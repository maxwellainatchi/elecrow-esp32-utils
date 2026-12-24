#include "Draw.h"
#include "Panel.h"

Ink ink = BLACK;

void px(int x, int y) { panel.pixel(x, y, ink == WHITE); }

void hline(int x0, int x1, int y) { for (int x = x0; x <= x1; x++) px(x, y); }
void vline(int x, int y0, int y1) { for (int y = y0; y <= y1; y++) px(x, y); }
void box(int x, int y, int w, int h) { for (int j = y; j < y + h; j++) hline(x, x + w - 1, j); }

void line(int x0, int y0, int x1, int y1) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
  while (true) {
    px(x0, y0);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * e;
    if (e2 >= dy) { e += dy; x0 += sx; }
    if (e2 <= dx) { e += dx; y0 += sy; }
  }
}

const Glyph *glyph(const Font &f, char c) {
  const char *at = c ? strchr(f.chars, c) : nullptr;
  return at ? &f.g[at - f.chars] : nullptr;
}

int textWidth(const Font &f, const String &s, int track) {
  int w = 0;
  for (size_t i = 0; i < s.length(); i++) if (const Glyph *g = glyph(f, s[i])) w += g->adv;
  return w + track * (s.length() > 0 ? s.length() - 1 : 0);
}

int drawText(const Font &f, int x, int baseline, const String &s, int track) {
  for (size_t i = 0; i < s.length(); i++) {
    const Glyph *g = glyph(f, s[i]);
    if (!g) continue;
    const int rowBytes = (g->w + 7) / 8;
    for (int j = 0; j < g->h; j++)
      for (int k = 0; k < g->w; k++)
        if (f.bmp[g->off + j * rowBytes + k / 8] & (0x80 >> (k % 8))) px(x + g->xo + k, baseline + g->yo + j);
    x += g->adv + track;
  }
  return x;
}

void centerText(const Font &f, int cx, int baseline, const String &s, int track) {
  drawText(f, (2 * cx - textWidth(f, s, track)) / 2, baseline, s, track);
}

void rightText(const Font &f, int right, int baseline, const String &s, int track) {
  drawText(f, right - textWidth(f, s, track), baseline, s, track);
}

String fitText(const Font &f, String s, int w) {
  if (textWidth(f, s) <= w) return s;
  while (s.length() && textWidth(f, s + "...") > w) s.remove(s.length() - 1);
  return s + "...";
}
