#include <iostream>
#include <fstream>
#include <string>

#include "reader/FileReader.hpp"
#include "tokenizer/Tokenizer.hpp"
#include "parser/Parser.hpp"
#include "parser/AST.hpp"
#include "semantic/SemanticAnalyzer.hpp"
#include "codegen/Generator.hpp"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./comp <path_to_file.txt>" << std::endl;
        return 1;
    }

    std::cout << "============================================================" << std::endl;
    std::cout << "   CUSTOM COMPILER v1.0              " << std::endl;
    std::cout << "   (c) 2025 OrlovVl & dev1lfreak     " << std::endl;
    std::cout << "============================================================" << std::endl;

    try {
        std::string sourcePath = argv[1];
        std::string outputPath;

        if (argc >= 3) {
            outputPath = argv[2];
            std::filesystem::path p(outputPath);

            if (p.has_extension() && p.extension() != ".bin") {
                throw std::runtime_error("Invalid output file extension: '" + p.extension().string() +
                                         "'. Expected '.bin'");
            }

            if (!p.has_extension()) {
                outputPath += ".bin";
            }
        } else {
            std::filesystem::path p(sourcePath);
            // Save .bin next to the source file
            outputPath = p.replace_extension(".bin").string();
        }

        std::string sourceCode = Compiler::readFile(sourcePath);

        // Lexical and syntactic analysis
        Compiler::Tokenizer parserTokenizer(sourceCode.c_str());
        Compiler::Parser parser(parserTokenizer);
        std::unique_ptr<Compiler::Program> program = parser.parse();
        std::cout << "\n[1/4] Reading source code...          DONE" << std::endl;
        std::cout << "[2/4] Parsing AST tree...             DONE" << std::endl;

        // Semantic analysis
        Compiler::SemanticAnalyzer semanticAnalyzer;
        semanticAnalyzer.analyze(program.get());
        std::cout << "[3/4] Semantic validation...          DONE" << std::endl;

        // Generator
        Compiler::Generator generator;
        generator.generate(program.get(), outputPath);
        std::cout << "[4/4] Generating bytecode...          DONE" << std::endl;

        std::cout << "\n------------------------------------------" << std::endl;
        std::cout << "  SUCCESS: Compilation finished" << std::endl;
        std::cout << "  Output:  " << std::filesystem::absolute(outputPath).string() << std::endl;
        std::cout << "------------------------------------------" << std::endl;
    } catch (const std::exception &e) {
        std::cerr << "\n[!] COMPILATION FAILED" << std::endl;
        std::cerr << "    Reason: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
