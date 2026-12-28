#include "ServerUpdate.h"
#include "FirmwareUpdate.h"
#include <HTTPClient.h>
#include <Update.h>
#include <WiFiClientSecure.h>
#include <mbedtls/base64.h>
#include <mbedtls/pk.h>
#include <mbedtls/sha256.h>
#include <memory>

#define STALL_MS    15000UL                 // give up when nothing has arrived for this long
#define DOWNLOAD_MS (5UL * 60UL * 1000UL)   // or when the whole download takes longer than this

bool ServerUpdate::fail(const String &why) {
  error_ = why;
  Serial.println("[update] failed: " + why);
  return false;
}

// The certificate isn't checked, because the signature is.
static std::unique_ptr<WiFiClient> clientFor(const String &url) {
  if (!url.startsWith("https:")) return std::unique_ptr<WiFiClient>(new WiFiClient);
  auto *secure = new WiFiClientSecure;
  secure->setInsecure();
  return std::unique_ptr<WiFiClient>(secure);
}

static bool signedBy(const char *key, const String &text, const String &signature) {
  uint8_t sig[MBEDTLS_PK_SIGNATURE_MAX_SIZE], hash[32];
  size_t sigLen = 0;
  if (mbedtls_base64_decode(sig, sizeof sig, &sigLen, (const uint8_t *)signature.c_str(), signature.length()) != 0) return false;
  mbedtls_sha256_ret((const uint8_t *)text.c_str(), text.length(), hash, 0);
  mbedtls_pk_context pk;
  mbedtls_pk_init(&pk);
  bool ok = mbedtls_pk_parse_public_key(&pk, (const uint8_t *)key, strlen(key) + 1) == 0
         && mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, hash, sizeof hash, sig, sigLen) == 0;
  mbedtls_pk_free(&pk);
  return ok;
}

// text: a line with tab-separated fields, then a line with its signature.
bool ServerUpdate::readDescription(const String &text) {
  int end = text.indexOf('\n');
  if (end < 0) return false;
  String line = text.substring(0, end + 1), signature = text.substring(end + 1);
  signature.trim();
  if (!signedBy(key_, line, signature)) return false;

  String start = String("display-firmware\t1\t") + product_ + "\t";
  char hex[65];
  unsigned version, size;
  if (!line.startsWith(start) || sscanf(line.c_str() + start.length(), "%u\t%u\t%64[0-9a-f]", &version, &size, hex) != 3
      || strlen(hex) != 64) return false;
  for (int i = 0; i < 32; i++) sscanf(hex + 2 * i, "%2hhx", &hash_[i]);
  size_ = size;
  newest_ = version;
  return true;
}

bool ServerUpdate::check(const String &server) {
  newest_ = 0;
  error_ = "";
  url_ = server + "/firmware/" + product_;
  auto client = clientFor(url_);
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(10000);
  int code = http.begin(*client, url_) ? http.GET() : -1;
  String text = code == 200 && http.getSize() < 1000 ? http.getString() : String("");
  http.end();
  if (code == 404) return fail("The server has no firmware yet.");
  if (code < 0) return fail("Can't reach the server.");
  if (code != 200) return fail("The server answered with error " + String(code) + ".");
  if (!readDescription(text)) return fail("The server's firmware isn't signed correctly.");
  Serial.printf("[update] the server has version %u, this is %u\n", newest_, version_);
  return true;
}

bool ServerUpdate::install() {
  error_ = "";
  if (!available()) return fail("There is nothing new to install.");
  String url = url_ + "/" + String(newest_) + ".bin";
  auto client = clientFor(url);
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(10000);
  int code = http.begin(*client, url) ? http.GET() : -1;
  if (code != 200) {
    http.end();
    return fail(code < 0 ? String("Can't reach the server.") : "The server answered with error " + String(code) + ".");
  }
  if (http.getSize() != (int)size_) {
    http.end();
    return fail("The download has the wrong size.");
  }

  Serial.printf("[update] downloading %u bytes\n", size_);
  FirmwareUpdate::confirm();                // this build becomes the one to go back to
  if (!Update.begin(size_)) {
    http.end();
    return fail(String("Can't install it: ") + Update.errorString());
  }
  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  mbedtls_sha256_starts_ret(&sha, 0);
  std::unique_ptr<uint8_t[]> buf(new uint8_t[4096]);
  size_t got = 0;
  uint32_t started = millis(), lastData = started;
  String why;
  while (got < size_ && why.length() == 0) {
    int n = client->available() ? client->read(buf.get(), min<size_t>(4096, size_ - got)) : 0;
    if (n > 0) {
      mbedtls_sha256_update_ret(&sha, buf.get(), n);
      if (Update.write(buf.get(), n) != (size_t)n) why = String("Couldn't save it: ") + Update.errorString();
      got += n;
      lastData = millis();
    } else if (!client->connected() || millis() - lastData >= STALL_MS) {
      why = "The connection was lost.";
    } else {
      delay(2);
    }
    if (millis() - started >= DOWNLOAD_MS) why = "The download took too long.";
  }
  http.end();
  uint8_t hash[32];
  mbedtls_sha256_finish_ret(&sha, hash);
  mbedtls_sha256_free(&sha);
  if (why.length() == 0 && memcmp(hash, hash_, sizeof hash) != 0) why = "The download was damaged.";
  if (why.length()) {
    Update.abort();
    return fail(why);
  }
  if (!Update.end()) return fail(String("Can't install it: ") + Update.errorString());   // also makes it the one that starts next
  Serial.println("[update] installed");
  return true;
}
