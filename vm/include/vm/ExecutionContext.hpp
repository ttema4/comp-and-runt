#pragma once
#include "vm/Stack.hpp"
#include "memory/Heap.hpp"
#include "loader/BytecodeLoader.hpp"
#include <vector>
#include <stdexcept>
#include <type_traits>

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
    size_t ip = 0; // Instruction Pointer (index into current function's code)
    
    // Error State
    std::string errorMessage;

    // Memory
    Heap* heap = nullptr; // Shared heap reference

    // Code Context
    const Program* program = nullptr;
    const Function* currentFunction = nullptr;

    ExecutionContext(Heap* h, const Program* p) : heap(h), program(p) {}

    // --- Bytecode Reading Helpers ---

    uint8_t readU8()   { return read<uint8_t>(); }
    uint16_t readU16() { return read<uint16_t>(); }
    uint32_t readU32() { return read<uint32_t>(); }
    int32_t readI32()  { return read<int32_t>(); }
    int64_t readI64()  { return read<int64_t>(); }

private:
    template <typename T>
    T read() {
        static_assert(std::is_integral<T>::value, "T must be an integral type");
        
        if (!currentFunction || ip + sizeof(T) > currentFunction->code.size()) {
             throw std::runtime_error("Instruction Pointer Out of Bounds");
        }

        using U = typename std::make_unsigned<T>::type;
        U result = 0;
        
        // Read bytes in Little-Endian order
        for (size_t i = 0; i < sizeof(T); ++i) {
            result |= static_cast<U>(currentFunction->code[ip + i]) << (i * 8);
        }

        ip += sizeof(T);
        return static_cast<T>(result);
    }
};

} // namespace VM
