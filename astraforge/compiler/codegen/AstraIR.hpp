#pragma once

#include "../type-system/TypeSystem.hpp"
#include <sstream>
#include <string>
#include <vector>

namespace astra {

enum class IROp {
    ConstInt,
    ConstFloat,
    ConstBool,
    ConstStr,
    Alloca,
    Load,
    Store,
    Add,
    Sub,
    Mul,
    Div,
    Mod,
    Neg,
    Not,
    CmpEq,
    CmpNe,
    CmpLt,
    CmpLe,
    CmpGt,
    CmpGe,
    And,
    Or,
    Call,
    Print,
    Jump,
    Branch,
    Ret
};

struct IRInstr {
    IROp op = IROp::Ret;
    std::string dest = "";
    AstraType type = AstraType::makeVoid();
    std::vector<std::string> args = {};
    std::string labelTrue = "";
    std::string labelFalse = "";

    std::string toString() const {
        std::ostringstream out;
        auto joinArgs = [&](size_t start = 0) {
            for (size_t i = start; i < args.size(); ++i) {
                if (i > start) out << ", ";
                out << args[i];
            }
        };
        switch (op) {
            case IROp::ConstInt: out << dest << " = const.int " << (args.empty() ? "0" : args[0]); break;
            case IROp::ConstFloat: out << dest << " = const.float " << (args.empty() ? "0.0" : args[0]); break;
            case IROp::ConstBool: out << dest << " = const.bool " << (args.empty() ? "false" : args[0]); break;
            case IROp::ConstStr: out << dest << " = const.str \"" << (args.empty() ? "" : args[0]) << "\""; break;
            case IROp::Alloca: out << dest << " = alloca " << type.toString(); break;
            case IROp::Load: out << dest << " = load " << type.toString() << ", " << (args.empty() ? "" : args[0]); break;
            case IROp::Store: out << "store " << type.toString() << " " << (args.size() > 0 ? args[0] : "") << " -> " << (args.size() > 1 ? args[1] : ""); break;
            case IROp::Add: out << dest << " = add " << type.toString() << " "; joinArgs(); break;
            case IROp::Sub: out << dest << " = sub " << type.toString() << " "; joinArgs(); break;
            case IROp::Mul: out << dest << " = mul " << type.toString() << " "; joinArgs(); break;
            case IROp::Div: out << dest << " = div " << type.toString() << " "; joinArgs(); break;
            case IROp::Mod: out << dest << " = mod " << type.toString() << " "; joinArgs(); break;
            case IROp::Neg: out << dest << " = neg " << type.toString() << " "; joinArgs(); break;
            case IROp::Not: out << dest << " = not bool "; joinArgs(); break;
            case IROp::CmpEq: out << dest << " = cmp.eq "; joinArgs(); break;
            case IROp::CmpNe: out << dest << " = cmp.ne "; joinArgs(); break;
            case IROp::CmpLt: out << dest << " = cmp.lt "; joinArgs(); break;
            case IROp::CmpLe: out << dest << " = cmp.le "; joinArgs(); break;
            case IROp::CmpGt: out << dest << " = cmp.gt "; joinArgs(); break;
            case IROp::CmpGe: out << dest << " = cmp.ge "; joinArgs(); break;
            case IROp::And: out << dest << " = and bool "; joinArgs(); break;
            case IROp::Or: out << dest << " = or bool "; joinArgs(); break;
            case IROp::Call:
                if (!dest.empty()) out << dest << " = ";
                out << "call " << type.toString() << " @" << (args.empty() ? "" : args[0]) << "(";
                joinArgs(1);
                out << ")";
                break;
            case IROp::Print:
                out << "builtin.print(";
                joinArgs();
                out << ")";
                break;
            case IROp::Jump: out << "jmp %" << labelTrue; break;
            case IROp::Branch: out << "br " << (args.empty() ? "" : args[0]) << ", %" << labelTrue << ", %" << labelFalse; break;
            case IROp::Ret:
                out << "ret " << type.toString();
                if (!args.empty()) out << " " << args[0];
                break;
        }
        return out.str();
    }
};

struct IRBasicBlock {
    std::string label;
    std::vector<IRInstr> instructions;
};

struct IRFunction {
    std::string name;
    std::vector<std::pair<std::string, AstraType>> params;
    AstraType returnType;
    std::vector<IRBasicBlock> blocks;
};

struct IRModule {
    std::string moduleName = "astra_main";
    std::vector<IRFunction> functions;

    std::string toString() const {
        std::ostringstream out;
        out << "; Astra IR Module: " << moduleName << "\n\n";
        for (const auto& fn : functions) {
            out << "fn @" << fn.name << "(";
            for (size_t i = 0; i < fn.params.size(); ++i) {
                if (i > 0) out << ", ";
                out << "%" << fn.params[i].first << ": " << fn.params[i].second.toString();
            }
            out << ") -> " << fn.returnType.toString() << " {\n";
            for (const auto& bb : fn.blocks) {
                out << bb.label << ":\n";
                for (const auto& ins : bb.instructions) {
                    out << "  " << ins.toString() << "\n";
                }
            }
            out << "}\n\n";
        }
        return out.str();
    }

    size_t instructionCount() const {
        size_t total = 0;
        for (const auto& fn : functions) {
            for (const auto& bb : fn.blocks) {
                total += bb.instructions.size();
            }
        }
        return total;
    }
};

}  // namespace astra
