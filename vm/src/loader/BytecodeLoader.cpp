#include "loader/BytecodeLoader.hpp"
#include <fstream>
#include <iostream>
#include <cstring>

namespace VM {

Program BytecodeLoader::loadFromFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    BytecodeHeader header;
    if (!file.read(reinterpret_cast<char*>(&header), sizeof(header))) {
        throw std::runtime_error("Failed to read header");
    }
    
    const char expectedMagic[] = {'P', 'R', 'O', 'G'};
    if (std::memcmp(&header.magic, expectedMagic, 4) != 0) {
        throw std::runtime_error("Invalid magic bytes");
    }

    Program prog;
    prog.entryPoint = header.entryPoint;

    for (uint32_t i = 0; i < header.funcCount; ++i) {
        FunctionHeader fHeader;
        if (!file.read(reinterpret_cast<char*>(&fHeader), sizeof(fHeader))) {
            throw std::runtime_error("Failed to read function header");
        }

        if (fHeader.localsCount < fHeader.argsCount) {
            throw std::runtime_error("Invalid function definition: locals < args");
        }

        Function func;
        func.id = fHeader.id;
        func.argsCount = fHeader.argsCount;
        func.localsCount = fHeader.localsCount;
        
        func.code.resize(fHeader.codeSize);
        if (!file.read(reinterpret_cast<char*>(func.code.data()), fHeader.codeSize)) {
            throw std::runtime_error("Failed to read bytecode");
        }
        
        prog.functions.push_back(func);
    }

    // Check for EOF? Not strictly necessary, but good practice.
    // But we might have extra data (debug info etc) so we ignore it.

    return prog;
}

} // namespace VM
