#pragma once

#include <string>

namespace astra {

enum class TokenKind {
    // Keywords
    Fn,
    Let,
    Const,
    Return,
    If,
    Else,
    While,
    Struct,
    True,
    False,

    // Built-in types
    IntType,
    FloatType,
    BoolType,
    StringType,
    VoidType,

    // Identifiers & literals
    Identifier,
    IntLit,
    FloatLit,
    StringLit,

    // Operators & punctuation
    Arrow,      // ->
    EqEq,       // ==
    BangEq,     // !=
    LtEq,       // <=
    GtEq,       // >=
    AndAnd,     // &&
    OrOr,       // ||
    Plus,       // +
    Minus,      // -
    Star,       // *
    Slash,      // /
    Percent,    // %
    Eq,         // =
    Bang,       // !
    Lt,         // <
    Gt,         // >
    LParen,     // (
    RParen,     // )
    LBrace,     // {
    RBrace,     // }
    Comma,      // ,
    Colon,      // :
    Semicolon,  // ;
    Dot,        // .

    Eof,
    Invalid
};

struct SourceLocation {
    int line = 1;
    int column = 1;
    int length = 1;
};

struct Token {
    TokenKind kind = TokenKind::Invalid;
    std::string lexeme;
    SourceLocation loc;
};

inline std::string tokenKindName(TokenKind kind) {
    switch (kind) {
        case TokenKind::Fn: return "KW_FN";
        case TokenKind::Let: return "KW_LET";
        case TokenKind::Const: return "KW_CONST";
        case TokenKind::Return: return "KW_RETURN";
        case TokenKind::If: return "KW_IF";
        case TokenKind::Else: return "KW_ELSE";
        case TokenKind::While: return "KW_WHILE";
        case TokenKind::Struct: return "KW_STRUCT";
        case TokenKind::True: return "BOOL_TRUE";
        case TokenKind::False: return "BOOL_FALSE";
        case TokenKind::IntType: return "TYPE_INT";
        case TokenKind::FloatType: return "TYPE_FLOAT";
        case TokenKind::BoolType: return "TYPE_BOOL";
        case TokenKind::StringType: return "TYPE_STRING";
        case TokenKind::VoidType: return "TYPE_VOID";
        case TokenKind::Identifier: return "IDENTIFIER";
        case TokenKind::IntLit: return "INT_LITERAL";
        case TokenKind::FloatLit: return "FLOAT_LITERAL";
        case TokenKind::StringLit: return "STRING_LITERAL";
        case TokenKind::Arrow: return "OP_ARROW";
        case TokenKind::EqEq: return "OP_EQ";
        case TokenKind::BangEq: return "OP_NEQ";
        case TokenKind::LtEq: return "OP_LE";
        case TokenKind::GtEq: return "OP_GE";
        case TokenKind::AndAnd: return "OP_AND";
        case TokenKind::OrOr: return "OP_OR";
        case TokenKind::Plus: return "OP_PLUS";
        case TokenKind::Minus: return "OP_MINUS";
        case TokenKind::Star: return "OP_MUL";
        case TokenKind::Slash: return "OP_DIV";
        case TokenKind::Percent: return "OP_MOD";
        case TokenKind::Eq: return "OP_ASSIGN";
        case TokenKind::Bang: return "OP_NOT";
        case TokenKind::Lt: return "OP_LT";
        case TokenKind::Gt: return "OP_GT";
        case TokenKind::LParen: return "LPAREN";
        case TokenKind::RParen: return "RPAREN";
        case TokenKind::LBrace: return "LBRACE";
        case TokenKind::RBrace: return "RBRACE";
        case TokenKind::Comma: return "COMMA";
        case TokenKind::Colon: return "COLON";
        case TokenKind::Semicolon: return "SEMICOLON";
        case TokenKind::Dot: return "DOT";
        case TokenKind::Eof: return "EOF";
        case TokenKind::Invalid: return "INVALID";
    }
    return "UNKNOWN";
}

}  // namespace astra
