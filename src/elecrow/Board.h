// Facts about the CrowPanel 5.79". The panel's own pins are in epd/epd_bus.h.
#pragma once
#include <stdint.h>

const int SCREEN_W = 792, SCREEN_H = 272;

const uint8_t PIN_SCREEN_POWER = 7;
const uint8_t PIN_MENU = 2, PIN_EXIT = 1;                         // the two buttons
const uint8_t PIN_DIAL_UP = 6, PIN_DIAL_DOWN = 4, PIN_DIAL_PRESS = 5;   // the dial (a rotary switch)
