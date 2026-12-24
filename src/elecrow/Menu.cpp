#include "Menu.h"
#include <WiFi.h>
#include "Board.h"
#include "Keys.h"
#include "Net.h"
#include "Panel.h"
#include "WifiIcon.h"

#define TIMEOUT_MS (2UL * 60UL * 1000UL)    // the menu closes after this long without a press

static const int X = 126, W = SCREEN_W - 2 * X, PAD = 14;
static const int TOP = 66, LIST_HEIGHT = 172, ROW_HEIGHT = 41, MAX_ROWS = 5;   // more rows than this scroll

void Menu::add(const String &name, std::function<MenuNext()> choose, Value value) {
  items.push_back({name, choose, value, nullptr});
}

void Menu::addSwitch(const String &name, std::function<bool()> isOn, std::function<void(bool)> set) {
  add(name, [=]() { set(!isOn()); return MENU_STAY; }, [=]() { return String(isOn() ? "On" : "Off"); });
}

void Menu::addPage(const String &name, std::function<void()> draw) {
  items.push_back({name, nullptr, nullptr, draw});
}

void Menu::drawList(int selected) {
  const int n = items.size(), rows = min(n, MAX_ROWS), rowH = min(ROW_HEIGHT, LIST_HEIGHT / max(rows, 1));
  const int first = max(0, min(selected - rows / 2, n - rows));    // keeps the selected row near the middle
  theme.drawHeader("MENU");
  for (int r = 0; r < rows; r++) {
    const Item &item = items[first + r];
    const int y = TOP + r * rowH;
    if (first + r == selected) {        // white on black
      box(X, y, W, rowH);
      ink = WHITE;
    }
    int end = drawText(theme.body, X + PAD, y + rowH / 2 + 9, item.name);
    if (item.value) {
      const int right = X + W - PAD;
      rightText(theme.small, right, y + rowH / 2 + 8, fitText(theme.small, item.value(), right - end - 24));
    }
    ink = BLACK;
  }
  for (int i = 0; i < 7; i++) {         // small arrows where the list goes on
    if (first > 0) hline(X + W + 16 - i, X + W + 16 + i, TOP + 14 + i);
    if (first + rows < n) hline(X + W + 16 - i, X + W + 16 + i, TOP + rows * rowH - 14 - i);
  }
  centerText(theme.small, SCREEN_W / 2, 259, "Turn the dial to move, press it to choose. EXIT closes the menu.");
}

void Menu::open() {
  if (items.empty()) return;
  int  selected = 0;
  bool inPage = false;                  // showing the selected row's page instead of the list
  auto draw = [&]() {
    panel.clear();
    if (inPage) items[selected].page(); else drawList(selected);
    drawWifiIcon();
  };

  Serial.println("[menu] open");
  keys.drop();                          // repeat presses made while the sketch was too busy to open the menu
  draw();
  panel.show();
  uint32_t lastUse = millis();
  while (millis() - lastUse < TIMEOUT_MS) {
    bool moved = false, turnedPage = false;
    while (keys.waiting()) {            // take every waiting press before the next (slow) redraw
      Key k = keys.next();
      lastUse = millis();
      if (k == KEY_EXIT) {
        Serial.println("[menu] closed");
        panel.clean();
        return;
      }
      if (inPage) {
        if (k == KEY_OK) { inPage = false; turnedPage = true; }
      } else if (k == KEY_UP || k == KEY_DOWN) {
        const int n = items.size();
        selected = (selected + (k == KEY_DOWN ? 1 : n - 1)) % n;
        moved = true;
      } else if (k == KEY_OK) {
        Item &item = items[selected];
        if (item.page) {
          inPage = turnedPage = true;
        } else {
          if (item.choose() == MENU_CLOSE) return;
          lastUse = millis();
          moved = true;
        }
      }
    }
    if (turnedPage) {
      draw();
      panel.show();
    } else if (moved || wifiIconChanged()) {
      draw();
      panel.show(REFRESH_PARTIAL);
    }
    delay(20);
  }
  Serial.println("[menu] timed out");
  panel.clean();
}

void Menu::addNetworkInfo() {
  addPage("Network information", [this]() {
    int y = 88;
    auto row = [&](const char *name, const String &value) {
      drawText(theme.small, X + PAD, y, name);
      drawText(theme.small, X + 184, y, fitText(theme.small, value, W - 184));
      y += 28;
    };
    theme.drawHeader("NETWORK INFORMATION");
    row("Network", net.ssid());
    if (net.connected()) {
      int rssi = WiFi.RSSI();
      const char *strength = rssi >= -60 ? "Strong" : rssi >= -70 ? "Good" : rssi >= -80 ? "Weak" : "Very weak";
      row("Status", net.internet() ? "Connected" : "Connected, but no internet");
      row("Signal", String(strength) + " (" + rssi + " dBm)");
      row("IP address", WiFi.localIP().toString());
      row("Router", WiFi.gatewayIP().toString());
    } else {
      row("Status", "Not connected");
    }
    row("MAC address", WiFi.macAddress());
    centerText(theme.small, SCREEN_W / 2, 259, "Press the dial to go back. EXIT closes the menu.");
  });
}
