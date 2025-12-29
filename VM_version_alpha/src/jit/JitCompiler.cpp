#include "jit/JitCompiler.hpp"
#include "jit/model/IRBuilder.hpp"
#include "jit/passes/PeepholePass.hpp"
#include "jit/codegen/Arm64Emitter.hpp"
#include "jit/codegen/ExecutableMemory.hpp"
#include <iostream>

namespace VM {

using namespace JIT;
using namespace JIT::Model;
using namespace JIT::Codegen;

extern "C" {
    void jit_helper_print(int64_t val);
    int64_t jit_helper_new_arr(void* ctx, int64_t sizeRaw);
    int64_t jit_helper_new_arr_lit(void* ctx, int64_t count);
    int64_t jit_helper_get_el(int64_t arrRaw, int64_t idxRaw);
    void jit_helper_set_el(int64_t arrRaw, int64_t idxRaw, int64_t valRaw);
    int64_t jit_helper_sqrt(int64_t valRaw);
    int64_t jit_helper_len(int64_t arrRaw);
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
            
            switch (inst.op) {
                case OpCode::HALT:
                case OpCode::RET:
                    emitter.str(REG_X20, REG_X19, 0);
                    emitter.pop_pair(REG_X21, REG_X22);
                    emitter.pop_pair(REG_X19, REG_X20);
                    emitter.pop_pair(REG_X29, REG_X30);
                    emitter.ret();
                    break;

                case OpCode::LOAD_CONST:
                    if (inst.arg) {
                         emitter.mov_imm(REG_X0, inst.arg->getRaw());
                         emitter.str(REG_X0, REG_X20, 0);
                         emitter.add_imm(REG_X20, REG_X20, 8);
                    }
                    break;
                
                case OpCode::LOAD_VAR: {
                    uint16_t idx = static_cast<uint16_t>(inst.arg->asInt());
                    emitter.ldr(REG_X0, REG_X21, idx * 8);
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;
                }

                case OpCode::STORE_VAR: {
                    uint16_t idx = static_cast<uint16_t>(inst.arg->asInt());
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X0, REG_X20, 0);
                    emitter.str(REG_X0, REG_X21, idx * 8);
                    break;
                }
                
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
                    emitter.ldr(REG_X0, REG_X20, 0);
                    {
                         uint64_t addr = (uint64_t)&jit_helper_print;
                         emitter.mov_imm(REG_X1, addr);
                         emitter.blr(REG_X1);
                    }
                    break;
                
                case OpCode::NEW_ARR:
                    // Pop size -> x1
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X1, REG_X20, 0); // size
                    // Load ctx from JitState (offset 16) -> x0
                    emitter.ldr(REG_X0, REG_X19, 16);
                    {
                        uint64_t addr = (uint64_t)&jit_helper_new_arr;
                        emitter.mov_imm(REG_X2, addr); // x2 to avoid clobbering x0/x1
                        emitter.blr(REG_X2);
                    }
                    // Result in x0. Push.
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::NEW_ARR_LIT:
                    // Arg is count. Elements on stack.
                    // call helper(ctx, count)
                    // Helper pops from ctx->stack.
                    // PROBLEM: JIT hasn't synced stack back to ctx->stack!
                    // We must sync x20 to ctx.stack before calling this helper!
                    emitter.str(REG_X20, REG_X19, 0); // Sync SP
                    emitter.ldr(REG_X0, REG_X19, 16); // ctx
                    {
                        int64_t count = inst.arg->asInt();
                        emitter.mov_imm(REG_X1, count);
                        uint64_t addr = (uint64_t)&jit_helper_new_arr_lit;
                        emitter.mov_imm(REG_X2, addr);
                        emitter.blr(REG_X2);
                    }
                    // Helper modified stack (popped elements).
                    // We need to reload SP from ctx!
                    emitter.ldr(REG_X20, REG_X19, 0);
                    
                    // Push result
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::GET_EL:
                    // Stack: arr, idx. -> val
                    emitter.sub_imm(REG_X20, REG_X20, 16);
                    emitter.ldr(REG_X1, REG_X20, 8); // idx
                    emitter.ldr(REG_X0, REG_X20, 0); // arr
                    {
                        uint64_t addr = (uint64_t)&jit_helper_get_el;
                        emitter.mov_imm(REG_X2, addr);
                        emitter.blr(REG_X2);
                    }
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::SET_EL:
                    // Stack: arr, idx, val -> void
                    emitter.sub_imm(REG_X20, REG_X20, 24);
                    emitter.ldr(REG_X2, REG_X20, 16); // val
                    emitter.ldr(REG_X1, REG_X20, 8);  // idx
                    emitter.ldr(REG_X0, REG_X20, 0);  // arr
                    {
                        uint64_t addr = (uint64_t)&jit_helper_set_el;
                        emitter.mov_imm(REG_X3, addr);
                        emitter.blr(REG_X3);
                    }
                    break;

                case OpCode::SQRT:
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X0, REG_X20, 0);
                    {
                        uint64_t addr = (uint64_t)&jit_helper_sqrt;
                        emitter.mov_imm(REG_X1, addr);
                        emitter.blr(REG_X1);
                    }
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;

                case OpCode::LEN:
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X0, REG_X20, 0);
                    {
                        uint64_t addr = (uint64_t)&jit_helper_len;
                        emitter.mov_imm(REG_X1, addr);
                        emitter.blr(REG_X1);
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
                    if (inst.pseudoOp == PseudoOp::JMP_COND) {
                        int32_t rel = static_cast<int32_t>(inst.arg->asInt());
                        size_t targetBC = inst.offset + 5 + rel;
                        
                        OpCode condOp = static_cast<OpCode>(inst.arg2->asInt());
                        Condition cond = Condition::EQ;
                        // JZ jumps if False (0).
                        // If CMP_LT is True (1), JZ falls through.
                        // If CMP_LT is False (0), JZ jumps.
                        // So we jump if NOT (Condition).
                        switch (condOp) {
                            case OpCode::CMP_LT: cond = Condition::GE; break; // !LT -> GE
                            case OpCode::CMP_LE: cond = Condition::GT; break; // !LE -> GT
                            case OpCode::CMP_GT: cond = Condition::LE; break; // !GT -> LE
                            case OpCode::CMP_GE: cond = Condition::LT; break; // !GE -> LT
                            case OpCode::CMP_EQ: cond = Condition::NE; break; // !EQ -> NE
                            case OpCode::CMP_NE: cond = Condition::EQ; break; // !NE -> EQ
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
                    }
                    break;
            }
        }
    }
    
    for (auto const& [patchPos, targetBC] : pendingJumps) {
        if (bcToAsm.count(targetBC)) {
            size_t targetAsm = bcToAsm[targetBC];
            emitter.patchBranch(patchPos, targetAsm);
        }
    }

    std::vector<uint8_t> code = emitter.getCode();
    size_t size = code.size();
    void* mem = ExecutableMemory::allocate(size);
    std::memcpy(mem, code.data(), size);
    ExecutableMemory::finalize(mem, size);

    nativeFunctions[funcId] = mem;
    std::cout << "JIT: Compiled Function " << funcId << " (" << size << " bytes)." << std::endl;
}

} // namespace VM