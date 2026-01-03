#pragma once
#include <cstdint>

namespace VM {

// Forward declaration for Heap Objects
struct HeapObject;

/**
 * Value (Tagged Pointer Implementation)
 * Stack Slot Size: 64 bits
 *
 * Scheme (Little-Endian assumption for pointers):
 *   Tag bit is LSB (Least Significant Bit).
 *
 *   Tag = 0 (Primitive / Int):
 *     Format: [vvvv...vvv0]
 *     Value = raw >> 1
 *     Range: 63-bit signed integer
 *
 *   Tag = 1 (Reference / Pointer):
 *     Format: [pppp...ppp1]
 *     Pointer = raw & ~1
 *     Points to a HeapObject (must be 2-byte aligned)
 */
class Value {
private:
    uint64_t raw;

    static constexpr uint64_t TAG_MASK = 1;
    static constexpr uint64_t REF_TAG = 1;
    static constexpr uint64_t PRIM_TAG = 0;

public:
    constexpr Value() : raw(0) {} // Default to int 0
    explicit constexpr Value(uint64_t rawData) : raw(rawData) {}

    // --- Constructors ---

    static constexpr Value fromInt(int64_t val) {
        return Value(static_cast<uint64_t>(val) << 1);
    }

    static Value fromPtr(HeapObject* ptr) {
        uint64_t addr = reinterpret_cast<uint64_t>(ptr);
        return Value(addr | REF_TAG);
    }

    // --- Type Checking ---

    constexpr bool isRef() const {
        return (raw & TAG_MASK) == REF_TAG;
    }

    constexpr bool isInt() const {
        return (raw & TAG_MASK) == PRIM_TAG;
    }

    // --- Accessors ---

    constexpr int64_t asInt() const {
        return static_cast<int64_t>(raw) >> 1;
    }

    HeapObject* asPtr() const {
        return reinterpret_cast<HeapObject*>(raw & ~TAG_MASK);
    }

    constexpr uint64_t getRaw() const {
        return raw;
    }

    // --- Helpers ---
    
    constexpr bool isTruthy() const {
        if (isInt()) return asInt() != 0;
        return true; 
    }

    constexpr bool operator==(const Value& other) const { return raw == other.raw; }
    constexpr bool operator!=(const Value& other) const { return raw != other.raw; }
};

} // namespace VM
