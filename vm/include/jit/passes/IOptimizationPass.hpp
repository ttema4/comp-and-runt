#pragma once
#include "jit/model/ControlFlowGraph.hpp"
#include <string>

namespace VM::JIT {

/**
 * Interface for Optimization Passes.
 * Every new optimization (Peephole, DCE, etc.) must implement this.
 */
class IOptimizationPass {
public:
    virtual ~IOptimizationPass() = default;

    // Returns the name of the pass for logging/debugging
    virtual std::string getName() const = 0;

    // Executes the optimization on the given CFG
    // Returns true if any changes were made
    virtual bool run(Model::ControlFlowGraph& cfg) = 0;
};

} // namespace VM::JIT
