//
// Created by Alon Maidan on 15/10/2026.
//

#include "Cpu.h"
#include "Memory.h"
#include <cassert>
#include <iostream>
#include <sstream>

void test_print_regs_format() {
  Memory mem(1024);
  Cpu cpu(mem);
  cpu.reset(0x20);
  cpu.set_reg(2, 10);   // $v0 = 10
  cpu.set_reg(8, 55);   // $t0 = 55
  cpu.set_reg(9, 11);   // $t1 = 11
  cpu.set_reg(10, 11);  // $t2 = 11

  std::ostringstream oss;
  cpu.print_regs(oss);

  std::string expected =
      "halted at PC=0x00000020 after 0 instructions\n"
      "$v0   = 0x0000000a (10)\n"
      "$t0   = 0x00000037 (55)\n"
      "$t1   = 0x0000000b (11)\n"
      "$t2   = 0x0000000b (11)\n";

  assert(oss.str() == expected);
  std::cout << "test_print_regs_format passed!\n";
}

void test_print_regs_negative() {
  Memory mem(1024);
  Cpu cpu(mem);
  cpu.reset(0x34);
  cpu.set_reg(2, 10);
  cpu.set_reg(8, 5);
  cpu.set_reg(9, static_cast<uint32_t>(-3));

  std::ostringstream oss;
  cpu.print_regs(oss);

  std::string expected =
      "halted at PC=0x00000034 after 0 instructions\n"
      "$v0   = 0x0000000a (10)\n"
      "$t0   = 0x00000005 (5)\n"
      "$t1   = 0xfffffffd (-3)\n";

  assert(oss.str() == expected);
  std::cout << "test_print_regs_negative passed!\n";
}

int main() {
  test_print_regs_format();
  test_print_regs_negative();
  std::cout << "All unit tests passed successfully!\n";
  return 0;
}
