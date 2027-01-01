// The saved Wi-Fi networks, and whether there's internet behind the one that's joined.
#pragma once
#include <Arduino.h>
#include <vector>

class Net {
 public:
  // Loads the networks picked in Wi-Fi setup. The one given here, if any, is tried after those.
  void begin(const String &ssid = "", const String &pass = "");

  // Joins a network if none is joined. With one saved, waits up to 20 seconds for it. With several, first looks
  // for the ones in range (a few seconds), then tries those, last used first, for up to 20 seconds each. A key
  // press ends the wait early, so the sketch can answer it: check keys.waiting(). If this returns false, error()
  // says why.
  bool connect();
  void connectLater();                // starts joining the last used network and returns at once
  bool connected();
  const String &error() { return problem; }
  String ssid() { return known.empty() ? String() : known[0].ssid; }   // the last used network, "" if none is saved

  // Remembers a network, also after a power cycle, and prefers it from now on. Keeps the 8 last used ones.
  // connect() doesn't switch by itself.
  void save(const String &ssid, const String &pass);
  const String *savedPassword(const String &ssid);   // nullptr if that network isn't saved

  // Checks in the background, every minute, that the internet can be reached. Without this, internet() is always true.
  void watchInternet();
  bool internet() { return reachable; }

 private:
  struct Network { String ssid, pass; };
  struct Candidate { Network network; bool seen; };
  static void watch(void *net);
  void add(const String &ssid, const String &pass);
  void store();
  std::vector<Candidate> candidates();
  std::vector<Network> known;         // last used first
  String problem;
  volatile bool reachable = true;     // written by watch()
};

extern Net net;

// Starts a Wi-Fi scan in the background. WiFi.scanComplete() then says when it's done.
bool startWifiScan(bool showHidden = false);
