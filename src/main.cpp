#include "interpreter.hpp"
#include "transpiler.hpp"
#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

using std::cout;
using namespace BrainFK;

int main(int argc, char *argv[]) {
    constexpr std::string_view VERSION = "0.1.0";
    constexpr std::string_view HELP =
        R"(Usage: bfkengine [--version] [--optimize] [--output <FILE>] [--help]
<MODE> FILE

MODES:

    interpret   Interpret a .bf file
    transpile   Transpile the .bf file into a .c file
    compile     Transpile a .bf file and compile it

FLAGS:

    [--version]
        Shows the current version

    [--help]
        Shows this screen

    [--optimize]
        Shrinks multiple instructions into a single one (>>>>> becomes cell_index += 5)

    [--output <FILE>]
        Outputs to a file in transpile and compile mode ONLY
)";
    // TODO: Change `const` to `constexpr` in C++26
    const std::unordered_set<char> BRAINFK_SYMBOLS = {'+', '-', '>', '<',
                                                      '.', ',', '[', ']'};

    if (argc == 1) {
        std::cerr << HELP;
        return 1;
    }
    std::vector<std::string> args(argv + 1, argv + argc);
    std::unordered_set<Flag> flags;
    Mode mode{-1}; // mode is invalid until declared
    bool areFlagsEnded{};
    std::optional<std::string> output{std::nullopt};
    std::string filename;

    // Parse arguments
    for (std::size_t i{}; i < args.size(); i++) {
        const auto &arg{args[i]};

        // Add flags to set
        if (arg.starts_with("--") && !areFlagsEnded) {
            if (arg == "--") {
                // End of flags delimiter
                areFlagsEnded = true;
            } else if (arg == "--help") {
                cout << HELP;
                return 0;
            } else if (arg == "--version") {
                cout << "brainfk-engine v" << VERSION << '\n';
                return 0;
            } else if (arg == "--optimize") {
                flags.insert(Flag::Optimize);
            } else if (arg == "--output") {
                if (i + 1 >= args.size()) {
                    std::cerr << "ERROR: --output requires a file name.\n";
                    return 1;
                }
                output = args[++i];
                flags.insert(Flag::Output);
            } else {
                std::cerr << "ERROR: '" << arg << "' is not a valid flag.\n";
                return 1;
            }
            continue;
        }

        // Set target mode
        if (mode == static_cast<Mode>(-1)) {
            if (arg == "interpret") {
                mode = Mode::Interpret;
            } else if (arg == "transpile") {
                mode = Mode::Transpile;
            } else if (arg == "compile") {
                mode = Mode::Compile;
            } else {
                std::cerr << "ERROR: '" << arg << "' is not a valid mode.\n";
                return 1;
            }
            continue; // The mode is not the file name
        }
        if (!filename.empty()) {
            std::cerr << "ERROR: Unexpected extra argument '" << arg << "'.\n";
            return 1;
        }
        filename = arg;
    }
    if (mode == static_cast<Mode>(-1)) {
        std::cerr << "ERROR: Mode not set!\n";
        return 1;
    }
    if (filename.empty()) {
        std::cerr << "ERROR: No input file given!\n";
        return 1;
    }
    if (flags.contains(Flag::Output) && mode == Mode::Interpret) {
        std::cerr << "ERROR: Cannot use output flag with interpret\n";
        return 1;
    }

    std::ifstream program_file(filename);

    std::string program;

    if (!program_file.is_open()) {
        std::cerr << "Error opening '" << filename << "' for reading\n";
        return 1;
    }
    char ch;
    // Get rid of everything that isn't an instruction
    while (program_file.get(ch)) {
        if (BRAINFK_SYMBOLS.contains(ch)) {
            program.push_back(ch);
        }
    }
    try {
        switch (mode) {
        case Mode::Interpret:
            interpret(program, flags);
            break;
        case Mode::Transpile: {
            const std::string c_source{transpile(program, flags)};
            if (output) {
                std::ofstream output_file(*output);
                if (!output_file.is_open()) {
                    std::cerr << "Error opening '" << *output
                              << "' for writing\n";
                    return 1;
                }
                output_file << c_source << '\n';
            } else {
                cout << c_source << '\n';
            }
            break;
        }
        case Mode::Compile:
            std::FILE *cc = popen("cc -x c -", "w");
            if (!cc) {
                std::perror("popen failed");
                return 1;
            }
            std::fprintf(cc, "%s", transpile(program, flags).c_str());
            pclose(cc);
            break;
        }
    } catch (const std::exception &error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
