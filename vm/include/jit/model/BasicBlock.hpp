#pragma once
#include "Instruction.hpp"
#include <vector>
#include <memory>

namespace VM::JIT::Model {

struct BasicBlock {
    int id;
    std::vector<Instruction> instructions;
    
    // Control Flow Graph Edges
    std::vector<BasicBlock*> successors;
    std::vector<BasicBlock*> predecessors;

    explicit BasicBlock(int blockId) : id(blockId) {}

    void addInstruction(const Instruction& inst) {
        instructions.push_back(inst);
    }
    
    bool isEmpty() const {
        return instructions.empty();
    }
};

} // namespace VM::JIT::Model
