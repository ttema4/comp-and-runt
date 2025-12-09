#pragma once
#include "vm/ExecutionContext.hpp"
#include "common/OpCodes.hpp"

namespace VM {

// Standard signature for all intrinsic functions
using IntrinsicFn = void (*)(ExecutionContext& ctx);

// Helper to register intrinsics
struct IntrinsicEntry {
    OpCode op;
    IntrinsicFn fn;
};

} // namespace VM