//
// Created by Alon Maidan on 15/10/2026.
//

#include "Cpu.h"
#include "SimError.h"
#include <iomanip>

namespace {
constexpr std::array<const char*, 32> kRegNames = {
  "zero", "at", "v0", "v1", "a0", "a1", "a2", "a3",   //  0- 7
  "t0",   "t1", "t2", "t3", "t4", "t5", "t6", "t7",   //  8-15
  "s0",   "s1", "s2", "s3", "s4", "s5", "s6", "s7",   // 16-23
  "t8",   "t9", "k0", "k1", "gp", "sp", "fp", "ra"    // 24-31
};
}  // namespace

namespace isa {
enum class Op : uint8_t {
    RType = 0x00, J = 0x02, Jal = 0x03, Beq = 0x04, Bne = 0x05,
    Addi = 0x08, Andi = 0x0c, Ori = 0x0d, Lui = 0x0f, Lw = 0x23, Sw = 0x2b,
};
enum class Funct : uint8_t {
    Jr = 0x08, Syscall = 0x0c, Add = 0x20, Sub = 0x22, And = 0x24, Or = 0x25, Slt = 0x2a,
};
}  // namespace isa

// ============================================================================
// MIPS32 subset implemented by this CPU
// No branch delay slot. No overflow traps (add/addi/sub just wrap).
//
// Instruction formats (bit ranges):
//   R: opcode[31:26] rs[25:21] rt[20:16] rd[15:11] shamt[10:6] funct[5:0]
//   I: opcode[31:26] rs[25:21] rt[20:16] imm[15:0]
//   J: opcode[31:26] target[25:0]
//
// Mnemonic           Fmt opcode funct  Operation
// ------------------ --- ------ -----  ----------------------------------------
// add  rd, rs, rt     R  0x00   0x20   R[rd] = R[rs] + R[rt]
// sub  rd, rs, rt     R  0x00   0x22   R[rd] = R[rs] - R[rt]
// and  rd, rs, rt     R  0x00   0x24   R[rd] = R[rs] & R[rt]
// or   rd, rs, rt     R  0x00   0x25   R[rd] = R[rs] | R[rt]
// slt  rd, rs, rt     R  0x00   0x2a   R[rd] = (int32)R[rs] < (int32)R[rt] ? 1 : 0
// jr   rs             R  0x00   0x08   PC = R[rs]
// syscall             R  0x00   0x0c   halt (PC stays on the syscall)
// nop                 R  0x00   0x00   only the all-zero word 0x00000000
// addi rt, rs, imm    I  0x08    -     R[rt] = R[rs] + SignExt(imm)
// andi rt, rs, imm    I  0x0c    -     R[rt] = R[rs] & ZeroExt(imm)
// ori  rt, rs, imm    I  0x0d    -     R[rt] = R[rs] | ZeroExt(imm)
// lui  rt, imm        I  0x0f    -     R[rt] = imm << 16
// lw   rt, imm(rs)    I  0x23    -     R[rt] = MEM32[R[rs] + SignExt(imm)]
// sw   rt, imm(rs)    I  0x2b    -     MEM32[R[rs] + SignExt(imm)] = R[rt]
// beq  rs, rt, label  I  0x04    -     if R[rs] == R[rt]: PC = PC + 4 + (SignExt(imm) << 2)
// bne  rs, rt, label  I  0x05    -     if R[rs] != R[rt]: PC = PC + 4 + (SignExt(imm) << 2)
// j    label          J  0x02    -     PC = ((PC + 4) & 0xF0000000) | (target << 2)
// jal  label          J  0x03    -     R[31] = PC + 4; then same as j
//
// PC above = address of the instruction being executed.
// Writes to $zero (register 0) are ignored.
// The PC and lw/sw addresses must be multiples of 4.
//
// Example: 0x20080005 = addi $t0, $zero, 5
//          opcode 0x08, rs 0 ($zero), rt 8 ($t0), imm 0x0005
// ============================================================================

Cpu::Cpu(Device& mem) : device_(mem), trace_(nullptr) {
  reset(0);
}

void Cpu::reset(uint32_t pc) {
  registers_.fill(0);
  pc_ = pc;
  instret_ = 0;
}

StepResult Cpu::step() {
  // check pc alignment, then fetch instruction
  if ((pc_ % 4) != 0) {
    throw SimError(ErrorKind::UnalignedAccess, "address " + hex8(pc_));
  }
  const uint32_t inst = device_.read32(pc_);
  auto last_registers = registers_;
  uint32_t next_pc = pc_ + 4;
  std::string chosen_command;
  StoreInfo store;

  // decode and execute the instruction; throw if instruction is illegal
  const Instruction ins = decode(inst);
  auto result = StepResult::Continue;
  if (ins.word != 0) { // skip nop instructions (all-zero word) 
    switch (static_cast<isa::Op>(ins.opcode)) {
    case isa::Op::RType:
      opc_zero(ins, next_pc, chosen_command);
      if (static_cast<isa::Funct>(ins.funct) == isa::Funct::Syscall)
        result = StepResult::Halt;
      break;
    case isa::Op::Addi:
      addi(ins);
      chosen_command = "addi";
      break;
    case isa::Op::Andi:
      andi(ins);
      chosen_command = "andi";
      break;
    case isa::Op::Ori:
      ori(ins);
      chosen_command = "ori";
      break;
    case isa::Op::Lui:
      lui(ins);
      chosen_command = "lui";
      break;
    case isa::Op::Lw:
      lw(ins);
      chosen_command = "lw";
      break;
    case isa::Op::Sw:
      sw(ins, store);
      chosen_command = "sw";
      break;
    case isa::Op::Beq:
      beq(ins, next_pc);
      chosen_command = "beq";
      break;
    case isa::Op::Bne:
      bne(ins, next_pc);
      chosen_command = "bne";
      break;
    case isa::Op::J:
      j(ins, next_pc);
      chosen_command = "j";
      break;
    case isa::Op::Jal:
      jal(ins, next_pc);
      chosen_command = "jal";
      break;
    default:
      throw SimError(ErrorKind::IllegalInstruction, hex8(ins.word));
    }
  }
  // handle nop instructions (all-zero word) by setting chosen_command to "nop"
  if (ins.word == 0) {
    chosen_command = "nop";
  }

  if (trace_) {
    // print the instruction and the changed registers
    trace_print(ins, chosen_command, last_registers, store);
  }

  // Ensure $0 is hardwired to 0
  registers_[0] = 0;
  pc_ = next_pc;
  instret_++;
  return result;
}

Instruction Cpu::decode(uint32_t word) {
  // split the 32-bit instruction word into its fields
  Instruction ins{};
  ins.word = word;
  ins.opcode = (word >> 26) & 0x3f;
  ins.funct = (word >> 0) & 0x3f;
  ins.rs = (word >> 21) & 0x1f;
  ins.rt = (word >> 16) & 0x1f;
  ins.rd = (word >> 11) & 0x1f;
  ins.shamt = (word >> 6) & 0x1f;
  ins.target = word & 0x3ffffff;
  ins.imm = word & 0xffff;
  return ins;
}

void Cpu::trace_print(const Instruction ins, const std::string& command,
                      const std::array<uint32_t, 32> &last_registers, const StoreInfo& store) const {
  *trace_ << '[' << std::dec << std::setfill(' ') << std::right << std::setw(6) << (instret_ + 1)
          << "] PC=0x" << std::hex << std::setfill('0') << std::setw(8) << pc_
          << "  0x" << std::setw(8) << ins.word
          << "  " << std::left << std::setfill(' ') << std::setw(7) << command
          << std::right << std::dec;
  // go over all registers and print the changed ones
  for (int i = 0; i < 32; i++) {
    if (registers_[i] != last_registers[i]) {
      *trace_ << " $" << kRegNames[i] << "=0x" << std::hex
              << std::setfill('0') << std::setw(8) << registers_[i]
              << std::dec << std::setfill(' ');
    }
  }
  if (store.happened) {
    *trace_ << " M[0x" << std::hex << std::setfill('0') << std::setw(8) << store.addr
            << "]=0x" << std::setw(8) << store.value
            << std::dec << std::setfill(' ');
  }
  *trace_ << "\n";
}

void Cpu::opc_zero(const Instruction ins, uint32_t &next_pc, std::string &chosen_command) {
  // execute according to funct value
  switch (static_cast<isa::Funct>(ins.funct)) {
    case isa::Funct::Add:
      registers_[ins.rd] = registers_[ins.rs] + registers_[ins.rt];
      chosen_command = "add";
      break;
    case isa::Funct::Sub:
      registers_[ins.rd] = registers_[ins.rs] - registers_[ins.rt];
      chosen_command = "sub";
      break;
    case isa::Funct::And:
      registers_[ins.rd] = registers_[ins.rs] & registers_[ins.rt];
      chosen_command = "and";
      break;
    case isa::Funct::Or:
      registers_[ins.rd] = registers_[ins.rs] | registers_[ins.rt];
      chosen_command = "or";
      break;
    case isa::Funct::Slt:
      registers_[ins.rd] = static_cast<int32_t>(registers_[ins.rs]) < static_cast<int32_t>(registers_[ins.rt]);
      chosen_command = "slt";
      break;
    case isa::Funct::Jr:
      if ((registers_[ins.rs] % 4) != 0) {
        throw SimError(ErrorKind::UnalignedAccess, "address " + hex8(registers_[ins.rs]));
      }
      chosen_command = "jr";
      next_pc = registers_[ins.rs];
      break;
    case isa::Funct::Syscall:
      chosen_command = "syscall";
      next_pc = pc_;
      break;
    default:
      throw SimError(ErrorKind::IllegalInstruction, hex8(ins.word));
  }
}

void Cpu::addi(const Instruction ins) {
  // sign extension to imm and then add to rs and imm into rt
  const auto imm = static_cast<int32_t>(static_cast<int16_t>(ins.imm));
  registers_[ins.rt] = registers_[ins.rs] + static_cast<uint32_t>(imm);
}

void Cpu::andi(const Instruction ins) {
  // zero extension to imm and then and to rs and imm into rt
  registers_[ins.rt] = registers_[ins.rs] & static_cast<uint32_t>(ins.imm);
}

void Cpu::ori(const Instruction ins) {
  // zero extension to imm and then or to rs and imm into rt
  registers_[ins.rt] = registers_[ins.rs] | static_cast<uint32_t>(ins.imm);
}

void Cpu::lui(const Instruction ins) {
  registers_[ins.rt] = static_cast<uint32_t>(ins.imm) << 16;
}

void Cpu::lw(const Instruction ins) {
  const auto imm = static_cast<int32_t>(static_cast<int16_t>(ins.imm));
  const uint32_t addr = registers_[ins.rs] + static_cast<uint32_t>(imm);
  if ((addr % 4) != 0) {
    throw SimError(ErrorKind::UnalignedAccess, "address " + hex8(addr));
  }
  registers_[ins.rt] = device_.read32(addr);
}

void Cpu::sw(const Instruction ins, StoreInfo& store) const {
  const auto imm = static_cast<int32_t>(static_cast<int16_t>(ins.imm));
  const uint32_t addr = registers_[ins.rs] + static_cast<uint32_t>(imm);
  if ((addr % 4) != 0) {
    throw SimError(ErrorKind::UnalignedAccess, "address " + hex8(addr));
  }
  device_.write32(addr, registers_[ins.rt]);
  store = {true, addr, registers_[ins.rt]};
}

void Cpu::beq(const Instruction ins, uint32_t &next_pc) {
  // if rs == rt, branch to address pc + imm
  const auto imm = static_cast<int32_t>(static_cast<int16_t>(ins.imm));
  if (registers_[ins.rs] == registers_[ins.rt]) {
    next_pc = ((pc_ + 4) + (static_cast<uint32_t>(imm) << 2));
  }
}

void Cpu::bne(const Instruction ins, uint32_t &next_pc) {
  // if rs != rt, branch to address pc + imm
  const auto imm = static_cast<int32_t>(static_cast<int16_t>(ins.imm));
  if (registers_[ins.rs] != registers_[ins.rt]) {
    next_pc = ((pc_ + 4) + (static_cast<uint32_t>(imm) << 2));
  }
}

void Cpu::j(const Instruction ins, uint32_t &next_pc) {
  // next_pc = ((pc+4) & 0xf0000000) | (ins.target << 2)
  next_pc = ((pc_ + 4) & 0xf0000000) | (static_cast<uint32_t>(ins.target) << 2);
}

void Cpu::jal(const Instruction ins, uint32_t &next_pc) {
  // jal is like j, but also saves the return address (pc + 4) into $ra (register 31)
  j(ins, next_pc);
  registers_[31] = pc_ + 4;
}

uint32_t Cpu::reg(uint8_t reg) const {
  if (reg >= 32) {
    throw std::out_of_range("Invalid register number");
  }
  return registers_[reg];
}

void Cpu::set_reg(uint8_t reg, uint32_t value) {
  if (reg >= 32) {
    throw std::out_of_range("Invalid register number");
  }
  if (reg != 0) {
    registers_[reg] = value;
  }
}

uint32_t Cpu::pc() const {
  return pc_;
}

uint64_t Cpu::instret() const {
  return instret_;
}

void Cpu::set_trace(std::ostream *os) {
  trace_ = os;
}

void Cpu::print_regs(std::ostream &os) const {
  // print report of program execution after halt
  os << "halted at PC=0x" << std::hex << std::setw(8) << std::setfill('0') << pc_
     << std::dec << " after " << instret_ << " instructions\n";
  // prints each register where value != 0 by MIPS naming convention
  for (size_t i = 0; i < registers_.size(); ++i) {
    if (registers_[i] != 0) {
      std::string reg_name = "$" + std::string(kRegNames[i]);
      os << std::left << std::setw(6) << std::setfill(' ') << reg_name
         << "= 0x" << std::right << std::hex << std::setw(8) << std::setfill('0') << registers_[i]
         << std::dec << " (" << static_cast<int32_t>(registers_[i]) << ")\n";
    }
  }
}
