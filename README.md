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
| `Menu` | An on-screen menu with actions, on/off switches and pages. More than five rows scroll |
| `net` | Joins the saved Wi-Fi network, and checks in the background that there's internet |
| `wifiSetup()` | Picks the home network from a phone: a QR code on the panel, then a page on the phone |
| `drawWifiIcon()` | The Wi-Fi symbol in the top right corner, with an X when there's no internet |
| `Theme` | The three fonts and the header that the library's own screens use, so they match the project |

Each header in `src/elecrow/` explains its part. `examples/Starter` is a complete small sketch to copy for a new project.

Wireless firmware updates aren't here yet. They're being written in gold-price-display first.

## Using it in a project

Add it as a submodule, so that each project stays on the version it was tested with:

```sh
git submodule add ../elecrow-esp32-utils.git firmware/libraries/elecrow-esp32-utils
arduino-cli compile --library firmware/libraries/elecrow-esp32-utils ...
```

To move a project to a newer version, run `git submodule update --remote` in it, test it, and commit the change.

It needs ESP32 board support 2.0.17, which ELECROW's display code is written for. 3.x is untested.

## Things to know

- `menu.open()` and `wifiSetup()` take over until they're done, and leave the panel white. Draw the normal screen after them.
- Drawing without `panel.clear()` first adds to the picture already on the panel.
- Partial refreshes leave faint ghosts. Set `panel.cleanEvery` to do a full redraw after that many.
- The chosen network is stored under the name `wifi` in the board's settings, so don't use that name for a project's own settings.
- Only one Elecrow board is supported. Its pins are in `src/elecrow/Board.h` and `src/elecrow/epd/`.

## Fonts

`#include <ElecrowFonts.h>` for Inter in three sizes, or make others with `extras/make_fonts.py`. Inter is under the SIL Open Font License (`extras/INTER-LICENSE.txt`).

## Where the code comes from

The panel driver in `src/elecrow/epd/` is ELECROW's, from their 5.79_WIFI_refresh example, with partial refresh added after GxEPD2's driver for this panel. The rest comes from gold-price-display.
