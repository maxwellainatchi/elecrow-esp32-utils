#include "Keys.h"
#include <Arduino.h>
#include "Board.h"

#define SETTLE_MS   50UL      // a press must come this long after the button was last released
#define MIN_GAP_MS  300UL     // and this long after the previous accepted press
#define TURN_GAP_MS 120UL     // the same for turning the dial, which is done in quick steps

Keys keys;

void Keys::begin() {
  add(PIN_MENU, KEY_MENU);
  add(PIN_EXIT, KEY_EXIT);
  add(PIN_DIAL_UP, KEY_UP);
  add(PIN_DIAL_DOWN, KEY_DOWN);
  add(PIN_DIAL_PRESS, KEY_OK);
}

void Keys::add(uint8_t pin, Key key) {
  if (count == sizeof buttons / sizeof buttons[0]) return;
  Button &b = buttons[count++];
  b.pin = pin;
  b.key = key;
  b.keys = this;
  pinMode(pin, INPUT_PULLUP);
  attachInterruptArg(digitalPinToInterrupt(pin), onEdge, &b, CHANGE);
}

// Runs on both edges. Debounce: a press counts only if the button had been released for SETTLE_MS (filters
// bounce on both press and release) and the previous press was long enough ago.
void IRAM_ATTR Keys::onEdge(void *button) {
  Button &b = *(Button *)button;
  uint32_t now = millis();
  if (digitalRead(b.pin) == HIGH) {   // release (or bounce)
    b.releasedAt = now;
    b.down = false;
    return;
  }
  uint32_t gap = b.key == KEY_UP || b.key == KEY_DOWN ? TURN_GAP_MS : MIN_GAP_MS;
  if (b.down || now - b.releasedAt < SETTLE_MS || now - b.pressedAt < gap) return;
  b.down = true;
  b.pressedAt = now;
  Keys &k = *b.keys;
  uint8_t next = (k.head + 1) % sizeof k.queue;
  if (next == k.tail) return;         // full: drop the press
  k.queue[k.head] = b.key;
  k.head = next;
}

uint32_t Keys::idleMs() {
  uint32_t idle = millis();
  for (uint8_t i = 0; i < count; i++) idle = min(idle, (uint32_t)(millis() - buttons[i].pressedAt));
  return idle;
}

Key Keys::peek() { return waiting() ? queue[tail] : KEY_NONE; }

Key Keys::next() {
  Key k = peek();
  if (k != KEY_NONE) tail = (tail + 1) % sizeof queue;
  return k;
}
