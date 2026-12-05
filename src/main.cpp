// main.cpp - command-line entry point for the MIPS virtual platform (Part A).
#include "Platform.h"
#include "SimError.h"

#include <charconv>
#include <cstdint>
#include <exception>
#include <iostream>
#include <string>
#include <system_error>

namespace {

const char* const kUsage =
    "Usage: mipsvp <program.hex> [--trace] [--regs] [--max-steps N] "
    "[--cache LINES BLOCK_BYTES]";

// Parses a whole string as an unsigned decimal number. Returns false if the
// string is empty, has extra characters ("12abc") or doesn't fit in T.
template <typename T>
bool parse_unsigned(const std::string& text, T& out) {
    const char* first = text.data();
    const char* last = text.data() + text.size();
    auto [ptr, ec] = std::from_chars(first, last, out);
    return ec == std::errc() && ptr == last && first != last;
}

// Fills cfg and path from argv. Returns false on any usage error.
bool parse_args(int argc, char* argv[], PlatformConfig& cfg, std::string& path) {
    if (argc < 2) return false;
    path = argv[1];
    if (path.rfind("--", 0) == 0) return false;  // first argument must be the file

    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--trace") {
            cfg.trace = true;
        } else if (arg == "--regs") {
            cfg.print_regs = true;
        } else if (arg == "--max-steps") {
            if (i + 1 >= argc || !parse_unsigned(argv[++i], cfg.max_steps)) return false;
        } else {
            return false;  // unknown flag or extra positional argument
        }
    }
    return true;
}

}  // namespace

int main(int argc, char* argv[]) {
    PlatformConfig cfg{};
    std::string path;
    if (!parse_args(argc, argv, cfg, path)) {
        std::cerr << kUsage << '\n';
        return 1;
    }

    // Declared outside the try block so the catch can still ask it for the PC.
    // Constructing it can't fail with a SimError, so it's safe here.
    Platform platform(cfg);

    try {
        platform.load_program(path);
        platform.run();
        platform.print_report(std::cout);
    } catch (const SimError& e) {
        if (e.kind() == ErrorKind::InputError) {
            std::cerr << "Error: " << e.what() << '\n';
        } else {
            std::cerr << "Error: " << kind_name(e.kind()) << " at PC="
                      << hex8(platform.cpu().pc()) << ": " << e.what() << '\n';
        }
        return e.exit_code();
    } catch (const std::exception& e) {
        std::cerr << "Error: internal error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}