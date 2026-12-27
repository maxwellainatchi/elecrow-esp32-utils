// The smallest useful sketch: a screen with the time, a menu, Wi-Fi setup from a phone and wireless updates.
// Compile it with PartitionScheme=min_spiffs, which has room for a second copy of the firmware.
#include <ElecrowUtils.h>
#include <ElecrowFonts.h>
#include <time.h>

const char PROJECT[] = "Starter";
const char MARK[] = "#starter-firmware";      // change it with the name: updates from other projects are refused
const char BUILT[] = __DATE__ ", " __TIME__;
const Theme theme(INTER_26, INTER_21, INTER_16);
Menu menu(theme);
int  drawnMinute = -1;

void drawScreen() {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  drawnMinute = t.tm_min;
  char text[24] = "Waiting for the time";
  if (now > 1700000000) strftime(text, sizeof text, "%H:%M", &t);

  panel.clear();
  theme.drawHeader(PROJECT);
  centerText(INTER_26, SCREEN_W / 2, 145, text);
  centerText(INTER_16, SCREEN_W / 2, 259, net.connected() ? "Press MENU for settings." : "Press MENU to choose a Wi-Fi network.");
  drawWifiIcon();
}

void setup() {
  Serial.begin(115200);
  menu.add("Choose Wi-Fi network", [] { wifiSetup(theme, PROJECT); return MENU_CLOSE; }, [] { return net.ssid(); });
  menu.addNetworkInfo();
  menu.add("Update firmware", [] {
    updateFirmware(theme, {PROJECT, MARK, BUILT, "Run send_update.sh, or scan to send a file."});
    return MENU_CLOSE;
  });

  panel.cleanEvery = 30;
  panel.begin();
  keys.begin();
  net.begin();                  // or net.begin(WIFI_SSID, WIFI_PASSWORD) to start with a network
  if (net.ssid().length() == 0) wifiSetup(theme, PROJECT);
  else net.connect();
  net.watchInternet();
  configTzTime("EST5EDT,M3.2.0,M11.1.0", "pool.ntp.org");
  drawScreen();
  panel.show();
}

void loop() {
  if (net.connected()) FirmwareUpdate::confirm();   // this build works. Without this, an update is undone.

  if (keys.next() == KEY_MENU) {
    menu.open();
    drawScreen();
    panel.show();
  }
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  if (t.tm_min != drawnMinute) {
    drawScreen();
    panel.show(REFRESH_PARTIAL);
  }
  refreshWifiIcon();
  delay(20);
}
