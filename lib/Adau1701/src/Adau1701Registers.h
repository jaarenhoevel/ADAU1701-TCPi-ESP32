// ADAU1701 memory map. No Arduino dependencies.
#pragma once
#include <stdint.h>

namespace adau1701 {

constexpr uint8_t  I2C_ADDRESS    = 0x34;

constexpr uint16_t PARAM_RAM_END  = 0x03FF;
constexpr uint16_t PROG_RAM_START = 0x0400;
constexpr uint16_t PROG_RAM_END   = 0x07FF;

constexpr uint16_t SAFELOAD_DATA_0 = 0x0810;
constexpr uint16_t SAFELOAD_ADDR_0 = 0x0815;
constexpr int      SAFELOAD_SLOTS  = 5;

constexpr uint16_t CORE_CONTROL = 0x081C;
// Bits in the low byte of the core control register
constexpr uint8_t  CORE_RUN     = 0x04;  // CR:  0 = core cleared and silent
constexpr uint8_t  CORE_UNMUTE  = 0x18;  // ADM, DAM: 0 = converters muted
constexpr uint8_t  CORE_IST     = 0x20;  // initiate safeload transfer

// Bytes per address: parameter RAM 4, program RAM 5, control registers 2.
constexpr int wordSize(uint16_t address) {
  return address <= PARAM_RAM_END ? 4 : address <= PROG_RAM_END ? 5 : 2;
}

}  // namespace adau1701
