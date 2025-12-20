#include "memory/GC.hpp"
#include <iostream>

namespace VM {

// Helper function for recursive marking
static void markObject(HeapObject* obj, bool verbose) {
    // 1. Safety check & Base case: if nullptr or already marked, stop.
    if (!obj || obj->marked) {
        return;
    }

    // 2. Mark the object
    obj->marked = true;
    if (verbose) {
        std::cout << "[GC] Marked object at " << obj << "\n";
    }

    // 3. Recursive step: Traverse children
    // We pass a lambda that calls markObject recursively
    obj->scan([verbose](HeapObject* child) {
        markObject(child, verbose);
    });
}

void GarbageCollector::run(Heap& heap, Stack& stack, bool verbose) {
    if (verbose) {
        std::cout << "[GC] --- Start (Heap Objects: " << heap.getObjectCount() << ") ---\n";
        std::cout << "[GC] Phase 1: Mark (Scanning Roots from Stack)\n";
    }

    // --- PHASE 1: MARK ---
    // Iterate over all values in the Stack (Roots)
    for (const auto& value : stack) {
        if (value.isRef()) {
            markObject(value.asPtr(), verbose);
        }
    }

    if (verbose) {
        std::cout << "[GC] Mark phase complete.\n";
        std::cout << "[GC] Phase 2: Sweep (Cleaning Unmarked)\n";
    }

    // --- PHASE 2: SWEEP ---
    size_t freed = heap.sweep();
    
    if (verbose) {
        std::cout << "[GC] Sweep finished. Freed " << freed << " objects.\n";
        std::cout << "[GC] --- End (New Heap Size: " << heap.getObjectCount() << ") ---\n";
    }
}

} // namespace VM