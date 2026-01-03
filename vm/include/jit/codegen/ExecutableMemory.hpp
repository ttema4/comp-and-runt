#pragma once
#include <cstring>
#include <stdexcept>
#include <vector>

#if defined(_WIN32) || defined(_WIN64)
    #include <windows.h>
#else
    #include <sys/mman.h>
    #include <unistd.h>
#endif

namespace VM::JIT::Codegen {

class ExecutableMemory {
public:
    static void* allocate(size_t size) {
#if defined(_WIN32) || defined(_WIN64)
        void* ptr = VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!ptr) {
            throw std::runtime_error("Failed to allocate executable memory (Windows)");
        }
        return ptr;
#else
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
#endif
    }

    static void finalize(void* ptr, size_t size) {
#if defined(_WIN32) || defined(_WIN64)
        DWORD oldProtect;
        if (!VirtualProtect(ptr, size, PAGE_EXECUTE_READ, &oldProtect)) {
            throw std::runtime_error("Failed to make memory executable (Windows)");
        }
        FlushInstructionCache(GetCurrentProcess(), ptr, size);
#else
        // Change protection to RX (Read + Execute)
        if (mprotect(ptr, size, PROT_READ | PROT_EXEC) != 0) {
            throw std::runtime_error("Failed to set executable memory protection with mprotect");
        }
        
        // Flush instruction cache (Important for ARM64!)
        __builtin___clear_cache((char*)ptr, (char*)ptr + size);
#endif
    }
    
    static void free(void* ptr, size_t size) {
#if defined(_WIN32) || defined(_WIN64)
        (void)size; // Unused on Windows (MEM_RELEASE requires size 0)
        VirtualFree(ptr, 0, MEM_RELEASE);
#else
        munmap(ptr, size);
#endif
    }
};

} // namespace VM::JIT::Codegen
