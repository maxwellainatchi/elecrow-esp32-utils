// The MENU and EXIT buttons and the dial. Presses are caught by an interrupt and wait in a queue, so none
// are lost while the sketch is busy with a request or a screen refresh.
#pragma once
#include <stdint.h>

enum Key : uint8_t { KEY_NONE, KEY_MENU, KEY_EXIT, KEY_UP, KEY_DOWN, KEY_OK };   // up, down and OK are the dial

class Keys {
 public:
  void begin();                       // the board's own buttons
  void add(uint8_t pin, Key key);     // another button, wired between a free pin and GND. At most 3.

  bool waiting() { return tail != head; }
  Key  next();                        // takes the oldest press, or returns KEY_NONE
  Key  peek();                        // the same without taking it
  void drop() { tail = head; }        // forgets the presses so far
  uint32_t idleMs();                  // how long ago the last press was, or the start if there was none

 private:
  struct Button {
    uint8_t  pin;
    Key      key;
    Keys    *keys;
    // set in the interrupt
    uint32_t pressedAt;               // millis() of the last accepted press
    uint32_t releasedAt;              // millis() of the last release edge
    bool     down;                    // not seen released since the last accepted press
  };
  static void onEdge(void *button);

  Button  buttons[8] = {};
  uint8_t count = 0;
  // Oldest first. Only the interrupt moves head, and only the sketch moves tail.
  volatile Key     queue[8] = {};
  volatile uint8_t head = 0, tail = 0;
};

extern Keys keys;
