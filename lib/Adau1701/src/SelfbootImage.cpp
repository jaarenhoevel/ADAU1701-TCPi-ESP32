#include "SelfbootImage.h"
#include <string.h>
#include "Adau1701Registers.h"

static constexpr size_t HEADER_SIZE = 6;
static constexpr size_t MAX_WORDS   = 32;  // the selfboot I2C master has a limited buffer

// Record format (datasheet Table 19):
//   0x01                write message
//   [len_hi][len_lo]    chip address (1) + register address (2) + data
//   0x00                chip address, always 0 in EEPROM messages
//   [addr_hi][addr_lo]  register address
//   [data...]
bool SelfbootImage::append(uint16_t address, const uint8_t* data, size_t len) {
  const size_t word  = adau1701::wordSize(address);
  const size_t chunk = MAX_WORDS * word;
  for (size_t offset = 0; offset < len; offset += chunk) {
    size_t bytes = len - offset < chunk ? len - offset : chunk;
    if (length_ + HEADER_SIZE + bytes + END_MARKER_SIZE > CAPACITY) return false;

    uint16_t at    = address + offset / word;
    uint16_t count = bytes + 3;
    uint8_t* out   = buffer_ + length_;
    out[0] = 0x01;
    out[1] = count >> 8;
    out[2] = count & 0xFF;
    out[3] = 0x00;
    out[4] = at >> 8;
    out[5] = at & 0xFF;
    memcpy(out + HEADER_SIZE, data + offset, bytes);
    length_ += HEADER_SIZE + bytes;
  }
  return true;
}

bool SelfbootImage::Reader::next(Record& record) {
  if (left_ < HEADER_SIZE || pos_[0] != 0x01) return false;
  const size_t count = (pos_[1] << 8) | pos_[2];
  if (count < 3 || count + 3 > left_) return false;
  record.address = (pos_[4] << 8) | pos_[5];
  record.data    = pos_ + HEADER_SIZE;
  record.length  = count - 3;
  pos_  += count + 3;
  left_ -= count + 3;
  return true;
}
