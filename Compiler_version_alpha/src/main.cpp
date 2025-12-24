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
        std::cout << "Usage: ./comp <path_to_file.txt>" << std::endl;
        return 1;
    }

    // Parse source code
    try {
        std::string sourceCode = Compiler::readFile(argv[1]);

        // Lexical and syntactic analysis
        Compiler::Tokenizer parserTokenizer(sourceCode.c_str());
        Compiler::Parser parser(parserTokenizer);
        std::unique_ptr<Compiler::Program> program = parser.parse();
        std::cout << "\nTokenizer and parser completed successfully" << std::endl;

        // Semantic analysis
        Compiler::SemanticAnalyzer semanticAnalyzer;
        semanticAnalyzer.analyze(program.get());
        std::cout << "Semantic analysis completed successfully" << std::endl;

        // Generator
        Compiler::Generator generator;
        generator.generate(program.get());
        std::cout << "Code generation completed successfully" << std::endl;
        std::cout << "Code generation completed successfully" << std::endl;

        std::cout << "\n------------------------------------------" << std::endl;
        std::cout << "SUCCESS: Compilation finished" << std::endl;
        std::cout << "------------------------------------------" << std::endl;

    } catch (const std::exception &e) {
        std::cerr << "\n[!] COMPILATION FAILED" << std::endl;
        std::cerr << "Reason: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
