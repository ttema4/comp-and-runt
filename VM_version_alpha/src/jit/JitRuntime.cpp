#include "vm/ExecutionContext.hpp"
#include "memory/Heap.hpp"
#include <iostream>
#include <vector>

namespace VM::JIT::Runtime {

extern "C" {

// --- Debug / IO ---
void jit_helper_print(int64_t val) {
    // Tagged pointer decoding: LSB is tag.
    // If tag=0 (Int), val >> 1.
    // If tag=1 (Ptr), print address.
    if ((val & 1) == 0) {
        std::cout << (val >> 1) << std::endl;
    } else {
        std::cout << "<Ref: " << std::hex << (val & ~1) << ">" << std::dec << std::endl;
    }
}

// --- Arrays ---

// NEW_ARR (size on stack) -> Ref
int64_t jit_helper_new_arr(ExecutionContext* ctx, int64_t sizeRaw) {
    int64_t size = sizeRaw >> 1; // Untag
    // std::cout << "DEBUG: Allocating array size " << size << std::endl;
    if (size < 0) {
        std::cerr << "Runtime Error: Negative array size" << std::endl;
        exit(1);
    }
    
    ArrayObject* arr = ctx->heap->allocateArray(static_cast<uint32_t>(size), ctx->stack);
    
    // Init with 0
    for(auto& v : arr->data) v = Value::fromInt(0);
    
    return Value::fromPtr(arr).getRaw();
}

// NEW_ARR_LIT (count passed, elements on stack)
int64_t jit_helper_new_arr_lit(ExecutionContext* ctx, int64_t count) {
    // Elements are on the stack. JIT should have pushed them?
    // Wait, JIT calling convention: 
    // Arguments are passed in registers or stack?
    // Our JIT emits pushes to ctx->stack before calling helper.
    // So 'count' elements are at the top of ctx->stack.
    
    if (ctx->stack.size() < (size_t)count) {
        std::cerr << "Runtime Error: Stack underflow in NEW_ARR_LIT" << std::endl;
        exit(1);
    }
    
    ArrayObject* arr = ctx->heap->allocateArray((uint32_t)count, ctx->stack);
    
    // Pop elements from stack (reverse order)
    // We access ctx->stack directly.
    for (int i = (int)count - 1; i >= 0; --i) {
        // We need to pop.
        // Stack::pop() returns Value.
        arr->data[i] = ctx->stack.pop();
    }
    
    return Value::fromPtr(arr).getRaw();
}

int64_t jit_helper_get_el(int64_t arrRaw, int64_t idxRaw) {
    if ((arrRaw & 1) == 0) {
        std::cerr << "Type Error: Expected Array Reference" << std::endl;
        exit(1);
    }
    
    ArrayObject* arr = reinterpret_cast<ArrayObject*>(arrRaw & ~1);
    int64_t idx = idxRaw >> 1; // Untag
    
    if (idx < 0 || idx >= (int64_t)arr->length) {
        std::cerr << "Runtime Error: Index out of bounds " << idx << std::endl;
        exit(1);
    }
    
    return arr->data[idx].getRaw();
}

void jit_helper_set_el(int64_t arrRaw, int64_t idxRaw, int64_t valRaw) {
    if ((arrRaw & 1) == 0) {
        std::cerr << "Type Error: Expected Array Reference" << std::endl;
        exit(1);
    }
    ArrayObject* arr = reinterpret_cast<ArrayObject*>(arrRaw & ~1);
    int64_t idx = idxRaw >> 1;
    
    if (idx < 0 || idx >= (int64_t)arr->length) {
        std::cerr << "Runtime Error: Index out of bounds" << std::endl;
        exit(1);
    }
    
    arr->data[idx] = Value(valRaw);
}

// --- Math Helpers (SQRT) ---
int64_t jit_helper_sqrt(int64_t valRaw) {
    int64_t val = valRaw >> 1;
    if (val < 0) {
        std::cerr << "Runtime Error: SQRT negative" << std::endl;
        exit(1);
    }
    int64_t res = (int64_t)std::ceil(std::sqrt(val));
    return Value::fromInt(res).getRaw();
}

int64_t jit_helper_len(int64_t arrRaw) {
    if ((arrRaw & 1) == 0) {
        std::cerr << "Type Error: Expected Array Reference" << std::endl;
        exit(1);
    }
    ArrayObject* arr = reinterpret_cast<ArrayObject*>(arrRaw & ~1);
    return Value::fromInt(arr->length).getRaw();
}

}

} // namespace VM::JIT::Runtime
