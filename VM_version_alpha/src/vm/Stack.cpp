#include "vm/Stack.hpp"

namespace VM {

void Stack::push(Value v) {
    data.push_back(v);
}

Value Stack::pop() {
    Value v = data.back();
    data.pop_back();
    return v;
}

Value Stack::peek(size_t offset) const {
    return data[data.size() - 1 - offset];
}

Value& Stack::at(size_t index) {
    return data[index];
}

size_t Stack::size() const {
    return data.size();
}

void Stack::resize(size_t newSize) {
    data.resize(newSize);
}

std::vector<Value>::iterator Stack::begin() { return data.begin(); }
std::vector<Value>::iterator Stack::end() { return data.end(); }

} // namespace VM
