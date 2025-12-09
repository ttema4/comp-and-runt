#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <fstream>
#include <stdexcept>

namespace VM {

// Matches BYTECODE.md Header
struct BytecodeHeader {
    uint32_t magic;
    uint32_t entryPoint;
    uint32_t funcCount;
};

// Matches BYTECODE.md Function Table
struct Function {
    uint16_t id;
    uint8_t  argsCount;
    uint16_t localsCount;
    uint32_t codeSize;
    std::vector<uint8_t> code;
};

struct Program {
    uint32_t entryPoint;
    std::vector<Function> functions;
};

class BytecodeLoader {
public:
    static Program loadFromFile(const std::string& filename);
};

} // namespace VM
