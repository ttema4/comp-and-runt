#include "vm/VirtualMachine.hpp"
#include <iostream>

namespace VM {

VirtualMachine::VirtualMachine() {
    // Heap initialized automatically
}

VirtualMachine::~VirtualMachine() {
    delete mainContext;
    delete jit;
}

void VirtualMachine::loadProgram(const Program& prog) {
    program = prog;
    // Reset context
    if (mainContext) delete mainContext;
    if (jit) delete jit;
    
    mainContext = new ExecutionContext(&heap, &program);
    jit = new JitCompiler(program);
    
    // Compile ALL functions
    for (const auto& func : program.functions) {
        jit->compileFunction(func.id);
    }
}

void VirtualMachine::run() {
    if (!mainContext) {
        std::cerr << "No program loaded!" << std::endl;
        return;
    }
    
    try {
        interpreter.run(*mainContext, jit);
    } catch (const std::exception& e) {
        std::cerr << "Runtime Error: " << e.what() << std::endl;
    }
}

} // namespace VM