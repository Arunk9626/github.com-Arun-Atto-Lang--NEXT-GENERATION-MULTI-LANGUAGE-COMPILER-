#pragma once

#include "AstraIR.hpp"
#include <string>

namespace astra {

class LLVMIRGenerator {
public:
    std::string generate(const IRModule& module, const std::string& targetTriple = "x86_64-unknown-linux-gnu");
};

}  // namespace astra
