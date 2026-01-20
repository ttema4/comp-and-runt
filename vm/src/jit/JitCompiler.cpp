#include "jit/JitCompiler.hpp"
#include "jit/model/IRBuilder.hpp"
#include "jit/passes/PeepholePass.hpp"
#include "jit/codegen/Arm64Emitter.hpp"
#include "jit/codegen/ExecutableMemory.hpp"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <map>

namespace VM {

using namespace JIT;
using namespace JIT::Model;
using namespace JIT::Codegen;

// Define offsets for JitState members
namespace {
    constexpr size_t OFF_SP = offsetof(JitState, sp);
    constexpr size_t OFF_LOCALS = offsetof(JitState, locals);
    constexpr size_t OFF_CTX = offsetof(JitState, ctx);
    constexpr size_t OFF_HAS_ERROR = offsetof(JitState, hasError);
    constexpr size_t OFF_IS_HALTED = offsetof(JitState, isHalted);
    constexpr size_t OFF_FUNC_TABLE = offsetof(JitState, funcTable);
}

extern "C" {
    void jit_helper_print(void* state, int64_t val);
    int64_t jit_helper_new_arr(void* state, int64_t sizeRaw);
    int64_t jit_helper_new_arr_lit(void* state, int64_t count);
    int64_t jit_helper_get_el(void* state, int64_t arrRaw, int64_t idxRaw);
    void jit_helper_set_el(void* state, int64_t arrRaw, int64_t idxRaw, int64_t valRaw);
    int64_t jit_helper_sqrt(void* state, int64_t valRaw);
    int64_t jit_helper_len(void* state, int64_t arrRaw);
    void jit_helper_throw_underflow(void* state);
}

JitCompiler::JitCompiler(const Program& prog) : program(prog) {
    initializePipeline();
    // Resize function table to accommodate the largest function ID
    uint16_t maxId = 0;
    for (const auto& f : prog.functions) {
        if (f.id > maxId) maxId = f.id;
    }
    functionTable.resize(maxId + 1, nullptr);
}

void JitCompiler::initializePipeline() {
    optimizationPipeline.push_back(std::make_unique<PeepholePass>());
}

namespace {
class StackCache {
    Arm64Emitter& emitter;
    // Pool: x0-x7 (8 registers) - Safe subset
    const std::vector<uint8_t> pool = {
        REG_X0, REG_X1, REG_X2, REG_X3, REG_X4, REG_X5, REG_X6, REG_X7
    };
    std::vector<uint8_t> cache;
    size_t nextRegIdx = 0;

public:
    StackCache(Arm64Emitter& e) : emitter(e) {
        cache.reserve(pool.size());
    }

    void flush() {
        for (uint8_t reg : cache) {
            emitter.str(reg, REG_X20, 0);
            emitter.add_imm(REG_X20, REG_X20, 8);
        }
        cache.clear();
        nextRegIdx = 0; // Reset RR on flush
    }

    uint8_t allocateReg() {
        // Try to find a free register using Round Robin
        for (size_t i = 0; i < pool.size(); ++i) {
            uint8_t r = pool[nextRegIdx];
            nextRegIdx = (nextRegIdx + 1) % pool.size();
            
            bool used = false;
            for (uint8_t c : cache) if (c == r) used = true;
            if (!used) return r;
        }
        
        // Spill oldest
        uint8_t spilled = cache.front();
        emitter.str(spilled, REG_X20, 0);
        emitter.add_imm(REG_X20, REG_X20, 8);
        cache.erase(cache.begin());
        return spilled;
    }

    void push(uint8_t reg) {
        cache.push_back(reg);
    }

    uint8_t pop() {
        if (cache.empty()) {
            // Check for stack underflow: if (SP == Locals)
            emitter.cmp(REG_X20, REG_X21);
            size_t safeLabel = emitter.b_cond(Condition::NE, 0);
            
            // Underflow case:
            // Call jit_helper_throw_underflow(state)
            emitter.mov(REG_X0, REG_X19); // arg0 = state
            emitter.mov_imm(REG_X10, (uintptr_t)jit_helper_throw_underflow);
            emitter.blr(REG_X10);
            
            // Exit function immediately
            emitter.pop_pair(REG_X21, REG_X22);
            emitter.pop_pair(REG_X19, REG_X20);
            emitter.pop_pair(REG_X29, REG_X30);
            emitter.ret();
            
            // Safe case
            emitter.patchBranch(safeLabel, emitter.getCurrentOffset());
            
            emitter.sub_imm(REG_X20, REG_X20, 8);
            uint8_t reg = allocateReg();
            emitter.ldr(reg, REG_X20, 0);
            return reg;
        }
        uint8_t reg = cache.back();
        cache.pop_back();
        return reg;
    }
    
    bool isEmpty() const { return cache.empty(); }
};
}

void JitCompiler::compileFunction(uint16_t funcId) {
    if (hasNativeCode(funcId)) return;
    if (compilingFunctions.count(funcId)) return; // Break cycle

    compilingFunctions.insert(funcId);

    using Clock = std::chrono::steady_clock;
    auto compileStart = Clock::now();

    const Function* func = nullptr;
    for (const auto& f : program.functions) {
        if (f.id == funcId) {
            func = &f;
            break;
        }
    }
    if (!func) {
        compilingFunctions.erase(funcId);
        return;
    }

    auto cfg = IRBuilder::build(*func);

    // Recursive Compilation: Scan for CALLs
    for (const auto& block : cfg->getBlocks()) {
        for (const auto& inst : block->instructions) {
            if (inst.op == OpCode::CALL) {
                uint16_t targetId = static_cast<uint16_t>(inst.arg->asInt());
                if (!hasNativeCode(targetId)) {
                    compileFunction(targetId);
                }
            }
        }
    }

    for (auto& pass : optimizationPipeline) {
        pass->run(*cfg);
    }
    
    // Validate supported opcodes
    for (const auto& block : cfg->getBlocks()) {
        for (const auto& inst : block->instructions) {
            if (inst.isDead) continue;
             switch (inst.op) {
                // Whitelist supported ops
                case OpCode::HALT: case OpCode::RET: case OpCode::CALL:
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
                    // std::cerr << "JIT: Skipping function " << funcId << " (opcode " << (int)inst.op << ")" << std::endl;
                    compilingFunctions.erase(funcId);
                    return;
            }
        }
    }

    Arm64Emitter emitter;
    std::vector<size_t> errorPatches;
    
    // Prologue
    emitter.push_pair(REG_X29, REG_X30);
    emitter.add_imm(REG_X29, REG_SP, 0); // mov x29, sp
    emitter.push_pair(REG_X19, REG_X20);
    emitter.push_pair(REG_X21, REG_X22);

    // x19 = JitState*
    emitter.mov(REG_X19, REG_X0);
    emitter.ldr(REG_X20, REG_X19, OFF_SP); // SP
    emitter.ldr(REG_X21, REG_X19, OFF_LOCALS); // Locals

    // Map: Bytecode Offset -> ASM Offset
    std::map<size_t, size_t> bcToAsm;
    std::map<size_t, size_t> pendingJumps;

    StackCache cache(emitter);

    for (const auto& block : cfg->getBlocks()) {
        for (const auto& inst : block->instructions) {
            if (inst.isDead) continue;
            
            bcToAsm[inst.offset] = emitter.getCurrentOffset();
            
            if (inst.pseudoOp != PseudoOp::NONE) {
                switch (inst.pseudoOp) {
                    case PseudoOp::ADD_IMM: {
                        int64_t imm = inst.arg->asInt();
                        int64_t rawImm = imm << 1;
                        uint8_t r = cache.pop();
                        if (rawImm >= 0 && rawImm < 4096) {
                            emitter.add_imm(r, r, (uint16_t)rawImm);
                        } else {
                            emitter.mov_imm(REG_X15, rawImm);
                            emitter.add(r, r, REG_X15);
                        }
                        cache.push(r);
                        break;
                    }
                    case PseudoOp::SUB_IMM: {
                        int64_t imm = inst.arg->asInt();
                        int64_t rawImm = imm << 1;
                        uint8_t r = cache.pop();
                        if (rawImm >= 0 && rawImm < 4096) {
                            emitter.sub_imm(r, r, (uint16_t)rawImm);
                        } else {
                            emitter.mov_imm(REG_X15, rawImm);
                            emitter.sub(r, r, REG_X15);
                        }
                        cache.push(r);
                        break;
                    }
                    case PseudoOp::MUL_IMM: {
                        int64_t imm = inst.arg->asInt();
                        uint8_t r = cache.pop();
                        emitter.mov_imm(REG_X15, imm);
                        emitter.mul(r, r, REG_X15);
                        cache.push(r);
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
                        
                        uint8_t r2 = cache.pop();
                        uint8_t r1 = cache.pop();
                        emitter.cmp(r1, r2);
                        
                        cache.flush(); // Flush before branch
                        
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
                    cache.flush();
                    emitter.mov_imm(REG_X0, 1);
                    emitter.str(REG_X0, REG_X19, OFF_IS_HALTED); // offset 32
                    emitter.str(REG_X20, REG_X19, OFF_SP);
                    emitter.pop_pair(REG_X21, REG_X22);
                    emitter.pop_pair(REG_X19, REG_X20);
                    emitter.pop_pair(REG_X29, REG_X30);
                    emitter.ret();
                    break;
                case OpCode::RET:
                    cache.flush();
                    // Check if we have a return value (SP > Locals)
                    emitter.cmp(REG_X20, REG_X21);
                    {
                        size_t p = emitter.b_cond(Condition::LS, 0);
                        emitter.sub_imm(REG_X20, REG_X20, 8);
                        emitter.ldr(REG_X0, REG_X20, 0);
                        emitter.mov(REG_X20, REG_X21);
                        emitter.str(REG_X0, REG_X20, 0);
                        emitter.add_imm(REG_X20, REG_X20, 8);
                        size_t p2 = emitter.b(0);
                        emitter.patchBranch(p, emitter.getCurrentOffset());
                        emitter.mov(REG_X20, REG_X21); 
                        emitter.patchBranch(p2, emitter.getCurrentOffset());
                    }
                    emitter.str(REG_X20, REG_X19, OFF_SP);
                    emitter.pop_pair(REG_X21, REG_X22);
                    emitter.pop_pair(REG_X19, REG_X20);
                    emitter.pop_pair(REG_X29, REG_X30);
                    emitter.ret();
                    break;

                case OpCode::CALL: {
                    cache.flush();
                    uint16_t targetId = static_cast<uint16_t>(inst.arg->asInt());
                    const Function* targetFunc = nullptr;
                    for (const auto& f : program.functions) {
                        if (f.id == targetId) { targetFunc = &f; break; }
                    }
                    if (!targetFunc) break;
                    // Ensure targetId fits in the function table
                    if (targetId >= functionTable.size()) break;
                    
                    emitter.mov(REG_X1, REG_X20);
                    emitter.sub_imm(REG_X1, REG_X1, targetFunc->argsCount * 8);

                    int needed = targetFunc->localsCount - targetFunc->argsCount;
                    if (needed > 0) {
                        emitter.mov_imm(REG_X2, 0);
                        if (needed <= 8) {
                            for (int i = 0; i < needed; ++i) {
                                emitter.str(REG_X2, REG_X20, 0);
                                emitter.add_imm(REG_X20, REG_X20, 8);
                            }
                        } else {
                            emitter.mov_imm(REG_X3, needed);
                            size_t loopStart = emitter.getCurrentOffset();
                            emitter.str(REG_X2, REG_X20, 0);
                            emitter.add_imm(REG_X20, REG_X20, 8);
                            emitter.sub_imm(REG_X3, REG_X3, 1);
                            emitter.cmp(REG_X3, REG_X2); 
                            size_t branchIdx = emitter.b_cond(Condition::NE, 0);
                            emitter.patchBranch(branchIdx, loopStart);
                        }
                    }
                    
                    emitter.sub_imm(REG_SP, REG_SP, 48);
                    emitter.str(REG_X20, REG_SP, 0);
                    emitter.str(REG_X1, REG_SP, 8);
                    emitter.ldr(REG_X2, REG_X19, OFF_CTX);
                    emitter.str(REG_X2, REG_SP, 16);
                    emitter.mov_imm(REG_X2, 0);
                    emitter.str(REG_X2, REG_SP, 24);
                    emitter.str(REG_X2, REG_SP, 32);
                    emitter.ldr(REG_X2, REG_X19, OFF_FUNC_TABLE);
                    emitter.str(REG_X2, REG_SP, 40);
                    emitter.ldr(REG_X3, REG_X2, targetId * 8);
                    emitter.add_imm(REG_X0, REG_SP, 0);
                    emitter.blr(REG_X3);
                    
                    emitter.ldr(REG_X2, REG_SP, 24);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::EQ, 0);
                         emitter.mov_imm(REG_X3, 1);
                         emitter.str(REG_X3, REG_X19, OFF_HAS_ERROR);
                         size_t p2 = emitter.b(0);
                         errorPatches.push_back(p2);
                         emitter.patchBranch(p, emitter.getCurrentOffset());
                    }
                    
                    emitter.ldr(REG_X2, REG_SP, 32);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::EQ, 0);
                         emitter.mov_imm(REG_X3, 1);
                         emitter.str(REG_X3, REG_X19, OFF_IS_HALTED);
                         emitter.add_imm(REG_SP, REG_SP, 48);
                         emitter.str(REG_X20, REG_X19, OFF_SP);
                         emitter.pop_pair(REG_X21, REG_X22);
                         emitter.pop_pair(REG_X19, REG_X20);
                         emitter.pop_pair(REG_X29, REG_X30);
                         emitter.ret();
                         emitter.patchBranch(p, emitter.getCurrentOffset());
                    }
                    
                    emitter.ldr(REG_X20, REG_SP, 0);
                    emitter.add_imm(REG_SP, REG_SP, 48);
                    break;
                }

                case OpCode::LOAD_CONST:
                    if (inst.arg) {
                         uint8_t r = cache.allocateReg();
                         emitter.mov_imm(r, inst.arg->getRaw());
                         cache.push(r);
                    }
                    break;
                
                case OpCode::LOAD_VAR: {
                    uint16_t idx = static_cast<uint16_t>(inst.arg->asInt());
                    if (idx >= func->localsCount) {
                        compilingFunctions.erase(funcId);
                        return; // Abort JIT on invalid access
                    }
                    uint8_t r = cache.allocateReg();
                    emitter.ldr(r, REG_X21, idx * 8);
                    cache.push(r);
                    break;
                }

                case OpCode::STORE_VAR: {
                    uint16_t idx = static_cast<uint16_t>(inst.arg->asInt());
                    if (idx >= func->localsCount) {
                        compilingFunctions.erase(funcId);
                        return; // Abort JIT on invalid access
                    }
                    uint8_t r = cache.pop();
                    emitter.str(r, REG_X21, idx * 8);
                    break;
                }

                case OpCode::POP:
                    cache.pop(); // Just discard
                    break;
                
                case OpCode::ADD: {
                    uint8_t r2 = cache.pop();
                    uint8_t r1 = cache.pop();
                    emitter.add(r1, r1, r2);
                    cache.push(r1);
                    break;
                }

                case OpCode::SUB: {
                    uint8_t r2 = cache.pop();
                    uint8_t r1 = cache.pop();
                    emitter.sub(r1, r1, r2);
                    cache.push(r1);
                    break;
                }

                case OpCode::MUL: {
                    uint8_t r2 = cache.pop();
                    uint8_t r1 = cache.pop();

                    emitter.asr_imm(r1, r1, 1);
                    emitter.asr_imm(r2, r2, 1);
                    emitter.mul(r1, r1, r2);
                    emitter.add(r1, r1, r1);
                    cache.push(r1);
                    break;
                }
                
                case OpCode::CMP_LT:
                case OpCode::CMP_LE:
                case OpCode::CMP_EQ:
                case OpCode::CMP_NE: {
                     uint8_t r2 = cache.pop();
                     uint8_t r1 = cache.pop();
                     emitter.cmp(r1, r2);
                     
                     Condition cond = Condition::EQ;
                     switch(inst.op) {
                         case OpCode::CMP_LT: cond = Condition::LT; break;
                         case OpCode::CMP_LE: cond = Condition::LE; break;
                         case OpCode::CMP_EQ: cond = Condition::EQ; break;
                         case OpCode::CMP_NE: cond = Condition::NE; break;
                         default: break;
                     }
                     
                     emitter.mov_imm(r1, 1);
                     size_t p = emitter.b_cond(cond, 0);
                     emitter.mov_imm(r1, 0);
                     emitter.patchBranch(p, emitter.getCurrentOffset());
                     
                     cache.push(r1);
                     break;
                }

                 case OpCode::PRINT: {
                    cache.flush();
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X1, REG_X20, 0);
                    emitter.mov(REG_X0, REG_X19);
                    {
                        uint64_t addr = (uint64_t)&jit_helper_print;
                        emitter.mov_imm(REG_X2, addr);
                        emitter.blr(REG_X2);
                    }
                    emitter.ldr(REG_X2, REG_X19, OFF_HAS_ERROR);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    break;
                }
                
                case OpCode::NEW_ARR: {
                    cache.flush();
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X1, REG_X20, 0); 
                    emitter.str(REG_X20, REG_X19, OFF_SP);
                    emitter.mov(REG_X0, REG_X19);
                    {
                        uint64_t addr = (uint64_t)&jit_helper_new_arr;
                        emitter.mov_imm(REG_X2, addr); 
                        emitter.blr(REG_X2);
                    }
                    emitter.ldr(REG_X2, REG_X19, OFF_HAS_ERROR);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;
                }

                case OpCode::NEW_ARR_LIT: {
                    cache.flush();
                    emitter.str(REG_X20, REG_X19, OFF_SP); 
                    emitter.mov(REG_X0, REG_X19);
                    {
                        int64_t count = inst.arg->asInt();
                        if (count < 0 || count > 100000000) {
                            compilingFunctions.erase(funcId);
                            return; // Prevent overflow
                        }

                        emitter.mov_imm(REG_X1, count);
                        uint64_t addr = (uint64_t)&jit_helper_new_arr_lit;
                        emitter.mov_imm(REG_X2, addr);
                        emitter.blr(REG_X2);
                        emitter.ldr(REG_X20, REG_X19, OFF_SP);
                        emitter.sub_imm(REG_X20, REG_X20, count * 8);
                    }
                    emitter.ldr(REG_X2, REG_X19, OFF_HAS_ERROR);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;
                }

                case OpCode::GET_EL: {
                    cache.flush();
                    emitter.sub_imm(REG_X20, REG_X20, 16);
                    emitter.ldr(REG_X2, REG_X20, 8); 
                    emitter.ldr(REG_X1, REG_X20, 0); 
                    emitter.mov(REG_X0, REG_X19);    
                    {
                        uint64_t addr = (uint64_t)&jit_helper_get_el;
                        emitter.mov_imm(REG_X3, addr);
                        emitter.blr(REG_X3);
                    }
                    emitter.ldr(REG_X2, REG_X19, OFF_HAS_ERROR);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;
                }

                case OpCode::SET_EL: {
                    cache.flush();
                    emitter.sub_imm(REG_X20, REG_X20, 24);
                    emitter.ldr(REG_X3, REG_X20, 16); 
                    emitter.ldr(REG_X2, REG_X20, 8);  
                    emitter.ldr(REG_X1, REG_X20, 0);  
                    emitter.mov(REG_X0, REG_X19);     
                    {
                        uint64_t addr = (uint64_t)&jit_helper_set_el;
                        emitter.mov_imm(REG_X4, addr);
                        emitter.blr(REG_X4);
                    }
                    emitter.ldr(REG_X2, REG_X19, OFF_HAS_ERROR);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    break;
                }

                case OpCode::SQRT: {
                    cache.flush();
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X1, REG_X20, 0); 
                    emitter.mov(REG_X0, REG_X19);    
                    {
                        uint64_t addr = (uint64_t)&jit_helper_sqrt;
                        emitter.mov_imm(REG_X2, addr);
                        emitter.blr(REG_X2);
                    }
                    emitter.ldr(REG_X2, REG_X19, OFF_HAS_ERROR);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;
                }

                case OpCode::LEN: {
                    cache.flush();
                    emitter.sub_imm(REG_X20, REG_X20, 8);
                    emitter.ldr(REG_X1, REG_X20, 0); 
                    emitter.mov(REG_X0, REG_X19);    
                    {
                        uint64_t addr = (uint64_t)&jit_helper_len;
                        emitter.mov_imm(REG_X2, addr);
                        emitter.blr(REG_X2);
                    }
                    emitter.ldr(REG_X2, REG_X19, OFF_HAS_ERROR);
                    emitter.mov_imm(REG_X3, 0);
                    emitter.cmp(REG_X2, REG_X3);
                    {
                         size_t p = emitter.b_cond(Condition::NE, 0);
                         errorPatches.push_back(p);
                    }
                    emitter.str(REG_X0, REG_X20, 0);
                    emitter.add_imm(REG_X20, REG_X20, 8);
                    break;
                }

                case OpCode::JMP: {
                    cache.flush();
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
                    cache.flush();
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
                    break;
            }
        }
        cache.flush();
    }
    
    for (auto const& [patchPos, targetBC] : pendingJumps) {
        if (bcToAsm.count(targetBC)) {
            size_t targetAsm = bcToAsm[targetBC];
            emitter.patchBranch(patchPos, targetAsm);
        } else {
            std::cout << "JIT: Unresolved jump target " << targetBC << " in func " << funcId << std::endl;
            compilingFunctions.erase(funcId);
            return; // Abort JIT
        }
    }

    // Error Handler
    size_t errorLabel = emitter.getCurrentOffset();
    for (auto p : errorPatches) {
        emitter.patchBranch(p, errorLabel);
    }
    
    // Emit Epilogue for error path
    emitter.str(REG_X20, REG_X19, OFF_SP);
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
    if (funcId < functionTable.size()) {
        functionTable[funcId] = mem;
    }

    compilingFunctions.erase(funcId);

    auto compileEnd = Clock::now();
    double ms = std::chrono::duration_cast<std::chrono::microseconds>(compileEnd - compileStart).count() / 1000.0;
    std::cout << "  [+] Function " << std::setw(3) << funcId 
              << " : " << std::setw(4) << size << " bytes native code in "
              << std::fixed << std::setprecision(3) << ms << " ms" << std::endl;
}

} // namespace VM