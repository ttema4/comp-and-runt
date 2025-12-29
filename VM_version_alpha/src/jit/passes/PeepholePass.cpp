#include "jit/passes/PeepholePass.hpp"
#include <iostream>

namespace VM::JIT {

using namespace Model;

// Helper to check if opcode is a comparison
static bool isComparison(OpCode op) {
    return op >= OpCode::CMP_EQ && op <= OpCode::CMP_GE;
}

// Helper to get matching arithmetic immediate pseudo-op
static PseudoOp getImmOp(OpCode op) {
    switch (op) {
        case OpCode::ADD: return PseudoOp::ADD_IMM;
        case OpCode::SUB: return PseudoOp::SUB_IMM;
        case OpCode::MUL: return PseudoOp::MUL_IMM;
        default: return PseudoOp::NONE;
    }
}

bool PeepholePass::run(ControlFlowGraph& cfg) {
    bool changed = false;

    for (auto& blockPtr : cfg.getBlocks()) {
        auto& insts = blockPtr->instructions;
        if (insts.empty()) continue;

        // Iterate through instructions
        // We use index because we might look ahead or modify previous
        for (size_t i = 0; i < insts.size(); ++i) {
            if (insts[i].isDead) continue;

            // --- Optimization 1: Branch Fusion (CMP + JZ) ---
            // Pattern: [CMP_xx] -> [JZ target]
            if (isComparison(insts[i].op) && (i + 1 < insts.size())) {
                auto& next = insts[i+1];
                if (!next.isDead && next.op == OpCode::JZ) {
                    // Found it! Convert JZ to JMP_COND
                    // Arg1: Jump Target (from JZ)
                    // Arg2: Condition Code (from CMP)
                    
                    Value target = next.arg.value();
                    Value condCode = Value::fromInt(static_cast<int64_t>(insts[i].op));
                    
                    // Replace 'next' (JZ) with JMP_COND
                    next.op = OpCode::HALT; // Clear OpCode
                    next.pseudoOp = PseudoOp::JMP_COND;
                    next.arg = target;
                    next.arg2 = condCode;
                    
                    // Kill the CMP instruction
                    insts[i].isDead = true;
                    
                    changed = true;
                    continue; // Skip processing the now-dead CMP
                }
            }

            // --- Optimization 2: Constant Folding (CONST + CONST + OP) ---
            // Pattern: [LOAD_CONST A] -> [LOAD_CONST B] -> [BinaryOp]
            if (insts[i].op == OpCode::LOAD_CONST && (i + 2 < insts.size())) {
                auto& second = insts[i+1];
                auto& opInst = insts[i+2];
                
                if (!second.isDead && second.op == OpCode::LOAD_CONST && !opInst.isDead) {
                    // Check if third instruction is a foldable binary op
                    bool isFoldable = (opInst.op == OpCode::ADD || 
                                       opInst.op == OpCode::SUB || 
                                       opInst.op == OpCode::MUL);
                                       
                    if (isFoldable) {
                        int64_t a = insts[i].arg->asInt();
                        int64_t b = second.arg->asInt();
                        int64_t result = 0;
                        
                        switch (opInst.op) {
                            case OpCode::ADD: result = a + b; break;
                            case OpCode::SUB: result = a - b; break;
                            case OpCode::MUL: result = a * b; break;
                            default: break;
                        }
                        
                        // Replace the OP with LOAD_CONST result
                        opInst.op = OpCode::LOAD_CONST;
                        opInst.arg = Value::fromInt(result);
                        
                        // Kill the first two loads
                        insts[i].isDead = true;
                        second.isDead = true;
                        
                        changed = true;
                        i += 1; // Skip the next dead instruction
                        continue;
                    }
                }
            }

            // --- Optimization 3: Arithmetic Strength Reduction (CONST + OP) ---
            // Pattern: [LOAD_CONST A] -> [BinaryOp] (Wait, stack is A, B... Op pops B then A)
            // Actually: Stack: [Values...] [Top]
            // LOAD_CONST A -> Stack: [Values...] [Top] [A]
            // ADD -> Pop A, Pop Top, Push (Top + A)
            // Can be folded to: ADD_IMM A (applied to Top)
            
            if (insts[i].op == OpCode::LOAD_CONST && (i + 1 < insts.size())) {
                auto& next = insts[i+1];
                PseudoOp pOp = getImmOp(next.op);
                
                if (!next.isDead && pOp != PseudoOp::NONE) {
                    // Convert OP to OP_IMM
                    next.op = OpCode::HALT;
                    next.pseudoOp = pOp;
                    next.arg = insts[i].arg; // Move constant to arg
                    
                    // Kill the LOAD_CONST
                    insts[i].isDead = true;
                    
                    changed = true;
                    continue;
                }
            }
        }
    }
    
    // Cleanup: Remove dead instructions to keep the IR clean? 
    // Or just leave them marked isDead for Codegen to ignore. 
    // Leaving them is faster (O(1) vs O(N) shift).
    
    return changed;
}

} // namespace VM::JIT
