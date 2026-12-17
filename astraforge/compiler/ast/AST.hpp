#pragma once

#include "../lexer/Token.hpp"
#include "../type-system/TypeSystem.hpp"
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace astra {

struct Expr {
    SourceLocation loc;
    AstraType resolvedType = AstraType::makeUnknown();
    virtual ~Expr() = default;
    virtual std::string kindName() const = 0;
};

struct IntLiteralExpr : Expr {
    long long value = 0;
    std::string kindName() const override { return "IntLiteral"; }
};

struct FloatLiteralExpr : Expr {
    double value = 0.0;
    std::string kindName() const override { return "FloatLiteral"; }
};

struct BoolLiteralExpr : Expr {
    bool value = false;
    std::string kindName() const override { return "BoolLiteral"; }
};

struct StringLiteralExpr : Expr {
    std::string value;
    std::string kindName() const override { return "StringLiteral"; }
};

struct IdentExpr : Expr {
    std::string name;
    std::string kindName() const override { return "Identifier"; }
};

struct UnaryExpr : Expr {
    std::string op;
    std::unique_ptr<Expr> operand;
    std::string kindName() const override { return "UnaryExpr"; }
};

struct BinaryExpr : Expr {
    std::string op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
    std::string kindName() const override { return "BinaryExpr"; }
};

struct CallExpr : Expr {
    std::string callee;
    std::vector<std::unique_ptr<Expr>> args;
    std::string kindName() const override { return "CallExpr"; }
};

struct FieldAccessExpr : Expr {
    std::unique_ptr<Expr> object;
    std::string field;
    std::string kindName() const override { return "FieldAccessExpr"; }
};

struct StructInitExpr : Expr {
    std::string structName;
    std::vector<std::pair<std::string, std::unique_ptr<Expr>>> fields;
    std::string kindName() const override { return "StructInitExpr"; }
};

struct Stmt {
    SourceLocation loc;
    virtual ~Stmt() = default;
    virtual std::string kindName() const = 0;
};

struct BlockStmt : Stmt {
    std::vector<std::unique_ptr<Stmt>> statements;
    std::string kindName() const override { return "BlockStmt"; }
};

struct LetStmt : Stmt {
    std::string name;
    bool isConst = false;
    std::string typeAnnotation;  // empty if inferred
    AstraType resolvedType = AstraType::makeUnknown();
    std::unique_ptr<Expr> initializer;
    std::string kindName() const override { return isConst ? "ConstStmt" : "LetStmt"; }
};

struct AssignStmt : Stmt {
    std::string targetName;
    std::string fieldName;  // optional for struct field assignment
    std::unique_ptr<Expr> value;
    std::string kindName() const override { return "AssignStmt"; }
};

struct ReturnStmt : Stmt {
    std::unique_ptr<Expr> value;
    std::string kindName() const override { return "ReturnStmt"; }
};

struct IfStmt : Stmt {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<BlockStmt> thenBranch;
    std::unique_ptr<BlockStmt> elseBranch;
    std::string kindName() const override { return "IfStmt"; }
};

struct WhileStmt : Stmt {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<BlockStmt> body;
    std::string kindName() const override { return "WhileStmt"; }
};

struct ExprStmt : Stmt {
    std::unique_ptr<Expr> expr;
    std::string kindName() const override { return "ExprStmt"; }
};

struct Param {
    std::string name;
    std::string typeName;
    AstraType resolvedType = AstraType::makeUnknown();
    SourceLocation loc;
};

struct FunctionDecl {
    std::string name;
    std::vector<Param> params;
    std::string returnTypeName = "void";
    AstraType resolvedReturnType = AstraType::makeVoid();
    std::unique_ptr<BlockStmt> body;
    SourceLocation loc;
};

struct StructField {
    std::string name;
    std::string typeName;
    AstraType resolvedType = AstraType::makeUnknown();
    SourceLocation loc;
};

struct StructDecl {
    std::string name;
    std::vector<StructField> fields;
    SourceLocation loc;
};

struct Program {
    std::vector<StructDecl> structs;
    std::vector<FunctionDecl> functions;
};

}  // namespace astra
