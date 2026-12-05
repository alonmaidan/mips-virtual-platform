//
// Created by Alon Maidan on 15/10/2026.
//

#include "Memory.h"
#include "SimError.h"

uint32_t Memory::read32(uint32_t addr) {
  // check if addr is in memory range
  if (addr > size() - 4)
    throw SimError(ErrorKind::BusError, "address " + hex8(addr) + " is not mapped");
  // return the little endian word at addr in memory
  uint32_t word = 0;
  for (int i = 0; i < 4; i++) {
    word |= static_cast<uint32_t>(memory_[addr + i]) << (i * 8);
  }
  return word;
}

void Memory::write32(uint32_t addr, uint32_t value) {
  // check if addr is in memory range
  if (addr > size() - 4)
    throw SimError(ErrorKind::BusError, "address " + hex8(addr) + " is not mapped");
  // split the value into bytes
  for (int i = 0; i < 4; i++) {
    memory_[addr + i] = (value >> (i * 8)) & 0xFF;
  }
}
