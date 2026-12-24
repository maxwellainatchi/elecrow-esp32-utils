#include "Theme.h"
#include "Board.h"

void Theme::drawHeader(const String &text) const {
  if (header) { header(text); return; }
  centerText(title, SCREEN_W / 2, 34, text, titleTrack);
  hline(SCREEN_W / 2 - 58, SCREEN_W / 2 + 58, 50);
}
