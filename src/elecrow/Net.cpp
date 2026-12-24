#include "Net.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include "Keys.h"

#define CHECK_MS   60000UL    // how often to check for internet while it's working
#define RECHECK_MS 15000UL    // and while it isn't
#define FAILS      2          // failed checks in a row before calling it "no internet"

// Plain-HTTP addresses that answer 204 with no body. A captive portal answers something else.
static const char *const CHECK_URLS[] = {"http://connectivitycheck.gstatic.com/generate_204",
                                         "http://cp.cloudflare.com/generate_204"};

Net net;

void Net::begin(const String &ssid, const String &pass) {
  name = ssid;
  password = pass;
  Preferences prefs;
  prefs.begin("wifi", true);
  if (prefs.isKey("ssid")) {
    name = prefs.getString("ssid");
    password = prefs.getString("pass");
  }
  prefs.end();
}

void Net::save(const String &ssid, const String &pass) {
  name = ssid;
  password = pass;
  Preferences prefs;
  prefs.begin("wifi", false);
  prefs.putString("pass", password);
  prefs.putString("ssid", name);
  prefs.end();
}

bool Net::connected() { return WiFi.status() == WL_CONNECTED; }

void Net::connectLater() {
  if (name.length() == 0) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(name.c_str(), password.c_str());
}

bool Net::connect() {
  if (connected()) return true;
  if (name.length() == 0) {
    problem = "No Wi-Fi network has been chosen";
    return false;
  }
  Serial.printf("[wifi] connecting to %s\n", name.c_str());
  connectLater();
  for (int i = 0; i < 40 && !connected() && !keys.waiting(); i++) { delay(500); Serial.print("."); }
  Serial.println();
  if (!connected()) {
    Serial.println("[wifi] FAILED");
    problem = WiFi.status() == WL_NO_SSID_AVAIL ? "Wi-Fi network not found" : "Couldn't join the Wi-Fi network";
    return false;
  }
  problem = "";
  Serial.print("[wifi] connected, IP "); Serial.println(WiFi.localIP());
  return true;
}

static bool internetReachable() {
  for (const char *url : CHECK_URLS) {
    WiFiClient client;
    HTTPClient http;
    http.setConnectTimeout(5000);
    http.setTimeout(5000);
    if (!http.begin(client, url)) continue;
    int code = http.GET();
    http.end();
    if (code == 204) return true;
  }
  return false;
}

void Net::watchInternet() { xTaskCreate(watch, "internet", 8192, this, 1, nullptr); }

// Its own task, so a slow check never holds up the buttons or the screen.
void Net::watch(void *arg) {
  Net &n = *(Net *)arg;
  int fails = 0;
  while (true) {
    if (!n.connected()) {
      fails = 0;
      n.reachable = true;     // unknown: count as reachable after a reconnect until a check says otherwise
      delay(1000);
      continue;
    }
    bool ok = internetReachable();
    if (!n.connected()) continue;
    fails = ok ? 0 : fails + 1;
    bool now = fails < FAILS && (ok || n.reachable);
    if (now != n.reachable) Serial.printf("[net] internet %s\n", now ? "reachable" : "NOT reachable");
    n.reachable = now;
    delay(ok ? CHECK_MS : RECHECK_MS);
  }
}
