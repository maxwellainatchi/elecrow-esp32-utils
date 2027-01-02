// Choosing the home network from a phone.
#pragma once
#include <functional>
#include "Theme.h"

// One more box on the page, for something else the project needs, such as an API key.
struct SetupField {
  String label;
  String help;                // under the box
  String helpSet;             // the same when the board has a value already. Leaving the box empty keeps that.
  bool   hasValue;            // it has one now
  bool   secret;              // hide what's typed
  std::function<String(const String &)> check;    // returns what's wrong with a value, or "". May be nullptr.
  std::function<void(const String &)>   save;     // called with a new value once a network is joined
};

// Opens the board's own network and shows a QR code to join it. A page on the phone then lists the networks
// nearby and takes the password, which saved networks don't need again. The choice goes to net.save(), and the board joins it.
//
// Takes over until a network is joined, a button or the dial is pressed, or nobody has used the page for 10
// minutes. Returns true if a network was joined. Otherwise the old one is being joined again. Either way its
// screen stays on the panel until you show() the normal one, so do that next.
//
// `name` is what the project is called: the board's own network gets this name, and so does the page. Up to 32
// characters.
bool wifiSetup(const Theme &theme, const String &name, const SetupField *extra = nullptr);
