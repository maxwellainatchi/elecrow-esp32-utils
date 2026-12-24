// The Wi-Fi symbol in the top right corner: filled when connected, outlined when not, and filled with an X
// when connected without internet (needs net.watchInternet()).
#pragma once

void drawWifiIcon();          // covers x 726 to 790 and y 8 to 46
bool wifiIconChanged();       // the icon last drawn is out of date

// Updates the icon on the panel if it's out of date, leaving the rest of the screen alone. Call from loop().
void refreshWifiIcon();
