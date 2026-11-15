#include "lexer/Token.h"

#include <array>

namespace bminor {

namespace {

struct KeywordEntry {
    std::string_view text;
    TokenKind kind;
};

constexpr std::array<KeywordEntry, 15> keywordTable{{
    {"array", TokenKind::KwArray},
    {"boolean", TokenKind::KwBoolean},
    {"char", TokenKind::KwChar},
    {"else", TokenKind::KwElse},
    {"false", TokenKind::KwFalse},
    {"for", TokenKind::KwFor},
    {"function", TokenKind::KwFunction},
    {"if", TokenKind::KwIf},
    {"integer", TokenKind::KwInteger},
    {"print", TokenKind::KwPrint},
    {"return", TokenKind::KwReturn},
    {"string", TokenKind::KwString},
    {"true", TokenKind::KwTrue},
    {"void", TokenKind::KwVoid},
    {"while", TokenKind::KwWhile},
}};

std::string hexByte(unsigned char byte) {
    static const char digits[] = "0123456789ABCDEF";
    std::string text = "\\x";
    text += digits[byte >> 4];
    text += digits[byte & 0x0F];
    return text;
}

}

TokenCategory tokenCategory(TokenKind kind) {
    switch (kind) {
    case TokenKind::Identifier:
        return TokenCategory::Identifier;
    case TokenKind::IntegerLiteral:
        return TokenCategory::IntegerLiteral;
    case TokenKind::CharLiteral:
        return TokenCategory::CharLiteral;
    case TokenKind::StringLiteral:
        return TokenCategory::StringLiteral;
    case TokenKind::KwTrue:
    case TokenKind::KwFalse:
        return TokenCategory::BooleanLiteral;
    case TokenKind::KwArray:
    case TokenKind::KwBoolean:
    case TokenKind::KwChar:
    case TokenKind::KwElse:
    case TokenKind::KwFor:
    case TokenKind::KwFunction:
    case TokenKind::KwIf:
    case TokenKind::KwInteger:
    case TokenKind::KwPrint:
    case TokenKind::KwReturn:
    case TokenKind::KwString:
    case TokenKind::KwVoid:
    case TokenKind::KwWhile:
        return TokenCategory::Keyword;
    case TokenKind::Plus:
    case TokenKind::Minus:
    case TokenKind::Star:
    case TokenKind::Slash:
    case TokenKind::Percent:
    case TokenKind::Caret:
    case TokenKind::Increment:
    case TokenKind::Decrement:
    case TokenKind::Not:
    case TokenKind::And:
    case TokenKind::Or:
    case TokenKind::Less:
    case TokenKind::LessEqual:
    case TokenKind::Greater:
    case TokenKind::GreaterEqual:
    case TokenKind::Equal:
    case TokenKind::NotEqual:
    case TokenKind::Assign:
        return TokenCategory::Operator;
    case TokenKind::LeftParen:
    case TokenKind::RightParen:
    case TokenKind::LeftBracket:
    case TokenKind::RightBracket:
    case TokenKind::LeftBrace:
    case TokenKind::RightBrace:
    case TokenKind::Comma:
    case TokenKind::Semicolon:
    case TokenKind::Colon:
        return TokenCategory::Delimiter;
    case TokenKind::LineComment:
    case TokenKind::BlockComment:
        return TokenCategory::Comment;
    case TokenKind::Invalid:
        return TokenCategory::Invalid;
    case TokenKind::EndOfFile:
        return TokenCategory::EndOfFile;
    }
    return TokenCategory::Invalid;
}

std::string_view tokenKindName(TokenKind kind) {
    switch (kind) {
    case TokenKind::Identifier:
        return "IDENT";
    case TokenKind::IntegerLiteral:
        return "INT";
    case TokenKind::CharLiteral:
        return "CHAR";
    case TokenKind::StringLiteral:
        return "STRING";
    case TokenKind::Assign:
        return "ASSIGN";
    case TokenKind::LeftParen:
        return "LPAREN";
    case TokenKind::RightParen:
        return "RPAREN";
    case TokenKind::LeftBracket:
        return "LBRACKET";
    case TokenKind::RightBracket:
        return "RBRACKET";
    case TokenKind::LeftBrace:
        return "LBRACE";
    case TokenKind::RightBrace:
        return "RBRACE";
    case TokenKind::Comma:
        return "COMMA";
    case TokenKind::Semicolon:
        return "SEMI";
    case TokenKind::Colon:
        return "COLON";
    case TokenKind::LineComment:
    case TokenKind::BlockComment:
        return "COMMENT";
    case TokenKind::Invalid:
        return "INVALID";
    case TokenKind::EndOfFile:
        return "EOF";
    default:
        break;
    }
    switch (tokenCategory(kind)) {
    case TokenCategory::Keyword:
        return "KW";
    case TokenCategory::BooleanLiteral:
        return "BOOL";
    case TokenCategory::Operator:
        return "OP";
    default:
        return "TOKEN";
    }
}

std::string_view tokenSpelling(TokenKind kind) {
    for (const KeywordEntry& entry : keywordTable) {
        if (entry.kind == kind) {
            return entry.text;
        }
    }
    switch (kind) {
    case TokenKind::Plus:
        return "+";
    case TokenKind::Minus:
        return "-";
    case TokenKind::Star:
        return "*";
    case TokenKind::Slash:
        return "/";
    case TokenKind::Percent:
        return "%";
    case TokenKind::Caret:
        return "^";
    case TokenKind::Increment:
        return "++";
    case TokenKind::Decrement:
        return "--";
    case TokenKind::Not:
        return "!";
    case TokenKind::And:
        return "&&";
    case TokenKind::Or:
        return "||";
    case TokenKind::Less:
        return "<";
    case TokenKind::LessEqual:
        return "<=";
    case TokenKind::Greater:
        return ">";
    case TokenKind::GreaterEqual:
        return ">=";
    case TokenKind::Equal:
        return "==";
    case TokenKind::NotEqual:
        return "!=";
    case TokenKind::Assign:
        return "=";
    case TokenKind::LeftParen:
        return "(";
    case TokenKind::RightParen:
        return ")";
    case TokenKind::LeftBracket:
        return "[";
    case TokenKind::RightBracket:
        return "]";
    case TokenKind::LeftBrace:
        return "{";
    case TokenKind::RightBrace:
        return "}";
    case TokenKind::Comma:
        return ",";
    case TokenKind::Semicolon:
        return ";";
    case TokenKind::Colon:
        return ":";
    default:
        return {};
    }
}

std::optional<TokenKind> keywordKind(std::string_view text) {
    for (const KeywordEntry& entry : keywordTable) {
        if (entry.text == text) {
            return entry.kind;
        }
    }
    return std::nullopt;
}

bool isComment(TokenKind kind) {
    return kind == TokenKind::LineComment || kind == TokenKind::BlockComment;
}

std::string printableText(std::string_view text) {
    std::string result;
    result.reserve(text.size());
    for (char character : text) {
        const unsigned char byte = static_cast<unsigned char>(character);
        if (byte == '\n') {
            result += "\\n";
        } else if (byte == '\t') {
            result += "\\t";
        } else if (byte == '\r') {
            result += "\\r";
        } else if (byte < 0x20 || byte == 0x7F) {
            result += hexByte(byte);
        } else {
            result += character;
        }
    }
    return result;
}

std::string describeToken(const Token& token) {
    const std::string name(tokenKindName(token.kind));
    switch (tokenCategory(token.kind)) {
    case TokenCategory::Delimiter:
    case TokenCategory::EndOfFile:
        return name;
    case TokenCategory::Operator:
        if (token.kind == TokenKind::Assign) {
            return name;
        }
        break;
    case TokenCategory::Invalid:
        return name + "('" + printableText(token.lexeme) + "')";
    default:
        break;
    }
    return name + "(" + printableText(token.lexeme) + ")";
}

std::string tokenForMessage(const Token& token) {
    switch (tokenCategory(token.kind)) {
    case TokenCategory::EndOfFile:
        return "end of file";
    case TokenCategory::Identifier:
        return "identifier '" + token.lexeme + "'";
    case TokenCategory::IntegerLiteral:
        return "integer literal " + token.lexeme;
    case TokenCategory::StringLiteral:
        return "string literal " + printableText(token.lexeme);
    case TokenCategory::CharLiteral:
        return "character literal " + printableText(token.lexeme);
    case TokenCategory::Keyword:
        return "keyword '" + token.lexeme + "'";
    case TokenCategory::Comment:
        return "comment";
    case TokenCategory::Invalid:
        return "invalid token '" + printableText(token.lexeme) + "'";
    default:
        return "'" + token.lexeme + "'";
    }
}

std::string describeTokenStream(const std::vector<Token>& tokens) {
    std::string result;
    for (const Token& token : tokens) {
        if (!result.empty()) {
            result += ' ';
        }
        result += describeToken(token);
    }
    return result;
}

}
