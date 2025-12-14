#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace VM {

// --- Binary File Structures (Packed) ---
// These match the layout in the .bin file exactly (Little-Endian)

#pragma pack(push, 1)

struct BytecodeHeader {
    uint32_t magic;      // "PROG" (0x50524F47)
    uint32_t entryPoint; // ID of the entry function
    uint32_t funcCount;  // Number of functions in the file
};

struct FunctionHeader {
    uint16_t id;          // Function ID
    uint8_t  argsCount;   // Number of arguments
    uint16_t localsCount; // Total locals (args + vars)
    uint32_t codeSize;    // Size of bytecode in bytes
};

#pragma pack(pop)

// --- Runtime Representations ---
// These are used by the VM during execution

struct Function {
    uint16_t id;
    uint8_t  argsCount;
    uint16_t localsCount;
    std::vector<uint8_t> code; // Bytecode instructions
};

struct Program {
    uint32_t entryPoint;
    std::vector<Function> functions;
};

// --- Loader ---

class BytecodeLoader {
public:
    /**
     * Loads a compiled bytecode program from a file.
     * Throws std::runtime_error on failure or invalid format.
     */
    static Program loadFromFile(const std::string& filename);
};

} // namespace VM
