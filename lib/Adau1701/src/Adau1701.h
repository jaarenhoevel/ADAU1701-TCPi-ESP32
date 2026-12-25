// ADAU1701 DSP driver: reset, program loading, block writes, glitch-free safeload and reads.
#pragma once
#include <I2cBus.h>
#include "Adau1701Registers.h"

class Adau1701 {
 public:
  explicit Adau1701(I2cBus& bus, uint8_t device = adau1701::I2C_ADDRESS)
    : bus_(bus), device_(device) {}

  // selfbootPin may be -1 if it is not connected.
  void begin(int resetPin, int selfbootPin);
  // Reset and wait until the DSP is ready, including its own boot from EEPROM
  // if SELFBOOT is high. During that time the DSP is the I2C master.
  void reset();
  bool selfBoots() const { return selfBoots_; }  // seen at the last reset

  // Load and start a program in SelfbootImage format, muting the current one.
  bool load(const uint8_t* image, size_t len);

  // Direct write, split into chunks. Also tracks the core control register.
  bool write(uint16_t address, const uint8_t* data, size_t len);
  // Glitch-free parameter RAM update. Returns the number of transfers used.
  int safeload(uint16_t address, const uint8_t* data, size_t len);
  size_t read(uint16_t address, uint8_t* out, size_t len) { return bus_.read(device_, address, out, len); }

  bool running() const { return running_; }

  // Chunked write to any device on the bus, using the ADAU1701 word sizes.
  static bool writeBlock(I2cBus& bus, uint8_t device, uint16_t address, const uint8_t* data, size_t len);

 private:
  void mute();
  void safeloadChunk(uint16_t address, const uint8_t* data, int words);

  I2cBus& bus_;
  uint8_t device_;
  int     resetPin_       = -1;
  bool    running_        = false;
  bool    selfBoots_      = false;
  uint8_t coreControl_[2] = {0x00, 0x1C};
};
