//
// Created by Alon Maidan on 15/10/2026.
//

#ifndef MIPS_VP_EXERCISE_DEVICE_H
#define MIPS_VP_EXERCISE_DEVICE_H
#include <cstdint>

class Device {
public:
  Device() = default;
  virtual ~Device() = default;
  Device(const Device&) = delete;
  Device(Device&&) = delete;
  Device& operator=(const Device&) = delete;
  Device& operator=(Device&&) = delete;

  virtual uint32_t read32(uint32_t addr) = 0;
  virtual void write32(uint32_t addr, uint32_t value) = 0;
  virtual void tick() {} // for implementing devices that need to do something every cycle (like a timer)
  [[nodiscard]] virtual bool irq() const { return false; } // for implementing devices that can raise an interrupt request (IRQ) to the CPU
};

#endif // MIPS_VP_EXERCISE_DEVICE_H
