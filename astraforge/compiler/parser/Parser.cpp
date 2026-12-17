#include "Parser.hpp"
#include <cstdlib>
#include <stdexcept>

namespace astra {

namespace {
struct ParseFailure : public std::runtime_error {
    ParseFailure() : std::runtime_error("parse failure") {}
};
}  // namespace

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

const Token& Parser::peek(int offset) const {
    size_t idx = current_ + static_cast<size_t>(offset);
    if (idx >= tokens_.size()) return tokens_.back();
    return tokens_[idx];
}

const Token& Parser::previous() const {
    if (current_ == 0) return tokens_.front();
    return tokens_[current_ - 1];
}

bool Parser::isAtEnd() const {
    return peek().kind == TokenKind::Eof;
}

const Token& Parser::advance() {
    if (!isAtEnd()) current_++;
    return previous();
}

bool Parser::check(TokenKind kind) const {
    if (isAtEnd()) return false;
    return peek().kind == kind;
}

bool Parser::match(TokenKind kind) {
    if (check(kind)) {
        advance();
        return true;
    }
    return false;
}

bool Parser::matchAny(std::initializer_list<TokenKind> kinds) {
    for (TokenKind k : kinds) {
        if (check(k)) {
            advance();
            return true;
        }
    }
    return false;
}

void Parser::reportError(const Token& tok, const std::string& message) {
    diagnostics_.push_back({tok.loc.line, tok.loc.column, message});
}

const Token& Parser::consume(TokenKind kind, const std::string& message) {
    if (check(kind)) return advance();
    reportError(peek(), message + " (found '" + peek().lexeme + "')");
    throw ParseFailure();
}

void Parser::synchronize() {
    advance();
    while (!isAtEnd()) {
        if (previous().kind == TokenKind::Semicolon || previous().kind == TokenKind::RBrace) return;
        switch (peek().kind) {
            case TokenKind::Fn:
            case TokenKind::Struct:
            case TokenKind::Let:
            case TokenKind::Const:
            case TokenKind::Return:
            case TokenKind::If:
            case TokenKind::While:
                return;
            default:
                advance();
                break;
        }
    }
}

std::string Parser::parseTypeName() {
    if (matchAny({TokenKind::IntType, TokenKind::FloatType, TokenKind::BoolType, TokenKind::StringType, TokenKind::VoidType, TokenKind::Identifier})) {
        return previous().lexeme;
    }
    reportError(peek(), "Expected type name");
    throw ParseFailure();
}

Program Parser::parseProgram() {
    Program prog;
    while (!isAtEnd()) {
        try {
            if (match(TokenKind::Struct)) {
                prog.structs.push_back(parseStructDecl());
            } else if (match(TokenKind::Fn)) {
                prog.functions.push_back(parseFunctionDecl());
            } else {
                reportError(peek(), "Expected top-level 'fn' or 'struct' declaration");
                synchronize();
            }
        } catch (const ParseFailure&) {
            synchronize();
        }
    }
    return prog;
}

StructDecl Parser::parseStructDecl() {
    StructDecl decl;
    const Token& nameTok = consume(TokenKind::Identifier, "Expected struct name");
    decl.name = nameTok.lexeme;
    decl.loc = nameTok.loc;
    consume(TokenKind::LBrace, "Expected '{' after struct name");
    while (!check(TokenKind::RBrace) && !isAtEnd()) {
        const Token& fieldTok = consume(TokenKind::Identifier, "Expected field name");
        consume(TokenKind::Colon, "Expected ':' after field name");
        std::string typeName = parseTypeName();
        decl.fields.push_back({fieldTok.lexeme, typeName, AstraType::makeUnknown(), fieldTok.loc});
        if (!match(TokenKind::Comma)) {
            match(TokenKind::Semicolon);
        }
    }
    consume(TokenKind::RBrace, "Expected '}' after struct fields");
    return decl;
}

FunctionDecl Parser::parseFunctionDecl() {
    FunctionDecl fn;
    const Token& nameTok = consume(TokenKind::Identifier, "Expected function name");
    fn.name = nameTok.lexeme;
    fn.loc = nameTok.loc;

    consume(TokenKind::LParen, "Expected '(' after function name");
    if (!check(TokenKind::RParen)) {
        do {
            const Token& paramTok = consume(TokenKind::Identifier, "Expected parameter name");
            consume(TokenKind::Colon, "Expected ':' after parameter name");
            std::string pType = parseTypeName();
            fn.params.push_back({paramTok.lexeme, pType, AstraType::makeUnknown(), paramTok.loc});
        } while (match(TokenKind::Comma));
    }
    consume(TokenKind::RParen, "Expected ')' after parameters");

    if (match(TokenKind::Arrow)) {
        fn.returnTypeName = parseTypeName();
    } else {
        fn.returnTypeName = "void";
    }

    fn.body = parseBlock();
    return fn;
}

std::unique_ptr<BlockStmt> Parser::parseBlock() {
    consume(TokenKind::LBrace, "Expected '{'");
    auto block = std::make_unique<BlockStmt>();
    block->loc = previous().loc;
    while (!check(TokenKind::RBrace) && !isAtEnd()) {
        try {
            block->statements.push_back(parseStatement());
        } catch (const ParseFailure&) {
            synchronize();
        }
    }
    consume(TokenKind::RBrace, "Expected '}'");
    return block;
}

std::unique_ptr<Stmt> Parser::parseStatement() {
    if (match(TokenKind::Let)) return parseLetOrConst(false);
    if (match(TokenKind::Const)) return parseLetOrConst(true);
    if (match(TokenKind::Return)) return parseReturnStmt();
    if (match(TokenKind::If)) return parseIfStmt();
    if (match(TokenKind::While)) return parseWhileStmt();
    if (check(TokenKind::LBrace)) return parseBlock();

    // Check for assignment: `ident = expr;` or `ident.field = expr;`
    if (check(TokenKind::Identifier) && peek(1).kind == TokenKind::Eq) {
        const Token& id = advance();
        advance();  // '='
        auto assign = std::make_unique<AssignStmt>();
        assign->loc = id.loc;
        assign->targetName = id.lexeme;
        assign->value = parseExpression();
        consume(TokenKind::Semicolon, "Expected ';' after assignment");
        return assign;
    }
    if (check(TokenKind::Identifier) && peek(1).kind == TokenKind::Dot &&
        peek(2).kind == TokenKind::Identifier && peek(3).kind == TokenKind::Eq) {
        const Token& id = advance();
        advance();  // '.'
        const Token& fld = advance();
        advance();  // '='
        auto assign = std::make_unique<AssignStmt>();
        assign->loc = id.loc;
        assign->targetName = id.lexeme;
        assign->fieldName = fld.lexeme;
        assign->value = parseExpression();
        consume(TokenKind::Semicolon, "Expected ';' after field assignment");
        return assign;
    }

    auto exprStmt = std::make_unique<ExprStmt>();
    exprStmt->loc = peek().loc;
    exprStmt->expr = parseExpression();
    consume(TokenKind::Semicolon, "Expected ';' after expression");
    return exprStmt;
}

std::unique_ptr<Stmt> Parser::parseLetOrConst(bool isConst) {
    const Token& nameTok = consume(TokenKind::Identifier, isConst ? "Expected constant name" : "Expected variable name");
    auto stmt = std::make_unique<LetStmt>();
    stmt->loc = nameTok.loc;
    stmt->name = nameTok.lexeme;
    stmt->isConst = isConst;

    if (match(TokenKind::Colon)) {
        stmt->typeAnnotation = parseTypeName();
    }
    consume(TokenKind::Eq, "Expected '=' in variable declaration");
    stmt->initializer = parseExpression();
    consume(TokenKind::Semicolon, "Expected ';' after variable declaration");
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseReturnStmt() {
    auto stmt = std::make_unique<ReturnStmt>();
    stmt->loc = previous().loc;
    if (!check(TokenKind::Semicolon)) {
        stmt->value = parseExpression();
    }
    consume(TokenKind::Semicolon, "Expected ';' after return statement");
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseIfStmt() {
    auto stmt = std::make_unique<IfStmt>();
    stmt->loc = previous().loc;
    bool hasParen = match(TokenKind::LParen);
    stmt->condition = parseExpression();
    if (hasParen) {
        consume(TokenKind::RParen, "Expected ')' after if condition");
    }
    stmt->thenBranch = parseBlock();
    if (match(TokenKind::Else)) {
        if (check(TokenKind::If)) {
            advance();
            auto nestedBlock = std::make_unique<BlockStmt>();
            nestedBlock->loc = peek().loc;
            nestedBlock->statements.push_back(parseIfStmt());
            stmt->elseBranch = std::move(nestedBlock);
        } else {
            stmt->elseBranch = parseBlock();
        }
    }
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseWhileStmt() {
    auto stmt = std::make_unique<WhileStmt>();
    stmt->loc = previous().loc;
    bool hasParen = match(TokenKind::LParen);
    stmt->condition = parseExpression();
    if (hasParen) {
        consume(TokenKind::RParen, "Expected ')' after while condition");
    }
    stmt->body = parseBlock();
    return stmt;
}

std::unique_ptr<Expr> Parser::parseExpression() { return parseOr(); }

std::unique_ptr<Expr> Parser::parseOr() {
    auto expr = parseAnd();
    while (match(TokenKind::OrOr)) {
        Token op = previous();
        auto rhs = parseAnd();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = "||";
        bin->left = std::move(expr);
        bin->right = std::move(rhs);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseAnd() {
    auto expr = parseEquality();
    while (match(TokenKind::AndAnd)) {
        Token op = previous();
        auto rhs = parseEquality();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = "&&";
        bin->left = std::move(expr);
        bin->right = std::move(rhs);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseEquality() {
    auto expr = parseComparison();
    while (matchAny({TokenKind::EqEq, TokenKind::BangEq})) {
        Token op = previous();
        auto rhs = parseComparison();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = op.lexeme;
        bin->left = std::move(expr);
        bin->right = std::move(rhs);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseComparison() {
    auto expr = parseTerm();
    while (matchAny({TokenKind::Lt, TokenKind::LtEq, TokenKind::Gt, TokenKind::GtEq})) {
        Token op = previous();
        auto rhs = parseTerm();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = op.lexeme;
        bin->left = std::move(expr);
        bin->right = std::move(rhs);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseTerm() {
    auto expr = parseFactor();
    while (matchAny({TokenKind::Plus, TokenKind::Minus})) {
        Token op = previous();
        auto rhs = parseFactor();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = op.lexeme;
        bin->left = std::move(expr);
        bin->right = std::move(rhs);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseFactor() {
    auto expr = parseUnary();
    while (matchAny({TokenKind::Star, TokenKind::Slash, TokenKind::Percent})) {
        Token op = previous();
        auto rhs = parseUnary();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = op.lexeme;
        bin->left = std::move(expr);
        bin->right = std::move(rhs);
        expr = std::move(bin);
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseUnary() {
    if (matchAny({TokenKind::Minus, TokenKind::Bang})) {
        Token op = previous();
        auto operand = parseUnary();
        auto un = std::make_unique<UnaryExpr>();
        un->loc = op.loc;
        un->op = op.lexeme;
        un->operand = std::move(operand);
        return un;
    }
    return parsePostfix();
}

std::unique_ptr<Expr> Parser::parsePostfix() {
    auto expr = parsePrimary();
    while (true) {
        if (match(TokenKind::Dot)) {
            const Token& fieldTok = consume(TokenKind::Identifier, "Expected field name after '.'");
            auto acc = std::make_unique<FieldAccessExpr>();
            acc->loc = fieldTok.loc;
            acc->object = std::move(expr);
            acc->field = fieldTok.lexeme;
            expr = std::move(acc);
        } else {
            break;
        }
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parsePrimary() {
    if (match(TokenKind::IntLit)) {
        auto lit = std::make_unique<IntLiteralExpr>();
        lit->loc = previous().loc;
        lit->value = std::strtoll(previous().lexeme.c_str(), nullptr, 10);
        return lit;
    }
    if (match(TokenKind::FloatLit)) {
        auto lit = std::make_unique<FloatLiteralExpr>();
        lit->loc = previous().loc;
        lit->value = std::strtod(previous().lexeme.c_str(), nullptr);
        return lit;
    }
    if (match(TokenKind::True)) {
        auto lit = std::make_unique<BoolLiteralExpr>();
        lit->loc = previous().loc;
        lit->value = true;
        return lit;
    }
    if (match(TokenKind::False)) {
        auto lit = std::make_unique<BoolLiteralExpr>();
        lit->loc = previous().loc;
        lit->value = false;
        return lit;
    }
    if (match(TokenKind::StringLit)) {
        auto lit = std::make_unique<StringLiteralExpr>();
        lit->loc = previous().loc;
        lit->value = previous().lexeme;
        return lit;
    }
    if (match(TokenKind::Identifier)) {
        Token id = previous();
        if (match(TokenKind::LParen)) {
            auto call = std::make_unique<CallExpr>();
            call->loc = id.loc;
            call->callee = id.lexeme;
            if (!check(TokenKind::RParen)) {
                do {
                    call->args.push_back(parseExpression());
                } while (match(TokenKind::Comma));
            }
            consume(TokenKind::RParen, "Expected ')' after arguments");
            return call;
        }
        // Check for struct initializer: `Point { x: 1, y: 2 }`
        if (check(TokenKind::LBrace) && peek(1).kind == TokenKind::Identifier && peek(2).kind == TokenKind::Colon) {
            advance();  // '{'
            auto init = std::make_unique<StructInitExpr>();
            init->loc = id.loc;
            init->structName = id.lexeme;
            while (!check(TokenKind::RBrace) && !isAtEnd()) {
                const Token& fld = consume(TokenKind::Identifier, "Expected field name in struct initializer");
                consume(TokenKind::Colon, "Expected ':' after field name");
                auto val = parseExpression();
                init->fields.push_back({fld.lexeme, std::move(val)});
                if (!match(TokenKind::Comma)) break;
            }
            consume(TokenKind::RBrace, "Expected '}' after struct initializer");
            return init;
        }
        auto ident = std::make_unique<IdentExpr>();
        ident->loc = id.loc;
        ident->name = id.lexeme;
        return ident;
    }
    if (match(TokenKind::LParen)) {
        auto expr = parseExpression();
        consume(TokenKind::RParen, "Expected ')' after expression");
        return expr;
    }
    reportError(peek(), "Expected expression");
    throw ParseFailure();
}

}  // namespace astra
