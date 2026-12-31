#include "Net.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <algorithm>
#include "Keys.h"

#define CHECK_MS   60000UL    // how often to check for internet while it's working
#define RECHECK_MS 15000UL    // and while it isn't
#define MAX_SAVED      8          // networks to remember
#define JOIN_MS        20000UL    // how long to try a network
#define JOIN_UNSEEN_MS 10000UL    // and one that the scan didn't find
#define FAILS      2          // failed checks in a row before calling it "no internet"

// Plain-HTTP addresses that answer 204 with no body. A captive portal answers something else.
static const char *const CHECK_URLS[] = {"http://connectivitycheck.gstatic.com/generate_204",
                                         "http://cp.cloudflare.com/generate_204"};

Net net;

// Saved under "wifi": the last used network as "ssid" and "pass", as before there could be several, so an older
// build still finds it. "known" has all of them, last used first, as a password and a name on a line each.
void Net::begin(const String &ssid, const String &pass) {
  known.clear();
  Preferences prefs;
  prefs.begin("wifi", true);
  if (prefs.isKey("ssid")) add(prefs.getString("ssid"), prefs.getString("pass"));
  String all = prefs.isKey("known") ? prefs.getString("known") : String("");
  prefs.end();
  for (int at = 0; at < (int)all.length();) {
    int mid = all.indexOf('\n', at), end = mid < 0 ? -1 : all.indexOf('\n', mid + 1);
    if (end < 0) break;
    add(all.substring(mid + 1, end), all.substring(at, mid));
    at = end + 1;
  }
  add(ssid, pass);
}

// Adds a network at the end, unless it's there already.
void Net::add(const String &ssid, const String &pass) {
  if (ssid.length() && !savedPassword(ssid)) known.push_back({ssid, pass});
}

const String *Net::savedPassword(const String &ssid) {
  for (const Network &n : known)
    if (n.ssid == ssid) return &n.pass;
  return nullptr;
}

void Net::save(const String &ssid, const String &pass) {
  Network used = {ssid, pass};        // copies, because the arguments may be in the list
  for (size_t i = 0; i < known.size(); i++)
    if (known[i].ssid == used.ssid) { known.erase(known.begin() + i); break; }
  known.insert(known.begin(), used);
  if (known.size() > MAX_SAVED) known.resize(MAX_SAVED);
  store();
}

void Net::store() {
  String all;
  for (const Network &n : known)
    if (n.ssid.indexOf('\n') < 0) all += n.pass + "\n" + n.ssid + "\n";
  Preferences prefs;
  prefs.begin("wifi", false);
  prefs.putString("known", all);      // first, so a power cut can't lose the network that was used until now
  prefs.putString("pass", known[0].pass);
  prefs.putString("ssid", known[0].ssid);
  prefs.end();
}

bool Net::connected() { return WiFi.status() == WL_CONNECTED; }

void Net::connectLater() {
  if (known.empty()) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(known[0].ssid.c_str(), known[0].pass.c_str());
}

bool startWifiScan(bool showHidden) {
  for (int i = 0; i < 10; i++) {      // refused while the radio is still leaving a network
    if (i) delay(200);
    if (WiFi.scanNetworks(true, showHidden) == WIFI_SCAN_RUNNING) return true;
  }
  return false;
}

// The saved networks that are worth trying now, in that order.
std::vector<Net::Candidate> Net::candidates() {
  std::vector<Candidate> all, seen;
  if (known.size() == 1) return {{known[0], true}};       // no need to look around

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);       // a retry would stop the scan
  WiFi.disconnect();
  int found = startWifiScan(true) ? WIFI_SCAN_RUNNING : WIFI_SCAN_FAILED;
  while (found == WIFI_SCAN_RUNNING && !keys.waiting()) {
    delay(50);
    found = WiFi.scanComplete();
  }
  std::vector<String> names;
  for (int i = 0; i < found; i++) names.push_back(WiFi.SSID(i));
  if (found >= 0) WiFi.scanDelete();
  WiFi.setAutoReconnect(true);

  auto inRange = [&](const String &name) { return std::find(names.begin(), names.end(), name) != names.end(); };
  for (const Network &n : known) (inRange(n.ssid) ? seen : all).push_back({n, inRange(n.ssid)});
  Serial.printf("[wifi] %u of %u saved networks in range\n", (unsigned)seen.size(), (unsigned)known.size());
  // A network that hides its name shows up without one, so then any of the others could be it.
  if (found < 0 || inRange("")) seen.insert(seen.end(), all.begin(), all.end());
  else if (seen.empty()) seen.push_back(all[0]);          // the scan may have missed it
  return seen;
}

bool Net::connect() {
  if (connected()) return true;
  if (known.empty()) {
    problem = "No Wi-Fi network has been chosen";
    return false;
  }
  String tried;
  for (const Candidate &c : candidates()) {
    if (keys.waiting()) break;
    tried = c.network.ssid;
    Serial.printf("[wifi] connecting to %s\n", tried.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(tried.c_str(), c.network.pass.c_str());
    uint32_t start = millis(), limit = c.seen ? JOIN_MS : JOIN_UNSEEN_MS;
    while (millis() - start < limit && !connected() && !keys.waiting()) { delay(500); Serial.print("."); }
    Serial.println();
    if (!connected()) continue;
    if (tried != known[0].ssid) save(tried, c.network.pass);
    problem = "";
    Serial.print("[wifi] connected, IP "); Serial.println(WiFi.localIP());
    return true;
  }
  Serial.println("[wifi] FAILED");
  problem = WiFi.status() == WL_NO_SSID_AVAIL ? "Wi-Fi network not found" : "Couldn't join the Wi-Fi network";
  if (tried != known[0].ssid) connectLater();             // keep trying the last used one in the background
  return false;
}

static bool internetReachable() {
  for (const char *url : CHECK_URLS) {
    WiFiClient client;
    HTTPClient http;
    http.setConnectTimeout(5000);
    http.setTimeout(5000);
    if (!http.begin(client, url)) continue;
    int code = http.GET();
    http.end();
    if (code == 204) return true;
  }
  return false;
}

void Net::watchInternet() { xTaskCreate(watch, "internet", 8192, this, 1, nullptr); }

// Its own task, so a slow check never holds up the buttons or the screen.
void Net::watch(void *arg) {
  Net &n = *(Net *)arg;
  int fails = 0;
  while (true) {
    if (!n.connected()) {
      fails = 0;
      n.reachable = true;     // unknown: count as reachable after a reconnect until a check says otherwise
      delay(1000);
      continue;
    }
    bool ok = internetReachable();
    if (!n.connected()) continue;
    fails = ok ? 0 : fails + 1;
    bool now = fails < FAILS && (ok || n.reachable);
    if (now != n.reachable) Serial.printf("[net] internet %s\n", now ? "reachable" : "NOT reachable");
    n.reachable = now;
    delay(ok ? CHECK_MS : RECHECK_MS);
  }
}
