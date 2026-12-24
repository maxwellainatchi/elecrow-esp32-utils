// The home Wi-Fi network, and whether there's internet behind it.
#pragma once
#include <Arduino.h>

class Net {
 public:
  // Loads the network picked in Wi-Fi setup. Until one has been picked, uses the one given here, if any.
  void begin(const String &ssid = "", const String &pass = "");

  // Joins the network if it isn't joined, waiting up to 20 seconds. A key press ends the wait early, so the
  // sketch can answer it: check keys.waiting(). If this returns false, error() says why.
  bool connect();
  void connectLater();                // starts joining and returns at once
  bool connected();
  const String &error() { return problem; }
  const String &ssid() { return name; }

  // Remembers a network, also after a power cycle, and uses it from now on. connect() doesn't switch by itself.
  void save(const String &ssid, const String &pass);

  // Checks in the background, every minute, that the internet can be reached. Without this, internet() is always true.
  void watchInternet();
  bool internet() { return reachable; }

 private:
  static void watch(void *net);
  String name, password, problem;
  volatile bool reachable = true;     // written by watch()
};

extern Net net;
