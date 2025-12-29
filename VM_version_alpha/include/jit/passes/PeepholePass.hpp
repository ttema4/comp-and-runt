#pragma once
#include "IOptimizationPass.hpp"

namespace VM::JIT {

class PeepholePass : public IOptimizationPass {
public:
    std::string getName() const override { return "Peephole Optimization"; }
    
    // Implementation in src/jit/passes/PeepholePass.cpp
    bool run(Model::ControlFlowGraph& cfg) override;
};

} // namespace VM::JIT