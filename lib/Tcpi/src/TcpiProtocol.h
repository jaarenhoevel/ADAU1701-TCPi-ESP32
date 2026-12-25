// SigmaStudio TCPi protocol: packet parsing and responses.
// No Arduino or network dependencies.
//
// Write         09 [safeload] [placement] [total:2] [chip] [len:2] [addr:2] [data...]
// Read request  0A [total:2] [chip] [len:2] [addr:2]
// Read response 0B [total:2] [chip] [len:2] [addr:2] [success] [data...]
#pragma once
#include <stddef.h>
#include <stdint.h>

struct TcpiWrite {
  uint8_t        chip;
  uint16_t       address;
  const uint8_t* data;
  uint16_t       length;
  uint8_t        safeload;  // 0 = download, 1 = real-time parameter update
};

struct TcpiRead {
  uint8_t  chip;
  uint16_t address;
  uint16_t length;
};

class TcpiPacketHandler {
 public:
  virtual ~TcpiPacketHandler() = default;
  virtual void onWrite(const TcpiWrite& packet) = 0;
  virtual void onRead(const TcpiRead& packet)   = 0;
};

namespace tcpi {

constexpr size_t RESPONSE_HEADER_SIZE = 9;

// Dispatches every complete packet and returns the number of bytes consumed.
// Keep the remaining bytes and call again when more data has arrived.
size_t parse(const uint8_t* buf, size_t len, TcpiPacketHandler& handler);

// Writes the header for a read response carrying `count` data bytes.
void writeResponseHeader(uint8_t* out, const TcpiRead& request, uint16_t count);

}  // namespace tcpi
