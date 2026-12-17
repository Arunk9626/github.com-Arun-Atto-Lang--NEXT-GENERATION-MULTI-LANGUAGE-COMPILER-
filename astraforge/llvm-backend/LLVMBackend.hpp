#pragma once

#include <string>

namespace astra::backend {

struct TargetConfig {
    std::string triple = "x86_64-unknown-linux-gnu";
    std::string cpu = "generic";
    int optLevel = 1;  // 0 = O0, 1 = O1, 2 = O2
    bool emitObjectOnly = false;
};

struct BackendResult {
    bool success = false;
    std::string outputPath;
    std::string diagnostics;
};

class LLVMBackend {
public:
    BackendResult compileIRToObject(const std::string& llvmIR,
                                    const std::string& objectOutPath,
                                    const TargetConfig& config);
};

}  // namespace astra::backend
