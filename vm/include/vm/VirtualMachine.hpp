#pragma once
#include "loader/BytecodeLoader.hpp"
#include "memory/Heap.hpp"
#include "vm/ExecutionContext.hpp"
#include "vm/Interpreter.hpp"
#include "jit/JitCompiler.hpp"

namespace VM {

class VirtualMachine {
public:
    enum class JitMode { Disabled, AOT, Hot };

    VirtualMachine();
    ~VirtualMachine();

    void loadProgram(const Program& prog);
    void run();
    
    void setJitMode(JitMode mode) { jitMode = mode; }
    JitMode getJitMode() const { return jitMode; }

    ExecutionContext* getMainContext() const { return mainContext; }

private:
    Program program;
    Heap heap;
    Interpreter interpreter;
    JitCompiler* jit = nullptr;
    JitMode jitMode = JitMode::AOT;
    
    // The state is now encapsulated here
    // In future, this could be a vector<ExecutionContext*> for threads
    ExecutionContext* mainContext = nullptr;
};

} // namespace VM