#pragma once
#include "memory/Heap.hpp"
#include "vm/Stack.hpp"

namespace VM {

class GarbageCollector {
public:
    // Basic Mark-and-Sweep interface
    static void run(Heap& heap, Stack& stack);
};

} // namespace VM
