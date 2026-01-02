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
    if (mainContext) {
        delete mainContext;
        mainContext = nullptr;
    }
    if (jit) {
        delete jit;
        jit = nullptr;
    }
    
    mainContext = new ExecutionContext(&heap, &program);
    
    if (jitEnabled) {
        jit = new JitCompiler(program);
        // Compile ALL functions
        for (const auto& func : program.functions) {
            jit->compileFunction(func.id);
        }
    }
}

void VirtualMachine::run() {
    if (!mainContext) {
        std::cerr << "No program loaded!" << std::endl;
        return;
    }
    
    interpreter.run(*mainContext, jit);
}

} // namespace VM