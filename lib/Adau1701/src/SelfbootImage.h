// Builds and reads ADAU1701 selfboot images: a recorded sequence of register writes.
// The same format is used for the EEPROM and for programs stored on the ESP32.
// No Arduino dependencies.
#pragma once
#include <stddef.h>
#include <stdint.h>

class SelfbootImage {
 public:
  // An image in EEPROM needs this many zero bytes after it.
  static constexpr size_t END_MARKER_SIZE = 2;
  static constexpr size_t CAPACITY = 28 * 1024;  // fits a 32 KB 24LC256

  void clear() { length_ = 0; }
  // Append one write. Returns false if the image is full.
  bool append(uint16_t address, const uint8_t* data, size_t len);

  const uint8_t* data() const { return buffer_; }
  size_t length() const { return length_; }

  struct Record {
    uint16_t       address;
    const uint8_t* data;
    size_t         length;
  };

  class Reader {
   public:
    Reader(const uint8_t* image, size_t len) : pos_(image), left_(len) {}
    bool next(Record& record);                // false at the end or on invalid data
    bool atEnd() const { return left_ == 0; }

   private:
    const uint8_t* pos_;
    size_t         left_;
  };

 private:
  uint8_t buffer_[CAPACITY];
  size_t  length_ = 0;
};
