// The e-paper panel. Draw a picture (Draw.h), then show() it.
#pragma once
#include <stdint.h>

const int FRAME_BYTES = 27200;

enum Refresh : uint8_t {
  REFRESH_FAST,       // redraws everything, with one short flash. For a new screen, without clean() first.
  REFRESH_PARTIAL,    // changes only the pixels that differ, without flashing. Leaves faint ghosts over time.
};

class Panel {
 public:
  // After this many partial refreshes, the next one becomes a full redraw that clears the ghosts. 0: never.
  uint16_t cleanEvery = 0;

  void begin();       // powers the panel and clears it. Call once, from setup().
  void clear();       // starts a new, white picture. Without this, drawing adds to the picture already shown.
  void show(Refresh how = REFRESH_FAST);    // a partial refresh does nothing if the picture hasn't changed
  void clean();       // clears the panel to white. Removes every ghost, but flashes about 15 times over 3 s.

  // Ignores positions outside the screen.
  void pixel(int x, int y, bool white);

 private:
  uint8_t  picture[FRAME_BYTES];    // being drawn, in the panel's own layout
  uint8_t  shown[FRAME_BYTES];      // on the panel now
  uint16_t partials = 0;            // since the last refresh of another kind
};

extern Panel panel;
