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
    // Check Threshold
    if (objects.size() >= gcThreshold) {
        // Trigger GC
        GarbageCollector::run(*this, stack, gcVerbose);
        
        // Adaptive Threshold Logic:
        // If after GC we are still very full (e.g. > 75% of threshold), 
        // it means we have a lot of live objects. Increase threshold to avoid thrashing.
        if (objects.size() > gcThreshold * 0.75) {
            size_t oldThreshold = gcThreshold;
            gcThreshold = objects.size() * 2 + 10; 
            if (gcVerbose) {
                 std::cout << "[Heap] High memory pressure. Threshold increased from " 
                           << oldThreshold << " to " << gcThreshold << "\n";
            }
        }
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
