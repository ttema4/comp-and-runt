#pragma once
#include <vector>
#include "common/Types.hpp"
#include "loader/BytecodeLoader.hpp"
#include "memory/Heap.hpp"
#include "vm/Stack.hpp"

namespace VM {

struct CallFrame {
    uint16_t funcId;
    size_t returnIp; // Instruction Pointer to return to
    size_t basePointer; // Index in stack where locals start
};

class VirtualMachine {
public:
    VirtualMachine();
    ~VirtualMachine();

    void loadProgram(const Program& prog);
    void run();

private:
    Program program;
    Heap heap;
    Stack stack;
    std::vector<CallFrame> callStack;
    
    size_t ip = 0; // Instruction Pointer
    
    void executeInstruction();
    
    // Helper to get current function code
    const Function& getCurrentFunction() const;
};

} // namespace VM
