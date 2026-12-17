#pragma once

#include "Token.hpp"
#include <string>
#include <vector>

namespace astra {

struct LexerDiagnostic {
    int line = 1;
    int column = 1;
    std::string message;
};

class Lexer {
public:
    explicit Lexer(std::string source);

    std::vector<Token> tokenize();
    const std::vector<LexerDiagnostic>& diagnostics() const { return diagnostics_; }

private:
    char peek(int offset = 0) const;
    char advance();
    bool isAtEnd() const;
    void skipWhitespaceAndComments();
    Token scanIdentifierOrKeyword();
    Token scanNumber();
    Token scanString();

    std::string source_;
    size_t pos_ = 0;
    int line_ = 1;
    int column_ = 1;
    std::vector<LexerDiagnostic> diagnostics_;
};

}  // namespace astra
