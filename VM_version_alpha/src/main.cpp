#include <iostream>
#include <chrono>
#include <string>
#include <vector>
#include <iomanip>
#include "loader/BytecodeLoader.hpp"
#include "vm/VirtualMachine.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: vm <program.bin> [--no-jit]" << std::endl;
        return 1;
    }

    std::string programFile;
    bool useJit = true;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-jit") {
            useJit = false;
        } else {
            programFile = arg;
        }
    }

    if (programFile.empty()) {
        std::cerr << "Error: No program file specified." << std::endl;
        return 1;
    }

    std::cout << "============================================================" << std::endl;
    std::cout << "                  CUSTOM VM v0.1 Alpha                      " << std::endl;
    std::cout << "              (c) 2025 matmercs & ttema4                    " << std::endl;
    std::cout << "============================================================" << std::endl;
    std::cout << " File       : " << programFile << std::endl;
    std::cout << " Mode       : " << (useJit ? "JIT Enabled" : "Interpreter Only") << std::endl;

    try {
        VM::Program prog = VM::BytecodeLoader::loadFromFile(programFile);
        
        size_t totalCodeSize = 0;
        for(const auto& f : prog.functions) {
            totalCodeSize += f.code.size();
        }

        std::cout << "------------------------------------------------------------" << std::endl;
        std::cout << " Program Information" << std::endl;
        std::cout << "------------------------------------------------------------" << std::endl;
        std::cout << " Entry Point    : " << prog.entryPoint << std::endl;
        std::cout << " Functions      : " << prog.functions.size() << std::endl;
        std::cout << " Code Size      : " << totalCodeSize << " bytes" << std::endl;

        VM::VirtualMachine vm;
        vm.setJitEnabled(useJit);

        if (useJit) {
            std::cout << "------------------------------------------------------------" << std::endl;
            std::cout << " JIT Compilation" << std::endl;
            std::cout << "------------------------------------------------------------" << std::endl;
        }
        
        vm.loadProgram(prog);

        std::cout << "------------------------------------------------------------" << std::endl;
        std::cout << " Program Output" << std::endl;
        std::cout << "------------------------------------------------------------" << std::endl;

        auto start = std::chrono::high_resolution_clock::now();
        vm.run();
        auto end = std::chrono::high_resolution_clock::now();
        
        std::chrono::duration<double> elapsed = end - start;
        double seconds = elapsed.count();

        std::cout << "\n============================================================" << std::endl;
        std::cout << " Execution Statistics" << std::endl;
        std::cout << "============================================================" << std::endl;
        if (seconds < 1.0) {
             std::cout << " Time       : " << std::fixed << std::setprecision(3) << (seconds * 1000) << " ms" << std::endl;
        } else {
             std::cout << " Time       : " << std::fixed << std::setprecision(4) << seconds << " s" << std::endl;
        }
        std::cout << " Exit Code  : 0" << std::endl;
        std::cout << "============================================================" << std::endl;

    } catch (const std::exception& e) {
        std::cout << "\n============================================================" << std::endl;
        std::cout << " Execution Failed" << std::endl;
        std::cout << "============================================================" << std::endl;
        std::cout << " Error      : " << e.what() << std::endl;
        std::cout << " Exit Code  : 1" << std::endl;
        std::cout << "============================================================" << std::endl;
        return 1;
    }
    
    return 0;
}
