#include "jit/model/IRBuilder.hpp"
#include "common/OpCodes.hpp"
#include <cstring>

namespace VM::JIT::Model {

std::set<size_t> IRBuilder::findBasicBlockBoundaries(const Function& func) {
    std::set<size_t> boundaries;
    boundaries.insert(0); // Start of function

    size_t ip = 0;
    while (ip < func.code.size()) {
        OpCode op = static_cast<OpCode>(func.code[ip++]);

        switch (op) {
            case OpCode::LOAD_CONST: ip += 8; break;
            case OpCode::LOAD_VAR:   ip += 2; break;
            case OpCode::STORE_VAR:  ip += 2; break;
            case OpCode::CALL:       ip += 2; break;
            case OpCode::NEW_ARR_LIT: ip += 4; break;
            case OpCode::JMP:
            case OpCode::JZ: {
                int32_t relativeAddr;
                std::memcpy(&relativeAddr, &func.code[ip], sizeof(int32_t));
                ip += 4;
                
                // Boundary 1: The target of the jump
                size_t target = ip + relativeAddr;
                boundaries.insert(target);
                
                // Boundary 2: The instruction after the jump (starts a new block)
                if (ip < func.code.size()) {
                    boundaries.insert(ip);
                }
                break;
            }
            case OpCode::RET:
            case OpCode::HALT: {
                // Instruction after a return or halt starts a new block (if any)
                if (ip < func.code.size()) {
                    boundaries.insert(ip);
                }
                break;
            }
            default: break;
        }
    }
    return boundaries;
}

std::unique_ptr<ControlFlowGraph> IRBuilder::build(const Function& func) {
    auto cfg = std::make_unique<ControlFlowGraph>();
    auto boundaries = findBasicBlockBoundaries(func);
    
    std::map<size_t, BasicBlock*> offsetToBlock;
    
    // Create blocks
    int nextId = 0;
    for (size_t offset : boundaries) {
        auto block = std::make_unique<BasicBlock>(nextId++);
        offsetToBlock[offset] = block.get();
        cfg->addBlock(std::move(block));
    }
    
    cfg->setEntry(offsetToBlock[0]);

    // Fill blocks with instructions
    for (auto& [offset, block] : offsetToBlock) {
        size_t ip = offset;
        auto nextBoundaryIt = boundaries.upper_bound(offset);
        size_t end = (nextBoundaryIt != boundaries.end()) ? *nextBoundaryIt : func.code.size();

        while (ip < end) {
            size_t instOffset = ip;
            OpCode op = static_cast<OpCode>(func.code[ip++]);
            
            switch (op) {
                case OpCode::LOAD_CONST: {
                    int64_t val;
                    std::memcpy(&val, &func.code[ip], 8);
                    ip += 8;
                    block->addInstruction(Instruction(op, Value::fromInt(val), instOffset));
                    break;
                }
                case OpCode::LOAD_VAR:
                case OpCode::STORE_VAR:
                case OpCode::CALL: {
                    uint16_t val;
                    std::memcpy(&val, &func.code[ip], 2);
                    ip += 2;
                    block->addInstruction(Instruction(op, Value::fromInt(val), instOffset));
                    break;
                }
                case OpCode::NEW_ARR_LIT: {
                    uint32_t val;
                    std::memcpy(&val, &func.code[ip], 4);
                    ip += 4;
                    block->addInstruction(Instruction(op, Value::fromInt(val), instOffset));
                    break;
                }
                case OpCode::JMP:
                case OpCode::JZ: {
                    int32_t relativeAddr;
                    std::memcpy(&relativeAddr, &func.code[ip], sizeof(int32_t));
                    ip += 4;
                    block->addInstruction(Instruction(op, Value::fromInt(relativeAddr), instOffset));
                    
                    // Add edges
                    size_t targetOffset = ip + relativeAddr;
                    if (offsetToBlock.count(targetOffset)) {
                        block->successors.push_back(offsetToBlock[targetOffset]);
                        offsetToBlock[targetOffset]->predecessors.push_back(block);
                    }
                    
                    if (op == OpCode::JZ) {
                        // JZ also has a fall-through
                        if (offsetToBlock.count(ip)) {
                            block->successors.push_back(offsetToBlock[ip]);
                            offsetToBlock[ip]->predecessors.push_back(block);
                        }
                    }
                    break;
                }
                default: {
                    block->addInstruction(Instruction(op, instOffset));
                    break;
                }
            }
            
            // Fall-through for non-terminating blocks
            if (ip == end && op != OpCode::JMP && op != OpCode::RET && op != OpCode::HALT) {
                if (offsetToBlock.count(ip)) {
                    block->successors.push_back(offsetToBlock[ip]);
                    offsetToBlock[ip]->predecessors.push_back(block);
                }
            }
        }
    }

    return cfg;
}

} // namespace VM::JIT::Model
