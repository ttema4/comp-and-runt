#include "memory/GC.hpp"
#include <iostream>

namespace VM {

static void markObject(HeapObject* obj, bool verbose) {
    if (!obj || obj->marked) return;

    obj->marked = true;
    if (verbose) {
        std::cout << "[GC] Marked object at " << obj << "\n";
    }

    obj->scan([verbose](HeapObject* child) {
        markObject(child, verbose);
    });
}

void GarbageCollector::run(Heap& heap, Stack& stack, bool verbose) {
    if (verbose) {
        std::cout << "[GC] --- Start (Heap Objects: " << heap.getObjectCount() << ") ---\n";
        std::cout << "[GC] Phase 1: Mark (Scanning Roots from Stack)\n";
    }

    for (const auto& value : stack) {
        if (value.isRef()) {
            markObject(value.asPtr(), verbose);
        }
    }

    if (verbose) {
        std::cout << "[GC] Mark phase complete.\n";
        std::cout << "[GC] Phase 2: Sweep (Cleaning Unmarked)\n";
    }

    size_t freed = heap.sweep();
    
    if (verbose) {
        std::cout << "[GC] Sweep finished. Freed " << freed << " objects.\n";
        std::cout << "[GC] --- End (New Heap Size: " << heap.getObjectCount() << ") ---\n";
    }
}

} // namespace VM