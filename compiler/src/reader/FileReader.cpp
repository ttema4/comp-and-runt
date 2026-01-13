#include "reader/FileReader.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace Compiler {
    std::string readFile(const std::string &filePath) {
        std::ifstream file(filePath);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open file: " + filePath);
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }
} // namespace Compiler
