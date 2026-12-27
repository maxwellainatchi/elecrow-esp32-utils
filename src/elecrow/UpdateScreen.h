// The screen for installing new firmware over Wi-Fi.
#pragma once
#include "FirmwareUpdate.h"
#include "Theme.h"

struct UpdateInfo {
  String name;            // what the project is called
  const char *mark;       // text that only this project's builds contain, such as "#my-project-firmware". See FirmwareUpdate.h.
  String version;         // shown on the screen, to tell builds apart. __DATE__ and __TIME__ from the sketch will do.
  String hint;            // how to send a build, in one line
};

// Shows the board's address, a one-time code and a QR code, and accepts a new build from a computer
// (extras/send_update.sh) or a phone. Takes over until a build is installed, which restarts the board, or a
// button or the dial is pressed, or 10 minutes pass without a request. Leaves the panel clean, so draw the
// normal screen next.
//
// A new build has to call FirmwareUpdate::confirm(), or the next restart goes back to the old one.
void updateFirmware(const Theme &theme, const UpdateInfo &info);
