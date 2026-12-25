#include "DspBridge.h"

using namespace adau1701;

// A download without new data for this long is considered abandoned.
static constexpr uint32_t DOWNLOAD_TIMEOUT_MS = 3000;

// SigmaStudio addresses chips by index (1 = DSP, 2 = EEPROM) or I2C address.
uint8_t DspBridge::i2cAddress(uint8_t chip) const {
  if (chip == 0x01) return I2C_ADDRESS;
  if (chip == 0x02) return eepromAddress_;
  return chip;
}

void DspBridge::onConnect() {
  led_.set(true);
  led_.blink(2);
  startCapture();
}

void DspBridge::onWrite(const TcpiWrite& p) {
  Serial.printf("[W] 0x%04X len=%d sl=%d |", p.address, p.length, p.safeload);
  for (int i = 0; i < min((int)p.length, 8); i++) Serial.printf(" %02X", p.data[i]);
  Serial.println();

  const uint8_t device = i2cAddress(p.chip);
  if (device != I2C_ADDRESS) {
    Adau1701::writeBlock(bus_, device, p.address, p.data, p.length);
    return;
  }

  if (p.safeload == 1 && dsp_.running() && p.address <= PARAM_RAM_END) {
    int transfers = dsp_.safeload(p.address, p.data, p.length);
    Serial.printf("[SAFELOAD] 0x%04X %d words %d ISTs\n", p.address, p.length / 4, transfers);
    return;
  }

  dsp_.write(p.address, p.data, p.length);
  if (p.safeload == 0) capture(p);
}

size_t DspBridge::onRead(const TcpiRead& p, uint8_t* out, size_t capacity) {
  return bus_.read(i2cAddress(p.chip), p.address, out, min((size_t)p.length, capacity));
}

// ── Download capture ──────────────────────────────────────────
// A download stops the core, writes program, parameters and registers, and
// starts the core again. Everything from the first to the last write is kept.

void DspBridge::startCapture() {
  image_.clear();
  hasProgram_ = hasParams_ = truncated_ = complete_ = false;
}

bool DspBridge::downloading() const {
  return !complete_ && hasProgram_ && millis() - lastWriteMs_ < DOWNLOAD_TIMEOUT_MS;
}

void DspBridge::capture(const TcpiWrite& p) {
  const bool coreControl = p.address == CORE_CONTROL && p.length >= 2;
  const bool runs        = coreControl && (p.data[1] & CORE_RUN);
  const bool stops       = coreControl && !runs;
  const bool abandoned   = image_.length() > 0 && millis() - lastWriteMs_ >= DOWNLOAD_TIMEOUT_MS;

  if ((complete_ || abandoned) && (stops || p.address == PROG_RAM_START)) startCapture();
  if (complete_) return;  // single writes after a download are not part of it

  lastWriteMs_ = millis();
  hasProgram_ |= p.address >= PROG_RAM_START && p.address <= PROG_RAM_END;
  hasParams_  |= p.address <= PARAM_RAM_END;
  if (!image_.append(p.address, p.data, p.length)) truncated_ = true;

  // Starting the core without a new program is not a download (e.g. a mute button).
  if (runs && hasProgram_ && hasParams_) {
    complete_ = true;
    Serial.printf("[DSP] Download complete: %u bytes\n", (unsigned)image_.length());
    if (downloadHandler_) downloadHandler_(image_, truncated_);
  }
}
