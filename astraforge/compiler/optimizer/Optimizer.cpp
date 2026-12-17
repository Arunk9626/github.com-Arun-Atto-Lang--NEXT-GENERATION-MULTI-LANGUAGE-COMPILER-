#include "Optimizer.hpp"
#include <cstdlib>
#include <unordered_map>
#include <unordered_set>

namespace astra {

OptimizationStats Optimizer::optimize(IRModule& module) {
    OptimizationStats stats;
    stats.instructionsBefore = module.instructionCount();

    for (auto& fn : module.functions) {
        // Pass 1: Constant Folding within each basic block
        for (auto& bb : fn.blocks) {
            std::unordered_map<std::string, long long> intConsts;
            for (auto& ins : bb.instructions) {
                if (ins.op == IROp::ConstInt && !ins.args.empty()) {
                    intConsts[ins.dest] = std::strtoll(ins.args[0].c_str(), nullptr, 10);
                } else if ((ins.op == IROp::Add || ins.op == IROp::Sub || ins.op == IROp::Mul ||
                            ins.op == IROp::Div || ins.op == IROp::Mod) &&
                           ins.type == AstraType::makeInt() && ins.args.size() == 2) {
                    auto itL = intConsts.find(ins.args[0]);
                    auto itR = intConsts.find(ins.args[1]);
                    if (itL != intConsts.end() && itR != intConsts.end()) {
                        long long a = itL->second;
                        long long b = itR->second;
                        long long res = 0;
                        bool canFold = true;
                        if (ins.op == IROp::Add) res = a + b;
                        else if (ins.op == IROp::Sub) res = a - b;
                        else if (ins.op == IROp::Mul) res = a * b;
                        else if (ins.op == IROp::Div) {
                            if (b != 0) res = a / b;
                            else canFold = false;
                        } else if (ins.op == IROp::Mod) {
                            if (b != 0) res = a % b;
                            else canFold = false;
                        }
                        if (canFold) {
                            ins.op = IROp::ConstInt;
                            ins.args = {std::to_string(res)};
                            intConsts[ins.dest] = res;
                            stats.constantsFolded++;
                        }
                    }
                }
            }
        }

        // Pass 2: Dead Code Elimination after terminators & unused pure constants
        for (auto& bb : fn.blocks) {
            std::vector<IRInstr> liveAfterTerm;
            bool terminated = false;
            for (auto& ins : bb.instructions) {
                if (terminated) {
                    stats.deadInstructionsRemoved++;
                    continue;
                }
                liveAfterTerm.push_back(ins);
                if (ins.op == IROp::Ret || ins.op == IROp::Jump || ins.op == IROp::Branch) {
                    terminated = true;
                }
            }
            bb.instructions = std::move(liveAfterTerm);
        }

        // Collect all referenced temporaries across the function
        std::unordered_set<std::string> usedTemps;
        for (const auto& bb : fn.blocks) {
            for (const auto& ins : bb.instructions) {
                for (size_t i = (ins.op == IROp::Call ? 1 : 0); i < ins.args.size(); ++i) {
                    const std::string& arg = ins.args[i];
                    size_t colonPos = arg.find(':');
                    std::string cleanArg = (colonPos != std::string::npos) ? arg.substr(0, colonPos) : arg;
                    usedTemps.insert(cleanArg);
                }
            }
        }
        for (auto& bb : fn.blocks) {
            std::vector<IRInstr> filtered;
            for (auto& ins : bb.instructions) {
                bool isPureConst = (ins.op == IROp::ConstInt || ins.op == IROp::ConstFloat ||
                                    ins.op == IROp::ConstBool || ins.op == IROp::ConstStr);
                if (isPureConst && !ins.dest.empty() && !usedTemps.count(ins.dest)) {
                    stats.deadInstructionsRemoved++;
                    continue;
                }
                filtered.push_back(std::move(ins));
            }
            bb.instructions = std::move(filtered);
        }
    }

    stats.instructionsAfter = module.instructionCount();
    return stats;
}

}  // namespace astra
