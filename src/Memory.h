//
// Created by Alon Maidan on 15/10/2026.
//

#ifndef MIPS_VP_EXERCISE_MEMORY_H
#define MIPS_VP_EXERCISE_MEMORY_H

#include "Device.h"
#include <cstdint>
#include <stdexcept>
#include <vector>

class Memory : public Device {
private:
  std::vector<uint8_t> memory_;
public:
  explicit Memory(uint32_t size_bytes) : memory_(size_bytes) {
    // size_bytes should be a multiple of 4 and bigger than 0
    if (size_bytes % 4 != 0 || size_bytes == 0) {
      throw std::invalid_argument("size_bytes should be a multiple of 4 and bigger than 0");
    }
  }
  uint32_t read32(uint32_t addr) override;
  void write32(uint32_t addr, uint32_t value) override;
  [[nodiscard]] uint32_t size() const { return static_cast<uint32_t>(memory_.size()); }
};

#endif // MIPS_VP_EXERCISE_MEMORY_H
