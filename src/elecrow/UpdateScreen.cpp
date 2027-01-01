#include "UpdateScreen.h"
#include <WiFi.h>
#include <Preferences.h>
#include <time.h>
#include "Board.h"
#include "Keys.h"
#include "Net.h"
#include "Pairing.h"
#include "Panel.h"

#define UPDATE_TIMEOUT_MS (10UL * 60UL * 1000UL)  // stop waiting for an update after this long
#define AUTO_MS       (5UL * 60UL * 1000UL)          // automatic checks, the first one this long after starting
#define AUTO_RETRY_MS (60UL * 60UL * 1000UL)         // after a build that couldn't be installed, since a try takes over the screen
#define AUTO_IDLE_MS  (60UL * 1000UL)                // wait until nobody has used the buttons for this long
#define CONFIRM_MS    (10UL * 60UL * 1000UL)         // a new build that hasn't joined Wi-Fi by then is undone

static String versionText(const UpdateInfo &info, uint32_t version) {
  if (version == 0) return info.built;
  time_t at = version;
  struct tm t;
  localtime_r(&at, &t);
  char day[20], hour[16];
  strftime(day, sizeof day, "%b %e, %Y, ", &t);
  strftime(hour, sizeof hour, "%I:%M %p", &t);
  return String(day) + (hour[0] == '0' ? hour + 1 : hour);
}

// ---- sending a file ----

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
  drawText(theme.small, x, 200, fitText(theme.small, "This version: " + versionText(info, info.version), w));
  drawText(theme.small, x, 248, "Press the dial or EXIT to cancel.");
  panel.show();
}

static void updateFromFile(const Theme &theme, const UpdateInfo &info) {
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

// ---- updates from a server ----

static bool hasServer(const UpdateInfo &info) { return info.server.length() && strlen(info.product) && strlen(info.key); }

static void drawServerUpdate(const Theme &theme, const UpdateInfo &info, const String &title, const String &detail, const String &hint) {
  const int cx = SCREEN_W / 2;
  panel.clear();
  theme.drawHeader("UPDATE FIRMWARE");
  centerText(theme.body, cx, 115, title);
  centerText(theme.small, cx, 150, detail);
  if (hint.length()) {
    centerText(theme.small, cx, 176, String(FirmwareUpdate::rolledBack() ? "The last update didn't work, so it was undone. " : "")
                                         + "This version: " + versionText(info, info.version));
    centerText(theme.small, cx, 226, hint);
    centerText(theme.small, cx, 250, "Turn the dial down to send a file instead. Press EXIT to go back.");
  }
  panel.show();
}

// Installs the build that u found and restarts into it. Returns only if that fails.
static void installUpdate(const Theme &theme, const UpdateInfo &info, ServerUpdate &u) {
  drawServerUpdate(theme, info, "Downloading the update", "Keep the display plugged in.", "");
  if (!u.install()) return;
  Preferences prefs;
  prefs.begin("update", false);
  prefs.putUInt("installed", u.newest());
  prefs.end();
  drawServerUpdate(theme, info, "Update installed", "Restarting", "");
  delay(500);
  ESP.restart();
}

void updateFirmware(const Theme &theme, const UpdateInfo &info) {
  if (!hasServer(info) || !net.connected()) return updateFromFile(theme, info);
  ServerUpdate u(info.product, info.key, info.version);
  panel.clean();
  for (bool install = false;;) {
    if (install) {
      installUpdate(theme, info, u);
    } else {
      drawServerUpdate(theme, info, "Looking for a new version", "", "");
      u.check(info.server);
    }
    if (u.error().length())
      drawServerUpdate(theme, info, install ? "The update didn't work" : "Couldn't check for a new version", u.error(), "Press the dial to try again.");
    else if (u.available())
      drawServerUpdate(theme, info, "A new version is ready", "New version: " + versionText(info, u.newest()), "Press the dial to install it.");
    else
      drawServerUpdate(theme, info, "This is the newest version", info.version ? "The display also checks by itself every 5 minutes." : "", "Press the dial to check again.");

    keys.drop();                    // only presses made after seeing this screen count
    Key k = KEY_NONE;
    for (uint32_t start = millis(); k == KEY_NONE || k == KEY_UP; delay(20)) {
      k = keys.next();
      if (millis() - start >= UPDATE_TIMEOUT_MS) k = KEY_EXIT;
    }
    if (k == KEY_DOWN) return updateFromFile(theme, info);
    if (k != KEY_OK) break;
    install = u.error().length() == 0 && u.available();
  }
  Serial.println("[update] closed");
  panel.clean();
}

// Checks the server from time to time and installs a newer build without asking. Leaves alone a build without a
// version, which was made by hand, and doesn't install the same version twice: if this isn't that version, it was
// undone or replaced on purpose. The menu can still install it.
static bool autoUpdate(const Theme &theme, const UpdateInfo &info) {
  static uint32_t last = 0, wait = AUTO_MS;
  if (info.version == 0 || !hasServer(info) || millis() - last < wait) return false;
  if (keys.idleMs() < AUTO_IDLE_MS) return false;
  last = millis();
  wait = AUTO_MS;
  if (!net.connected()) return false;
  ServerUpdate u(info.product, info.key, info.version);
  if (!u.check(info.server)) return false;
  Preferences prefs;
  prefs.begin("update", false);
  uint32_t installed = prefs.getUInt("installed", 0);
  prefs.end();
  if (!u.available() || u.newest() == installed) return false;
  if (keys.waiting()) {             // pressed during the check: do that first, and check again once it's quiet
    wait = 0;
    return false;
  }
  wait = AUTO_RETRY_MS;
  panel.clean();
  installUpdate(theme, info, u);
  panel.clean();
  return true;
}

bool updateLoop(const Theme &theme, const UpdateInfo &info) {
  // A build that can't join goes back to the previous one by restarting, since nobody may be there to do it.
  if (net.connected()) FirmwareUpdate::confirm();
  else if (millis() >= CONFIRM_MS && FirmwareUpdate::unconfirmed()) {
    Serial.println("[update] no Wi-Fi with the new build, going back");
    ESP.restart();
  }
  return autoUpdate(theme, info);
}
