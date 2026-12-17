#include "LLVMIRGen.hpp"
#include <sstream>
#include <unordered_map>
#include <vector>

namespace astra {

namespace {
std::string llvmType(const AstraType& t) {
    switch (t.kind) {
        case TypeKind::Int: return "i64";
        case TypeKind::Float: return "double";
        case TypeKind::Bool: return "i1";
        case TypeKind::String: return "ptr";
        case TypeKind::Void: return "void";
        default: return "i64";
    }
}

std::string escapeLLVMString(const std::string& s, size_t& byteLen) {
    std::ostringstream out;
    byteLen = 1;  // null terminator
    for (unsigned char c : s) {
        if (c == '\n') {
            out << "\\0A";
            byteLen++;
        } else if (c == '\t') {
            out << "\\09";
            byteLen++;
        } else if (c == '"') {
            out << "\\22";
            byteLen++;
        } else if (c == '\\') {
            out << "\\5C";
            byteLen++;
        } else if (c < 32 || c >= 127) {
            char buf[8];
            snprintf(buf, sizeof(buf), "\\%02X", c);
            out << buf;
            byteLen++;
        } else {
            out << static_cast<char>(c);
            byteLen++;
        }
    }
    out << "\\00";
    return out.str();
}
}  // namespace

std::string LLVMIRGenerator::generate(const IRModule& module, const std::string& targetTriple) {
    std::ostringstream globals;
    std::ostringstream body;
    int strCounter = 0;

    globals << "; ModuleID = '" << module.moduleName << "'\n";
    globals << "source_filename = \"" << module.moduleName << ".astra\"\n";
    if (targetTriple.find("aarch64") != std::string::npos) {
        globals << "target datalayout = \"e-m:e-i8:8:32-i16:16:32-i64:64-i128:128-n32:64-S128\"\n";
    } else {
        globals << "target datalayout = \"e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-f80:128-n8:16:32:64-S128\"\n";
    }
    globals << "target triple = \"" << targetTriple << "\"\n\n";
    globals << "declare i32 @printf(ptr noundef, ...)\n\n";
    globals << "@.fmt_int = private unnamed_addr constant [5 x i8] c\"%ld\\0A\\00\", align 1\n";
    globals << "@.fmt_float = private unnamed_addr constant [4 x i8] c\"%g\\0A\\00\", align 1\n";
    globals << "@.fmt_str = private unnamed_addr constant [4 x i8] c\"%s\\0A\\00\", align 1\n";
    globals << "@.str_true = private unnamed_addr constant [5 x i8] c\"true\\00\", align 1\n";
    globals << "@.str_false = private unnamed_addr constant [6 x i8] c\"false\\00\", align 1\n";

    for (const auto& fn : module.functions) {
        body << "define " << llvmType(fn.returnType) << " @" << fn.name << "(";
        for (size_t i = 0; i < fn.params.size(); ++i) {
            if (i > 0) body << ", ";
            body << llvmType(fn.params[i].second) << " %" << fn.params[i].first;
        }
        body << ") {\n";

        std::unordered_map<std::string, std::string> constMap;
        std::unordered_map<std::string, std::string> strGlobalMap;
        int localId = 0;

        auto valRef = [&](const std::string& v) -> std::string {
            auto it = constMap.find(v);
            if (it != constMap.end()) return it->second;
            auto sit = strGlobalMap.find(v);
            if (sit != strGlobalMap.end()) return sit->second;
            return v;
        };

        for (const auto& bb : fn.blocks) {
            body << bb.label << ":\n";
            for (const auto& ins : bb.instructions) {
                switch (ins.op) {
                    case IROp::ConstInt:
                        constMap[ins.dest] = ins.args.empty() ? "0" : ins.args[0];
                        break;
                    case IROp::ConstFloat:
                        constMap[ins.dest] = ins.args.empty() ? "0.0" : ins.args[0];
                        break;
                    case IROp::ConstBool:
                        constMap[ins.dest] = (!ins.args.empty() && ins.args[0] == "true") ? "1" : "0";
                        break;
                    case IROp::ConstStr: {
                        size_t len = 0;
                        std::string esc = escapeLLVMString(ins.args.empty() ? "" : ins.args[0], len);
                        std::string gName = "@.str." + std::to_string(strCounter++);
                        globals << gName << " = private unnamed_addr constant [" << len << " x i8] c\"" << esc
                                << "\", align 1\n";
                        strGlobalMap[ins.dest] = gName;
                        break;
                    }
                    case IROp::Alloca:
                        body << "  " << ins.dest << " = alloca " << llvmType(ins.type) << "\n";
                        break;
                    case IROp::Load:
                        body << "  " << ins.dest << " = load " << llvmType(ins.type) << ", ptr " << ins.args[0] << "\n";
                        break;
                    case IROp::Store:
                        body << "  store " << llvmType(ins.type) << " " << valRef(ins.args[0]) << ", ptr " << ins.args[1]
                             << "\n";
                        break;
                    case IROp::Add:
                        body << "  " << ins.dest << " = " << (ins.type.kind == TypeKind::Float ? "fadd " : "add nsw ")
                             << llvmType(ins.type) << " " << valRef(ins.args[0]) << ", " << valRef(ins.args[1]) << "\n";
                        break;
                    case IROp::Sub:
                        body << "  " << ins.dest << " = " << (ins.type.kind == TypeKind::Float ? "fsub " : "sub nsw ")
                             << llvmType(ins.type) << " " << valRef(ins.args[0]) << ", " << valRef(ins.args[1]) << "\n";
                        break;
                    case IROp::Mul:
                        body << "  " << ins.dest << " = " << (ins.type.kind == TypeKind::Float ? "fmul " : "mul nsw ")
                             << llvmType(ins.type) << " " << valRef(ins.args[0]) << ", " << valRef(ins.args[1]) << "\n";
                        break;
                    case IROp::Div:
                        body << "  " << ins.dest << " = " << (ins.type.kind == TypeKind::Float ? "fdiv " : "sdiv ")
                             << llvmType(ins.type) << " " << valRef(ins.args[0]) << ", " << valRef(ins.args[1]) << "\n";
                        break;
                    case IROp::Mod:
                        body << "  " << ins.dest << " = srem i64 " << valRef(ins.args[0]) << ", " << valRef(ins.args[1])
                             << "\n";
                        break;
                    case IROp::Neg:
                        if (ins.type.kind == TypeKind::Float) {
                            body << "  " << ins.dest << " = fneg double " << valRef(ins.args[0]) << "\n";
                        } else {
                            body << "  " << ins.dest << " = sub nsw i64 0, " << valRef(ins.args[0]) << "\n";
                        }
                        break;
                    case IROp::Not:
                        body << "  " << ins.dest << " = xor i1 " << valRef(ins.args[0]) << ", true\n";
                        break;
                    case IROp::CmpEq:
                        body << "  " << ins.dest << " = icmp eq i64 " << valRef(ins.args[0]) << ", " << valRef(ins.args[1])
                             << "\n";
                        break;
                    case IROp::CmpNe:
                        body << "  " << ins.dest << " = icmp ne i64 " << valRef(ins.args[0]) << ", " << valRef(ins.args[1])
                             << "\n";
                        break;
                    case IROp::CmpLt:
                        body << "  " << ins.dest << " = icmp slt i64 " << valRef(ins.args[0]) << ", "
                             << valRef(ins.args[1]) << "\n";
                        break;
                    case IROp::CmpLe:
                        body << "  " << ins.dest << " = icmp sle i64 " << valRef(ins.args[0]) << ", "
                             << valRef(ins.args[1]) << "\n";
                        break;
                    case IROp::CmpGt:
                        body << "  " << ins.dest << " = icmp sgt i64 " << valRef(ins.args[0]) << ", "
                             << valRef(ins.args[1]) << "\n";
                        break;
                    case IROp::CmpGe:
                        body << "  " << ins.dest << " = icmp sge i64 " << valRef(ins.args[0]) << ", "
                             << valRef(ins.args[1]) << "\n";
                        break;
                    case IROp::And:
                        body << "  " << ins.dest << " = and i1 " << valRef(ins.args[0]) << ", " << valRef(ins.args[1])
                             << "\n";
                        break;
                    case IROp::Or:
                        body << "  " << ins.dest << " = or i1 " << valRef(ins.args[0]) << ", " << valRef(ins.args[1])
                             << "\n";
                        break;
                    case IROp::Call: {
                        body << "  ";
                        if (!ins.dest.empty()) body << ins.dest << " = ";
                        body << "call " << llvmType(ins.type) << " @" << ins.args[0] << "(";
                        for (size_t i = 1; i < ins.args.size(); ++i) {
                            if (i > 1) body << ", ";
                            body << "i64 " << valRef(ins.args[i]);
                        }
                        body << ")\n";
                        break;
                    }
                    case IROp::Print: {
                        for (const auto& rawArg : ins.args) {
                            size_t colon = rawArg.rfind(':');
                            std::string v = (colon == std::string::npos) ? rawArg : rawArg.substr(0, colon);
                            std::string ty = (colon == std::string::npos) ? "string" : rawArg.substr(colon + 1);
                            std::string tmp = "%.pr" + std::to_string(localId++);
                            if (ty == "int") {
                                body << "  " << tmp << " = call i32 (ptr, ...) @printf(ptr @.fmt_int, i64 "
                                     << valRef(v) << ")\n";
                            } else if (ty == "float") {
                                body << "  " << tmp << " = call i32 (ptr, ...) @printf(ptr @.fmt_float, double "
                                     << valRef(v) << ")\n";
                            } else if (ty == "bool") {
                                std::string sel = "%.bstr" + std::to_string(localId++);
                                body << "  " << sel << " = select i1 " << valRef(v)
                                     << ", ptr @.str_true, ptr @.str_false\n";
                                body << "  " << tmp << " = call i32 (ptr, ...) @printf(ptr @.fmt_str, ptr " << sel
                                     << ")\n";
                            } else {
                                body << "  " << tmp << " = call i32 (ptr, ...) @printf(ptr @.fmt_str, ptr "
                                     << valRef(v) << ")\n";
                            }
                        }
                        break;
                    }
                    case IROp::Jump:
                        body << "  br label %" << ins.labelTrue << "\n";
                        break;
                    case IROp::Branch:
                        body << "  br i1 " << valRef(ins.args[0]) << ", label %" << ins.labelTrue << ", label %"
                             << ins.labelFalse << "\n";
                        break;
                    case IROp::Ret:
                        body << "  ret " << llvmType(ins.type);
                        if (!ins.args.empty()) body << " " << valRef(ins.args[0]);
                        body << "\n";
                        break;
                }
            }
        }
        body << "}\n\n";
    }

    return globals.str() + "\n" + body.str();
}

}  // namespace astra
