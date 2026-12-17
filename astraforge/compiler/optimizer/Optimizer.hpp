#pragma once

#include "../codegen/AstraIR.hpp"

namespace astra {

struct OptimizationStats {
    size_t instructionsBefore = 0;
    size_t instructionsAfter = 0;
    size_t constantsFolded = 0;
    size_t deadInstructionsRemoved = 0;
};

class Optimizer {
public:
    OptimizationStats optimize(IRModule& module);
};

}  // namespace astra
