#include "TcpiProtocol.h"

namespace {
constexpr uint8_t CTRL_WRITE         = 0x09;
constexpr uint8_t CTRL_READ_REQUEST  = 0x0A;
constexpr uint8_t CTRL_READ_RESPONSE = 0x0B;
constexpr size_t  WRITE_HEADER_SIZE  = 10;
constexpr size_t  READ_REQUEST_SIZE  = 8;

uint16_t be16(const uint8_t* p) { return (p[0] << 8) | p[1]; }

void putBe16(uint8_t* p, uint16_t v) {
  p[0] = v >> 8;
  p[1] = v & 0xFF;
}
}  // namespace

size_t tcpi::parse(const uint8_t* buf, size_t len, TcpiPacketHandler& handler) {
  size_t pos = 0;
  while (pos < len) {
    const uint8_t* p    = buf + pos;
    const size_t   left = len - pos;

    if (p[0] == CTRL_WRITE) {
      if (left < WRITE_HEADER_SIZE) break;
      const size_t    total = be16(p + 3);
      const TcpiWrite packet{p[5], be16(p + 8), p + WRITE_HEADER_SIZE, be16(p + 6), p[1]};
      if (total < WRITE_HEADER_SIZE + packet.length) {  // inconsistent lengths: resynchronise
        pos++;
        continue;
      }
      if (left < total) break;
      handler.onWrite(packet);
      pos += total;

    } else if (p[0] == CTRL_READ_REQUEST) {
      if (left < READ_REQUEST_SIZE) break;
      size_t total = be16(p + 1);
      if (total < READ_REQUEST_SIZE) total = READ_REQUEST_SIZE;
      if (left < total) break;
      handler.onRead(TcpiRead{p[3], be16(p + 6), be16(p + 4)});
      pos += total;

    } else {
      pos++;
    }
  }
  return pos;
}

void tcpi::writeResponseHeader(uint8_t* out, const TcpiRead& request, uint16_t count) {
  out[0] = CTRL_READ_RESPONSE;
  putBe16(out + 1, RESPONSE_HEADER_SIZE + count);
  out[3] = request.chip;
  putBe16(out + 4, count);
  putBe16(out + 6, request.address);
  out[8] = 0x01;
}
