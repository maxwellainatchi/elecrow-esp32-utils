#include "WifiSetup.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <algorithm>
#include <vector>
#include "Board.h"
#include "Keys.h"
#include "Net.h"
#include "Pairing.h"
#include "Panel.h"
#include "setup_page.h"

#define SETUP_TIMEOUT_MS (10UL * 60UL * 1000UL)   // give up after this long without anyone using the page
#define JOIN_TIMEOUT_MS  20000UL                  // how long to try the chosen network
#define SETUP_LINGER_MS  6000UL                   // keep the page up this long after success, so the phone sees it

enum SetupState : uint8_t { SETUP_CHOOSING, SETUP_JOINING, SETUP_JOINED };

struct WifiSetup {
  String name;                    // of the project
  const SetupField *extra = nullptr;   // the sketch's own box on the page, if any
  String extraValue;              // what was typed in it ("" if nothing)
  SetupState state = SETUP_CHOOSING;
  String apPass;                  // new for every setup, shown only on the panel
  std::vector<String> names;      // networks found, strongest first
  std::vector<bool> open;         // matching: true if it has no password
  bool scanning = false;
  String ssid, pass;              // what the phone asked for
  String error;                   // why the last try failed ("" if none)
  String hint;                    // and what to do about it
  uint32_t joinAt = 0;            // millis() when joining (or, once joined, lingering) started
  uint32_t lastUse = 0;           // millis() of the last page request
};

static String htmlEscape(const String &s) {
  String o;
  for (char c : s) {
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else o += c;
  }
  return o;
}

// The text of a Wi-Fi QR code, in which these characters need a backslash.
static String qrText(const WifiSetup &s) {
  String name;
  for (char c : s.name) {
    if (strchr("\\;,:\"", c)) name += '\\';
    name += c;
  }
  return "WIFI:T:WPA;S:" + name + ";P:" + s.apPass + ";;";
}

static void drawSetup(const Theme &theme, const WifiSetup &s) {
  panel.clear();
  if (s.state == SETUP_JOINING) {
    theme.drawHeader("WI-FI SETUP");
    centerText(theme.body, SCREEN_W / 2, 145, "Joining " + fitText(theme.body, s.ssid, 560));
    panel.show();
    return;
  }

  drawQrCode(qrText(s));
  const int x = QR_RIGHT, w = SCREEN_W - x - 16;
  drawText(theme.title, x, 48, "WI-FI SETUP", theme.titleTrack);
  if (s.error.length()) {
    drawText(theme.body, x, 90, fitText(theme.body, s.error, w));
    drawText(theme.body, x, 124, s.hint);
  } else {
    drawText(theme.body, x, 90, "1. Scan this with your phone to join.");
    drawText(theme.body, x, 124, "2. Pick your Wi-Fi on the page that opens.");
  }
  hline(x, SCREEN_W - 24, 146);
  drawText(theme.small, x, 176, fitText(theme.small, "Network: " + s.name, w));
  drawText(theme.small, x, 200, "Password: " + s.apPass);
  drawText(theme.small, x, 224, "No page? Open http://" + WiFi.softAPIP().toString());
  drawText(theme.small, x, 248, "Press the dial or EXIT to cancel.");
  panel.show();
}

// Collects the results of a finished scan: one entry per name, strongest first.
static void pollScan(WifiSetup &s) {
  if (!s.scanning) return;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  s.scanning = false;
  s.names.clear();
  s.open.clear();
  for (int i = 0; i < n && s.names.size() < 20; i++) {   // n < 0 if the scan failed: an empty list
    String name = WiFi.SSID(i);
    if (name.length() == 0 || name == s.name) continue;
    if (std::find(s.names.begin(), s.names.end(), name) != s.names.end()) continue;
    s.names.push_back(name);
    s.open.push_back(WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
  }
  WiFi.scanDelete();
  Serial.printf("[setup] %u networks found\n", s.names.size());
}

static String setupPage(const WifiSetup &s) {
  String h = HEAD + htmlEscape(s.name) + STYLE;
  bool waiting = s.state == SETUP_JOINING || (s.state == SETUP_CHOOSING && s.scanning);
  if (waiting) h += "<meta http-equiv=\"refresh\" content=\"2;url=/\">";
  h += "</head><body>";
  if (s.state == SETUP_JOINED) {
    h += "<h1>Connected</h1><p>The display is now on " + htmlEscape(s.ssid) +
         ". You can close this page. Your phone will go back to its usual Wi-Fi.</p>";
  } else if (s.state == SETUP_JOINING) {
    h += "<h1>Joining " + htmlEscape(s.ssid) + "</h1><p>This can take 20 seconds. If this page "
         "disappears, look at the display for the result.</p>";
  } else if (s.scanning) {
    h += "<h1>Looking for Wi-Fi networks</h1><p>This takes a few seconds.</p>";
  } else {
    h += "<h1>Choose your Wi-Fi</h1><p>The display can only use 2.4 GHz networks.</p>";
    if (s.error.length()) h += "<p class=\"e\" role=\"alert\">" + htmlEscape(s.error + " " + s.hint) + "</p>";
    h += "<form method=\"post\" action=\"/join\"><fieldset>";
    bool picked = false, saved = false;
    for (size_t i = 0; i < s.names.size(); i++) {
      bool sel = s.names[i] == s.ssid;
      picked |= sel;
      bool known = !s.open[i] && net.savedPassword(s.names[i]);
      saved |= known;
      String v = htmlEscape(s.names[i]);
      h += "<label class=\"n\"><input type=\"radio\" name=\"net\" value=\"" + String(i) + "\"" + (sel ? " checked" : "") +
           " required>" + v + (s.open[i] ? "<small>No password</small>" : known ? "<small>Saved</small>" : "") + "</label>";
    }
    bool other = !picked && (s.ssid.length() || s.names.empty());
    h += String("<label class=\"n\"><input type=\"radio\" name=\"net\" value=\"other\"") + (other ? " checked" : "") +
         " required>Another network</label></fieldset>"
         "<label for=\"o\">Name, if it isn't listed</label>"
         "<input class=\"t\" id=\"o\" name=\"other\" maxlength=\"32\" autocapitalize=\"off\" autocorrect=\"off\" "
         "spellcheck=\"false\" oninput=\"document.querySelector('[value=other]').checked=true\" value=\"" +
         (other ? htmlEscape(s.ssid) : String("")) + "\">"
         "<label for=\"p\">Wi-Fi password</label>"
         "<input class=\"t\" id=\"p\" name=\"pass\" type=\"password\" maxlength=\"64\" autocomplete=\"off\" "
         "autocapitalize=\"off\" autocorrect=\"off\" spellcheck=\"false\">"
         "<label class=\"s\"><input type=\"checkbox\" onchange=\"document.getElementById('p').type="
         "this.checked?'text':'password'\">Show password</label>";
    if (saved) h += "<p>The display knows the password of a saved network. Leave the box empty to use it.</p>";
    if (s.extra)
      h += "<label for=\"k\">" + htmlEscape(s.extra->label) + "</label>"
           "<input class=\"t\" id=\"k\" name=\"extra\" type=\"" + (s.extra->secret ? "password" : "text") + "\" maxlength=\"128\" "
           "autocomplete=\"off\" autocapitalize=\"off\" autocorrect=\"off\" spellcheck=\"false\">"
           "<p>" + htmlEscape(s.extraValue.length() || s.extra->hasValue ? s.extra->helpSet : s.extra->help) + "</p>";
    h += "<button>Connect</button></form><p style=\"margin-top:20px\"><a href=\"/scan\">Search again</a></p>";
  }
  return h + FOOT;
}

// Reads the submitted form. Returns "" if it can be tried, or what's wrong with it.
static String readChoice(WebServer &server, WifiSetup &s) {
  String choice = server.arg("net");
  bool open = false, listed = false;
  s.ssid = "";
  if (choice == "other") {
    s.ssid = server.arg("other");
  } else if (choice.length()) {
    size_t i = choice.toInt();
    if (i < s.names.size()) { s.ssid = s.names[i]; open = s.open[i]; listed = true; }
  }
  s.pass = open ? String("") : server.arg("pass");
  const String *saved = net.savedPassword(s.ssid);
  if (!open && s.pass.length() == 0 && saved) s.pass = *saved;
  if (s.extra) {
    String value = server.arg("extra");
    value.trim();
    String problem = value.length() && s.extra->check ? s.extra->check(value) : String("");
    if (problem.length()) return problem;
    if (value.length()) s.extraValue = value;   // kept if joining fails, so it needn't be typed again
  }
  if (s.ssid.length() == 0) return "Choose a network first.";
  if (s.ssid.length() > 32) return "That network name is too long.";
  if (listed && !open && s.pass.length() == 0) return "Enter the password for " + s.ssid + ".";
  if (s.pass.length() && (s.pass.length() < 8 || s.pass.length() > 64)) return "Wi-Fi passwords have at least 8 characters.";
  return "";
}

bool wifiSetup(const Theme &theme, const String &name, const SetupField *extra) {
  WifiSetup s;
  s.name = name;
  s.extra = extra;
  s.apPass = randomCode();
  Serial.println("[setup] started");
  WiFi.setAutoReconnect(false);     // retries would keep pulling the radio off the phone's channel
  WiFi.mode(WIFI_AP_STA);
  WiFi.disconnect();
  if (!WiFi.softAP(name.c_str(), s.apPass.c_str())) Serial.println("[setup] couldn't open the network");

  DNSServer dns;                    // answers every name with this board, so the phone opens the page by itself
  dns.start(53, "*", WiFi.softAPIP());
  WebServer server(80);
  String home = "http://" + WiFi.softAPIP().toString() + "/";
  auto redirect = [&]() {
    server.sendHeader("Location", home);
    server.sendHeader("Cache-Control", "no-store");
    server.send(302, "text/plain", "");
  };
  server.on("/", HTTP_GET, [&]() {
    s.lastUse = millis();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/html", setupPage(s));
  });
  server.on("/scan", HTTP_GET, [&]() {
    s.lastUse = millis();
    if (s.state == SETUP_CHOOSING && !s.scanning) s.scanning = startWifiScan();
    redirect();
  });
  server.on("/join", HTTP_POST, [&]() {
    s.lastUse = millis();
    if (s.state == SETUP_CHOOSING && !s.scanning) {
      s.error = readChoice(server, s);
      s.hint = "";
      if (s.error.length() == 0) s.state = SETUP_JOINING;
    }
    redirect();
  });
  server.onNotFound(redirect);      // includes the addresses phones request to detect a sign-in page
  server.begin();

  s.scanning = startWifiScan();
  panel.clean();
  drawSetup(theme, s);
  keys.drop();
  s.lastUse = millis();

  bool joining = false;             // WiFi.begin() has been called for the current choice
  const char *result = nullptr;
  while (!result) {
    dns.processNextRequest();
    server.handleClient();
    pollScan(s);

    if (s.state == SETUP_JOINING && !joining) {
      joining = true;
      Serial.printf("[setup] joining %s\n", s.ssid.c_str());
      WiFi.begin(s.ssid.c_str(), s.pass.c_str());
      s.joinAt = millis();
      drawSetup(theme, s);
    } else if (s.state == SETUP_JOINING && WiFi.status() == WL_CONNECTED) {
      net.save(s.ssid, s.pass);
      if (s.extraValue.length()) extra->save(s.extraValue);
      s.state = SETUP_JOINED;
      s.joinAt = millis();
      Serial.println("[setup] joined and saved");
    } else if (s.state == SETUP_JOINING && millis() - s.joinAt >= JOIN_TIMEOUT_MS) {
      bool missing = WiFi.status() == WL_NO_SSID_AVAIL;
      WiFi.disconnect();
      joining = false;
      s.state = SETUP_CHOOSING;
      s.error = missing ? "Couldn't find " + s.ssid + "." : "Couldn't join " + s.ssid + ".";
      s.hint = missing ? "Check the name and try again." : "Check the password and try again.";
      s.lastUse = millis();
      Serial.println("[setup] " + s.error);
      drawSetup(theme, s);
    } else if (s.state == SETUP_JOINED && millis() - s.joinAt >= SETUP_LINGER_MS) {
      result = "done";
    }
    if (s.state != SETUP_JOINED) {
      Key k = keys.next();            // turning the dial does nothing here
      if (k == KEY_MENU || k == KEY_EXIT || k == KEY_OK) result = "cancelled";
      else if (millis() - s.lastUse >= SETUP_TIMEOUT_MS) result = "timed out";
    }
    delay(2);
  }
  Serial.printf("[setup] %s\n", result);

  server.stop();
  dns.stop();
  WiFi.scanDelete();
  WiFi.softAPdisconnect(true);
  WiFi.setAutoReconnect(true);
  keys.drop();
  if (s.state != SETUP_JOINED) {
    WiFi.disconnect();
    net.connectLater();             // back to the previous network
  }
  panel.clean();
  return s.state == SETUP_JOINED;
}
