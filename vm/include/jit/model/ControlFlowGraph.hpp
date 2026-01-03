#pragma once
#include "BasicBlock.hpp"
#include <map>
#include <memory>

namespace VM::JIT::Model {

/**
 * Control Flow Graph (CFG) for a single function.
 */
class ControlFlowGraph {
public:
    using BlockPtr = std::unique_ptr<BasicBlock>;

    void addBlock(BlockPtr block) {
        blocks.push_back(std::move(block));
    }

    BasicBlock* getEntry() const { return entry; }
    void setEntry(BasicBlock* block) { entry = block; }

    const std::vector<BlockPtr>& getBlocks() const { return blocks; }

private:
    std::vector<BlockPtr> blocks;
    BasicBlock* entry = nullptr;
};

} // namespace VM::JIT::Model
