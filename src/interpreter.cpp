#include "interpreter.hpp"
#include <array>
#include <cstdint>
#include <iostream>
#include <stack>
#include <stdexcept>
#include <string>
#include <unordered_map>
using namespace BrainFK;
using std::size_t;
using std::string;
using std::string_view;

namespace {
std::unordered_map<size_t, size_t> build_loop_table(string_view program) {
    std::unordered_map<size_t, size_t> loop_map;
    std::stack<size_t> loop_stack;

    // The value of the index of a '[' is equal to the index of its matching
    // ']'.
    for (size_t ii{}; ii < program.length(); ii++) {
        const char &instruction{program[ii]};
        if (instruction == '[') {
            loop_stack.push(ii);
        } else if (instruction == ']') {
            if (loop_stack.empty()) {
                throw std::runtime_error("Unmatched ']'");
            }
            size_t loop_start_index = loop_stack.top();
            loop_stack.pop();
            loop_map[loop_start_index] = ii;
            loop_map[ii] = loop_start_index;
        }
    }
    if (!loop_stack.empty()) {
        throw std::runtime_error("Unmatched '['");
    }
    return loop_map;
}
} // namespace
void BrainFK::interpret(string_view program,
                        const std::unordered_set<Flag> &options) {

    const bool &optimized = options.contains(Flag::Optimize);

    std::array<uint8_t, 30000> tape{};
    size_t byte_index{};

    std::unordered_map<size_t, size_t> loop_map = build_loop_table(program);

    for (size_t ii{}; ii < program.length(); ii++) {
        const char &instruction = program[ii];
        switch (instruction) {
        case '>':
            byte_index++;
            if (byte_index >= tape.size()) {
                throw std::out_of_range("Index above 30000");
            }
            break;
        case '<':
            if (byte_index == 0) {
                throw std::out_of_range("Index below 0");
            }
            byte_index--;
            break;
        case '+':
            tape[byte_index]++;
            break;
        case '-':
            tape[byte_index]--;
            break;
        case '.':
            std::cout << tape[byte_index];
            break;
        case ',': {
            // EOF stores 0 (same as the transpiled C), so `,[.,]` terminates
            const int ch = std::cin.get();
            tape[byte_index] =
                ch == std::char_traits<char>::eof() ? 0 : static_cast<uint8_t>(ch);
            break;
        }
        case '[':
            if (program.substr(ii, 3) == "[-]" && optimized) {
                tape[byte_index] = 0;
                ii += 2;
                break;
            }
            if (!tape[byte_index]) { // Stop the loop if the current byte is 0
                ii = loop_map[ii];
            }
            break;
        case ']':
            if (tape[byte_index]) { // Continue the loop if the current byte is
                                    // not 0
                ii = loop_map[ii];
            }
            break;
        default:
            std::cerr << "Undefined symbol: '" << instruction << "'"
                      << std::endl;
            throw std::runtime_error("Undefined symbol");
        }
    }
}
