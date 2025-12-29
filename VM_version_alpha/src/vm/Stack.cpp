#include "vm/Stack.hpp"

namespace VM {

void Stack::push(Value v) {
    stack_data.push_back(v);
}

Value Stack::pop() {
    Value v = stack_data.back();
    stack_data.pop_back();
    return v;
}

Value Stack::peek(size_t offset) const {
    return stack_data[stack_data.size() - 1 - offset];
}

Value& Stack::at(size_t index) {
    return stack_data[index];
}

size_t Stack::size() const {
    return stack_data.size();
}

void Stack::resize(size_t newSize) {
    stack_data.resize(newSize);
}

std::vector<Value>::iterator Stack::begin() { return stack_data.begin(); }
std::vector<Value>::iterator Stack::end() { return stack_data.end(); }

} // namespace VM