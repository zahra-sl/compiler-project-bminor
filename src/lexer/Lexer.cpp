#include "lexer/Lexer.h"

#include "common/Utf8.h"

#include <array>
#include <cstdint>
#include <limits>
#include <string_view>
#include <utility>

namespace bminor {

namespace {

struct FixedToken {
    std::string_view text;
    TokenKind kind;
};

constexpr std::array<FixedToken, 27> operatorsAndDelimiters{{
    {"++", TokenKind::Increment},
    {"--", TokenKind::Decrement},
    {"&&", TokenKind::And},
    {"||", TokenKind::Or},
    {"<=", TokenKind::LessEqual},
    {">=", TokenKind::GreaterEqual},
    {"==", TokenKind::Equal},
    {"!=", TokenKind::NotEqual},
    {"+", TokenKind::Plus},
    {"-", TokenKind::Minus},
    {"*", TokenKind::Star},
    {"/", TokenKind::Slash},
    {"%", TokenKind::Percent},
    {"^", TokenKind::Caret},
    {"!", TokenKind::Not},
    {"<", TokenKind::Less},
    {">", TokenKind::Greater},
    {"=", TokenKind::Assign},
    {"(", TokenKind::LeftParen},
    {")", TokenKind::RightParen},
    {"[", TokenKind::LeftBracket},
    {"]", TokenKind::RightBracket},
    {"{", TokenKind::LeftBrace},
    {"}", TokenKind::RightBrace},
    {",", TokenKind::Comma},
    {";", TokenKind::Semicolon},
    {":", TokenKind::Colon},
}};

bool isLetter(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool isDigit(unsigned char c) {
    return c >= '0' && c <= '9';
}

bool isIdentifierStart(unsigned char c) {
    return isLetter(c) || c == '_';
}

bool isIdentifierPart(unsigned char c) {
    return isIdentifierStart(c) || isDigit(c);
}

bool isWhitespace(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

}

Lexer::Lexer(const SourceFile& source, Diagnostics& diagnostics)
    : source_(source), text_(source.text()), diagnostics_(diagnostics) {
    if (utf8::startsWithByteOrderMark(text_)) {
        offset_ = utf8::byteOrderMark.size();
    }
}

bool Lexer::atEnd() const {
    return offset_ >= text_.size();
}

unsigned char Lexer::peek(std::size_t ahead) const {
    const std::size_t index = offset_ + ahead;
    return index < text_.size() ? static_cast<unsigned char>(text_[index]) : '\0';
}

void Lexer::advance() {
    if (atEnd()) {
        return;
    }
    const unsigned char current = static_cast<unsigned char>(text_[offset_]);
    ++offset_;
    if (current == '\n') {
        ++line_;
        column_ = 1;
    } else if (!utf8::isContinuationByte(current)) {
        ++column_;
    }
}

void Lexer::advanceBy(std::size_t count) {
    for (std::size_t step = 0; step < count; ++step) {
        advance();
    }
}

SourceLocation Lexer::currentLocation() const {
    SourceLocation location;
    location.file = source_.sharedName();
    location.line = line_;
    location.column = column_;
    location.offset = offset_;
    return location;
}

void Lexer::reportError(const SourceLocation& location, std::string message) {
    diagnostics_.report(DiagnosticKind::Lexical, location, std::move(message));
}

void Lexer::skipWhitespace() {
    while (!atEnd() && isWhitespace(peek())) {
        advance();
    }
}

Token Lexer::finishToken(TokenKind kind, const SourceLocation& start) const {
    Token token;
    token.kind = kind;
    token.location = start;
    token.lexeme = text_.substr(start.offset, offset_ - start.offset);
    return token;
}

Token Lexer::nextToken() {
    skipWhitespace();
    const SourceLocation start = currentLocation();
    if (atEnd()) {
        return finishToken(TokenKind::EndOfFile, start);
    }
    const unsigned char current = peek();
    if (isIdentifierStart(current)) {
        return scanIdentifierOrKeyword(start);
    }
    if (isDigit(current)) {
        return scanIntegerLiteral(start);
    }
    if (std::optional<Token> fixed = scanOperatorOrDelimiter(start)) {
        return *fixed;
    }
    return scanInvalidCharacter(start);
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (true) {
        tokens.push_back(nextToken());
        if (tokens.back().kind == TokenKind::EndOfFile) {
            return tokens;
        }
    }
}

Token Lexer::scanIdentifierOrKeyword(const SourceLocation& start) {
    while (!atEnd() && isIdentifierPart(peek())) {
        advance();
    }
    Token token = finishToken(TokenKind::Identifier, start);
    if (std::optional<TokenKind> keyword = keywordKind(token.lexeme)) {
        token.kind = *keyword;
        return token;
    }
    if (token.lexeme.size() > maxIdentifierLength) {
        reportError(start, "identifier is " + std::to_string(token.lexeme.size()) +
                               " characters long, the limit is " + std::to_string(maxIdentifierLength));
    }
    return token;
}

Token Lexer::scanIntegerLiteral(const SourceLocation& start) {
    constexpr std::uint64_t limit = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    std::uint64_t value = 0;
    bool overflow = false;
    while (!atEnd() && isDigit(peek())) {
        const std::uint64_t digit = static_cast<std::uint64_t>(peek() - '0');
        if (!overflow && value > (limit - digit) / 10) {
            overflow = true;
        }
        if (!overflow) {
            value = value * 10 + digit;
        }
        advance();
    }
    Token token = finishToken(TokenKind::IntegerLiteral, start);
    if (overflow) {
        reportError(start, "integer literal " + token.lexeme + " is too large for a 64-bit signed integer");
        token.integerValue = std::numeric_limits<std::int64_t>::max();
    } else {
        token.integerValue = static_cast<std::int64_t>(value);
    }
    return token;
}

std::optional<Token> Lexer::scanOperatorOrDelimiter(const SourceLocation& start) {
    const std::string_view rest(text_.data() + offset_, text_.size() - offset_);
    for (const FixedToken& candidate : operatorsAndDelimiters) {
        if (rest.substr(0, candidate.text.size()) == candidate.text) {
            advanceBy(candidate.text.size());
            return finishToken(candidate.kind, start);
        }
    }
    return std::nullopt;
}

Token Lexer::scanInvalidCharacter(const SourceLocation& start) {
    const unsigned char lead = peek();
    advance();
    const std::size_t expectedLength = utf8::sequenceLength(lead);
    for (std::size_t index = 1; index < expectedLength && !atEnd() && utf8::isContinuationByte(peek()); ++index) {
        advance();
    }
    Token token = finishToken(TokenKind::Invalid, start);
    std::string message = "invalid character '" + printableText(token.lexeme) + "'";
    if (lead == '&') {
        message += ", B-Minor uses '&&' for logical and";
    } else if (lead == '|') {
        message += ", B-Minor uses '||' for logical or";
    }
    reportError(start, message);
    return token;
}

std::vector<Token> tokenizeSource(const SourceFile& source, Diagnostics& diagnostics) {
    Lexer lexer(source, diagnostics);
    return lexer.tokenize();
}

}
