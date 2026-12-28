// Firmware updates from a server: checks whether it has a newer build, and installs it in the spare app slot.
// It draws nothing. UpdateScreen.h puts a screen around it. FirmwareUpdate.h has the other way to
// update, sending a file from a phone or computer, and keeps or undoes the new build in both cases.
//
//   ServerUpdate update("my-project", PUBLIC_KEY, FIRMWARE_VERSION);
//   if (update.check("https://example.com") && update.available() && update.install()) ESP.restart();
//
// The server is server/src/firmware.ts in github.com/maxwellainatchi/subway-display, which describes the format.
// The server isn't trusted, and neither is the connection: a build is installed only if it's signed with the
// private key that belongs to PUBLIC_KEY, is for this product and is newer than this one.
#pragma once
#include <Arduino.h>

class ServerUpdate {
 public:
  // key: the public key, in PEM. version: this build's, 0 if it has none (any version on the server is newer).
  ServerUpdate(const char *product, const char *key, uint32_t version) : product_(product), key_(key), version_(version) {}

  bool check(const String &server);   // asks what the newest build is. server: "https://..." with no slash at the end
  bool available() const { return newest_ > version_; }
  uint32_t newest() const { return newest_; }       // its version, 0 before a check has worked
  bool install();                     // downloads and installs the build that check() found. Restart after it returns true
  const String &error() const { return error_; }    // why the last call returned false

 private:
  bool fail(const String &why);
  bool readDescription(const String &text);

  const char *product_, *key_;
  uint32_t version_, newest_ = 0;
  size_t size_ = 0;
  uint8_t hash_[32];
  String url_, error_;
};
