#include "codegen/BytecodeEmitter.hpp"

#include <fstream>
#include <type_traits>
#include <stdexcept>

namespace Compiler {

    // Helper: Write raw bytes to stream
    static void writeRaw(std::ofstream &out, const void *data, size_t size) {
        out.write(reinterpret_cast<const char *>(data), static_cast<std::streamsize>(size));
    }

    // Helper: Write integral type in Little Endian format
    template<typename T>
    static void writeLE(std::ofstream &out, T value) {
        static_assert(std::is_integral_v<T>, "Integral type required");
        for (size_t i = 0; i < sizeof(T); ++i) {
            uint8_t b = static_cast<uint8_t>((static_cast<uint64_t>(value) >> (i * 8)) & 0xFF);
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
        current->push_back(static_cast<uint8_t>(v & 0xFF));
        current->push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    }

    void BytecodeEmitter::emitU32(uint32_t v) {
        if (!current) return;
        for (int i = 0; i < 4; ++i) {
            current->push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFF));
        }
    }

    void BytecodeEmitter::emitI32(int32_t v) {
        emitU32(static_cast<uint32_t>(v));
    }

    void BytecodeEmitter::emitI64(int64_t v) {
        if (!current) return;
        for (int i = 0; i < 8; ++i) {
            current->push_back(static_cast<uint8_t>((static_cast<uint64_t>(v) >> (i * 8)) & 0xFF));
        }
    }

    size_t BytecodeEmitter::getPos() const noexcept {
        if (!current) return 0;
        return current->size();
    }

    size_t BytecodeEmitter::emitPlaceholderI32() {
        if (!current) return 0;
        size_t pos = current->size();
        for(int i=0; i<4; ++i) current->push_back(0);
        return pos;
    }

    void BytecodeEmitter::patchI32At(size_t pos, int32_t value) {
        if (!current) return;
        if (pos + 4 > current->size()) {
            throw std::runtime_error("patchI32At: pos out of range");
        }
        uint32_t u = static_cast<uint32_t>(value);
        (*current)[pos + 0] = static_cast<uint8_t>(u & 0xFF);
        (*current)[pos + 1] = static_cast<uint8_t>((u >> 8) & 0xFF);
        (*current)[pos + 2] = static_cast<uint8_t>((u >> 16) & 0xFF);
        (*current)[pos + 3] = static_cast<uint8_t>((u >> 24) & 0xFF);
    }

    void BytecodeEmitter::saveBin(const std::vector<FunctionInfo> &funcs,
                                  const std::string &path,
                                  uint32_t entryPoint) {
        std::ofstream out(path, std::ios::binary);
        ensureOpen(out, path);

        // Header: Magic "PROG", Entry Point ID, Function Count
        writeRaw(out, "PROG", 4);
        writeLE<uint32_t>(out, entryPoint);
        writeLE<uint32_t>(out, static_cast<uint32_t>(funcs.size()));

        // Function Table
        for (const auto &fn: funcs) {
            writeLE<uint16_t>(out, fn.id);
            out.put(static_cast<char>(fn.args));
            writeLE<uint16_t>(out, fn.locals);
            writeLE<uint32_t>(out, static_cast<uint32_t>(fn.bytecode.size()));
            if (!fn.bytecode.empty()) {
                writeRaw(out, fn.bytecode.data(), fn.bytecode.size());
            }
        }
    }

} // namespace Compiler