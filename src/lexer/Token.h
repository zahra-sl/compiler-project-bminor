#pragma once

#include "common/SourceLocation.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace bminor {

enum class TokenKind {
    Identifier,
    IntegerLiteral,
    CharLiteral,
    StringLiteral,

    KwArray,
    KwBoolean,
    KwChar,
    KwElse,
    KwFalse,
    KwFor,
    KwFunction,
    KwIf,
    KwInteger,
    KwPrint,
    KwReturn,
    KwString,
    KwTrue,
    KwVoid,
    KwWhile,

    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    Caret,
    Increment,
    Decrement,
    Not,
    And,
    Or,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,
    Equal,
    NotEqual,
    Assign,

    LeftParen,
    RightParen,
    LeftBracket,
    RightBracket,
    LeftBrace,
    RightBrace,
    Comma,
    Semicolon,
    Colon,

    LineComment,
    BlockComment,

    Invalid,
    EndOfFile
};

enum class TokenCategory {
    Keyword,
    Identifier,
    IntegerLiteral,
    BooleanLiteral,
    CharLiteral,
    StringLiteral,
    Operator,
    Delimiter,
    Comment,
    Invalid,
    EndOfFile
};

struct Token {
    TokenKind kind = TokenKind::EndOfFile;
    std::string lexeme;
    SourceLocation location;
    std::int64_t integerValue = 0;
    std::string textValue;
    bool hasError = false;

    std::size_t endOffset() const { return location.offset + lexeme.size(); }
    bool is(TokenKind expected) const { return kind == expected; }
};

inline constexpr std::size_t maxIdentifierLength = 256;
inline constexpr std::size_t maxStringLength = 256;

TokenCategory tokenCategory(TokenKind kind);
std::string_view tokenKindName(TokenKind kind);
std::string_view tokenSpelling(TokenKind kind);
std::optional<TokenKind> keywordKind(std::string_view text);
bool isComment(TokenKind kind);

std::string printableText(std::string_view text);
std::string describeToken(const Token& token);
std::string tokenForMessage(const Token& token);
std::string describeTokenStream(const std::vector<Token>& tokens);

}
