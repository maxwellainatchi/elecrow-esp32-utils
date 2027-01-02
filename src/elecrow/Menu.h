// The on-screen menu. Turning the dial moves, pressing it chooses, and EXIT closes. Add the rows in setup(),
// and call open() when MENU is pressed.
#pragma once
#include <functional>
#include <vector>
#include "Theme.h"

enum MenuNext : uint8_t {
  MENU_STAY,          // back to the menu, with every row's value updated
  MENU_CLOSE,         // the row used the whole screen itself, so draw the normal screen next
};

class Menu {
 public:
  typedef std::function<String()> Value;

  explicit Menu(const Theme &theme) : theme(theme) {}

  // `choose` runs when the row is chosen. `value` is the text on the row's right side.
  void add(const String &name, std::function<MenuNext()> choose, Value value = nullptr);
  void addSwitch(const String &name, std::function<bool()> isOn, std::function<void(bool)> set);
  // A screen of its own, which the next press leaves. `draw` draws all of it, starting with theme.drawHeader().
  void addPage(const String &name, std::function<void()> draw);
  void addNetworkInfo();      // a page with the network, signal and addresses

  // Shows the menu until it's closed or nobody has used it for 2 minutes. Everything else in the sketch waits.
  // The menu stays on the panel until you show() the normal screen, so do that next.
  void open();

 private:
  struct Item {
    String name;
    std::function<MenuNext()> choose;
    Value value;
    std::function<void()> page;
  };
  void drawList(int selected);

  const Theme &theme;
  std::vector<Item> items;
};
