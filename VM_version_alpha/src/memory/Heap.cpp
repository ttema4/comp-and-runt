#include "memory/Heap.hpp"
#include "memory/GC.hpp"
#include "vm/Stack.hpp"
#include <algorithm>
#include <iostream>

namespace VM {

Heap::Heap() {}
Heap::~Heap() {
    for (auto obj : objects) {
        delete obj;
    }
}

ArrayObject* Heap::allocateArray(uint32_t length, Stack& stack) {
    // GC Trigger Threshold
    // For testing purposes, we use a very small limit (10 objects).
    // In production, this would be much higher (e.g., based on bytes allocated).
    const size_t GC_THRESHOLD = 10;

    if (objects.size() >= GC_THRESHOLD) {
        // Trigger GC!
        // We enable verbose logs to see it working.
        GarbageCollector::run(*this, stack, true); 
    }

    ArrayObject* arr = new ArrayObject(length);
    objects.push_back(arr);
    return arr;
}

size_t Heap::sweep() {
    size_t initialSize = objects.size();

    // Use erase-remove idiom
    auto it = std::remove_if(objects.begin(), objects.end(), [](HeapObject* obj) {
        if (!obj->marked) {
            // Unmarked object: it is garbage
            delete obj;
            return true; // Remove from vector
        } else {
            // Marked object: keep it, but reset mark for next GC cycle
            obj->marked = false;
            return false; // Keep in vector
        }
    });

    objects.erase(it, objects.end());

    return initialSize - objects.size();
}

size_t Heap::getObjectCount() const {
    return objects.size();
}

} // namespace VM