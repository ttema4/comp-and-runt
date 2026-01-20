#include "vm/Interpreter.hpp"
#include "jit/JitCompiler.hpp"
#include "common/OpCodes.hpp"
#include <iostream>
#include <cmath>
#include <stdexcept>
#include <random>

namespace VM {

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

// --- Intrinsics ---
static void intrinsic_print(ExecutionContext& ctx) {
    if (ctx.stack.size() == 0) throw std::runtime_error("Stack underflow in PRINT");
    Value v = ctx.stack.pop();
    if (v.isInt()) std::cout << v.asInt() << std::endl;
    else std::cout << "<Ref:" << std::hex << v.getRaw() << ">" << std::dec << std::endl;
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

static std::mt19937 rng(std::random_device{}());

static void intrinsic_rand(ExecutionContext& ctx) {
    int64_t max = popInt(ctx);
    int64_t min = popInt(ctx);
    if (min > max) throw std::runtime_error("Runtime Error: rand min > max");
    std::uniform_int_distribution<int64_t> dist(min, max);
    ctx.stack.push(Value::fromInt(dist(rng)));
}

// --- Interpreter ---

Interpreter::Interpreter() {
    intrinsics.fill(nullptr);
    initIntrinsics();
}

void Interpreter::initIntrinsics() {
    intrinsics[static_cast<uint8_t>(OpCode::PRINT) - 0x50] = &intrinsic_print;
    intrinsics[static_cast<uint8_t>(OpCode::SQRT) - 0x50]  = &intrinsic_sqrt;
    intrinsics[static_cast<uint8_t>(OpCode::LEN) - 0x50]   = &intrinsic_len;
    intrinsics[static_cast<uint8_t>(OpCode::RAND) - 0x50]  = &intrinsic_rand;
}

void Interpreter::run(ExecutionContext& ctx, JitCompiler* jit, bool hotJitEnabled) {
    if (!ctx.program) return;

    if (ctx.callStack.empty()) {
        const Function* entryFunc = findFunction(ctx.program, static_cast<uint16_t>(ctx.program->entryPoint));
        if (!entryFunc && !ctx.program->functions.empty()) entryFunc = &ctx.program->functions[0];
        if (!entryFunc) throw std::runtime_error("No entry function found");

        ctx.currentFunction = entryFunc;
        ctx.ip = 0;
        ctx.callStack.push_back({entryFunc->id, 0, 0});
        for (int i = 0; i < entryFunc->localsCount; ++i) ctx.stack.push(Value::fromInt(0));
    }

    while (true) {
        if (!ctx.currentFunction || ctx.ip >= ctx.currentFunction->code.size()) break;

        uint16_t funcId = ctx.currentFunction->id;

        // Hot JIT Trigger
        if (hotJitEnabled && jit && ctx.ip == 0) {
            if (!jit->hasNativeCode(funcId)) {
                hotnessCounters[funcId]++;
                if (hotnessCounters[funcId] >= HOTNESS_THRESHOLD) {
                    std::cout << "THRESHOLD REACHED" << std::endl;
                    jit->compileFunction(funcId);
                }
            }
        }

        if (jit && jit->hasNativeCode(funcId) && ctx.ip == 0) {
             typedef void (*NativeFunc)(JitState*);
             NativeFunc fastFunc = (NativeFunc)jit->getNativeAddress(funcId);

             size_t initialSize = ctx.stack.size();
             size_t jitStackSize = 4096;
             size_t maxStackSize = initialSize + jitStackSize;
             ctx.stack.resize(maxStackSize);

             JitState state;
             state.sp = (uint64_t*)(ctx.stack.data() + initialSize);
             state.locals = (uint64_t*)(ctx.stack.data() + ctx.callStack.back().basePointer);
             state.ctx = &ctx;
             state.hasError = 0;
             state.isHalted = 0;
             state.funcTable = jit->functionTable.data();

             fastFunc(&state);

             if (state.hasError) {
                 throw std::runtime_error(ctx.errorMessage);
             }

             uint64_t* begin = (uint64_t*)ctx.stack.data();

             if (state.sp < begin) {
                 ctx.errorMessage = "JIT Error: Invalid stack pointer (before stack base)";
                 throw std::runtime_error(ctx.errorMessage);
             }

             size_t newSize = state.sp - begin;

             if (newSize > maxStackSize) {
                 ctx.errorMessage = "JIT Error: Stack overflow (exceeded allocated size)";
                 throw std::runtime_error(ctx.errorMessage);
             }

             ctx.stack.resize(newSize);

             if (state.isHalted) break;

             if (!ctx.callStack.empty()) {
                 Value retVal = Value::fromInt(0);
                 bool hasValue = (ctx.stack.size() > ctx.callStack.back().basePointer);
                 if (hasValue) retVal = ctx.stack.pop();

                 CallFrame frame = ctx.callStack.back();
                 ctx.callStack.pop_back();

                 ctx.stack.resize(frame.basePointer);
                 if (hasValue) ctx.stack.push(retVal);

                 if (ctx.callStack.empty()) {
                     ctx.currentFunction = nullptr;
                 } else {
                     const CallFrame& caller = ctx.callStack.back();
                     ctx.currentFunction = findFunction(ctx.program, caller.funcId);
                     ctx.ip = frame.returnIp;
                 }
             } else {
                 break;
             }
             continue;
        }

        uint8_t opcode = ctx.currentFunction->code[ctx.ip];
        ctx.ip++;

        if (opcode == static_cast<uint8_t>(OpCode::HALT)) break;

        decodeAndExecute(ctx, opcode);
    }
}

void Interpreter::decodeAndExecute(ExecutionContext& ctx, uint8_t opcode) {
    if (opcode >= 0x50 && opcode <= 0x5F) {
        auto fn = intrinsics[opcode - 0x50];
        if (fn) fn(ctx); else throw std::runtime_error("Unknown intrinsic");
        return;
    }

    switch (static_cast<OpCode>(opcode)) {
        case OpCode::LOAD_CONST: ctx.stack.push(Value::fromInt(ctx.readI64())); break;
        case OpCode::LOAD_VAR: {
            uint16_t idx = ctx.readU16();
            if (idx >= ctx.currentFunction->localsCount) {
                throw std::runtime_error("Invalid variable index: " + std::to_string(idx));
            }
            ctx.stack.push(ctx.stack.at(ctx.callStack.back().basePointer + idx));
            break;
        }
        case OpCode::STORE_VAR: {
            uint16_t idx = ctx.readU16();
            if (idx >= ctx.currentFunction->localsCount) {
                throw std::runtime_error("Invalid variable index: " + std::to_string(idx));
            }
            Value val = ctx.stack.pop();
            ctx.stack.at(ctx.callStack.back().basePointer + idx) = val;
            break;
        }
        case OpCode::POP: ctx.stack.pop(); break;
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
        case OpCode::CMP_EQ: {
            Value b = ctx.stack.pop();
            Value a = ctx.stack.pop();
            ctx.stack.push(Value::fromInt(a.getRaw() == b.getRaw()));
            break;
        }
        case OpCode::CMP_NE: {
            Value b = ctx.stack.pop();
            Value a = ctx.stack.pop();
            ctx.stack.push(Value::fromInt(a.getRaw() != b.getRaw()));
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
        case OpCode::JMP: {
            int32_t offset = ctx.readI32();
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
        case OpCode::NEW_ARR: {
            int64_t size = popInt(ctx);
            if (size < 0) throw std::runtime_error("Negative array size");
            ArrayObject* arr = ctx.heap->allocateArray(static_cast<uint32_t>(size), ctx.stack);
            for(auto& val : arr->data) val = Value::fromInt(0);
            ctx.stack.push(Value::fromPtr(arr));
            break;
        }
        case OpCode::NEW_ARR_LIT: {
            uint32_t count = ctx.readU32();
            if (ctx.stack.size() < count) throw std::runtime_error("Stack underflow for NEW_ARR_LIT");
            ArrayObject* arr = ctx.heap->allocateArray(count, ctx.stack);
            for (int i = count - 1; i >= 0; --i) arr->data[i] = ctx.stack.pop();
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
            if (!target) throw std::runtime_error("Function not found");
            if (ctx.stack.size() < target->argsCount) throw std::runtime_error("Stack underflow for CALL arguments");
            size_t newBase = ctx.stack.size() - target->argsCount;
            ctx.callStack.push_back({target->id, ctx.ip, newBase});
            ctx.currentFunction = target;
            ctx.ip = 0;
            for (int i = 0; i < (target->localsCount - target->argsCount); ++i) ctx.stack.push(Value::fromInt(0));
            break;
        }
        case OpCode::RET: {
            if (ctx.callStack.empty()) return;
            Value retVal = Value::fromInt(0);
            bool hasValue = (ctx.stack.size() > ctx.callStack.back().basePointer);
            if (hasValue) retVal = ctx.stack.pop();
            CallFrame frame = ctx.callStack.back();
            ctx.callStack.pop_back();
            ctx.stack.resize(frame.basePointer);
            if (hasValue) ctx.stack.push(retVal);
            if (ctx.callStack.empty()) {
                ctx.currentFunction = nullptr;
            } else {
                ctx.currentFunction = findFunction(ctx.program, ctx.callStack.back().funcId);
                ctx.ip = frame.returnIp;
            }
            break;
        }
        default: throw std::runtime_error("Unimplemented OpCode");
    }
}

} // namespace VM