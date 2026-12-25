// Page writer for 24LCxx-style I2C EEPROMs with 16-bit addresses.
#pragma once
#include <I2cBus.h>

class I2cEeprom {
 public:
  // Defaults match a 24LC256: 64-byte pages, 5 ms maximum write cycle.
  explicit I2cEeprom(I2cBus& bus, uint8_t device = 0x50, size_t pageSize = 64, uint32_t writeCycleMs = 6)
    : bus_(bus), device_(device), pageSize_(pageSize), writeCycleMs_(writeCycleMs) {}

  uint8_t device() const { return device_; }
  bool write(uint16_t address, const uint8_t* data, size_t len);

 private:
  I2cBus&  bus_;
  uint8_t  device_;
  size_t   pageSize_;
  uint32_t writeCycleMs_;
};
