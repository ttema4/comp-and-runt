#pragma once
#include <vector>
#include <string>

namespace Compiler {

    struct FunctionInfo {
        uint16_t id = 0;
        uint8_t  args = 0;
        uint16_t locals = 0;
        std::vector<uint8_t> bytecode;
        std::string name;
    };

} // namespace Compiler