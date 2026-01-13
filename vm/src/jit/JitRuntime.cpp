#include "vm/ExecutionContext.hpp"
#include "memory/Heap.hpp"
#include "jit/JitCompiler.hpp"
#include <iostream>
#include <vector>
#include <cmath>
#include <stdexcept>

namespace VM::JIT::Runtime {

static constexpr int64_t MAX_ARRAY_SIZE = 100000000; // ~800MB limit

extern "C" {

// --- Debug / IO ---
void jit_helper_print(JitState* state, int64_t val) {
    try {
        if ((val & 1) == 0) {
            std::cout << (val >> 1) << std::endl;
        } else {
            std::cout << "<Ref: " << std::hex << (val & ~1) << ">" << std::dec << std::endl;
        }
    } catch (const std::exception& e) {
        state->hasError = 1;
        state->ctx->errorMessage = e.what();
    }
}

void jit_helper_throw_underflow(JitState* state) {
    state->hasError = 1;
    state->ctx->errorMessage = "Stack underflow";
}

// --- Arrays ---

int64_t jit_helper_new_arr(JitState* state, int64_t sizeRaw) {
    try {
        ExecutionContext* ctx = state->ctx;
        int64_t size = sizeRaw >> 1; 
        // std::cout << "DEBUG: new_arr size=" << size << " sp=" << state->sp << " stack_base=" << (void*)ctx->stack.data() << std::endl;
        if (size < 0) throw std::runtime_error("Runtime Error: Negative array size");
        if (size > MAX_ARRAY_SIZE) throw std::runtime_error("Runtime Error: Array size exceeds limit");
        
        ctx->stack.setJitTop((Value*)state->sp);
        ArrayObject* arr = ctx->heap->allocateArray(static_cast<uint32_t>(size), ctx->stack);
        ctx->stack.setJitTop(nullptr);
        
        for(auto& v : arr->data) v = Value::fromInt(0);
        int64_t res = Value::fromPtr(arr).getRaw();
        return res;
    } catch (const std::exception& e) {
        state->hasError = 1;
        state->ctx->errorMessage = e.what();
        return 0;
    }
}

int64_t jit_helper_new_arr_lit(JitState* state, int64_t count) {
    try {
        if (count > MAX_ARRAY_SIZE) throw std::runtime_error("Runtime Error: Array literal size exceeds limit");
        ExecutionContext* ctx = state->ctx;
        ctx->stack.setJitTop((Value*)state->sp);
        ArrayObject* arr = ctx->heap->allocateArray((uint32_t)count, ctx->stack);
        ctx->stack.setJitTop(nullptr);
        
        Value* sp = (Value*)state->sp;
        if (sp - count < ctx->stack.data()) {
             throw std::runtime_error("Stack underflow for NEW_ARR_LIT");
        }

        for (int i = 0; i < count; ++i) {
            arr->data[i] = *(sp - count + i);
        }
        return Value::fromPtr(arr).getRaw();
    } catch (const std::exception& e) {
        state->hasError = 1;
        state->ctx->errorMessage = e.what();
        return 0;
    }
}

int64_t jit_helper_get_el(JitState* state, int64_t arrRaw, int64_t idxRaw) {
    try {
        if ((arrRaw & 1) == 0) throw std::runtime_error("Type Error: Expected Array Reference");
        ArrayObject* arr = reinterpret_cast<ArrayObject*>(arrRaw & ~1);
        int64_t idx = idxRaw >> 1;
        if (idx < 0 || idx >= (int64_t)arr->length) throw std::runtime_error("Runtime Error: Index out of bounds");
        return arr->data[idx].getRaw();
    } catch (const std::exception& e) {
        state->hasError = 1;
        state->ctx->errorMessage = e.what();
        return 0;
    }
}

void jit_helper_set_el(JitState* state, int64_t arrRaw, int64_t idxRaw, int64_t valRaw) {
    try {
        if ((arrRaw & 1) == 0) throw std::runtime_error("Type Error: Expected Array Reference");
        ArrayObject* arr = reinterpret_cast<ArrayObject*>(arrRaw & ~1);
        int64_t idx = idxRaw >> 1;
        if (idx < 0 || idx >= (int64_t)arr->length) throw std::runtime_error("Runtime Error: Index out of bounds");
        arr->data[idx] = Value(valRaw);
    } catch (const std::exception& e) {
        state->hasError = 1;
        state->ctx->errorMessage = e.what();
    }
}

int64_t jit_helper_sqrt(JitState* state, int64_t valRaw) {
    try {
        int64_t val = valRaw >> 1;
        if (val < 0) throw std::runtime_error("Runtime Error: SQRT negative");
        int64_t res = (int64_t)std::ceil(std::sqrt(val));
        return Value::fromInt(res).getRaw();
    } catch (const std::exception& e) {
        state->hasError = 1;
        state->ctx->errorMessage = e.what();
        return 0;
    }
}

int64_t jit_helper_len(JitState* state, int64_t arrRaw) {
    try {
        if ((arrRaw & 1) == 0) throw std::runtime_error("Type Error: Expected Array Reference");
        ArrayObject* arr = reinterpret_cast<ArrayObject*>(arrRaw & ~1);
        return Value::fromInt(arr->length).getRaw();
    } catch (const std::exception& e) {
        state->hasError = 1;
        state->ctx->errorMessage = e.what();
        return 0;
    }
}

}

} // namespace VM::JIT::Runtime
