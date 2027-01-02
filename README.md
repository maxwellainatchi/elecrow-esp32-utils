# Elecrow ESP32 Utils

Shared code for projects on the Elecrow CrowPanel 5.79" e-paper display (ESP32-S3, 792 x 272). A sketch gets the screen, the buttons, a menu and Wi-Fi setup from here, and only has to fetch its data and draw it.

```cpp
#include <ElecrowUtils.h>
```

| Part | What it does |
| --- | --- |
| `panel` | The e-paper panel: `clear()`, draw, then `show()`. A partial refresh changes only what differs, without flashing |
| Drawing | `drawText`, `centerText`, `rightText`, `fitText`, `line`, `box` and so on, in the colour `ink` |
| `keys` | MENU, EXIT and the dial. Presses wait in a queue while the sketch is busy |
| `updateFirmware()` | Installs a new build over Wi-Fi, sent from a computer or phone, or fetched from a server |
| `updateLoop()` | Keeps a new build that works, undoes one that doesn't, and installs new versions from the server by itself |
| `Menu` | An on-screen menu with actions, on/off switches and pages. More than five rows scroll |
| `net` | Remembers the last 8 Wi-Fi networks, joins one that's in range, and checks in the background that there's internet |
| `wifiSetup()` | Picks the home network from a phone: a QR code on the panel, then a page on the phone. The page can take one more value, such as an API key |
| `drawWifiIcon()` | The Wi-Fi symbol in the top right corner, with an X when there's no internet |
| `Theme` | The three fonts and the header that the library's own screens use, so they match the project |

Each header in `src/elecrow/` explains its part. `examples/Starter` is a complete small sketch to copy for a new project.

## Using it in a project

Add it as a submodule, so that each project stays on the version it was tested with:

```sh
git submodule add ../elecrow-esp32-utils.git firmware/libraries/elecrow-esp32-utils
arduino-cli compile --library firmware/libraries/elecrow-esp32-utils ...
```

To move a project to a newer version, run `git submodule update --remote` in it, test it, and commit the change.

It needs ESP32 board support 2.0.17, which ELECROW's display code is written for. 3.x is untested.

## Wireless updates

1. Compile with `PartitionScheme=min_spiffs`, which has two slots of 1.9 MB. A board that had another scheme needs one USB flash to change it.
2. Fill in an `UpdateInfo`, with a mark that only this project's builds contain, and add a menu row that calls `updateFirmware()`.
3. Call `updateLoop()` from `loop()`. It keeps a new build once the board has joined Wi-Fi. **Without it, every update is undone at the next restart.**
4. Open the update screen and run `bash extras/send_update.sh path/to/project.ino.bin` on a computer on the same network. A phone can send the file too, on any network: the board opens its own, and the screen shows a QR code to join it and then one for the page.

A new build goes into the spare slot, so a lost connection, a damaged file or another project's file leaves the current one in place. If a new build crashes or can't join Wi-Fi within 10 minutes, the board goes back to the old one.

Sent files cross the home network unencrypted, and a build contains whatever is in `secrets.h`. Don't share or publish build files made with a filled-in one.

### From a server

With a server address, a product name and a public key in `UpdateInfo`, the board also checks for a newer version every 5 minutes and installs it without asking, once nobody has pressed a button for a minute. If a download or install fails, it tries again after an hour. "Update firmware" does the same at once.

- The board installs only a build that is signed with the matching private key, is for that product and is newer than its own. It doesn't trust the server or the connection.
- Compile with `-DFIRMWARE_VERSION=<unix time>` and pass that as `version`. A build without a version never updates by itself.
- Builds on the server must be made with an empty `secrets.h`, because anyone can download them.
- The server is in subway-display (`server/src/firmware.ts`). gold-price-display has the scripts that make the key, and that sign and upload a build.

## Things to know

- `menu.open()`, `wifiSetup()` and `updateFirmware()` take over until they're done, and leave the panel white. Draw the normal screen after them.
- Drawing without `panel.clear()` first adds to the picture already on the panel.
- Partial refreshes leave faint ghosts. Set `panel.cleanEvery` to do a full redraw after that many.
- With several saved networks, `net.connect()` prefers the last used one and looks for the others only when none is joined. It doesn't switch while the current one works.
- The chosen networks are stored under the name `wifi` in the board's settings, so don't use that name for a project's own settings. The same goes for `update`, which holds the version last installed from the server.
- Only one Elecrow board is supported. Its pins are in `src/elecrow/Board.h` and `src/elecrow/epd/`.

## Fonts

`#include <ElecrowFonts.h>` for Inter in three sizes, or make others with `extras/make_fonts.py`. Inter is under the SIL Open Font License (`extras/INTER-LICENSE.txt`).

## Where the code comes from

The panel driver in `src/elecrow/epd/` is ELECROW's, from their 5.79_WIFI_refresh example, with partial refresh added after GxEPD2's driver for this panel. The rest comes from gold-price-display.
