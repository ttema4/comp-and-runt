#include "vm/Stack.hpp"

namespace VM {

void Stack::push(Value v) {
    stack_data.push_back(v);
}

Value Stack::pop() {
    if (stack_data.empty()) {
        throw std::runtime_error("Stack underflow");
    }
    Value v = stack_data.back();
    stack_data.pop_back();
    return v;
}

Value Stack::peek(size_t offset) const {
    if (offset >= stack_data.size()) {
        throw std::runtime_error("Stack peek out of bounds");
    }
    return stack_data[stack_data.size() - 1 - offset];
}

Value& Stack::at(size_t index) {
    if (index >= stack_data.size()) {
        throw std::runtime_error("Stack access out of bounds");
    }
    return stack_data[index];
}

size_t Stack::size() const {
    return stack_data.size();
}

void Stack::resize(size_t newSize) {
    stack_data.resize(newSize);
}

std::vector<Value>::iterator Stack::begin() { return stack_data.begin(); }
std::vector<Value>::iterator Stack::end() { 
    if (jitTop) {
        Value* start = stack_data.data();
        // Check bounds to prevent UB
        if (jitTop < start || jitTop > start + stack_data.size()) {
            throw std::runtime_error("Stack corruption: jitTop out of bounds");
        }
        return stack_data.begin() + (jitTop - start);
    }
    return stack_data.end();
}

} // namespace VM