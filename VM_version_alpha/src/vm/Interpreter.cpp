#include "vm/Interpreter.hpp"
#include <iostream>
#include <cmath>

namespace VM {

// --- Intrinsic Implementations ---

static void intrinsic_print(ExecutionContext& ctx) {
    if (ctx.stack.size() == 0) {
        throw std::runtime_error("Stack underflow in PRINT");
    }
    Value v = ctx.stack.pop();
    if (v.isInt()) {
        std::cout << v.asInt() << std::endl;
    } else {
        std::cout << "<Ref:" << std::hex << v.getRaw() << ">" << std::dec << std::endl;
    }
}

static void intrinsic_sqrt(ExecutionContext& ctx) {
     if (ctx.stack.size() == 0) {
        throw std::runtime_error("Stack underflow in SQRT");
    }
    Value v = ctx.stack.pop();
    if (!v.isInt()) {
        throw std::runtime_error("SQRT requires int");
    }
    
    int64_t val = v.asInt();
    int64_t res = static_cast<int64_t>(std::ceil(std::sqrt(val)));
    ctx.stack.push(Value::fromInt(res));
}

static void intrinsic_len(ExecutionContext& ctx) {
    // Stub for now
    (void)ctx;
    std::cout << "[DEBUG] LEN called" << std::endl;
}

// --- Interpreter ---

Interpreter::Interpreter() {
    intrinsics.fill(nullptr);
    initIntrinsics();
}

void Interpreter::initIntrinsics() {
    intrinsics[static_cast<uint8_t>(OpCode::PRINT)] = &intrinsic_print;
    intrinsics[static_cast<uint8_t>(OpCode::SQRT)]  = &intrinsic_sqrt;
    intrinsics[static_cast<uint8_t>(OpCode::LEN)]   = &intrinsic_len;
}

void Interpreter::run(ExecutionContext& ctx) {
    if (!ctx.program) return;
    
    // Find entry function (e.g., ID from header)
    // For now, assume function 0 is entry, or use ctx.program->entryPoint
    // We need to set up the initial context if not already done.
    
    if (ctx.callStack.empty()) {
        // Bootstrap: Call entry point
        // In real VM, we might look up function by ID = entryPoint
        // Let's assume index 0 for MVP or search.
        
        const Function* entryFunc = nullptr;
        for(const auto& f : ctx.program->functions) {
            if (f.id == ctx.program->entryPoint) {
                entryFunc = &f;
                break;
            }
        }
        
        // If not found, try first one
        if (!entryFunc && !ctx.program->functions.empty()) {
             entryFunc = &ctx.program->functions[0];
        }

        if (!entryFunc) {
            throw std::runtime_error("No functions in program");
        }

        ctx.currentFunction = entryFunc;
        ctx.ip = 0;
        
        // Push initial frame
        ctx.callStack.push_back({entryFunc->id, 0, 0});
    }

    std::cout << "Interpreter: Starting execution..." << std::endl;

    while (true) {
        if (ctx.ip >= ctx.currentFunction->code.size()) {
            // End of function code without explicit RET/HALT?
            break;
        }

        uint8_t opcode = ctx.currentFunction->code[ctx.ip];
        ctx.ip++; // Advance past opcode

        if (opcode == static_cast<uint8_t>(OpCode::HALT)) {
            break;
        }

        decodeAndExecute(ctx, opcode);
    }
}

void Interpreter::decodeAndExecute(ExecutionContext& ctx, uint8_t opcode) {
    // Check for intrinsics first (0x50 - 0x5F range approx)
    if (opcode >= 0x50 && opcode <= 0x5F) {
        IntrinsicFn fn = intrinsics[opcode];
        if (fn) {
            fn(ctx);
        } else {
            throw std::runtime_error("Unknown intrinsic: " + std::to_string(opcode));
        }
        return;
    }

    switch (static_cast<OpCode>(opcode)) {
        case OpCode::LOAD_CONST: {
            // Read 8 bytes (i64)
            // Warning: unaligned read handling needed for strict safety, 
            // but x86 handles it. Let's do a safe copy.
            if (ctx.ip + 8 > ctx.currentFunction->code.size()) throw std::runtime_error("OOB Read");
            
            int64_t val;
            uint8_t* src = (uint8_t*)&ctx.currentFunction->code[ctx.ip];
            // Little-Endian assumption matches host for now
            std::memcpy(&val, src, 8);
            
            ctx.stack.push(Value::fromInt(val));
            ctx.ip += 8;
            break;
        }
        case OpCode::ADD: {
            Value b = ctx.stack.pop();
            Value a = ctx.stack.pop();
            // Check tags? Spec says "Tag=0 Only"
            ctx.stack.push(Value::fromInt(a.asInt() + b.asInt()));
            break;
        }
         case OpCode::SUB: {
            Value b = ctx.stack.pop();
            Value a = ctx.stack.pop();
            ctx.stack.push(Value::fromInt(a.asInt() - b.asInt()));
            break;
        }
        // ... Other opcodes implemented later
        default:
            std::cerr << "Unimplemented OpCode: " << std::hex << (int)opcode << std::dec << std::endl;
            break;
    }
}

} // namespace VM
