#pragma once
#include <cstdint>

namespace Compiler {

    enum class OpCode : uint8_t {
        HALT        = 0x00,
        LOAD_CONST  = 0x01,
        LOAD_VAR    = 0x02,
        STORE_VAR   = 0x03,
        POP         = 0x04,

        ADD         = 0x10,
        SUB         = 0x11,
        MUL         = 0x12,
        DIV         = 0x13,
        MOD         = 0x14,

        CMP_EQ      = 0x20,
        CMP_NE      = 0x21,
        CMP_LT      = 0x22,
        CMP_LE      = 0x23,
        CMP_GT      = 0x24,
        CMP_GE      = 0x25,

        JMP         = 0x30,
        JZ          = 0x31,
        CALL        = 0x32,
        RET         = 0x33,

        NEW_ARR     = 0x40,
        NEW_ARR_LIT = 0x41,
        GET_EL      = 0x42,
        SET_EL      = 0x43,

        PRINT       = 0x50,
        LEN         = 0x51,
        SQRT        = 0x52
    };

} // namespace Compiler