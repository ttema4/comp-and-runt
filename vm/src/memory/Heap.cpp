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
    if (objects.size() >= gcThreshold) {
        GarbageCollector::run(*this, stack, gcVerbose);
        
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

    auto it = std::remove_if(objects.begin(), objects.end(), [](HeapObject* obj) {
        if (!obj->marked) {
            delete obj;
            return true;
        } else {
            obj->marked = false;
            return false;
        }
    });

    objects.erase(it, objects.end());

    return initialSize - objects.size();
}

size_t Heap::getObjectCount() const {
    return objects.size();
}

} // namespace VM
