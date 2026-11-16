#pragma once

#include "ast/Ast.h"
#include "common/Diagnostics.h"
#include "lexer/Token.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace bminor {

enum class HighlightCategory {
    Plain,
    Keyword,
    TypeName,
    Variable,
    FunctionName,
    IntegerLiteral,
    StringLiteral,
    CharLiteral,
    BooleanLiteral,
    Operator,
    Punctuation,
    Comment,
    Invalid
};

std::string_view highlightCategoryName(HighlightCategory category);
bool isLiteralCategory(HighlightCategory category);

struct ClassifiedToken {
    std::size_t offset = 0;
    std::size_t length = 0;
    SourceLocation location;
    std::string lexeme;
    HighlightCategory category = HighlightCategory::Plain;
    bool isDeclaration = false;
    bool hasError = false;
    std::string errorMessage;
};

HighlightCategory baseCategory(TokenKind kind);

std::vector<ClassifiedToken> classifyTokens(const std::vector<Token>& tokens, const Program& program,
                                            const Diagnostics& diagnostics);

}
