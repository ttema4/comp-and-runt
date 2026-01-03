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
    
    // Only enable JIT on ARM64
#if defined(__aarch64__) || defined(_M_ARM64)
    if (jitEnabled) {
        jit = new JitCompiler(program);
        // Compile ALL functions
        for (const auto& func : program.functions) {
            jit->compileFunction(func.id);
        }
    }
#else
    // Disable JIT on non-ARM64 platforms to prevent SegFaults
    if (jitEnabled) {
        std::cerr << "Warning: JIT is only supported on ARM64. Falling back to Interpreter." << std::endl;
        jitEnabled = false;
    }
#endif
}

void VirtualMachine::run() {
    if (!mainContext) {
        std::cerr << "No program loaded!" << std::endl;
        return;
    }
    
    interpreter.run(*mainContext, jit);
}

} // namespace VM