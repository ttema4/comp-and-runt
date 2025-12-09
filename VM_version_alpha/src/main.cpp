#include <iostream>
#include "loader/BytecodeLoader.hpp"
#include "vm/VirtualMachine.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: vm <program.bin>" << std::endl;
        return 1;
    }

    std::cout << "VM v0.1 Alpha" << std::endl;
    std::cout << "Loading: " << argv[1] << std::endl;

    try {
        VM::Program prog = VM::BytecodeLoader::loadFromFile(argv[1]);
        std::cout << "Program loaded. Entry point: " << prog.entryPoint << std::endl;

        VM::VirtualMachine vm;
        vm.loadProgram(prog);
        vm.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
