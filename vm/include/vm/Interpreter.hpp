#pragma once
#include "vm/ExecutionContext.hpp"
#include "vm/Intrinsics.hpp"
#include <array>
#include <map>

namespace VM {

class JitCompiler; 

class Interpreter {
public:
    Interpreter();
    void run(ExecutionContext& ctx, JitCompiler* jit = nullptr, bool hotJitEnabled = false);

private:
    void decodeAndExecute(ExecutionContext& ctx, uint8_t opcode);
    
    // Intrinsic lookup table (O(1) access)
    // Range 0x50 - 0x5F is reserved for intrinsics
    std::array<IntrinsicFn, 16> intrinsics;
    void initIntrinsics();

    std::map<uint16_t, size_t> hotnessCounters;
    static constexpr size_t HOTNESS_THRESHOLD = 5;
};

} // namespace VM