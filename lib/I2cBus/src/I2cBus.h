// I2C master for devices with 16-bit register addresses.
#pragma once
#include <Arduino.h>
#include <Wire.h>

class I2cBus {
 public:
  explicit I2cBus(TwoWire& wire) : wire_(wire) {}

  void begin(int sda, int scl, uint32_t hz = 400000);
  void recover();  // restart the peripheral after a bus error
  void scan(Print& out);

  // Waits until both lines have been idle for quietMs. Use this when another
  // master may be on the bus. Returns false on timeout.
  bool waitUntilQuiet(uint32_t quietMs, uint32_t timeoutMs, bool* sawTraffic = nullptr);

  // Returns the Wire error code (0 = OK).
  uint8_t write(uint8_t device, uint16_t reg, const uint8_t* data, size_t len);
  // Returns the number of bytes read.
  size_t read(uint8_t device, uint16_t reg, uint8_t* out, size_t len);

 private:
  TwoWire& wire_;
  int      sda_ = -1;
  int      scl_ = -1;
  uint32_t hz_  = 400000;
};
