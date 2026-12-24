// Lines, boxes and text. Everything draws into the panel's next picture, in the colour `ink`.
// x runs right and y runs down from the top left corner. Text sits on a baseline.
#pragma once
#include <Arduino.h>

enum Ink : uint8_t { BLACK, WHITE };
extern Ink ink;               // BLACK unless you change it. Change it back when you're done.

// Bitmap fonts, made by extras/make_fonts.py. cap is the height of a digit.
struct Glyph { uint32_t off; uint8_t w, h; int8_t xo, yo; uint8_t adv; };
struct Font { const uint8_t *bmp; const Glyph *g; const char *chars; uint8_t cap; };

void px(int x, int y);
void hline(int x0, int x1, int y);            // both ends included
void vline(int x, int y0, int y1);
void line(int x0, int y0, int x1, int y1);
void box(int x, int y, int w, int h);         // filled

// `track` is extra space between letters. Characters the font doesn't have are skipped.
const Glyph *glyph(const Font &f, char c);    // nullptr if the font doesn't have it
int  textWidth(const Font &f, const String &s, int track = 0);
int  drawText(const Font &f, int x, int baseline, const String &s, int track = 0);   // returns where the next letter would go
void centerText(const Font &f, int cx, int baseline, const String &s, int track = 0);
void rightText(const Font &f, int right, int baseline, const String &s, int track = 0);
String fitText(const Font &f, String s, int w);   // shortened with "..." so it fits in w pixels
