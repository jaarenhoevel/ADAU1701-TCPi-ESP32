#include "WifiLink.h"

bool WifiLink::join(const String& ssid, const String& password) {
  WiFi.begin(ssid.c_str(), password.c_str());
  Serial.printf("[WiFi] Connecting to '%s'", ssid.c_str());
  for (int t = 0; t < 20 && !connected(); t++) {
    delay(500);
    Serial.print(".");
  }
  if (!connected()) {
    Serial.println("\n[WiFi] Failed");
    return false;
  }
  Serial.printf("\n[WiFi] IP: %s\n", stationIp().c_str());
  return true;
}

bool WifiLink::connect(const String& ssid, const String& password) {
  WiFi.mode(WIFI_STA);
  if (!join(ssid, password)) return false;
  accessPoint_ = false;
  return true;
}

bool WifiLink::tryNetwork(const String& ssid, const String& password) {
  WiFi.mode(WIFI_AP_STA);
  return join(ssid, password);
}

void WifiLink::startAccessPoint() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(apSsid_, apPassword_);
  accessPoint_ = true;
  Serial.printf("[AP] SSID:'%s' pass:'%s' -> http://%s\n", apSsid_, apPassword_, ip().c_str());
}
