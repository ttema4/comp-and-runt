#pragma once
#include "loader/BytecodeLoader.hpp"
#include "ControlFlowGraph.hpp"
#include <map>
#include <set>

namespace VM::JIT::Model {

/**
 * Builds a Control Flow Graph from raw bytecode.
 */
class IRBuilder {
public:
    static std::unique_ptr<ControlFlowGraph> build(const Function& func);

private:
    // Internal helper to find jump targets and split blocks
    static std::set<size_t> findBasicBlockBoundaries(const Function& func);
};

} // namespace VM::JIT::Model
