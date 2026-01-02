#include "jit/JitCompiler.hpp"
#include "jit/model/IRBuilder.hpp"
#include "jit/passes/PeepholePass.hpp"
#include "jit/codegen/Arm64Emitter.hpp"
#include "jit/codegen/ExecutableMemory.hpp"
#include <iostream>
#include <map>

namespace VM {

using namespace JIT;
using namespace JIT::Model;
using namespace JIT::Codegen;

extern "C" {
    void jit_helper_print(void* state, int64_t val);
    int64_t jit_helper_new_arr(void* state, int64_t sizeRaw);
    int64_t jit_helper_new_arr_lit(void* state, int64_t count);
    int64_t jit_helper_get_el(void* state, int64_t arrRaw, int64_t idxRaw);
    void jit_helper_set_el(void* state, int64_t arrRaw, int64_t idxRaw, int64_t valRaw);
    int64_t jit_helper_sqrt(void* state, int64_t valRaw);
    int64_t jit_helper_len(void* state, int64_t arrRaw);
}

JitCompiler::JitCompiler(const Program& prog) : program(prog) {
    initializePipeline();
}

void JitCompiler::initializePipeline() {
    optimizationPipeline.push_back(std::make_unique<PeepholePass>());
}

void JitCompiler::compileFunction(uint16_t funcId) {
    const Function* func = nullptr;
    for (const auto& f : program.functions) {
        if (f.id == funcId) {
            func = &f;
            break;
        }
    }
    if (!func) return;

    auto cfg = IRBuilder::build(*func);

    for (auto& pass : optimizationPipeline) {
        pass->run(*cfg);
    }
    
    // Validate supported opcodes
    for (const auto& block : cfg->getBlocks()) {
        for (const auto& inst : block->instructions) {
            if (inst.isDead) continue;
             switch (inst.op) {
                // Whitelist supported ops
                case OpCode::HALT: case OpCode::RET:
                case OpCode::LOAD_CONST: case OpCode::LOAD_VAR: case OpCode::STORE_VAR:
                case OpCode::POP:
                case OpCode::ADD: case OpCode::SUB: case OpCode::MUL:
                case OpCode::PRINT: case OpCode::JMP: case OpCode::JZ:
                case OpCode::CMP_LE: case OpCode::CMP_LT: case OpCode::CMP_EQ: case OpCode::CMP_NE:
                case OpCode::NEW_ARR: case OpCode::NEW_ARR_LIT:
                case OpCode::GET_EL: case OpCode::SET_EL:
                case OpCode::SQRT: case OpCode::LEN:
                    break; 
                default:
                    if (inst.pseudoOp != PseudoOp::NONE) break;
                    std::cout << "JIT: Skipping function " << funcId << " (opcode " << (int)inst.op << ")" << std::endl;
                    return;
            }
        }
    }

    Arm64Emitter emitter;
    std::vector<size_t> errorPatches;
    
    // Prologue
    emitter.push_pair(REG_X29, REG_X30);
    emitter.mov(REG_X29, REG_SP);
    emitter.push_pair(REG_X19, REG_X20);
    emitter.push_pair(REG_X21, REG_X22);

    // x19 = JitState*
    emitter.mov(REG_X19, REG_X0);
    emitter.ldr(REG_X20, REG_X19, 0); // SP
    emitter.ldr(REG_X21, REG_X19, 8); // Locals

    // Map: Bytecode Offset -> ASM Offset
    std::map<size_t, size_t> bcToAsm;
    std::map<size_t, size_t> pendingJumps;

    for (const auto& block : cfg->getBlocks()) {
        for (const auto& inst : block->instructions) {
            if (inst.isDead) continue;
            
            bcToAsm[inst.offset] = emitter.getCurrentOffset();
            
            if (inst.pseudoOp != PseudoOp::NONE) {
                switch (inst.pseudoOp) {
                    case PseudoOp::ADD_IMM: {
                        int64_t imm = inst.arg->asInt();
                        // Fix: Shift immediate for tagged integer arithmetic
                        int64_t rawImm = imm << 1;
                        
                        emitter.sub_imm(REG_X20, REG_X20, 8);
                        emitter.ldr(REG_X0, REG_X20, 0);
                        if (rawImm >= 0 && rawImm < 4096) {
                            emitter.add_imm(REG_X0, REG_X0, (uint16_t)rawImm);
                        } else {
                            emitter.mov_imm(REG_X1, rawImm);
                            emitter.add(REG_X0, REG_X0, REG_X1);
                        }
                        emitter.str(REG_X0, REG_X20, 0);
                        emitter.add_imm(REG_X20, REG_X20, 8);
                        break;
                    }
                    case PseudoOp::SUB_IMM: {
                        int64_t imm = inst.arg->asInt();
                        // Fix: Shift immediate for tagged integer arithmetic
                        int64_t rawImm = imm << 1;

                        emitter.sub_imm(REG_X20, REG_X20, 8);
                        emitter.ldr(REG_X0, REG_X20, 0);
                        if (rawImm >= 0 && rawImm < 4096) {
                            emitter.sub_imm(REG_X0, REG_X0, (uint16_t)rawImm);
                        } else {
                            emitter.mov_imm(REG_X1, rawImm);
                            emitter.sub(REG_X0, REG_X0, REG_X1);
                        }
                        emitter.str(REG_X0, REG_X20, 0);
                        emitter.add_imm(REG_X20, REG_X20, 8);
                        break;
                    }
                    case PseudoOp::MUL_IMM: {
                        int64_t imm = inst.arg->asInt();
                        // For MUL, we multiply raw value by untagged immediate
                        // (val << 1) * imm = (val * imm) << 1
                        
                        emitter.sub_imm(REG_X20, REG_X20, 8);
                        emitter.ldr(REG_X0, REG_X20, 0);
                        emitter.mov_imm(REG_X1, imm);
                        emitter.mul(REG_X0, REG_X0, REG_X1);
                        emitter.str(REG_X0, REG_X20, 0);
                        emitter.add_imm(REG_X20, REG_X20, 8);
                        break;
                    }
                    case PseudoOp::JMP_COND: {
                        int32_t rel = static_cast<int32_t>(inst.arg->asInt());
                        size_t targetBC = inst.offset + 5 + rel;
                        
                        OpCode condOp = static_cast<OpCode>(inst.arg2->asInt());
                        Condition cond = Condition::EQ;
                        switch (condOp) {
                            case OpCode::CMP_LT: cond = Condition::GE; break;
                            case OpCode::CMP_LE: cond = Condition::GT; break;
                            case OpCode::CMP_GT: cond = Condition::LE; break;
                            case OpCode::CMP_GE: cond = Condition::LT; break;
                            case OpCode::CMP_EQ: cond = Condition::NE; break;
                            case OpCode::CMP_NE: cond = Condition::EQ; break;
                            default: break;
                        }
                        
                        emitter.sub_imm(REG_X20, REG_X20, 16);
                        emitter.ldr(REG_X1, REG_X20, 8); 
                        emitter.ldr(REG_X0, REG_X20, 0); 
                        emitter.cmp(REG_X0, REG_X1);     
                        
                        if (bcToAsm.count(targetBC)) {
                            size_t targetAsm = bcToAsm[targetBC];
                            size_t currentAsm = emitter.getCurrentOffset();
                            int32_t diffBytes = (int32_t)targetAsm - (int32_t)currentAsm;
                            emitter.b_cond(cond, diffBytes / 4);
                        } else {
                            size_t patchPos = emitter.b_cond(cond, 0);
                            pendingJumps[patchPos] = targetBC;
                        }
                        break;
                    }
                    default: break;
                }
                continue;
            }

            switch (inst.op) {
                case OpCode::HALT:
                    // Set isHalted = 1
                    emitter.mov_imm(REG_X0, 1);
                    emitter.str(REG_X0, REG_X19, 32); // offset 32
                    
                    emitter.str(REG_X20, REG_X19, 0);
                    emitter.pop_pair(REG_X21, REG_X22);
                    emitter.pop_pair(REG_X19, REG_X20);
                    emitter.pop_pair(REG_X29, REG_X30);
                    emitter.ret();
                    break;
                case OpCode::RET:

                case OpCode::LOAD_CONST:
                    if (inst.arg) {
                         emitter.mov_imm(REG_X0, inst.arg->getRaw());
                         emitter.str(REG_X0, REG_X20, 0);
                         emitter.add_imm(REG_X20, REG_X20, 8);
                    }
                    break;
                
                case OpCode::LOAD_VAR: {
                    uint16_t idx = static_cast<uint16_t>(inst.arg->asInt());
                    if (idx >= func->localsCount) {
                        std::cout << "JIT: Invalid var index " << idx << " in func " << funcId << std::endl;
                        return;
                    }
                    emitter.ldr(REG_X0, REG_X21, idx * 8);
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;
                }

                case OpCode::STORE_VAR: {
                    uint16_t idx = static_cast<uint16_t>(inst.arg->asInt());
                    if (idx >= func->localsCount) {
                        std::cout << "JIT: Invalid var index " << idx << " in func " << funcId << std::endl;
                        return;
                    }
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X0, REG_X20, 0);
                    emitter.str(REG_X0, REG_X21, idx * 8);
                    break;
                }

                case OpCode::POP:
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    break;
                
                case OpCode::ADD:
                    emitter.sub_imm(REG_X20, REG_X20, 16);
                    emitter.ldr(REG_X1, REG_X20, 8); 
                    emitter.ldr(REG_X0, REG_X20, 0); 
                    emitter.add(REG_X0, REG_X0, REG_X1); 
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::SUB:
                    emitter.sub_imm(REG_X20, REG_X20, 16);
                    emitter.ldr(REG_X1, REG_X20, 8); 
                    emitter.ldr(REG_X0, REG_X20, 0); 
                    emitter.sub(REG_X0, REG_X0, REG_X1); 
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::MUL:
                    emitter.sub_imm(REG_X20, REG_X20, 16);
                    emitter.ldr(REG_X1, REG_X20, 8); 
                    emitter.ldr(REG_X0, REG_X20, 0);
                    emitter.mul(REG_X0, REG_X0, REG_X1); 
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;
                
                case OpCode::CMP_LT:
                case OpCode::CMP_LE:
                case OpCode::CMP_EQ:
                case OpCode::CMP_NE:
                     emitter.sub_imm(REG_X20, REG_X20, 16);
                     emitter.ldr(REG_X1, REG_X20, 8); 
                     emitter.ldr(REG_X0, REG_X20, 0); 
                     emitter.cmp(REG_X0, REG_X1);
                     emitter.mov_imm(REG_X0, 0); 
                     emitter.str(REG_X0, REG_X20, 0);
                     emitter.add_imm(REG_X20, REG_X20, 8);
                     break;

                 case OpCode::PRINT:
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X1, REG_X20, 0);
                    emitter.mov(REG_X0, REG_X19);
                    {
                        uint64_t addr = (uint64_t)&jit_helper_print;
                        emitter.mov_imm(REG_X2, addr);
                        emitter.blr(REG_X2);
                    }
                    // Check Error
                    emitter.ldr(REG_X2, REG_X19, 24);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    break;
                
                case OpCode::NEW_ARR:
                    // Pop size -> x1
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X1, REG_X20, 0); // size
                    
                    // Sync SP to JitState
                    emitter.str(REG_X20, REG_X19, 0);
                    
                    // Load JitState* -> x0 (x19 is JitState*)
                    emitter.mov(REG_X0, REG_X19);
                    
                    {
                        uint64_t addr = (uint64_t)&jit_helper_new_arr;
                        emitter.mov_imm(REG_X2, addr); // x2 to avoid clobbering x0/x1
                        emitter.blr(REG_X2);
                    }
                    
                    // Check Error
                    emitter.ldr(REG_X2, REG_X19, 24);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }

                    // Result in x0. Push.
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::NEW_ARR_LIT:
                    // Arg is count. Elements on stack.
                    
                    // Sync SP to JitState (x20 -> [x19])
                    emitter.str(REG_X20, REG_X19, 0); 
                    
                    // Arg 0: JitState* (x19)
                    emitter.mov(REG_X0, REG_X19);
                    
                    // Arg 1: count
                    {
                        int64_t count = inst.arg->asInt();
                        emitter.mov_imm(REG_X1, count);
                        
                        uint64_t addr = (uint64_t)&jit_helper_new_arr_lit;
                        emitter.mov_imm(REG_X2, addr);
                        emitter.blr(REG_X2);
                        
                        // Helper modified stack (popped elements).
                        // We need to adjust SP (REG_X20).
                        // Since helper popped 'count' elements, the new SP is lower.
                        // We reload the OLD SP (which we saved), then subtract count*8.
                        emitter.ldr(REG_X20, REG_X19, 0);
                        emitter.sub_imm(REG_X20, REG_X20, count * 8);
                    }
                    
                    // Check Error
                    emitter.ldr(REG_X2, REG_X19, 24);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }

                    // Push result
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::GET_EL:
                    // Stack: arr, idx. -> val
                    emitter.sub_imm(REG_X20, REG_X20, 16);
                    emitter.ldr(REG_X2, REG_X20, 8); // idx
                    emitter.ldr(REG_X1, REG_X20, 0); // arr
                    emitter.mov(REG_X0, REG_X19);    // state
                    {
                        uint64_t addr = (uint64_t)&jit_helper_get_el;
                        emitter.mov_imm(REG_X3, addr);
                        emitter.blr(REG_X3);
                    }
                    // Check Error
                    emitter.ldr(REG_X2, REG_X19, 24);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::SET_EL:
                    // Stack: arr, idx, val -> void
                    emitter.sub_imm(REG_X20, REG_X20, 24);
                    emitter.ldr(REG_X3, REG_X20, 16); // val
                    emitter.ldr(REG_X2, REG_X20, 8);  // idx
                    emitter.ldr(REG_X1, REG_X20, 0);  // arr
                    emitter.mov(REG_X0, REG_X19);     // state
                    {
                        uint64_t addr = (uint64_t)&jit_helper_set_el;
                        emitter.mov_imm(REG_X4, addr);
                        emitter.blr(REG_X4);
                    }
                    // Check Error
                    emitter.ldr(REG_X2, REG_X19, 24);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    break;

                case OpCode::SQRT:
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X1, REG_X20, 0); // val
                    emitter.mov(REG_X0, REG_X19);    // state
                    {
                        uint64_t addr = (uint64_t)&jit_helper_sqrt;
                        emitter.mov_imm(REG_X2, addr);
                        emitter.blr(REG_X2);
                    }
                    // Check Error
                    emitter.ldr(REG_X2, REG_X19, 24);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::LEN:
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X1, REG_X20, 0); // arr
                    emitter.mov(REG_X0, REG_X19);    // state
                    {
                        uint64_t addr = (uint64_t)&jit_helper_len;
                        emitter.mov_imm(REG_X2, addr);
                        emitter.blr(REG_X2);
                    }
                    // Check Error
                    emitter.ldr(REG_X2, REG_X19, 24);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::JMP: {
                    int32_t rel = static_cast<int32_t>(inst.arg->asInt());
                    size_t targetBC = inst.offset + 5 + rel;
                    if (bcToAsm.count(targetBC)) {
                        size_t targetAsm = bcToAsm[targetBC];
                        size_t currentAsm = emitter.getCurrentOffset();
                        int32_t diffBytes = (int32_t)targetAsm - (int32_t)currentAsm;
                        emitter.b(diffBytes / 4);
                    } else {
                        size_t patchPos = emitter.b(0);
                        pendingJumps[patchPos] = targetBC;
                    }
                    break;
                }
                
                case OpCode::JZ: {
                    int32_t rel = static_cast<int32_t>(inst.arg->asInt());
                    size_t targetBC = inst.offset + 5 + rel;
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X0, REG_X20, 0);
                    emitter.mov_imm(REG_X2, 0);
                    emitter.cmp(REG_X0, REG_X2);
                    
                    if (bcToAsm.count(targetBC)) {
                        size_t targetAsm = bcToAsm[targetBC];
                        size_t currentAsm = emitter.getCurrentOffset();
                        int32_t diffBytes = (int32_t)targetAsm - (int32_t)currentAsm;
                        emitter.b_cond(Condition::EQ, diffBytes / 4);
                    } else {
                        size_t patchPos = emitter.b_cond(Condition::EQ, 0);
                        pendingJumps[patchPos] = targetBC;
                    }
                    break;
                }
                
                default:
                    // Handled in pseudoOp check above
                    break;
            }
        }
    }
    
    for (auto const& [patchPos, targetBC] : pendingJumps) {
        if (bcToAsm.count(targetBC)) {
            size_t targetAsm = bcToAsm[targetBC];
            emitter.patchBranch(patchPos, targetAsm);
        } else {
            std::cout << "JIT: Unresolved jump target " << targetBC << " in func " << funcId << std::endl;
            return; // Abort JIT
        }
    }

    // Error Handler
    size_t errorLabel = emitter.getCurrentOffset();
    for (auto p : errorPatches) {
        emitter.patchBranch(p, errorLabel);
    }
    
    // Emit Epilogue for error path
    emitter.str(REG_X20, REG_X19, 0);
    emitter.pop_pair(REG_X21, REG_X22);
    emitter.pop_pair(REG_X19, REG_X20);
    emitter.mov(REG_SP, REG_X29);
    emitter.pop_pair(REG_X29, REG_X30);
    emitter.ret();

    std::vector<uint8_t> code = emitter.getCode();
    size_t size = code.size();
    void* mem = ExecutableMemory::allocate(size);
    std::memcpy(mem, code.data(), size);
    ExecutableMemory::finalize(mem, size);

    nativeFunctions[funcId] = mem;
    std::cout << "JIT: Compiled Function " << funcId << " (" << size << " bytes)." << std::endl;
}

} // namespace VM