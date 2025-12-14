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
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    
    const char expectedMagic[] = {'P', 'R', 'O', 'G'};
    if (std::memcmp(&header.magic, expectedMagic, 4) != 0) {
        throw std::runtime_error("Invalid magic bytes");
    }

    Program prog;
    prog.entryPoint = header.entryPoint;

    for (uint32_t i = 0; i < header.funcCount; ++i) {
        FunctionHeader fHeader;
        file.read(reinterpret_cast<char*>(&fHeader), sizeof(fHeader));

        Function func;
        func.id = fHeader.id;
        func.argsCount = fHeader.argsCount;
        func.localsCount = fHeader.localsCount;
        
        func.code.resize(fHeader.codeSize);
        file.read(reinterpret_cast<char*>(func.code.data()), fHeader.codeSize);
        
        prog.functions.push_back(func);
    }

    return prog;
}

} // namespace VM
