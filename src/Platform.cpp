//
// Created by Alon Maidan on 15/10/2026.
//

#include "Platform.h"

#include "SimError.h"
#include <fstream>
#include <cctype>
#include <vector>

void Platform::load_program(const std::string &path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    throw SimError(ErrorKind::InputError, "cannot open file " + path);
  }

  int line_num = 0;
  std::string line;
  std::vector<uint32_t> words; // validate the whole file first, load RAM after

  while (std::getline(file, line)) {
    line_num++;

    // Strip leading/trailing whitespace
    auto start = line.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) continue; // Skip empty lines
    auto end = line.find_last_not_of(" \t\r\n");
    std::string text = line.substr(start, end - start + 1);

    if (text[0] == '#') continue; // Skip comment lines

    // A word must be exactly 8 hex digits
    bool valid = (text.size() == 8);
    for (char c : text) {
      if (!std::isxdigit(static_cast<unsigned char>(c))) valid = false;
    }
    if (!valid) {
      throw SimError(ErrorKind::InputError, path + ":" + std::to_string(line_num) +
        ": bad hex word '" + text + "'");
    }

    words.push_back(static_cast<uint32_t>(std::stoul(text, nullptr, 16)));
  }

  if (words.size() > ram_.size() / 4) {
    throw SimError(ErrorKind::InputError,
      "program too large (" + std::to_string(words.size()) + " words, RAM holds " +
      std::to_string(ram_.size() / 4) + ")");
  }

  for (size_t i = 0; i < words.size(); i++) {
    ram_.write32(static_cast<uint32_t>(i * 4), words[i]);
  }

  program_end_ = static_cast<uint32_t>(words.size() * 4);
  cpu_.reset(0);
  if (config_.trace) {
    cpu_.set_trace(&std::cerr);
  }
}

void Platform::run() {
  while (true) {
    // check if max_steps limit reached
    if (config_.max_steps > 0 && cpu_.instret() >= config_.max_steps) {
      throw SimError(ErrorKind::StepLimit,
        std::to_string(cpu_.instret()) + " instructions executed");
    }
    // check if pc in range [0, program_end_)
    if (cpu_.pc() >= program_end_) {
      throw SimError(ErrorKind::PcOutOfProgram, "program ends at " + hex8(program_end_));
    }
    if (cpu_.step() == StepResult::Halt) {
      break;
    }
  }
}

void Platform::print_report(std::ostream &os) const {
  // if --regs flag is set, print registers
  if (config_.print_regs) {
    cpu_.print_regs(os);
  }
}
