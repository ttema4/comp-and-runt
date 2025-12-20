#include "vm/Interpreter.hpp"
#include <iostream>
#include <cmath>
#include <stdexcept>

namespace VM {

// --- Helpers ---

static inline int64_t popInt(ExecutionContext& ctx) {
    Value v = ctx.stack.pop();
    if (!v.isInt()) throw std::runtime_error("Type Error: Expected Integer");
    return v.asInt();
}

static inline ArrayObject* popArray(ExecutionContext& ctx) {
    Value v = ctx.stack.pop();
    if (!v.isRef()) throw std::runtime_error("Type Error: Expected Array Reference");
    return static_cast<ArrayObject*>(v.asPtr());
}

static inline void checkBounds(const ArrayObject* arr, int64_t idx) {
    if (idx < 0 || idx >= static_cast<int64_t>(arr->length)) {
        throw std::runtime_error("Runtime Error: Index out of bounds");
    }
}

static const Function* findFunction(const Program* prog, uint16_t id) {
    if (!prog) return nullptr;
    for (const auto& f : prog->functions) {
        if (f.id == id) return &f;
    }
    return nullptr;
}

// --- Intrinsic Implementations ---

static void intrinsic_print(ExecutionContext& ctx) {
    if (ctx.stack.size() == 0) throw std::runtime_error("Stack underflow in PRINT");
    Value v = ctx.stack.pop();
    if (v.isInt()) {
        std::cout << v.asInt() << std::endl;
    } else {
        std::cout << "<Ref:" << std::hex << v.getRaw() << ">" << std::dec << std::endl;
    }
}

static void intrinsic_sqrt(ExecutionContext& ctx) {
    int64_t val = popInt(ctx);
    if (val < 0) throw std::runtime_error("SQRT of negative number");
    int64_t res = static_cast<int64_t>(std::ceil(std::sqrt(val)));
    ctx.stack.push(Value::fromInt(res));
}

static void intrinsic_len(ExecutionContext& ctx) {
    ArrayObject* arr = popArray(ctx);
    ctx.stack.push(Value::fromInt(arr->length));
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
    
    // Bootstrap: Find entry point
    if (ctx.callStack.empty()) {
        const Function* entryFunc = findFunction(ctx.program, static_cast<uint16_t>(ctx.program->entryPoint));
        
        // Fallback: Try first function if entry point not found (legacy behavior)
        if (!entryFunc && !ctx.program->functions.empty()) {
             entryFunc = &ctx.program->functions[0];
        }

        if (!entryFunc) {
            throw std::runtime_error("No entry function found");
        }

        ctx.currentFunction = entryFunc;
        ctx.ip = 0;
        
        // Push initial frame
        ctx.callStack.push_back({entryFunc->id, 0, 0});

        // Allocate locals for main
        for (int i = 0; i < entryFunc->localsCount; ++i) {
            ctx.stack.push(Value::fromInt(0));
        }
    }

    // Main Loop
    while (true) {
        if (!ctx.currentFunction || ctx.ip >= ctx.currentFunction->code.size()) {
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
    // Check for intrinsics first (0x50 - 0x5F range)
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
        // --- Data ---
        case OpCode::LOAD_CONST: {
            ctx.stack.push(Value::fromInt(ctx.readI64()));
            break;
        }
        case OpCode::LOAD_VAR: {
            uint16_t idx = ctx.readU16();
            size_t base = ctx.callStack.back().basePointer;
            if (base + idx >= ctx.stack.size()) {
                throw std::runtime_error("Invalid variable index: " + std::to_string(idx));
            }
            ctx.stack.push(ctx.stack.at(base + idx));
            break;
        }
        case OpCode::STORE_VAR: {
            uint16_t idx = ctx.readU16();
            Value val = ctx.stack.pop();
            size_t base = ctx.callStack.back().basePointer;
            if (base + idx >= ctx.stack.size()) {
                throw std::runtime_error("Invalid variable index: " + std::to_string(idx));
            }
            ctx.stack.at(base + idx) = val;
            break;
        }
        case OpCode::POP: {
            ctx.stack.pop();
            break;
        }

        // --- Arithmetic ---
        case OpCode::ADD: {
            int64_t b = popInt(ctx);
            int64_t a = popInt(ctx);
            ctx.stack.push(Value::fromInt(a + b));
            break;
        }
        case OpCode::SUB: {
            int64_t b = popInt(ctx);
            int64_t a = popInt(ctx);
            ctx.stack.push(Value::fromInt(a - b));
            break;
        }
        case OpCode::MUL: {
            int64_t b = popInt(ctx);
            int64_t a = popInt(ctx);
            ctx.stack.push(Value::fromInt(a * b));
            break;
        }
        case OpCode::DIV: {
            int64_t b = popInt(ctx);
            int64_t a = popInt(ctx);
            if (b == 0) throw std::runtime_error("Division by zero");
            ctx.stack.push(Value::fromInt(a / b));
            break;
        }
        case OpCode::MOD: {
            int64_t b = popInt(ctx);
            int64_t a = popInt(ctx);
            if (b == 0) throw std::runtime_error("Division by zero");
            ctx.stack.push(Value::fromInt(a % b));
            break;
        }

        // --- Comparisons ---
        case OpCode::CMP_EQ: {
            Value b = ctx.stack.pop();
            Value a = ctx.stack.pop();
            
            // Type-aware equality: compare ints by value, references by address.
            int64_t result = 0;
            if (a.isInt() && b.isInt()) {
                result = (a.asInt() == b.asInt());
            } else if (a.isRef() && b.isRef()) {
                // NOTE: Reference equality compares pointer addresses, not contents.
                result = (a.asPtr() == b.asPtr());
            } else {
                // Different types are never equal
                result = 0;
            }
            ctx.stack.push(Value::fromInt(result));
            break;
        }
        case OpCode::CMP_NE: {
            Value b = ctx.stack.pop();
            Value a = ctx.stack.pop();
            
            // Type-aware inequality
            int64_t result = 0;
            if (a.isInt() && b.isInt()) {
                result = (a.asInt() != b.asInt());
            } else if (a.isRef() && b.isRef()) {
                result = (a.asPtr() != b.asPtr());
            } else {
                // Different types are always not equal
                result = 1;
            }
            ctx.stack.push(Value::fromInt(result));
            break;
        }
        case OpCode::CMP_LT: {
            int64_t b = popInt(ctx);
            int64_t a = popInt(ctx);
            ctx.stack.push(Value::fromInt(a < b));
            break;
        }
        case OpCode::CMP_LE: {
            int64_t b = popInt(ctx);
            int64_t a = popInt(ctx);
            ctx.stack.push(Value::fromInt(a <= b));
            break;
        }
        case OpCode::CMP_GT: {
            int64_t b = popInt(ctx);
            int64_t a = popInt(ctx);
            ctx.stack.push(Value::fromInt(a > b));
            break;
        }
        case OpCode::CMP_GE: {
            int64_t b = popInt(ctx);
            int64_t a = popInt(ctx);
            ctx.stack.push(Value::fromInt(a >= b));
            break;
        }

        // --- Control Flow ---
        case OpCode::JMP: {
            int32_t offset = ctx.readI32();
            // Use signed arithmetic for calculation to handle negative offsets correctly before casting back
            int64_t newIp = static_cast<int64_t>(ctx.ip) + offset;
            
            if (newIp < 0 || newIp >= static_cast<int64_t>(ctx.currentFunction->code.size())) {
                throw std::runtime_error("Jump target out of bounds");
            }
            ctx.ip = static_cast<size_t>(newIp);
            break;
        }
        case OpCode::JZ: {
            int32_t offset = ctx.readI32();
            Value cond = ctx.stack.pop();
            if (cond.asInt() == 0) {
                int64_t newIp = static_cast<int64_t>(ctx.ip) + offset;
                
                if (newIp < 0 || newIp >= static_cast<int64_t>(ctx.currentFunction->code.size())) {
                    throw std::runtime_error("Jump target out of bounds");
                }
                ctx.ip = static_cast<size_t>(newIp);
            }
            break;
        }

        // --- Arrays ---
        case OpCode::NEW_ARR: {
            int64_t size = popInt(ctx);
            if (size < 0) throw std::runtime_error("Array size cannot be negative");
            
            ArrayObject* arr = ctx.heap->allocateArray(static_cast<uint32_t>(size), ctx.stack);
            // Initialize with zeros
            for(auto& val : arr->data) val = Value::fromInt(0);
            
            ctx.stack.push(Value::fromPtr(arr));
            break;
        }

        case OpCode::NEW_ARR_LIT: {
            uint16_t count = ctx.readU16();
            if (ctx.stack.size() < count) {
                throw std::runtime_error("Stack underflow in NEW_ARR_LIT");
            }
            ArrayObject* arr = ctx.heap->allocateArray(count, ctx.stack);
            
            // Pop elements in reverse order (stack is LIFO)
            for (int i = count - 1; i >= 0; --i) {
                arr->data[i] = ctx.stack.pop();
            }
            
            ctx.stack.push(Value::fromPtr(arr));
            break;
        }

        case OpCode::GET_EL: {
            int64_t idx = popInt(ctx);
            ArrayObject* arr = popArray(ctx);
            checkBounds(arr, idx);
            ctx.stack.push(arr->data[idx]);
            break;
        }

        case OpCode::SET_EL: {
            Value val = ctx.stack.pop();
            int64_t idx = popInt(ctx);
            ArrayObject* arr = popArray(ctx);
            checkBounds(arr, idx);
            arr->data[idx] = val;
            break;
        }

        case OpCode::CALL: {
            uint16_t funcId = ctx.readU16();
            const Function* target = findFunction(ctx.program, funcId);
            if (!target) throw std::runtime_error("Function not found: " + std::to_string(funcId));

            if (ctx.stack.size() < target->argsCount) {
                throw std::runtime_error("Stack underflow for arguments");
            }
            size_t newBase = ctx.stack.size() - target->argsCount;

            // Push new frame
            ctx.callStack.push_back({
                target->id,
                ctx.ip,          // Return to here (instruction after CALL)
                newBase
            });

            // Switch context
            ctx.currentFunction = target;
            ctx.ip = 0;

            // Allocate locals (excluding args which are already on stack)
            int localsToAlloc = target->localsCount - target->argsCount;
            for (int i = 0; i < localsToAlloc; ++i) {
                ctx.stack.push(Value::fromInt(0));
            }
            break;
        }

        case OpCode::RET: {
            if (ctx.callStack.empty()) return;

            // 1. Capture return value (if any)
            Value retVal = Value::fromInt(0);
            bool hasValue = false;
            if (ctx.stack.size() > ctx.callStack.back().basePointer) {
                retVal = ctx.stack.pop();
                hasValue = true;
            }

            // 2. Pop frame
            CallFrame frame = ctx.callStack.back();
            ctx.callStack.pop_back();

            // 3. Clean stack (remove locals and args)
            ctx.stack.resize(frame.basePointer);

            // 4. Push return value
            if (hasValue) {
                ctx.stack.push(retVal);
            }

            // 5. Restore context
            if (ctx.callStack.empty()) {
                ctx.currentFunction = nullptr; // Stop execution
            } else {
                const CallFrame& caller = ctx.callStack.back();
                ctx.currentFunction = findFunction(ctx.program, caller.funcId);
                ctx.ip = frame.returnIp;
            }
            break;
        }

        default:
            throw std::runtime_error("Unimplemented OpCode: " + std::to_string(static_cast<int>(opcode)));
    }
}

} // namespace VM
