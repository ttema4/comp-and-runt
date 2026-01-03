#pragma once
#include "memory/Heap.hpp"
#include "vm/Stack.hpp"

namespace VM {

class GarbageCollector {
public:
    // Basic Mark-and-Sweep interface
    // verbose: enables debug logging
    static void run(Heap& heap, Stack& stack, bool verbose = false);
};

} // namespace VM
