#pragma once
#include <cstdint>

namespace VM {

// OpCode definitions based on BYTECODE.md Spec v2.1
enum class OpCode : uint8_t {
    // 3.1. Data (Stack & Locals)
    HALT        = 0x00,
    LOAD_CONST  = 0x01,
    LOAD_VAR    = 0x02,
    STORE_VAR   = 0x03,
    POP         = 0x04,

    // 3.2. Arithmetic (Tag=0 Only)
    ADD         = 0x10,
    SUB         = 0x11,
    MUL         = 0x12,
    DIV         = 0x13,
    MOD         = 0x14,

    // 3.3. Comparisons (Result: 0 or 1, Tag=0 Only)
    CMP_EQ      = 0x20,
    CMP_NE      = 0x21,
    CMP_LT      = 0x22,
    CMP_LE      = 0x23,
    CMP_GT      = 0x24,
    CMP_GE      = 0x25,

    // 3.4. Control Flow
    JMP         = 0x30,
    JZ          = 0x31,
    CALL        = 0x32,
    RET         = 0x33,

    // 3.5. Arrays (Heap & GC, Tag=1)
    NEW_ARR     = 0x40,
    NEW_ARR_LIT = 0x41,
    GET_EL      = 0x42,
    SET_EL      = 0x43,

    // 3.6. Intrinsics
    PRINT       = 0x50,
    LEN         = 0x51,
    SQRT        = 0x52,
    RAND        = 0x53
};

} // namespace VM
