#include "I2cEeprom.h"

bool I2cEeprom::write(uint16_t address, const uint8_t* data, size_t len) {
  size_t done = 0;
  while (done < len) {
    uint16_t at    = address + done;
    size_t   bytes = min(len - done, pageSize_ - at % pageSize_);
    uint8_t  err   = bus_.write(device_, at, data + done, bytes);
    if (err != 0) {
      Serial.printf("[EEPROM] I2C err=%d at 0x%04X\n", err, at);
      return false;
    }
    delay(writeCycleMs_);
    done += bytes;
  }
  return true;
}
