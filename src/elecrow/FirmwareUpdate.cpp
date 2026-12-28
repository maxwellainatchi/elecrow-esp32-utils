#include "FirmwareUpdate.h"
#include <Update.h>
#include <esp_ota_ops.h>

// The Arduino core normally confirms a new build before setup() runs, which would accept one that crashes there.
extern "C" bool verifyRollbackLater() { return true; }

static const char CODE_HEADER[] = "X-Update-Code";

static const char PAGE[] = R"html(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Update @@NAME@@</title>
<style>
*{box-sizing:border-box}
body{margin:0 auto;max-width:440px;padding:28px 20px 40px;background:#fff;color:#111;font:17px/1.45 -apple-system,system-ui,Roboto,sans-serif}
h1{font:500 27px/1.2 Georgia,serif;margin:0 0 6px}
p{margin:0 0 18px;color:#555}
input{display:block;width:100%;font:inherit;padding:12px;margin:6px 0 18px;border:1px solid #888;border-radius:8px;background:#fff;color:#111}
button{width:100%;font:inherit;font-weight:600;padding:14px;border:0;border-radius:8px;background:#111;color:#fff}
button:disabled{background:#767676}
#r{color:#111;margin:20px 0 0}
</style></head><body>
<h1>Update @@NAME@@</h1>
<p>Choose the firmware file, which ends in .ino.bin.</p>
<form>
<label for="f">Firmware file</label><input id="f" type="file" required>
<label for="c">Code on the display</label><input id="c" required autocomplete="off" autocapitalize="off" autocorrect="off" spellcheck="false">
<button>Install</button></form>
<p id="r" role="status"></p>
<script>
const $=i=>document.getElementById(i),b=document.querySelector('button');
$('c').value=location.hash.slice(1);
document.querySelector('form').onsubmit=e=>{
  e.preventDefault();
  const x=new XMLHttpRequest(),end=t=>{$('r').textContent=t;b.disabled=false};
  x.open('PUT','/update');
  x.setRequestHeader('X-Update-Code',encodeURIComponent($('c').value.trim().toLowerCase()));
  x.upload.onprogress=p=>{$('r').textContent='Sending: '+Math.round(100*p.loaded/p.total)+'%'};
  x.onload=()=>end(x.responseText);
  x.onerror=()=>end('The connection was lost. Look at the display for the result.');
  b.disabled=true;$('r').textContent='Sending';
  x.send($('f').files[0]);
};
</script></body></html>)html";

void FirmwareUpdate::sendPage() {
  String page = PAGE;
  page.replace("@@NAME@@", name_);
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "text/html", page);
}

void FirmwareUpdate::begin(const String &code) {
  code_ = code;
  error_ = "";
  state_ = WAITING;
  lastUse_ = millis();
  static const char *headers[] = {CODE_HEADER};
  server_.collectHeaders(headers, 1);
  server_.on("/", HTTP_GET, [this]() { lastUse_ = millis(); sendPage(); });
  // The build is the plain request body. A form upload would hang here if the sender vanished half way,
  // because the library waits for form data without a time limit.
  server_.on("/update", HTTP_PUT, [this]() {
    if (state_ != INSTALLED && error_.length() == 0) fail("No firmware was received.");
    server_.send(state_ == INSTALLED ? 200 : wrongCode_ ? 403 : 400, "text/plain",
                 state_ == INSTALLED ? String("Installed. The display is restarting.") : error_);
  }, [this]() { receive(); });
  server_.onNotFound([this]() { server_.send(404, "text/plain", "Not found"); });
  server_.begin();
}

void FirmwareUpdate::handle() {
  server_.handleClient();
}

void FirmwareUpdate::fail(const String &why) {
  if (Update.isRunning()) Update.abort();
  state_ = WAITING;
  error_ = why;
  Serial.println("[update] failed: " + why);
}

// Called by the web server for each piece of the request body.
void FirmwareUpdate::receive() {
  HTTPRaw &raw = server_.raw();
  lastUse_ = millis();
  if (raw.status == RAW_START) {
    server_.waitLonger();
    error_ = "";
    matched_ = 0;
    state_ = WAITING;
    int size = server_.clientContentLength();
    wrongCode_ = server_.header(CODE_HEADER) != code_;
    if (wrongCode_) return fail("Wrong code. Use the one on the display.");
    if (size <= 0) return fail("No firmware was received.");
    Serial.printf("[update] receiving %d bytes\n", size);
    confirm();                // this build becomes the one to go back to
    if (!Update.begin(size))
      return fail(Update.getError() == UPDATE_ERROR_SIZE ? String("That file is too big.")
                                                         : String("Can't install it: ") + Update.errorString());
    state_ = RECEIVING;
    if (onReceiving) onReceiving();
  } else if (state_ != RECEIVING) {
    return;                   // already refused: let the rest go by, so the sender gets the answer
  } else if (raw.status == RAW_WRITE) {
    for (size_t i = 0; i < raw.currentSize && mark_[matched_]; i++)
      matched_ = raw.buf[i] == mark_[matched_] ? matched_ + 1 : raw.buf[i] == mark_[0];
    if (Update.write(raw.buf, raw.currentSize) != raw.currentSize)
      fail(Update.getError() == UPDATE_ERROR_MAGIC_BYTE ? String("That isn't a firmware file.")
                                                        : String("Couldn't save it: ") + Update.errorString());
  } else if (raw.status == RAW_ABORTED) {
    fail("The connection was lost.");
  } else if (raw.status == RAW_END) {
    if (mark_[matched_]) fail("That file isn't firmware for this display.");
    else if (!Update.end()) fail("The file is damaged. Try sending it again.");   // checks the build's own checksum
    else {
      state_ = INSTALLED;
      Serial.println("[update] installed");
    }
  }
}

void FirmwareUpdate::confirm() {
  static bool checked = false;
  if (checked) return;
  checked = true;
  if (unconfirmed() && esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) Serial.println("[update] new build confirmed");
}

bool FirmwareUpdate::unconfirmed() {
  esp_ota_img_states_t state;
  return esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK && state == ESP_OTA_IMG_PENDING_VERIFY;
}

bool FirmwareUpdate::rolledBack() { return esp_ota_get_last_invalid_partition() != nullptr; }
