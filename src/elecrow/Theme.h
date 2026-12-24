// How the library's own screens (menu, Wi-Fi setup, network information) look, so they match the rest of a project.
#pragma once
#include "Draw.h"

struct Theme {
  const Font &title;          // about 23 to 26 px
  const Font &body;           // about 19 to 27 px: menu rows and instructions
  const Font &small;          // about 16 to 21 px: details and hints
  int titleTrack;             // extra space between the letters of a title
  // Draws the title at the top of a screen, in the first 60 rows. nullptr: centred, over a short line.
  void (*header)(const String &title);

  Theme(const Font &title, const Font &body, const Font &small, int titleTrack = 0, void (*header)(const String &) = nullptr)
      : title(title), body(body), small(small), titleTrack(titleTrack), header(header) {}

  void drawHeader(const String &text) const;
};
