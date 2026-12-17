#pragma once

#include "../ast/AST.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace astra {

struct SemanticDiagnostic {
    std::string severity;  // "error" | "warning"
    int line = 1;
    int column = 1;
    std::string message;
};

struct VarSymbol {
    std::string name;
    AstraType type;
    bool isConst = false;
    SourceLocation loc;
};

class SemanticAnalyzer {
public:
    bool analyze(Program& program);
    const std::vector<SemanticDiagnostic>& diagnostics() const { return diagnostics_; }
    bool hasErrors() const;

private:
    AstraType resolveTypeName(const std::string& name, const SourceLocation& loc);
    void pushScope();
    void popScope();
    bool declareVar(const VarSymbol& sym);
    const VarSymbol* lookupVar(const std::string& name) const;

    void analyzeFunction(FunctionDecl& fn);
    void analyzeBlock(BlockStmt& block, const AstraType& expectedReturn);
    void analyzeStmt(Stmt& stmt, const AstraType& expectedReturn);
    AstraType analyzeExpr(Expr& expr);
    bool blockGuaranteesReturn(const BlockStmt& block) const;

    std::unordered_map<std::string, const StructDecl*> structs_;
    std::unordered_map<std::string, const FunctionDecl*> functions_;
    std::vector<std::unordered_map<std::string, VarSymbol>> scopes_;
    std::vector<SemanticDiagnostic> diagnostics_;
};

}  // namespace astra
