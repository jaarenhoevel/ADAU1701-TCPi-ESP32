#include "Settings.h"
#include <Preferences.h>

static const char* const NAMESPACE = "tcpi";

void Settings::load() {
  Preferences prefs;
  prefs.begin(NAMESPACE, true);
  ssid          = prefs.getString("ssid", "");
  password      = prefs.getString("password", "");
  pins.scl      = prefs.getInt("pin_scl",      board::DEFAULT_PINS.scl);
  pins.sda      = prefs.getInt("pin_sda",      board::DEFAULT_PINS.sda);
  pins.reset    = prefs.getInt("pin_reset",    board::DEFAULT_PINS.reset);
  pins.selfboot = prefs.getInt("pin_selfboot", board::DEFAULT_PINS.selfboot);
  pins.led      = prefs.getInt("pin_led",      board::DEFAULT_PINS.led);
  activePreset  = prefs.getInt("preset", 0);
  prefs.end();
  Serial.printf("[NVS] SSID:%s  SCL:%d SDA:%d RST:%d SB:%d LED:%d\n",
    ssid.c_str(), pins.scl, pins.sda, pins.reset, pins.selfboot, pins.led);
}

void Settings::saveWifi(const String& newSsid, const String& newPassword) {
  ssid     = newSsid;
  password = newPassword;
  Preferences prefs;
  prefs.begin(NAMESPACE, false);
  prefs.putString("ssid", ssid);
  prefs.putString("password", password);
  prefs.end();
}

void Settings::savePins(const PinConfig& newPins) {
  pins = newPins;
  Preferences prefs;
  prefs.begin(NAMESPACE, false);
  prefs.putInt("pin_scl",      pins.scl);
  prefs.putInt("pin_sda",      pins.sda);
  prefs.putInt("pin_reset",    pins.reset);
  prefs.putInt("pin_selfboot", pins.selfboot);
  prefs.putInt("pin_led",      pins.led);
  prefs.end();
}

void Settings::saveActivePreset(int id) {
  if (id == activePreset) return;
  activePreset = id;
  Preferences prefs;
  prefs.begin(NAMESPACE, false);
  prefs.putInt("preset", id);
  prefs.end();
}

void Settings::clear() {
  Preferences prefs;
  prefs.begin(NAMESPACE, false);
  prefs.clear();
  prefs.end();
}
