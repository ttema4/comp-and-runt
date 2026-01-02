#pragma once
#include <sys/mman.h>
#include <unistd.h>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace VM::JIT::Codegen {

class ExecutableMemory {
public:
    static void* allocate(size_t size) {
        // Allocate with PROT_WRITE first
        #ifndef MAP_JIT
        #define MAP_JIT 0x800
        #endif
        
        void* ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE, 
                         MAP_PRIVATE | MAP_ANONYMOUS | MAP_JIT, -1, 0);
        if (ptr == MAP_FAILED) {
            // Fallback without MAP_JIT
             ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE, 
                         MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        }
        
        if (ptr == MAP_FAILED) {
            throw std::runtime_error("Failed to allocate executable memory");
        }
        return ptr;
    }

    static void finalize(void* ptr, size_t size) {
        // Change protection to RX (Read + Execute)
        mprotect(ptr, size, PROT_READ | PROT_EXEC);
        
        // Flush instruction cache (Important for ARM64!)
        __builtin___clear_cache((char*)ptr, (char*)ptr + size);
    }
    
    static void free(void* ptr, size_t size) {
        munmap(ptr, size);
    }
};

} // namespace VM::JIT::Codegen
