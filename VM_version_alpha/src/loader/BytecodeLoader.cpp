#include "loader/BytecodeLoader.hpp"
#include <fstream>
#include <iostream>

namespace VM {

Program BytecodeLoader::loadFromFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    BytecodeHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    
    if (header.magic != 0x50524F47) { // "PROG"
        throw std::runtime_error("Invalid magic bytes");
    }

    Program prog;
    prog.entryPoint = header.entryPoint;

    for (uint32_t i = 0; i < header.funcCount; ++i) {
        Function func;
        file.read(reinterpret_cast<char*>(&func.id), sizeof(func.id));
        file.read(reinterpret_cast<char*>(&func.argsCount), sizeof(func.argsCount));
        file.read(reinterpret_cast<char*>(&func.localsCount), sizeof(func.localsCount));
        file.read(reinterpret_cast<char*>(&func.codeSize), sizeof(func.codeSize));

        func.code.resize(func.codeSize);
        file.read(reinterpret_cast<char*>(func.code.data()), func.codeSize);
        
        prog.functions.push_back(func);
    }

    return prog;
}

} // namespace VM
