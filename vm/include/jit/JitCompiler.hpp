#pragma once
#include "loader/BytecodeLoader.hpp"
#include "jit/passes/IOptimizationPass.hpp"
#include <vector>
#include <memory>
#include <unordered_map>
#include <cstdint>
#include <set>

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

    void compileFunction(uint16_t funcId);

    bool hasNativeCode(uint16_t funcId) const {
        return funcId < functionTable.size() && functionTable[funcId] != nullptr;
    }

    void* getNativeAddress(uint16_t funcId) const {
        if (funcId >= functionTable.size()) return nullptr;
        return functionTable[funcId];
    }

private:
    const Program& program;
    std::map<uint16_t, void*> nativeFunctions;
    std::vector<std::unique_ptr<JIT::IOptimizationPass>> optimizationPipeline;
    std::set<uint16_t> compilingFunctions;

    void initializePipeline();
};

} // namespace VM