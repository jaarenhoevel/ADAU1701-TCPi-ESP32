#include "Adau1701.h"
#include "SelfbootImage.h"

using namespace adau1701;

// After reset the DSP is silent on the bus for up to 85 ms (PLL start-up with
// the slowest clock, datasheet Table 11) before it starts reading the EEPROM.
static constexpr uint32_t BUS_QUIET_MS   = 100;
static constexpr uint32_t BUS_TIMEOUT_MS = 5000;
static constexpr uint32_t MUTE_RAMP_MS   = 30;

void Adau1701::begin(int resetPin, int selfbootPin) {
  resetPin_ = resetPin;
  if (selfbootPin >= 0) {
    pinMode(selfbootPin, OUTPUT);
    digitalWrite(selfbootPin, LOW);
  }
  pinMode(resetPin_, OUTPUT);
  digitalWrite(resetPin_, HIGH);
}

void Adau1701::reset() {
  // Do not interrupt a boot from EEPROM: the EEPROM could be left holding SDA low.
  bus_.waitUntilQuiet(5, BUS_TIMEOUT_MS);
  running_ = false;
  digitalWrite(resetPin_, LOW);
  delay(10);
  digitalWrite(resetPin_, HIGH);
  delay(50);
  if (!bus_.waitUntilQuiet(BUS_QUIET_MS, BUS_TIMEOUT_MS, &selfBoots_))
    Serial.println("[DSP] I2C bus is still busy after reset");
  Serial.printf("[DSP] Reset OK%s\n", selfBoots_ ? " (booted from EEPROM)" : "");
}

void Adau1701::mute() {
  uint8_t core[2] = {coreControl_[0], (uint8_t)(coreControl_[1] & ~CORE_UNMUTE)};
  write(CORE_CONTROL, core, sizeof(core));  // converters ramp down
  delay(MUTE_RAMP_MS);
  core[1] &= ~CORE_RUN;
  write(CORE_CONTROL, core, sizeof(core));
}

bool Adau1701::load(const uint8_t* image, size_t len) {
  mute();
  SelfbootImage::Reader reader(image, len);
  SelfbootImage::Record r;
  while (reader.next(r))
    if (!write(r.address, r.data, r.length)) return false;
  return reader.atEnd() && running_;
}

bool Adau1701::write(uint16_t address, const uint8_t* data, size_t len) {
  if (address == CORE_CONTROL && len >= 2) {
    coreControl_[0] = data[0];
    coreControl_[1] = data[1];
    running_ = (coreControl_[1] & CORE_RUN) != 0;
  }
  return writeBlock(bus_, device_, address, data, len);
}

bool Adau1701::writeBlock(I2cBus& bus, uint8_t device, uint16_t address, const uint8_t* data, size_t len) {
  const size_t word  = wordSize(address);
  const size_t chunk = 30 * word;
  bool ok = true;
  for (size_t offset = 0; offset < len; offset += chunk) {
    size_t   bytes = min(len - offset, chunk);
    uint16_t at    = address + offset / word;
    uint8_t  err   = bus.write(device, at, data + offset, bytes);
    if (err != 0) {
      Serial.printf("[I2C] ERR 0x%04X len=%u err=%d\n", at, (unsigned)bytes, err);
      bus.recover();
      ok = false;
    }
  }
  return ok;
}

int Adau1701::safeload(uint16_t address, const uint8_t* data, size_t len) {
  int words = len / 4, transfers = 0;
  for (int i = 0; i < words; i += SAFELOAD_SLOTS) {
    safeloadChunk(address + i, data + i * 4, min(words - i, SAFELOAD_SLOTS));
    transfers++;
  }
  return transfers;
}

// Fill the data and address slots, then set IST: the DSP copies all slots
// into parameter RAM at the start of the next audio frame.
void Adau1701::safeloadChunk(uint16_t address, const uint8_t* data, int words) {
  for (int i = 0; i < words; i++) {
    const uint8_t* w = data + i * 4;
    const uint8_t slot[5] = {0x00, w[0], w[1], w[2], w[3]};
    bus_.write(device_, SAFELOAD_DATA_0 + i, slot, sizeof(slot));
  }
  for (int i = 0; i < words; i++) {
    uint16_t target = address + i;
    const uint8_t slot[2] = {(uint8_t)(target >> 8), (uint8_t)(target & 0xFF)};
    bus_.write(device_, SAFELOAD_ADDR_0 + i, slot, sizeof(slot));
  }
  const uint8_t core[2] = {coreControl_[0], (uint8_t)(coreControl_[1] | CORE_IST)};
  bus_.write(device_, CORE_CONTROL, core, sizeof(core));
}
