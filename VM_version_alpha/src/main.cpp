#include <iostream>
#include "loader/BytecodeLoader.hpp"
#include "vm/VirtualMachine.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: vm <program.bin>" << std::endl;
        return 1;
    }

    std::cout << "============================================================" << std::endl;
    std::cout << "   CUSTOM VM v0.1 Alpha              " << std::endl;
    std::cout << "   (c) 2025 matmercs & ttema4        " << std::endl;
    std::cout << "============================================================" << std::endl;
    std::cout << "Loading: " << argv[1] << std::endl;

    try {
        VM::Program prog = VM::BytecodeLoader::loadFromFile(argv[1]);
        
        size_t totalCodeSize = 0;
        for(const auto& f : prog.functions) {
            totalCodeSize += f.code.size();
        }

        std::cout << "------------------------------------------------------------" << std::endl;
        std::cout << " Program Info:" << std::endl;
        std::cout << "   Entry Point ID : " << prog.entryPoint << std::endl;
        std::cout << "   Function Count : " << prog.functions.size() << std::endl;
        std::cout << "   Total Code Size: " << totalCodeSize << " bytes" << std::endl;
        std::cout << "------------------------------------------------------------" << std::endl;
        std::cout << "Starting VM Execution...\n" << std::endl;

        VM::VirtualMachine vm;
        vm.loadProgram(prog);
        vm.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
