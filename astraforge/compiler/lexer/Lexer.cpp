#include "Lexer.hpp"
#include <cctype>
#include <unordered_map>

namespace astra {

namespace {
const std::unordered_map<std::string, TokenKind>& keywordMap() {
    static const std::unordered_map<std::string, TokenKind> kMap = {
        {"fn", TokenKind::Fn},
        {"let", TokenKind::Let},
        {"const", TokenKind::Const},
        {"return", TokenKind::Return},
        {"if", TokenKind::If},
        {"else", TokenKind::Else},
        {"while", TokenKind::While},
        {"struct", TokenKind::Struct},
        {"true", TokenKind::True},
        {"false", TokenKind::False},
        {"int", TokenKind::IntType},
        {"float", TokenKind::FloatType},
        {"bool", TokenKind::BoolType},
        {"string", TokenKind::StringType},
        {"void", TokenKind::VoidType},
    };
    return kMap;
}
}  // namespace

Lexer::Lexer(std::string source) : source_(std::move(source)) {}

char Lexer::peek(int offset) const {
    size_t idx = pos_ + static_cast<size_t>(offset);
    if (idx >= source_.size()) return '\0';
    return source_[idx];
}

char Lexer::advance() {
    if (isAtEnd()) return '\0';
    char c = source_[pos_++];
    if (c == '\n') {
        line_++;
        column_ = 1;
    } else {
        column_++;
    }
    return c;
}

bool Lexer::isAtEnd() const {
    return pos_ >= source_.size();
}

void Lexer::skipWhitespaceAndComments() {
    while (!isAtEnd()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
        } else if (c == '/' && peek(1) == '/') {
            while (!isAtEnd() && peek() != '\n') {
                advance();
            }
        } else if (c == '/' && peek(1) == '*') {
            int startLine = line_;
            int startCol = column_;
            advance();
            advance();
            bool closed = false;
            while (!isAtEnd()) {
                if (peek() == '*' && peek(1) == '/') {
                    advance();
                    advance();
                    closed = true;
                    break;
                }
                advance();
            }
            if (!closed) {
                diagnostics_.push_back({startLine, startCol, "Unterminated block comment"});
            }
        } else {
            break;
        }
    }
}

Token Lexer::scanIdentifierOrKeyword() {
    int startLine = line_;
    int startCol = column_;
    std::string text;
    while (!isAtEnd() && (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_')) {
        text += advance();
    }
    const auto& kw = keywordMap();
    auto it = kw.find(text);
    TokenKind kind = (it != kw.end()) ? it->second : TokenKind::Identifier;
    return Token{kind, text, {startLine, startCol, static_cast<int>(text.size())}};
}

Token Lexer::scanNumber() {
    int startLine = line_;
    int startCol = column_;
    std::string text;
    bool isFloat = false;
    while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
        text += advance();
    }
    if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peek(1)))) {
        isFloat = true;
        text += advance();
        while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
            text += advance();
        }
    }
    return Token{isFloat ? TokenKind::FloatLit : TokenKind::IntLit,
                 text,
                 {startLine, startCol, static_cast<int>(text.size())}};
}

Token Lexer::scanString() {
    int startLine = line_;
    int startCol = column_;
    advance();  // opening quote
    std::string value;
    bool terminated = false;
    while (!isAtEnd()) {
        char c = advance();
        if (c == '"') {
            terminated = true;
            break;
        }
        if (c == '\\') {
            if (isAtEnd()) break;
            char esc = advance();
            switch (esc) {
                case 'n': value += '\n'; break;
                case 't': value += '\t'; break;
                case 'r': value += '\r'; break;
                case '"': value += '"'; break;
                case '\\': value += '\\'; break;
                default:
                    value += esc;
                    break;
            }
        } else {
            value += c;
        }
    }
    if (!terminated) {
        diagnostics_.push_back({startLine, startCol, "Unterminated string literal"});
    }
    return Token{TokenKind::StringLit, value, {startLine, startCol, static_cast<int>(value.size() + 2)}};
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (true) {
        skipWhitespaceAndComments();
        if (isAtEnd()) {
            tokens.push_back({TokenKind::Eof, "", {line_, column_, 0}});
            break;
        }

        int startLine = line_;
        int startCol = column_;
        char c = peek();

        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            tokens.push_back(scanIdentifierOrKeyword());
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            tokens.push_back(scanNumber());
            continue;
        }
        if (c == '"') {
            tokens.push_back(scanString());
            continue;
        }

        advance();
        switch (c) {
            case '-':
                if (peek() == '>') {
                    advance();
                    tokens.push_back({TokenKind::Arrow, "->", {startLine, startCol, 2}});
                } else {
                    tokens.push_back({TokenKind::Minus, "-", {startLine, startCol, 1}});
                }
                break;
            case '=':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::EqEq, "==", {startLine, startCol, 2}});
                } else {
                    tokens.push_back({TokenKind::Eq, "=", {startLine, startCol, 1}});
                }
                break;
            case '!':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::BangEq, "!=", {startLine, startCol, 2}});
                } else {
                    tokens.push_back({TokenKind::Bang, "!", {startLine, startCol, 1}});
                }
                break;
            case '<':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::LtEq, "<=", {startLine, startCol, 2}});
                } else {
                    tokens.push_back({TokenKind::Lt, "<", {startLine, startCol, 1}});
                }
                break;
            case '>':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::GtEq, ">=", {startLine, startCol, 2}});
                } else {
                    tokens.push_back({TokenKind::Gt, ">", {startLine, startCol, 1}});
                }
                break;
            case '&':
                if (peek() == '&') {
                    advance();
                    tokens.push_back({TokenKind::AndAnd, "&&", {startLine, startCol, 2}});
                } else {
                    diagnostics_.push_back({startLine, startCol, "Unexpected character '&' (did you mean '&&'?)"});
                    tokens.push_back({TokenKind::Invalid, "&", {startLine, startCol, 1}});
                }
                break;
            case '|':
                if (peek() == '|') {
                    advance();
                    tokens.push_back({TokenKind::OrOr, "||", {startLine, startCol, 2}});
                } else {
                    diagnostics_.push_back({startLine, startCol, "Unexpected character '|' (did you mean '||'?)"});
                    tokens.push_back({TokenKind::Invalid, "|", {startLine, startCol, 1}});
                }
                break;
            case '+': tokens.push_back({TokenKind::Plus, "+", {startLine, startCol, 1}}); break;
            case '*': tokens.push_back({TokenKind::Star, "*", {startLine, startCol, 1}}); break;
            case '/': tokens.push_back({TokenKind::Slash, "/", {startLine, startCol, 1}}); break;
            case '%': tokens.push_back({TokenKind::Percent, "%", {startLine, startCol, 1}}); break;
            case '(': tokens.push_back({TokenKind::LParen, "(", {startLine, startCol, 1}}); break;
            case ')': tokens.push_back({TokenKind::RParen, ")", {startLine, startCol, 1}}); break;
            case '{': tokens.push_back({TokenKind::LBrace, "{", {startLine, startCol, 1}}); break;
            case '}': tokens.push_back({TokenKind::RBrace, "}", {startLine, startCol, 1}}); break;
            case ',': tokens.push_back({TokenKind::Comma, ",", {startLine, startCol, 1}}); break;
            case ':': tokens.push_back({TokenKind::Colon, ":", {startLine, startCol, 1}}); break;
            case ';': tokens.push_back({TokenKind::Semicolon, ";", {startLine, startCol, 1}}); break;
            case '.': tokens.push_back({TokenKind::Dot, ".", {startLine, startCol, 1}}); break;
            default: {
                std::string msg = "Unexpected character '";
                msg += c;
                msg += "'";
                diagnostics_.push_back({startLine, startCol, msg});
                tokens.push_back({TokenKind::Invalid, std::string(1, c), {startLine, startCol, 1}});
                break;
            }
        }
    }
    return tokens;
}

}  // namespace astra
