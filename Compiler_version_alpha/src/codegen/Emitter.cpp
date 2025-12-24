#include "codegen/BytecodeEmitter.hpp"

#include <fstream>
#include <limits>
#include <type_traits>
#include <stdexcept>

namespace Compiler {
    static constexpr size_t MAGIC_HEADER_SIZE = 4;
    static constexpr uint8_t BITS_PER_BYTE = 8;
    static constexpr uint8_t BITS_MASK_8 = 0xFF;

    // Helper: Write raw bytes to stream
    static void writeRaw(std::ofstream &out, const void *data, size_t size) {
        const auto *ptr = static_cast<const char *>(data);
        size_t remaining = size;
        const auto maxChunk = static_cast<size_t>(std::numeric_limits<std::streamsize>::max());

        while (remaining > 0) {
            const size_t chunk = (remaining > maxChunk) ? maxChunk : remaining;
            out.write(ptr, static_cast<std::streamsize>(chunk));
            ptr += chunk;
            remaining -= chunk;
        }
    }

    // Helper: Write integral type in Little Endian format
    template<typename T>
    static void writeLE(std::ofstream &out, T value) {
        static_assert(std::is_integral_v<T>, "Integral type required");

        using UnsignedT = std::make_unsigned_t<T>;
        auto uValue = static_cast<UnsignedT>(value);

        for (size_t i = 0; i < sizeof(T); ++i) {
            auto b = static_cast<uint8_t>((static_cast<uint64_t>(uValue) >> (i * BITS_PER_BYTE)) & BITS_MASK_8);
            out.put(static_cast<char>(b));
        }
    }

    namespace {
        inline void ensureOpen(const std::ofstream &out, const std::string &path) {
            if (!out.is_open()) {
                throw std::runtime_error("Failed to open file: " + path);
            }
        }
    }

    void BytecodeEmitter::setTarget(std::vector<uint8_t> *buf) noexcept {
        current = buf;
    }

    void BytecodeEmitter::emitOp(OpCode op) {
        if (!current) return;
        current->push_back(static_cast<uint8_t>(op));
    }

    void BytecodeEmitter::emitU8(uint8_t v) {
        if (!current) return;
        current->push_back(v);
    }

    void BytecodeEmitter::emitU16(uint16_t v) {
        if (!current) return;
        current->push_back(static_cast<uint8_t>(v & BITS_MASK_8));
        current->push_back(static_cast<uint8_t>((v >> BITS_PER_BYTE) & BITS_MASK_8));
    }

    void BytecodeEmitter::emitU32(uint32_t v) {
        if (!current) return;
        for (size_t i = 0; i < sizeof(uint32_t); ++i) {
            current->push_back(static_cast<uint8_t>((v >> (i * BITS_PER_BYTE)) & BITS_MASK_8));
        }
    }

    void BytecodeEmitter::emitI32(int32_t v) {
        emitU32(static_cast<uint32_t>(v));
    }

    void BytecodeEmitter::emitI64(int64_t v) {
        if (!current) return;
        for (size_t i = 0; i < sizeof(uint64_t); ++i) {
            current->push_back(static_cast<uint8_t>((static_cast<uint64_t>(v) >> (i * BITS_PER_BYTE)) & BITS_MASK_8));
        }
    }

    size_t BytecodeEmitter::getPos() const noexcept {
        if (!current) return 0;
        return current->size();
    }

    size_t BytecodeEmitter::emitPlaceholderI32() {
        if (!current) return 0;
        size_t pos = current->size();
        for (size_t i = 0; i < sizeof(int32_t); ++i) current->push_back(0);
        return pos;
    }

    void BytecodeEmitter::patchI32At(size_t pos, int32_t value) {
        if (!current) return;
        if (pos + sizeof(int32_t) > current->size()) {
            throw std::runtime_error("patchI32At: pos out of range");
        }
        uint32_t u = static_cast<uint32_t>(value);
        (*current)[pos + 0] = static_cast<uint8_t>(u & BITS_MASK_8);
        (*current)[pos + 1] = static_cast<uint8_t>((u >> 8) & BITS_MASK_8);
        (*current)[pos + 2] = static_cast<uint8_t>((u >> 16) & BITS_MASK_8);
        (*current)[pos + 3] = static_cast<uint8_t>((u >> 24) & BITS_MASK_8);
    }

    void BytecodeEmitter::saveBin(const std::vector<FunctionInfo> &funcs,
                                  const std::string &path,
                                  uint32_t entryPoint) {
        std::ofstream out(path, std::ios::binary);
        ensureOpen(out, path);

        if (funcs.size() > std::numeric_limits<uint32_t>::max()) {
            throw std::runtime_error("Too many functions: count exceeds 32-bit limit.");
        }

        // Header: Magic "PROG", Entry Point ID, Function Count
        writeRaw(out, "PROG", MAGIC_HEADER_SIZE);
        writeLE<uint32_t>(out, entryPoint);
        writeLE<uint32_t>(out, static_cast<uint32_t>(funcs.size()));

        // Function Table
        for (const auto &fn: funcs) {
            writeLE<uint16_t>(out, fn.id);
            out.put(static_cast<char>(fn.args));
            writeLE<uint16_t>(out, fn.locals);

            if (fn.bytecode.size() > std::numeric_limits<uint32_t>::max()) {
                throw std::runtime_error("Function bytecode size exceeds 32-bit limit.");
            }

            writeLE<uint32_t>(out, static_cast<uint32_t>(fn.bytecode.size()));
            if (!fn.bytecode.empty()) {
                writeRaw(out, fn.bytecode.data(), fn.bytecode.size());
            }
        }

        // Ensuring that all data is successfully written to disk
        out.flush();
        if (!out) {
            throw std::runtime_error("Failed to write bytecode file: " + path);
        }
    }
} // namespace Compiler
