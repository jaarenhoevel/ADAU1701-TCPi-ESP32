#include "I2cBus.h"
#include <driver/gpio.h>

void I2cBus::begin(int sda, int scl, uint32_t hz) {
  sda_ = sda;
  scl_ = scl;
  hz_  = hz;
  wire_.setBufferSize(2048);
  wire_.begin(sda_, scl_, hz_);
  wire_.setTimeOut(50);
}

void I2cBus::recover() {
  wire_.end();
  delay(5);
  begin(sda_, scl_, hz_);
}

void I2cBus::scan(Print& out) {
  out.println("[I2C] Scanning:");
  for (uint8_t a = 1; a < 127; a++) {
    wire_.beginTransmission(a);
    if (wire_.endTransmission() == 0) out.printf("  Found 0x%02X\n", a);
  }
}

bool I2cBus::waitUntilQuiet(uint32_t quietMs, uint32_t timeoutMs, bool* sawTraffic) {
  const uint32_t start = millis();
  uint32_t lastBusy = start;
  bool     traffic  = false;
  bool     quiet    = false;
  while (!quiet && millis() - start < timeoutMs) {
    if (!gpio_get_level((gpio_num_t)scl_) || !gpio_get_level((gpio_num_t)sda_)) {
      lastBusy = millis();
      traffic  = true;
    }
    quiet = millis() - lastBusy >= quietMs;
  }
  if (traffic) recover();  // our peripheral has seen foreign transfers, start clean
  if (sawTraffic) *sawTraffic = traffic;
  return quiet;
}

uint8_t I2cBus::write(uint8_t device, uint16_t reg, const uint8_t* data, size_t len) {
  wire_.beginTransmission(device);
  wire_.write((uint8_t)(reg >> 8));
  wire_.write((uint8_t)(reg & 0xFF));
  wire_.write(data, len);
  return wire_.endTransmission(true);
}

size_t I2cBus::read(uint8_t device, uint16_t reg, uint8_t* out, size_t len) {
  wire_.beginTransmission(device);
  wire_.write((uint8_t)(reg >> 8));
  wire_.write((uint8_t)(reg & 0xFF));
  wire_.endTransmission(false);
  wire_.requestFrom((int)device, (int)len, (int)true);
  size_t n = 0;
  while (n < len && wire_.available()) out[n++] = wire_.read();
  return n;
}
