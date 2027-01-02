// Installing new firmware over Wi-Fi: the screens, and the automatic updates.
//
//   UpdateInfo updates;                    // filled in by setup()
//   if (updateLoop(theme, updates)) ...    // at the start of loop(). True: draw the normal screen again
//   updateFirmware(theme, updates);        // from a menu row
#pragma once
#include "FirmwareUpdate.h"
#include "ServerUpdate.h"
#include "Theme.h"

struct UpdateInfo {
  String name;                  // what the project is called. The network for sending a file gets this name too: up to 32 characters.
  const char *mark = "";        // text that only this project's builds contain, such as "#my-project-firmware". See FirmwareUpdate.h.
  String built;                 // when this was built: __DATE__ and __TIME__ from the sketch

  // Updates from a server. Without all three of server, product and key, builds can only be sent as files.
  String server;                // "https://..." with no slash at the end
  const char *product = "";     // the project's name on the server
  const char *key = "";         // the public key that its builds are signed with, in PEM
  uint32_t version = 0;         // when this build was made, in unix time. 0: made by hand, which turns automatic updates off
};

// If there's a server, says whether it has a newer build, and a press of the dial installs it. Turning the dial
// down, or having no server or no Wi-Fi, opens the screen for sending a file.
//
// For a phone, the board opens its own network, so it doesn't matter which one the phone or the board is on. The
// screen shows a QR code to join it, and once a phone has, another one that opens the page for choosing the file.
// The board also stays on the home network, where a computer can send a build (extras/send_update.sh) with the
// address and code on the screen.
//
// Takes over until a build is installed, which restarts the board, or it's closed, or 10 minutes pass. Its
// screen stays on the panel until you show() the normal one, so do that next.
void updateFirmware(const Theme &theme, const UpdateInfo &info);

// Call this all the time from loop(), after the first screen has been drawn. It keeps a new build once the board has
// joined Wi-Fi, and goes back to the previous one if that hasn't happened 10 minutes after starting. Without this
// call, every update is undone at the next restart. (Or call FirmwareUpdate::confirm() yourself.)
//
// If there's a server, it also looks for a newer build every 5 minutes and installs it without asking, but not
// within a minute of a button press. A version that was undone isn't installed again by itself. Returns true if
// it has used the screen: show() the normal one again.
bool updateLoop(const Theme &theme, const UpdateInfo &info);
