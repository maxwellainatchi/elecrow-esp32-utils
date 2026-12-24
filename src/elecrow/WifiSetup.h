// Choosing the home network from a phone.
#pragma once
#include "Theme.h"

// Opens the board's own network and shows a QR code to join it. A page on the phone then lists the networks
// nearby and takes the password. The choice goes to net.save(), and the board joins it.
//
// Takes over until a network is joined, a button or the dial is pressed, or nobody has used the page for 10
// minutes. Returns true if a network was joined. Otherwise the old one is being joined again. Either way the
// panel is left clean, so draw the normal screen next.
//
// `name` is what the project is called: the board's own network gets this name, and so does the page. Up to 32
// characters.
bool wifiSetup(const Theme &theme, const String &name);
