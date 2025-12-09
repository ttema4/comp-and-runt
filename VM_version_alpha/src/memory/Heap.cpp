#include "memory/Heap.hpp"

namespace VM {

Heap::Heap() {}
Heap::~Heap() {
    for (auto obj : objects) {
        delete obj;
    }
}

ArrayObject* Heap::allocateArray(uint32_t length) {
    ArrayObject* arr = new ArrayObject(length);
    objects.push_back(arr);
    return arr;
}

void Heap::collectGarbage(const std::vector<Value*>& roots) {
    // Stub
    (void)roots;
}

size_t Heap::getObjectCount() const {
    return objects.size();
}

} // namespace VM
