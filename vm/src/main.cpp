#include <iostream>
#include <chrono>
#include <string>
#include <vector>
#include <iomanip>
#include "loader/BytecodeLoader.hpp"
#include "vm/VirtualMachine.hpp"

void printUsage() {
    std::cerr << "Usage: vm <program.bin> [--no-jit] [--hot-jit]\n"
              << "Options:\n"
              << "  --no-jit    Disable JIT compilation (Interpreter only)\n"
              << "  --hot-jit   Enable Hot JIT compilation (Compile frequently used code)\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 1;
    }

    std::string programFile;
    VM::VirtualMachine::JitMode jitMode = VM::VirtualMachine::JitMode::AOT;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--no-jit") {
            jitMode = VM::VirtualMachine::JitMode::Disabled;
        } else if (arg == "--hot-jit") {
            jitMode = VM::VirtualMachine::JitMode::Hot;
        } else if (arg == "--help" || arg == "-h") {
            printUsage();
            return 0;
        } else if (arg[0] == '-') {
            std::cerr << "Unknown option: " << arg << "\n";
            printUsage();
            return 1;
        } else {
            programFile = arg;
        }
    }

    if (programFile.empty()) {
        std::cerr << "Error: No program file specified.\n";
        return 1;
    }

    std::string modeStr;
    switch (jitMode) {
        case VM::VirtualMachine::JitMode::Disabled: modeStr = "Interpreter Only"; break;
        case VM::VirtualMachine::JitMode::AOT:      modeStr = "JIT Enabled (AOT)"; break;
        case VM::VirtualMachine::JitMode::Hot:      modeStr = "JIT Enabled (Hot)"; break;
    }

    std::cout << "============================================================\n"
              << "                  CUSTOM VM v0.1 Alpha                      \n"
              << "              (c) 2025 matmercs & ttema4                    \n"
              << "============================================================\n"
              << " File       : " << programFile << " \n"
              << " Mode       : " << modeStr << " \n";

    try {
        VM::Program prog = VM::BytecodeLoader::loadFromFile(programFile);
        
        size_t totalCodeSize = 0;
        for(const auto& f : prog.functions) {
            totalCodeSize += f.code.size();
        }

        std::cout << "------------------------------------------------------------\n"
                  << " Program Information\n"
                  << "------------------------------------------------------------\n"
                  << " Entry Point    : " << prog.entryPoint << " \n"
                  << " Functions      : " << prog.functions.size() << " \n"
                  << " Code Size      : " << totalCodeSize << " bytes\n";

        VM::VirtualMachine vm;
        vm.setJitMode(jitMode);

        if (jitMode == VM::VirtualMachine::JitMode::AOT) {
            std::cout << "------------------------------------------------------------\n"
                      << " JIT Compilation\n"
                      << "------------------------------------------------------------\n";
        }
        
        vm.loadProgram(prog);

        std::cout << "------------------------------------------------------------\n"
                  << " Program Output\n"
                  << "------------------------------------------------------------\n";

        auto start = std::chrono::high_resolution_clock::now();
        vm.run();
        auto end = std::chrono::high_resolution_clock::now();
        
        std::chrono::duration<double> elapsed = end - start;
        double seconds = elapsed.count();

        std::cout << "\n============================================================\n"
                  << " Execution Statistics\n"
                  << "============================================================\n";
        if (seconds < 1.0) {
             std::cout << " Time       : " << std::fixed << std::setprecision(3) << (seconds * 1000) << " ms\n";
        } else {
             std::cout << " Time       : " << std::fixed << std::setprecision(4) << seconds << " s\n";
        }
        std::cout << " Exit Code  : 0\n"
                  << "============================================================\n";

    } catch (const std::exception& e) {
        std::cerr << "\n============================================================\n"
                  << " Execution Failed\n"
                  << "============================================================\n"
                  << " Error      : " << e.what() << " \n"
                  << " Exit Code  : 1\n"
                  << "============================================================\n";
        return 1;
    }
    
    return 0;
}