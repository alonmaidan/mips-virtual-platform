#ifndef MIPS_VP_EXERCISE_SIMERROR_H
#define MIPS_VP_EXERCISE_SIMERROR_H

#include <stdexcept>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstdint>

enum class ErrorKind {InputError, IllegalInstruction, UnalignedAccess,
  BusError, PcOutOfProgram, StepLimit};

class SimError : public std::runtime_error {
  public:
    SimError(ErrorKind kind, const std::string& details) : std::runtime_error
    (details), kind_(kind) {}
    [[nodiscard]] ErrorKind kind() const { return kind_; }
    int exit_code() const{
      switch (kind_) {
        case ErrorKind::InputError:
          return 1;
        case ErrorKind::IllegalInstruction:
          return 2;
        case ErrorKind::UnalignedAccess:
          return 3;
        case ErrorKind::BusError:
          return 4;
        case ErrorKind::PcOutOfProgram:
          return 5;
        case ErrorKind::StepLimit:
          return 6;
      }
      return 1; // default exit code for unknown error kind
    }

  private:
    ErrorKind kind_;
};

inline const char* kind_name(ErrorKind k){
  switch (k) {
    case ErrorKind::InputError:
      return "input error";
    case ErrorKind::IllegalInstruction:
      return "illegal instruction";
    case ErrorKind::UnalignedAccess:
      return "unaligned access";
    case ErrorKind::BusError:
      return "bus error";
    case ErrorKind::PcOutOfProgram:
      return "PC out of program";
    case ErrorKind::StepLimit:
      return "step limit exceeded";
  }
  return "unknown error";
}

inline std::string hex8(uint32_t value) {
    std::ostringstream os;
    os << "0x" << std::hex << std::setw(8) << std::setfill('0') << value;
    return os.str();
}

#endif // MIPS_VP_EXERCISE_SIMERROR_H
