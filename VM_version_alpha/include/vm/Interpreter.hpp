#pragma once
#include "vm/ExecutionContext.hpp"
#include "vm/Intrinsics.hpp"
#include "common/OpCodes.hpp"
#include <array>

namespace VM {

class Interpreter {
public:
    Interpreter();

    // Run the entire program until HALT
    void run(ExecutionContext& ctx);

    // Run a single step (useful for debugging)
    void step(ExecutionContext& ctx);

private:
    // Table for intrinsic functions (indexed by opcode)
    // We only need slots for 0x50, 0x51, 0x52, but a full map/array is faster lookup
    // Since opcodes are u8, array of 256 is cheap.
    std::array<IntrinsicFn, 256> intrinsics;

    void initIntrinsics();
    
    // Core execution helpers
    void decodeAndExecute(ExecutionContext& ctx, uint8_t opcode);
};

} // namespace VM
