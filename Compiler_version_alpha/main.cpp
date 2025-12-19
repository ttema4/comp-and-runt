#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include "Tokenizer.hpp"

namespace Compiler {
    // function to read file content
    std::string loadSource(const std::string &path) {
        std::ifstream file(path);
        if (!file.is_open()) {
            std::cerr << "Failed to open file: " << path << std::endl;
            exit(1);
        }
        std::stringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    int main(int argc, char *argv[]) {
        if (argc < 2) {
            std::cout << "Usage: ./compiler <path_to_file.txt>" << std::endl;
            return 1;
        }

        std::string sourceCode = loadSource(argv[1]);
        Tokenizer tokenizer(sourceCode.c_str());

        // vector to store tokens for the parser
        std::vector<Token> tokenList;

        std::cout << "--- Tokenizing file: " << argv[1] << " ---" << std::endl;

        while (true) {
            Token t = tokenizer.next();
            tokenList.push_back(t);

            // print each token for debugging
            t.print();

            if (t.type == TOKEN_EOF) break;

            if (t.type == TOKEN_UNKNOWN) {
                std::cout << "[!] Unknown character on line " << t.line << ": " << t.text << std::endl;
            }
        }

        std::cout << "Successfully collected " << tokenList.size() << " tokens." << std::endl;

        // parser

        return 0;
    }
} // namespace Compiler
