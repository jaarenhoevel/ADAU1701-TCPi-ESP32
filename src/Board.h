// Board-specific defaults. To add a board: add its default pins and the data
// partition for presets here, and an environment in platformio.ini.
#pragma once
#include <Arduino.h>

struct PinConfig {
  int scl;
  int sda;
  int reset;
  int selfboot;  // -1 = not connected
  int led;
};

namespace board {

constexpr int BOOT_BUTTON = 0;

#if defined(ARDUINO_ADAFRUIT_QTPY_ESP32S3_NOPSRAM) || defined(ARDUINO_ADAFRUIT_QTPY_ESP32S3_N4R2)
// Adafruit QT Py ESP32-S3: pads SCL, SDA, A0, A1 and the onboard NeoPixel
constexpr PinConfig DEFAULT_PINS = {6, 7, 18, 17, PIN_NEOPIXEL};
constexpr const char* STORAGE_PARTITION = "ffat";
#else
// Generic ESP32 DevKit
constexpr PinConfig DEFAULT_PINS = {17, 16, 21, 19, 2};
constexpr const char* STORAGE_PARTITION = "spiffs";
#endif

#if CONFIG_IDF_TARGET_ESP32S3
constexpr int MAX_GPIO = 48;
// 19-20 native USB, 22-25 do not exist, 26-32 flash/PSRAM
constexpr int RESERVED_PINS[] = {19, 20, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32};
#else
constexpr int MAX_GPIO = 39;
constexpr int RESERVED_PINS[] = {6, 7, 8, 9, 10, 11};  // flash
#endif

// Returns nullptr if the pins are usable, otherwise an error message.
inline const char* checkPins(const PinConfig& p) {
  const int pins[] = {p.scl, p.sda, p.reset, p.led, p.selfboot};
  const int count  = p.selfboot == -1 ? 4 : 5;
  for (int i = 0; i < count; i++) {
    if (pins[i] < 0 || pins[i] > MAX_GPIO) return "Pin number out of range";
    for (int r : RESERVED_PINS)
      if (pins[i] == r) return "Pin is reserved";
    for (int j = 0; j < i; j++)
      if (pins[i] == pins[j]) return "Each function needs its own pin";
  }
  if (p.scl == 0 || p.sda == 0) return "GPIO 0 cannot be used for I2C";
  return nullptr;
}

}  // namespace board
