#pragma once
#include <vector>
#include <cstdint>
#include <stdexcept>

namespace VM::JIT::Codegen {

// Register aliases for clarity (Standard ARM64 ABI)
constexpr uint8_t REG_X0 = 0;  // Argument / Result
constexpr uint8_t REG_X1 = 1;  // Argument
constexpr uint8_t REG_X2 = 2;
constexpr uint8_t REG_X3 = 3;  // Argument
constexpr uint8_t REG_X4 = 4;
constexpr uint8_t REG_X5 = 5;
constexpr uint8_t REG_X6 = 6;
constexpr uint8_t REG_X7 = 7;
constexpr uint8_t REG_X8 = 8;
constexpr uint8_t REG_X9 = 9;
constexpr uint8_t REG_X10 = 10;
constexpr uint8_t REG_X11 = 11;
constexpr uint8_t REG_X12 = 12;
constexpr uint8_t REG_X13 = 13;
constexpr uint8_t REG_X14 = 14;
constexpr uint8_t REG_X15 = 15;
constexpr uint8_t REG_X16 = 16; // Intra-procedure-call scratch register (IP0)
constexpr uint8_t REG_X17 = 17; // Intra-procedure-call scratch register (IP1)
constexpr uint8_t REG_X19 = 19; // Callee-saved (Good for VM state)
constexpr uint8_t REG_X20 = 20; // Callee-saved
constexpr uint8_t REG_X21 = 21; // Callee-saved
constexpr uint8_t REG_X22 = 22; // Callee-saved
constexpr uint8_t REG_X29 = 29; // Frame Pointer
constexpr uint8_t REG_X30 = 30; // Link Register
constexpr uint8_t REG_SP  = 31; // Stack Pointer

// Condition Codes for Branches
enum class Condition {
    EQ = 0x0, // Equal
    NE = 0x1, // Not Equal
    HS = 0x2, // Unsigned >=
    LO = 0x3, // Unsigned <
    MI = 0x4, // Minus (Negative)
    PL = 0x5, // Plus (Positive or Zero)
    VS = 0x6, // Overflow
    VC = 0x7, // No Overflow
    HI = 0x8, // Unsigned >
    LS = 0x9, // Unsigned <=
    GE = 0xA, // Signed >=
    LT = 0xB, // Signed <
    GT = 0xC, // Signed >
    LE = 0xD, // Signed <=
    AL = 0xE  // Always (Implicit)
};

class Arm64Emitter {
public:
    std::vector<uint8_t> getCode() const { return code; }
    size_t getCurrentOffset() const { return code.size(); }

    // --- Core Instructions ---
    
    // RET (Return)
    void ret();

    // MOV xd, xs (Register to Register)
    void mov(uint8_t xd, uint8_t xs);

    // MOV xd, #imm (Immediate move, handles wide immediates via MOVZ/MOVK)
    void mov_imm(uint8_t xd, uint64_t imm);

    // --- Arithmetic ---
    
    // ADD xd, xn, xm
    void add(uint8_t xd, uint8_t xn, uint8_t xm);
    // SUB xd, xn, xm
    void sub(uint8_t xd, uint8_t xn, uint8_t xm);
    // ADD xd, xn, #imm (handles large immediates)
    void add_imm(uint8_t xd, uint8_t xn, uint64_t imm);
    // SUB xd, xn, #imm (handles large immediates)
    void sub_imm(uint8_t xd, uint8_t xn, uint64_t imm);
    
    // MUL xd, xn, xm
    void mul(uint8_t xd, uint8_t xn, uint8_t xm);
    
    // ASR xd, xn, #imm (Arithmetic Shift Right)
    void asr_imm(uint8_t xd, uint8_t xn, uint8_t shift);

    // CMP xn, xm (Alias for SUBS xzr, xn, xm)
    void cmp(uint8_t xn, uint8_t xm);

    // --- Memory ---
    
    // LDR xt, [xn, #offset]
    void ldr(uint8_t xt, uint8_t xn, int32_t offset);
    // STR xt, [xn, #offset]
    void str(uint8_t xt, uint8_t xn, int32_t offset);
    
    // PUSH pair (stp xt1, xt2, [sp, #-16]!)
    void push_pair(uint8_t xt1, uint8_t xt2);
    // POP pair (ldp xt1, xt2, [sp], #16)
    void pop_pair(uint8_t xt1, uint8_t xt2);

    // --- Control Flow ---
    
    // B #offset (Unconditional Branch)
    // Returns index of the instruction to patch later
    size_t b(int32_t offset = 0);
    
    // B.cond #offset (Conditional Branch)
    size_t b_cond(Condition cond, int32_t offset = 0);
    
    // BL #offset (Branch with Link)
    void bl(int32_t offset);

    // BLR xn (Branch with Link to Register)
    void blr(uint8_t xn);
    
    // Patch a branch at 'instOffset' to jump to 'targetOffset'
    void patchBranch(size_t instOffset, size_t targetOffset);

private:
    std::vector<uint8_t> code;

    void emit32(uint32_t inst);
};

} // namespace VM::JIT::Codegen
