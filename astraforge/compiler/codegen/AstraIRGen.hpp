#pragma once

#include "../ast/AST.hpp"
#include "AstraIR.hpp"
#include <string>
#include <unordered_map>

namespace astra {

class AstraIRGenerator {
public:
    IRModule generate(const Program& program);

private:
    std::string newTemp();
    std::string newLabel(const std::string& prefix);
    void emit(const IRInstr& instr);
    void switchBlock(const std::string& label);

    void genFunction(const FunctionDecl& fn);
    void genBlock(const BlockStmt& block);
    void genStmt(const Stmt& stmt);
    std::string genExpr(const Expr& expr);

    IRFunction* currentFn_ = nullptr;
    size_t currentBlockIdx_ = 0;
    int tempCounter_ = 0;
    int labelCounter_ = 0;
    std::unordered_map<std::string, std::pair<std::string, AstraType>> varSlots_;
};

}  // namespace astra
