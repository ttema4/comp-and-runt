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
    if (jitMode != JitMode::Disabled) {
        jit = new JitCompiler(program);
        
        if (jitMode == JitMode::AOT) {
            // Compile ALL functions
            for (const auto& func : program.functions) {
                jit->compileFunction(func.id);
            }
        }
        // In Hot mode, we compile nothing initially
    }
#else
    // Disable JIT on non-ARM64 platforms to prevent SegFaults
    if (jitMode != JitMode::Disabled) {
        std::cerr << "Warning: JIT is only supported on ARM64. Falling back to Interpreter." << std::endl;
        jitMode = JitMode::Disabled;
    }
#endif
}

void VirtualMachine::run() {
    if (!mainContext) {
        std::cerr << "No program loaded!" << std::endl;
        return;
    }
    
    bool hotJit = (jitMode == JitMode::Hot);
    interpreter.run(*mainContext, jit, hotJit);
}

} // namespace VM