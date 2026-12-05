//
// Created by Alon Maidan on 15/10/2026.
//

#ifndef MIPS_VP_EXERCISE_PLATFORM_H
#define MIPS_VP_EXERCISE_PLATFORM_H
#include <cstdint>
#include <ostream>
#include <string>
#include "Memory.h"
#include "Cpu.h"

struct PlatformConfig {
  bool trace = false;
  bool print_regs = false;
  uint64_t max_steps = 1'000'000;
};

// RAM_SIZE defines the size of the emulated RAM in bytes (64KB), matching the typical memory size for simple MIPS systems.
// Change this value if a different RAM size is required for your platform.
constexpr uint32_t RAM_SIZE = 0x10000; // 64KB

class Platform {
private:
  PlatformConfig config_;
  Memory ram_;
  Cpu cpu_;
  uint32_t program_end_;
public:
  explicit Platform(PlatformConfig cfg)
    : config_(cfg),
      ram_(RAM_SIZE),
      cpu_(ram_),
      program_end_(0) {}

  void load_program(const std::string& path);
  void run();
  void print_report(std::ostream& os) const;
  [[nodiscard]] const Cpu& cpu() const { return cpu_; }
};

#endif // MIPS_VP_EXERCISE_PLATFORM_H
