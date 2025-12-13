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
    
    // For GC
    std::vector<Value>::iterator begin();
    std::vector<Value>::iterator end();

private:
    std::vector<Value> data;
};

} // namespace VM
