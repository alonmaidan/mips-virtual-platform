//
// Created by Alon Maidan on 15/10/2026.
//

#ifndef MIPS_VP_EXERCISE_CPU_H
#define MIPS_VP_EXERCISE_CPU_H
#include "Device.h"
#include <array>
#include <cstdint>
#include <iostream>
#include <string>

struct Instruction {
  uint8_t opcode;   // bits 31:26 (6 bits) - Primary operation code
  uint8_t rs;       // bits 25:21 (5 bits) - Source register 1
  uint8_t rt;       // bits 20:16 (5 bits) - Source register 2 / target register
  uint8_t rd;       // bits 15:11 (5 bits) - Destination register (R-type)
  uint8_t shamt;    // bits 10:6  (5 bits) - Shift amount
  uint8_t funct;    // bits 5:0   (6 bits) - Function code for R-type operations
  uint16_t imm;     // bits 15:0  (16 bits) - Immediate constant / offset (I-type)
  uint32_t target;  // bits 25:0  (26 bits) - Jump target address (J-type)
  uint32_t word;    // Full 32-bit raw instruction word
};

struct StoreInfo {
  bool happened = false;
  uint32_t addr = 0;
  uint32_t value = 0;
};

enum class StepResult{ Continue, Halt };

class Cpu {
private:
  std::array<uint32_t, 32> registers_;
  uint32_t pc_;
  uint64_t instret_;
  Device& device_;
  std::ostream* trace_;

  void opc_zero(Instruction ins, uint32_t& next_pc, std::string& chosen_command);
  void addi(Instruction ins);
  void andi(Instruction ins);
  void ori(Instruction ins);
  void lui(Instruction ins);
  void lw(Instruction ins);
  void sw(Instruction ins, StoreInfo& store) const;
  void beq(Instruction ins, uint32_t& next_pc);
  void bne(Instruction ins, uint32_t& next_pc);
  void j(Instruction ins, uint32_t& next_pc);
  void jal(Instruction ins, uint32_t& next_pc);
  void trace_print(Instruction ins, const std::string& command,
                   const std::array<uint32_t, 32> &last_registers, const StoreInfo& store) const;

public:
  explicit Cpu(Device& mem);
  ~Cpu() = default;
  Cpu(Cpu const&) = delete;
  Cpu(Cpu&&) = delete;
  Cpu& operator=(Cpu const&) = delete;
  Cpu& operator=(Cpu&&) = delete;

  void reset(uint32_t pc);
  StepResult step();
  static Instruction decode(uint32_t word);
  [[nodiscard]] uint32_t reg(uint8_t reg) const;
  void set_reg(uint8_t reg, uint32_t value);
  [[nodiscard]] uint32_t pc() const;
  [[nodiscard]] uint64_t instret() const;
  void set_trace(std::ostream* os);
  void print_regs(std::ostream& os) const;
};

#endif // MIPS_VP_EXERCISE_CPU_H
