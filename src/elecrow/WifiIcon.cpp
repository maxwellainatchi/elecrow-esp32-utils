#include "WifiIcon.h"
#include "Board.h"
#include "Draw.h"
#include "Net.h"
#include "Panel.h"

enum Icon : uint8_t { ICON_NONE, ICON_OUTLINE, ICON_FILLED, ICON_NO_INTERNET };
static Icon drawn = ICON_NONE;

static const int R = 32, CX = SCREEN_W - 34, CY = 40;   // outer arc radius, centre of the dot

static Icon wanted() {
  if (!net.connected()) return ICON_OUTLINE;
  return net.internet() ? ICON_FILLED : ICON_NO_INTERNET;
}

// A dot with three arcs above it, each spanning 45 degrees either side of straight up.
static bool inIcon(int dx, int dy) {    // relative to the dot's centre, dy upwards
  float r = sqrtf(dx * dx + dy * dy);
  if (r <= 5.2f) return true;
  if (dy < abs(dx)) return false;
  return (r > 8.8f && r <= 13.4f) || (r > 17.8f && r <= 22.4f) || (r > 26.9f && r <= 31.6f);
}

void drawWifiIcon() {
  Icon icon = wanted();
  for (int dy = -6; dy <= R; dy++)
    for (int dx = -R; dx <= R; dx++) {
      bool black = inIcon(dx, dy);
      if (black && icon == ICON_OUTLINE)
        black = !(inIcon(dx - 1, dy) && inIcon(dx + 1, dy) && inIcon(dx, dy - 1) && inIcon(dx, dy + 1));
      panel.pixel(CX + dx, CY - dy, !black);
    }
  if (icon == ICON_NO_INTERNET) {       // the X goes in the empty corner beside the dot
    const int x = CX + 11, y = CY - 6, n = 11;
    for (int i = 0; i < n; i++)
      for (int t = 0; t < 3; t++) { panel.pixel(x + i + t, y + i, false); panel.pixel(x + n - 1 - i + t, y + i, false); }
  }
  drawn = icon;
}

bool wifiIconChanged() { return wanted() != drawn; }

void refreshWifiIcon() {
  if (!wifiIconChanged()) return;
  drawWifiIcon();
  panel.show(REFRESH_PARTIAL);
}
