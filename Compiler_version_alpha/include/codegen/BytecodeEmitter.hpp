#pragma once
#include "Opcode.hpp"
#include "FunctionInfo.hpp"

#include <vector>
#include <string>
#include <cstdint>

namespace Compiler {
    class BytecodeEmitter {
    public:
        // Set the buffer where bytecode will be written
        void setTarget(std::vector<uint8_t> *buf) noexcept;

        // --- Primitive Emitters ---
        void emitOp(OpCode op);

        void emitU8(uint8_t v);

        void emitU16(uint16_t v);

        void emitU32(uint32_t v);

        void emitI32(int32_t v);

        void emitI64(int64_t v);

        // --- Positioning & Patching ---

        // Returns the current offset in the buffer
        size_t getPos() const noexcept;

        // Writes a 4-byte placeholder (0) and returns the position of the first byte
        // Used for jumps where the target address is not yet known.
        size_t emitPlaceholderI32();

        // Overwrites a 32-bit value at a specific position (used for jump resolution)
        void patchI32At(size_t pos, int32_t value);

        // --- Binary Output ---

        // Saves the compiled functions to a binary file according to the VM spec
        static void saveBin(const std::vector<FunctionInfo> &funcs,
                            const std::string &path,
                            uint32_t entryPoint);

    private:
        std::vector<uint8_t> *current = nullptr;
    };
} // namespace Compiler
