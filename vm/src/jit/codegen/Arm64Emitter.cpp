#include "jit/codegen/Arm64Emitter.hpp"

namespace VM::JIT::Codegen {

void Arm64Emitter::emit32(uint32_t inst) {
    code.push_back(inst & 0xFF);
    code.push_back((inst >> 8) & 0xFF);
    code.push_back((inst >> 16) & 0xFF);
    code.push_back((inst >> 24) & 0xFF);
}

// RET
void Arm64Emitter::ret() {
    emit32(0xD65F03C0);
}

// MOV xd, xs -> ORR xd, xzr, xs
void Arm64Emitter::mov(uint8_t xd, uint8_t xs) {
    // sf=1, op=0, S=0 (ORR)
    uint32_t inst = 0xAA0003E0;
    inst |= (static_cast<uint32_t>(xs) << 16);
    inst |= static_cast<uint32_t>(xd);
    emit32(inst);
}

// MOV xd, #imm
void Arm64Emitter::mov_imm(uint8_t xd, uint64_t imm) {
    // MOVZ xd, imm16, LSL #0 (0xD2800000)
    uint32_t inst = 0xD2800000;
    inst |= ((imm & 0xFFFF) << 5);
    inst |= static_cast<uint32_t>(xd);
    emit32(inst);
    
    // Handle remaining 16-bit chunks with MOVK
    for (int shift = 16; shift < 64; shift += 16) {
        uint64_t chunk = (imm >> shift) & 0xFFFF;
        if (chunk != 0) {
            // MOVK xd, imm16, LSL #shift (0xF2800000)
            uint32_t movk = 0xF2800000;
            movk |= (chunk << 5);
            movk |= ((shift / 16) << 21); // hw shift
            movk |= static_cast<uint32_t>(xd);
            emit32(movk);
        }
    }
}

// ADD xd, xn, xm
void Arm64Emitter::add(uint8_t xd, uint8_t xn, uint8_t xm) {
    // ADD (shifted register) - 64-bit
    uint32_t inst = 0x8B000000;
    inst |= (static_cast<uint32_t>(xm) << 16);
    inst |= (static_cast<uint32_t>(xn) << 5);
    inst |= static_cast<uint32_t>(xd);
    emit32(inst);
}

// SUB xd, xn, xm
void Arm64Emitter::sub(uint8_t xd, uint8_t xn, uint8_t xm) {
    // SUB (shifted register) - 64-bit
    uint32_t inst = 0xCB000000;
    inst |= (static_cast<uint32_t>(xm) << 16);
    inst |= (static_cast<uint32_t>(xn) << 5);
    inst |= static_cast<uint32_t>(xd);
    emit32(inst);
}

// ADD xd, xn, #imm
void Arm64Emitter::add_imm(uint8_t xd, uint8_t xn, uint64_t imm) {
    if (imm > 0xFFF) {
        // Use x16 as scratch for large immediates
        mov_imm(REG_X16, imm);
        add(xd, xn, REG_X16);
    } else {
        // ADD (immediate) - 64-bit
        uint32_t inst = 0x91000000;
        inst |= ((static_cast<uint32_t>(imm) & 0xFFF) << 10);
        inst |= (static_cast<uint32_t>(xn) << 5);
        inst |= static_cast<uint32_t>(xd);
        emit32(inst);
    }
}

// SUB xd, xn, #imm
void Arm64Emitter::sub_imm(uint8_t xd, uint8_t xn, uint64_t imm) {
    if (imm > 0xFFF) {
        // Use x16 as scratch for large immediates
        mov_imm(REG_X16, imm);
        sub(xd, xn, REG_X16);
    } else {
        // SUB (immediate) - 64-bit
        uint32_t inst = 0xD1000000;
        inst |= ((static_cast<uint32_t>(imm) & 0xFFF) << 10);
        inst |= (static_cast<uint32_t>(xn) << 5);
        inst |= static_cast<uint32_t>(xd);
        emit32(inst);
    }
}

// MUL xd, xn, xm
void Arm64Emitter::mul(uint8_t xd, uint8_t xn, uint8_t xm) {
    // MADD xd, xn, xm, xzr (0x9B007C00)
    uint32_t inst = 0x9B000000;
    inst |= (static_cast<uint32_t>(xm) << 16);
    inst |= (static_cast<uint32_t>(xn) << 5);
    inst |= static_cast<uint32_t>(xd);
    inst |= 31 << 10; // Ra = xzr (31)
    emit32(inst);
}

// ASR xd, xn, #imm
void Arm64Emitter::asr_imm(uint8_t xd, uint8_t xn, uint8_t shift) {
    // SBFM 64-bit: 0x93400000
    // immr = shift
    // imms = 63
    uint32_t inst = 0x93400000;
    inst |= ((static_cast<uint32_t>(shift) & 0x3F) << 16);
    inst |= (63 << 10); // imms = 63
    inst |= (static_cast<uint32_t>(xn) << 5);
    inst |= static_cast<uint32_t>(xd);
    emit32(inst);
}

// CMP xn, xm (Alias for SUBS xzr, xn, xm)
void Arm64Emitter::cmp(uint8_t xn, uint8_t xm) {
    // SUBS (shifted register) 64-bit, Rd=31 (xzr)
    uint32_t inst = 0xEB000000;
    inst |= (static_cast<uint32_t>(xm) << 16);
    inst |= (static_cast<uint32_t>(xn) << 5);
    inst |= 31; // xzr
    emit32(inst);
}

// LDR xt, [xn, #offset]
void Arm64Emitter::ldr(uint8_t xt, uint8_t xn, int32_t offset) {
    // LDR (immediate) - 64-bit
    // 0xF9400000 base
    uint32_t inst = 0xF9400000;
    // Offset is scaled by 8
    uint32_t imm12 = (offset / 8) & 0xFFF; 
    inst |= (imm12 << 10);
    inst |= (static_cast<uint32_t>(xn) << 5);
    inst |= static_cast<uint32_t>(xt);
    emit32(inst);
}

// STR xt, [xn, #offset]
void Arm64Emitter::str(uint8_t xt, uint8_t xn, int32_t offset) {
    // STR (immediate) - 64-bit
    uint32_t inst = 0xF9000000;
    uint32_t imm12 = (offset / 8) & 0xFFF;
    inst |= (imm12 << 10);
    inst |= (static_cast<uint32_t>(xn) << 5);
    inst |= static_cast<uint32_t>(xt);
    emit32(inst);
}

// PUSH pair (stp xt1, xt2, [sp, #-16]!)
void Arm64Emitter::push_pair(uint8_t xt1, uint8_t xt2) {
    // STP 64-bit with pre-index
    // 1010 1001 10 (imm7) (Rn=31) (Rt2) (Rt1)
    // Rn is bits 5-9 (0x3E0). We want SP (31).
    // Base template: 0xA9BF03E0 has Rn=31.
    
    uint32_t inst = 0xA9BF03E0; 
    
    inst &= ~0x1F; // Clear Rt1 (bits 0-4)
    inst |= static_cast<uint32_t>(xt1);
    
    inst &= ~0x7C00; // Clear Rt2 (bits 10-14)
    inst |= (static_cast<uint32_t>(xt2) << 10);
    
    emit32(inst); 
}

// POP pair (ldp xt1, xt2, [sp], #16)
void Arm64Emitter::pop_pair(uint8_t xt1, uint8_t xt2) {
    // LDP 64-bit with post-index
    // 1010 1000 11 (imm7) (Rn=31) (Rt2) (Rt1)
    // Base template: 0xA8C103E0 has Rn=31.
    
    uint32_t inst = 0xA8C103E0; 
    
    inst &= ~0x1F; // Clear Rt1 (bits 0-4)
    inst |= static_cast<uint32_t>(xt1);
    
    inst &= ~0x7C00; // Clear Rt2 (bits 10-14)
    inst |= (static_cast<uint32_t>(xt2) << 10);
    
    emit32(inst);
}

// B #offset
size_t Arm64Emitter::b(int32_t offset) {
    size_t idx = code.size();
    // B (Unconditional) 0001 01 (imm26)
    uint32_t inst = 0x14000000;
    inst |= (offset & 0x3FFFFFF);
    emit32(inst);
    return idx;
}

// B.cond #offset
size_t Arm64Emitter::b_cond(Condition cond, int32_t offset) {
    size_t idx = code.size();
    // B.cond 0101 0100 (imm19) (0) (cond)
    uint32_t inst = 0x54000000;
    inst |= ((offset & 0x7FFFF) << 5);
    inst |= static_cast<uint32_t>(cond);
    emit32(inst);
    return idx;
}

// BL #offset (Branch with Link)
void Arm64Emitter::bl(int32_t offset) {
    // BL 1001 01 (imm26)
    // 0x94000000 | (imm26)
    uint32_t inst = 0x94000000;
    inst |= (offset & 0x3FFFFFF);
    emit32(inst);
}

// BLR xn (Branch with Link to Register)
void Arm64Emitter::blr(uint8_t xn) {
    // BLR 1101 0110 0011 1111 0000 00 (Rn) 00000
    // 0xD63F0000 | (Rn << 5)
    uint32_t inst = 0xD63F0000;
    inst |= (static_cast<uint32_t>(xn) << 5);
    emit32(inst);
}

void Arm64Emitter::patchBranch(size_t instOffset, size_t targetOffset) {
    if (instOffset >= code.size() || code.size() - instOffset < 4) return; // Out of bounds

    // Reconstruct the instruction
    uint32_t inst = code[instOffset] | (code[instOffset+1] << 8) | 
                    (code[instOffset+2] << 16) | (code[instOffset+3] << 24);

    int32_t diff = static_cast<int32_t>(targetOffset) - static_cast<int32_t>(instOffset);
    // Instructions are 4 bytes, so divide offset by 4
    diff /= 4;

    if ((inst & 0x7C000000) == 0x14000000) {
        // Unconditional B
        inst &= 0xFC000000; // Clear old imm
        inst |= (diff & 0x3FFFFFF);
    } else if ((inst & 0xFF000010) == 0x54000000) {
        // Conditional B.cond
        inst &= 0xFF00000F; // Clear imm19, keep cond
        inst |= ((diff & 0x7FFFF) << 5);
    } else if ((inst & 0xFC000000) == 0x94000000) {
        // BL
        inst &= 0xFC000000; // Clear old imm
        inst |= (diff & 0x3FFFFFF);
    }
    
    // Write back
    code[instOffset] = inst & 0xFF;
    code[instOffset+1] = (inst >> 8) & 0xFF;
    code[instOffset+2] = (inst >> 16) & 0xFF;
    code[instOffset+3] = (inst >> 24) & 0xFF;
}

} // namespace VM::JIT::Codegen