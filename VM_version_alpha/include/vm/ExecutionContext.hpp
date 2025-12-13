#pragma once
#include "vm/Stack.hpp"
#include "memory/Heap.hpp"
#include "loader/BytecodeLoader.hpp"
#include <vector>

namespace VM {

struct CallFrame {
    uint16_t funcId;
    size_t returnIp;    // Where to return in bytecode
    size_t basePointer; // Base offset in stack for local variables
};

/**
 * ExecutionContext
 * Holds the passive state of a running thread/fiber.
 * Decoupled from the execution logic (Interpreter/JIT).
 */
struct ExecutionContext {
    // Data Stacks
    Stack stack;
    std::vector<CallFrame> callStack;

    // Registers
    size_t ip = 0; // Instruction Pointer (absolute offset in current function code? Or global?)
                   // NOTE: Spec says "offset is signed i32".
                   // Let's store IP as index into current function's code for simplicity first,
                   // or simplify by having a pointer to current code buffer.
    
    // Memory
    Heap* heap = nullptr; // Shared heap reference

    // Code Context
    const Program* program = nullptr;
    const Function* currentFunction = nullptr;

    ExecutionContext(Heap* h, const Program* p) : heap(h), program(p) {
        if (p && !p->functions.empty()) {
            // Default to entry point function if possible, or wait for init
        }
    }
};

} // namespace VM
