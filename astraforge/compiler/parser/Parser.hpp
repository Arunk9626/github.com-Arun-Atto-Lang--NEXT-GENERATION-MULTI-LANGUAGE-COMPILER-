#pragma once

#include "../ast/AST.hpp"
#include "../lexer/Token.hpp"
#include <string>
#include <vector>

namespace astra {

struct ParserDiagnostic {
    int line = 1;
    int column = 1;
    std::string message;
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    Program parseProgram();
    const std::vector<ParserDiagnostic>& diagnostics() const { return diagnostics_; }
    bool hasErrors() const { return !diagnostics_.empty(); }

private:
    const Token& peek(int offset = 0) const;
    const Token& previous() const;
    bool isAtEnd() const;
    const Token& advance();
    bool check(TokenKind kind) const;
    bool match(TokenKind kind);
    bool matchAny(std::initializer_list<TokenKind> kinds);
    const Token& consume(TokenKind kind, const std::string& message);
    void reportError(const Token& tok, const std::string& message);
    void synchronize();

    std::string parseTypeName();
    StructDecl parseStructDecl();
    FunctionDecl parseFunctionDecl();
    std::unique_ptr<BlockStmt> parseBlock();
    std::unique_ptr<Stmt> parseStatement();
    std::unique_ptr<Stmt> parseLetOrConst(bool isConst);
    std::unique_ptr<Stmt> parseReturnStmt();
    std::unique_ptr<Stmt> parseIfStmt();
    std::unique_ptr<Stmt> parseWhileStmt();

    std::unique_ptr<Expr> parseExpression();
    std::unique_ptr<Expr> parseOr();
    std::unique_ptr<Expr> parseAnd();
    std::unique_ptr<Expr> parseEquality();
    std::unique_ptr<Expr> parseComparison();
    std::unique_ptr<Expr> parseTerm();
    std::unique_ptr<Expr> parseFactor();
    std::unique_ptr<Expr> parseUnary();
    std::unique_ptr<Expr> parsePostfix();
    std::unique_ptr<Expr> parsePrimary();

    std::vector<Token> tokens_;
    size_t current_ = 0;
    std::vector<ParserDiagnostic> diagnostics_;
};

}  // namespace astra
