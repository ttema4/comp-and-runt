#pragma once
#include "common/OpCodes.hpp"
#include "common/Types.hpp"
#include <vector>
#include <optional>
#include <cstdint>

namespace VM::JIT::Model {

// Extended OpCodes for JIT optimizations (Pseudo-instructions)
enum class PseudoOp : uint16_t {
    NONE = 0,
    
    // Arithmetic with Immediate (e.g., ADD top, const)
    ADD_IMM = 0x100, 
    SUB_IMM,
    MUL_IMM,
    
    // Fused Compare + Jump (CMP_xx + JZ) -> Branch if Condition
    // Arg1: Jump Target (Offset)
    // Arg2: Condition Code (e.g., CMP_LT)
    JMP_COND = 0x200,

    // Load constant directly (optimization helper)
    LOAD_IMM = 0x300
};

/**
 * JIT IR Instruction.
 * Represents a single operation in the Intermediate Representation.
 */
struct Instruction {
    OpCode op;
    PseudoOp pseudoOp; 
    
    std::optional<Value> arg;  // Primary argument
    std::optional<Value> arg2; // Secondary argument (e.g., condition for JMP_COND)
    
    // Offset in the original bytecode for mapping and debugging
    size_t offset;
    
    // If true, this instruction will be ignored during code generation
    bool isDead = false;

    Instruction(OpCode opcode, size_t off) 
        : op(opcode), pseudoOp(PseudoOp::NONE), offset(off) {}

    Instruction(OpCode opcode, Value argument, size_t off) 
        : op(opcode), pseudoOp(PseudoOp::NONE), arg(argument), offset(off) {}

    // Constructor for pseudo-instructions
    Instruction(PseudoOp pOp, Value v1, size_t off)
        : op(OpCode::HALT), pseudoOp(pOp), arg(v1), offset(off) {}

    // Constructor for pseudo-instructions with two args (e.g. Branch Fusion)
    Instruction(PseudoOp pOp, Value v1, Value v2, size_t off)
        : op(OpCode::HALT), pseudoOp(pOp), arg(v1), arg2(v2), offset(off) {}
};

} // namespace VM::JIT::Model
