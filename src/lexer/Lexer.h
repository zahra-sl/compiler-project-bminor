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
    enum class QuotedResult {
        Closed,
        Unterminated
    };

    bool atEnd() const;
    bool atLineEnd() const;
    unsigned char peek(std::size_t ahead = 0) const;
    void advance();
    void advanceBy(std::size_t count);
    void appendCurrentCharacter(std::string& output);
    SourceLocation currentLocation() const;

    void skipWhitespace();
    Token finishToken(TokenKind kind, const SourceLocation& start) const;
    Token scanIdentifierOrKeyword(const SourceLocation& start);
    Token scanIntegerLiteral(const SourceLocation& start);
    Token scanLineComment(const SourceLocation& start);
    Token scanBlockComment(const SourceLocation& start);
    Token scanStringLiteral(const SourceLocation& start);
    Token scanCharLiteral(const SourceLocation& start);
    QuotedResult readQuotedContent(char quote, std::string& decoded, std::size_t& characterCount);
    std::optional<Token> scanOperatorOrDelimiter(const SourceLocation& start);
    Token scanInvalidCharacter(const SourceLocation& start);

    void reportError(Token& token, std::string message);

    const SourceFile& source_;
    const std::string& text_;
    Diagnostics& diagnostics_;
    std::size_t offset_ = 0;
    int line_ = 1;
    int column_ = 1;
};

std::vector<Token> tokenizeSource(const SourceFile& source, Diagnostics& diagnostics);

}
