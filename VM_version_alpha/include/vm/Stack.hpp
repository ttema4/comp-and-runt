#pragma once
#include <vector>
#include <stdexcept>
#include "common/Types.hpp"

namespace VM {

class Stack {
public:
    void push(Value v);
    Value pop();
    Value peek(size_t offset = 0) const;
    
    // Access by absolute index (for local variables relative to frame base)
    Value& at(size_t index);
    
    // Size management
    size_t size() const;
    void resize(size_t newSize);
    
    // JIT Interface (Expose raw access)
    Value* data() { return stack_data.data(); }
    size_t capacity() const { return stack_data.capacity(); }
    void reserve(size_t n) { stack_data.reserve(n); }
    
    // For GC
    std::vector<Value>::iterator begin();
    std::vector<Value>::iterator end();

    // JIT Synchronization
    void setJitTop(Value* ptr) { jitTop = ptr; }

private:
    std::vector<Value> stack_data; // Renamed to avoid confusion
    Value* jitTop = nullptr;
};

} // namespace VM