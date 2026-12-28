// Firmware updates over Wi-Fi: a small web server that takes a new build and installs it in the spare app slot.
// It draws nothing. updateFirmware() in UpdateScreen.h puts a screen around it, which is what most projects want.
//
// Needs a partition scheme with two app slots (min_spiffs, default_8MB, ...), not huge_app.
//
//   FirmwareUpdate update("#my-project-firmware", "My Project");
//   update.begin(code);                          // code: made up by the sketch, shown only on the device
//   while (update.state() != FirmwareUpdate::INSTALLED) { update.handle(); delay(2); }
//   update.stop();
//   ESP.restart();
//
// Call FirmwareUpdate::confirm() from loop() once a new build has shown that it works, for example by joining
// Wi-Fi. Until then, any restart goes back to the previous build. Without that call, every update is undone.
#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <functional>

class FirmwareUpdate {
 public:
  enum State : uint8_t { WAITING, RECEIVING, INSTALLED };

  // mark: a build is accepted only if it contains this text. Being a literal in the sketch puts it in every build
  // of the project. Its first character must not appear in it again.
  // name: shown on the web page.
  FirmwareUpdate(const char *mark, const char *name) : mark_(mark), name_(name) {}

  void begin(const String &code);
  void handle();          // blocks while a build is being received
  void stop() { server_.stop(); }

  State state() const { return state_; }
  const String &code() const { return code_; }
  const String &error() const { return error_; }        // why the last try failed ("" if none)
  uint32_t lastUse() const { return lastUse_; }         // millis() of the last request
  std::function<void()> onReceiving;                    // called when a build with the right code starts to arrive

  static void confirm();      // keep the running build
  static bool unconfirmed();  // true if the running build is new and confirm() hasn't been called yet
  static bool rolledBack();   // true if the last update didn't work and the device went back to this build

 private:
  // The library waits only 1 s for more data, which a brief Wi-Fi hiccup can exceed.
  struct Server : WebServer {
    using WebServer::WebServer;
    void waitLonger() { _currentClient.setTimeout(10); }
  };

  void receive();
  void fail(const String &why);
  void sendPage();

  const char *mark_, *name_;
  Server server_{80};
  State state_ = WAITING;
  String code_, error_;
  uint32_t lastUse_ = 0;
  bool wrongCode_ = false;
  size_t matched_ = 0;        // characters of mark_ found so far
};
