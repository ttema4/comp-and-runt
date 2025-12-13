#pragma once
#include <vector>
#include <cstdint>
#include "common/Types.hpp"

namespace VM {

// Base class for all objects in Heap
struct HeapObject {
    bool marked = false;
    virtual ~HeapObject() = default;
};

// Array object: stores Values
struct ArrayObject : public HeapObject {
    uint32_t length;
    std::vector<Value> data;

    ArrayObject(uint32_t len) : length(len), data(len) {}
};

class Heap {
public:
    Heap();
    ~Heap();

    // Allocation
    ArrayObject* allocateArray(uint32_t length);

    // GC Interface
    void collectGarbage(const std::vector<Value*>& roots);
    
    // Debug/Stats
    size_t getObjectCount() const;

private:
    std::vector<HeapObject*> objects;
};

} // namespace VM
