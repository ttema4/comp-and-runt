#pragma once
#include "loader/BytecodeLoader.hpp"
#include "jit/passes/IOptimizationPass.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <cstdint>

namespace VM {

// Forward decl
struct ExecutionContext;

// Interface structure for JIT (POD)
// Must match the assembly offsets exactly:
// offset 0: sp (uint64_t*)
// offset 8: locals (uint64_t*)
// offset 16: ctx (ExecutionContext*)
struct JitState {
    uint64_t* sp;
    uint64_t* locals;
    ExecutionContext* ctx;
    uint64_t hasError;
    uint64_t isHalted;
    void** funcTable; // offset 40
};

class JitCompiler {
public:
    explicit JitCompiler(const Program& program);
    
    std::vector<void*> functionTable; // Global table of JIT entry points
    /**
     * Compiles a function from bytecode to native code.
     * Applies registered optimization passes.
     */
    void compileFunction(uint16_t funcId);

    /**
     * Checks if a function has been JIT-compiled.
     */
    bool hasNativeCode(uint16_t funcId) const {
        return nativeFunctions.count(funcId) > 0;
    }

    /**
     * Returns the address of the native code for a function.
     */
    void* getNativeAddress(uint16_t funcId) const {
        auto it = nativeFunctions.find(funcId);
        return it != nativeFunctions.end() ? it->second : nullptr;
    }

private:

    const Program& program;
    std::vector<std::unique_ptr<JIT::IOptimizationPass>> optimizationPipeline;
    
    // Maps function IDs to their entry points in executable memory
    std::unordered_map<uint16_t, void*> nativeFunctions;

    void initializePipeline();
};

} // namespace VM