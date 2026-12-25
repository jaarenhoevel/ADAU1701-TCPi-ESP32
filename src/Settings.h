// Persistent settings (NVS).
#pragma once
#include <Arduino.h>
#include "Board.h"

class Settings {
 public:
  String    ssid;
  String    password;
  PinConfig pins = board::DEFAULT_PINS;
  int       activePreset = 0;

  void load();
  void saveWifi(const String& newSsid, const String& newPassword);
  void savePins(const PinConfig& newPins);
  void saveActivePreset(int id);
  void clear();
};
