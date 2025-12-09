#include "vm/VirtualMachine.hpp"
#include <iostream>

namespace VM {

VirtualMachine::VirtualMachine() {
    // Heap initialized automatically
}

VirtualMachine::~VirtualMachine() {
    delete mainContext;
}

void VirtualMachine::loadProgram(const Program& prog) {
    program = prog;
    // Reset context
    if (mainContext) delete mainContext;
    mainContext = new ExecutionContext(&heap, &program);
}

void VirtualMachine::run() {
    if (!mainContext) {
        std::cerr << "No program loaded!" << std::endl;
        return;
    }
    
    try {
        interpreter.run(*mainContext);
    } catch (const std::exception& e) {
        std::cerr << "Runtime Error: " << e.what() << std::endl;
    }
}

} // namespace VM