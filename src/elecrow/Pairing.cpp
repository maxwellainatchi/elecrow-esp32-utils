#include "Pairing.h"
#include <qrcode.h>
#include "Board.h"
#include "Draw.h"

static void drawModules(esp_qrcode_handle_t qr) {
  const int cell = 7, n = esp_qrcode_get_size(qr), left = 48, top = (SCREEN_H - n * cell) / 2;
  for (int y = 0; y < n * cell; y++)
    for (int x = 0; x < n * cell; x++)
      if (esp_qrcode_get_module(qr, x / cell, y / cell)) px(left + x, top + y);
}

void drawQrCode(const String &text) {
  esp_qrcode_config_t cfg = ESP_QRCODE_CONFIG_DEFAULT();
  cfg.display_func = drawModules;
  cfg.max_qrcode_version = 4;       // up to 33 modules a side, which fits the panel's height
  esp_qrcode_generate(&cfg, text.c_str());
}

String wifiQrText(const String &name, const String &password) {
  String escaped;
  for (char c : name) {
    if (strchr("\\;,:\"", c)) escaped += '\\';   // these need a backslash
    escaped += c;
  }
  return "WIFI:T:WPA;S:" + escaped + ";P:" + password + ";;";
}

String randomCode() {
  const char set[] = "abcdefghjkmnpqrstuvwxyz";   // no digits, or letters that look alike on the panel
  String s;
  for (int i = 0; i < 10; i++) s += set[esp_random() % (sizeof set - 1)];
  return s;
}
