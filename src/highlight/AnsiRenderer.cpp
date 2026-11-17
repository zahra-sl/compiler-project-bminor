#include "highlight/AnsiRenderer.h"

#include <algorithm>

namespace bminor {

namespace {

void appendStyled(std::string& output, std::string_view text, const std::string& style) {
    if (style.empty()) {
        output += text;
        return;
    }
    output += style;
    for (char character : text) {
        if (character == '\n') {
            output += ansiReset;
            output += '\n';
            output += style;
        } else {
            output += character;
        }
    }
    output += ansiReset;
}

}

std::string ansiStyleFor(const ClassifiedToken& token) {
    if (token.hasError) {
        return "\x1b[4;31m";
    }
    switch (token.category) {
    case HighlightCategory::Keyword:
        return "\x1b[1;34m";
    case HighlightCategory::TypeName:
        return "\x1b[36m";
    case HighlightCategory::FunctionName:
        return token.isDeclaration ? "\x1b[1;33m" : "\x1b[33m";
    case HighlightCategory::Variable:
        return token.isDeclaration ? "\x1b[1m" : "";
    case HighlightCategory::IntegerLiteral:
    case HighlightCategory::BooleanLiteral:
        return "\x1b[38;5;208m";
    case HighlightCategory::StringLiteral:
    case HighlightCategory::CharLiteral:
        return "\x1b[38;5;114m";
    case HighlightCategory::Operator:
        return "\x1b[38;5;250m";
    case HighlightCategory::Punctuation:
        return "\x1b[38;5;246m";
    case HighlightCategory::Comment:
        return "\x1b[2;3;37m";
    case HighlightCategory::Invalid:
        return "\x1b[4;31m";
    case HighlightCategory::Plain:
        return "";
    }
    return "";
}

std::string renderAnsi(const std::string& source, const std::vector<ClassifiedToken>& tokens) {
    std::string output;
    output.reserve(source.size() * 2);
    std::size_t position = 0;
    for (const ClassifiedToken& token : tokens) {
        if (token.offset < position || token.offset > source.size()) {
            continue;
        }
        output.append(source, position, token.offset - position);
        const std::size_t length = std::min(token.length, source.size() - token.offset);
        appendStyled(output, std::string_view(source).substr(token.offset, length), ansiStyleFor(token));
        position = token.offset + length;
    }
    output.append(source, position, std::string::npos);
    return output;
}

}
