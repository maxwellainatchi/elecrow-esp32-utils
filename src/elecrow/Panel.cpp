#include "Panel.h"
#include <Arduino.h>
#include "Board.h"
#include "epd/epd_ssd1683.h"

Panel panel;

static void wake() {          // the panel sleeps after every refresh, and only a reset wakes it
  EPD_GPIOInit();
  EPD_FastMode1Init();
}

void Panel::begin() {
  pinMode(PIN_SCREEN_POWER, OUTPUT);
  digitalWrite(PIN_SCREEN_POWER, HIGH);
  clear();
  clean();
}

void Panel::clear() { memset(picture, 0xFF, FRAME_BYTES); }

// The panel is mounted upside down, and its two controllers have 8 unused columns between them.
void Panel::pixel(int x, int y, bool white) {
  if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return;
  int X = 799 - (x >= SCREEN_W / 2 ? x + 8 : x), Y = SCREEN_H - 1 - y;
  uint8_t &b = picture[Y * 100 + X / 8], bit = 0x80 >> (X % 8);
  if (white) b |= bit; else b &= ~bit;
}

void Panel::clean() {
  wake();
  EPD_Display_Clear();
  EPD_Update();
  memset(shown, 0xFF, FRAME_BYTES);
  partials = 0;
}

void Panel::show(Refresh how) {
  if (how == REFRESH_PARTIAL) {
    if (!memcmp(shown, picture, FRAME_BYTES)) return;
    if (cleanEvery && partials >= cleanEvery) {
      clean();
      how = REFRESH_FAST;
    }
  }
  wake();
  if (how == REFRESH_PARTIAL) {
    EPD_DisplayPrevious(shown);
    EPD_Display(picture);
    EPD_PartUpdate();
    partials++;
  } else {
    EPD_Display(picture);
    EPD_FastUpdate();
    partials = 0;
  }
  EPD_DeepSleep();
  memcpy(shown, picture, FRAME_BYTES);
}
