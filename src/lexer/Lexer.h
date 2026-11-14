#pragma once

#include "common/Diagnostics.h"
#include "common/SourceFile.h"
#include "lexer/Token.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace bminor {

class Lexer {
public:
    Lexer(const SourceFile& source, Diagnostics& diagnostics);

    Token nextToken();
    std::vector<Token> tokenize();

private:
    bool atEnd() const;
    unsigned char peek(std::size_t ahead = 0) const;
    void advance();
    void advanceBy(std::size_t count);
    SourceLocation currentLocation() const;

    void skipWhitespace();
    Token finishToken(TokenKind kind, const SourceLocation& start) const;
    Token scanIdentifierOrKeyword(const SourceLocation& start);
    Token scanIntegerLiteral(const SourceLocation& start);
    std::optional<Token> scanOperatorOrDelimiter(const SourceLocation& start);
    Token scanInvalidCharacter(const SourceLocation& start);

    void reportError(const SourceLocation& location, std::string message);

    const SourceFile& source_;
    const std::string& text_;
    Diagnostics& diagnostics_;
    std::size_t offset_ = 0;
    int line_ = 1;
    int column_ = 1;
};

std::vector<Token> tokenizeSource(const SourceFile& source, Diagnostics& diagnostics);

}
