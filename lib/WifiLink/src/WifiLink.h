// WiFi station with access point fallback.
#pragma once
#include <WiFi.h>

class WifiLink {
 public:
  WifiLink(const char* apSsid, const char* apPassword) : apSsid_(apSsid), apPassword_(apPassword) {}

  // Join a network (blocking, up to 10 s).
  bool connect(const String& ssid, const String& password);
  // Same, but keeps the access point up so its clients stay connected.
  bool tryNetwork(const String& ssid, const String& password);
  void startAccessPoint();

  bool   accessPoint() const { return accessPoint_; }
  bool   connected() { return WiFi.status() == WL_CONNECTED; }
  String stationIp() { return WiFi.localIP().toString(); }
  String ip() { return accessPoint_ ? WiFi.softAPIP().toString() : stationIp(); }

  const char* apSsid() const { return apSsid_; }

 private:
  bool join(const String& ssid, const String& password);

  const char* apSsid_;
  const char* apPassword_;
  bool        accessPoint_ = false;
};
