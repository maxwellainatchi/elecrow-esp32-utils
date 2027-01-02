// What a phone or computer needs to reach the board: a QR code to scan and a code to type.
#pragma once
#include <Arduino.h>

const int QR_RIGHT = 300;           // text beside a QR code starts here

void   drawQrCode(const String &text);    // on the left side of the screen. Up to about 60 characters.
String wifiQrText(const String &name, const String &password);   // for a QR code that joins a Wi-Fi network
String randomCode();                      // 10 letters that are easy to tell apart. Show it only on the panel.
