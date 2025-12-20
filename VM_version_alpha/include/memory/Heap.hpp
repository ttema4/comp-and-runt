#pragma once
#include <vector>
#include <cstdint>
#include <functional>
#include "common/Types.hpp"

namespace VM {

class Stack; // Forward declaration

// Base class for all objects in Heap
struct HeapObject {
    bool marked = false;
    virtual ~HeapObject() = default;

    // Traverse children references
    virtual void scan(std::function<void(HeapObject*)> marker) {}
};

// Array object: stores Values
struct ArrayObject : public HeapObject {
    uint32_t length;
    std::vector<Value> data;

    ArrayObject(uint32_t len) : length(len), data(len) {}

    void scan(std::function<void(HeapObject*)> marker) override {
        for (const auto& val : data) {
            if (val.isRef()) {
                marker(val.asPtr());
            }
        }
    }
};

class Heap {
public:
    Heap();
    ~Heap();

    // Allocation
    ArrayObject* allocateArray(uint32_t length, Stack& stack);

    // GC Interface
    // Returns number of freed objects
    size_t sweep();
    
    // Debug/Stats
    size_t getObjectCount() const;

private:
    std::vector<HeapObject*> objects;
    friend class GarbageCollector;
};

} // namespace VM
