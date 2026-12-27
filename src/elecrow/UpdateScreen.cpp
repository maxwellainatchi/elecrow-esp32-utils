#include "UpdateScreen.h"
#include <WiFi.h>
#include "Board.h"
#include "Keys.h"
#include "Net.h"
#include "Pairing.h"
#include "Panel.h"

#define UPDATE_TIMEOUT_MS (10UL * 60UL * 1000UL)  // stop waiting for an update after this long

// address: "" while the board isn't on a network.
static void drawUpdate(const Theme &theme, const UpdateInfo &info, const FirmwareUpdate &u, const String &address) {
  panel.clear();
  if (u.state() != FirmwareUpdate::WAITING) {
    bool receiving = u.state() == FirmwareUpdate::RECEIVING;
    theme.drawHeader("UPDATE FIRMWARE");
    centerText(theme.body, SCREEN_W / 2, 135, receiving ? "Receiving the update" : "Update installed");
    centerText(theme.small, SCREEN_W / 2, 170, receiving ? "Keep the display plugged in." : "Restarting");
    panel.show();
    return;
  }

  const int x = QR_RIGHT, w = SCREEN_W - x - 16;
  drawText(theme.title, x, 48, "UPDATE FIRMWARE", theme.titleTrack);
  if (address.length()) {
    drawQrCode("http://" + address + "/#" + u.code());
    drawText(theme.body, x, 90, "Address: " + address);
    drawText(theme.body, x, 124, "Code: " + u.code());
  } else {
    drawText(theme.body, x, 90, "Not connected to Wi-Fi.");
    drawText(theme.body, x, 124, "Updates need a connection.");
  }
  hline(x, SCREEN_W - 24, 146);
  String note = info.hint;
  if (u.error().length()) note = u.error();
  else if (FirmwareUpdate::rolledBack()) note = "The last update didn't work, so it was undone.";
  drawText(theme.small, x, 176, fitText(theme.small, note, w));
  drawText(theme.small, x, 200, fitText(theme.small, "This version: " + info.version, w));
  drawText(theme.small, x, 248, "Press the dial or EXIT to cancel.");
  panel.show();
}

void updateFirmware(const Theme &theme, const UpdateInfo &info) {
  FirmwareUpdate u(info.mark, info.name.c_str());
  auto addressNow = []() { return net.connected() ? WiFi.localIP().toString() : String(""); };
  String address = addressNow(), errorShown;
  bool drewReceiving = false;
  u.onReceiving = [&]() { drewReceiving = true; drawUpdate(theme, info, u, address); };
  u.begin(randomCode());
  Serial.println("[update] waiting");
  panel.clean();
  drawUpdate(theme, info, u, address);

  const char *result = nullptr;
  while (!result) {
    u.handle();
    if (u.state() == FirmwareUpdate::INSTALLED) {
      drawUpdate(theme, info, u, address);    // also gives the sender time to get the answer
      u.stop();
      delay(500);
      ESP.restart();
    }
    if (drewReceiving || u.error() != errorShown || addressNow() != address) {
      errorShown = u.error();
      address = addressNow();
      drewReceiving = false;
      drawUpdate(theme, info, u, address);
    }
    Key k = keys.next();            // turning the dial does nothing here
    if (k == KEY_MENU || k == KEY_EXIT || k == KEY_OK) result = "cancelled";
    else if (millis() - u.lastUse() >= UPDATE_TIMEOUT_MS) result = "timed out";
    delay(2);
  }
  Serial.printf("[update] %s\n", result);
  u.stop();
  keys.drop();
  panel.clean();
}
