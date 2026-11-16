#include "highlight/SemanticClassifier.h"

#include <unordered_map>
#include <utility>

namespace bminor {

namespace {

struct IdentifierRole {
    HighlightCategory category;
    bool isDeclaration;
};

class IdentifierRoleCollector final : public RecursiveAstVisitor {
public:
    using RecursiveAstVisitor::visit;

    void visit(const FuncDecl& node) override {
        record(node.location, HighlightCategory::FunctionName, true);
        RecursiveAstVisitor::visit(node);
    }

    void visit(const VarDecl& node) override {
        record(node.location, HighlightCategory::Variable, true);
        RecursiveAstVisitor::visit(node);
    }

    void visit(const Param& node) override {
        record(node.location, HighlightCategory::Variable, true);
        RecursiveAstVisitor::visit(node);
    }

    void visit(const CallExpr& node) override {
        record(node.location, HighlightCategory::FunctionName, false);
        RecursiveAstVisitor::visit(node);
    }

    void visit(const Identifier& node) override {
        record(node.location, HighlightCategory::Variable, false);
    }

    const std::unordered_map<std::size_t, IdentifierRole>& roles() const { return roles_; }

private:
    void record(const SourceLocation& location, HighlightCategory category, bool isDeclaration) {
        roles_[location.offset] = IdentifierRole{category, isDeclaration};
    }

    std::unordered_map<std::size_t, IdentifierRole> roles_;
};

}

std::string_view highlightCategoryName(HighlightCategory category) {
    switch (category) {
    case HighlightCategory::Plain:
        return "ident";
    case HighlightCategory::Keyword:
        return "kw";
    case HighlightCategory::TypeName:
        return "type";
    case HighlightCategory::Variable:
        return "var";
    case HighlightCategory::FunctionName:
        return "fn";
    case HighlightCategory::IntegerLiteral:
        return "num";
    case HighlightCategory::StringLiteral:
        return "str";
    case HighlightCategory::CharLiteral:
        return "chr";
    case HighlightCategory::BooleanLiteral:
        return "bool";
    case HighlightCategory::Operator:
        return "op";
    case HighlightCategory::Punctuation:
        return "punc";
    case HighlightCategory::Comment:
        return "com";
    case HighlightCategory::Invalid:
        return "invalid";
    }
    return "ident";
}

bool isLiteralCategory(HighlightCategory category) {
    return category == HighlightCategory::IntegerLiteral || category == HighlightCategory::StringLiteral ||
           category == HighlightCategory::CharLiteral || category == HighlightCategory::BooleanLiteral;
}

HighlightCategory baseCategory(TokenKind kind) {
    switch (kind) {
    case TokenKind::KwInteger:
    case TokenKind::KwBoolean:
    case TokenKind::KwChar:
    case TokenKind::KwString:
    case TokenKind::KwVoid:
        return HighlightCategory::TypeName;
    default:
        break;
    }
    switch (tokenCategory(kind)) {
    case TokenCategory::Keyword:
        return HighlightCategory::Keyword;
    case TokenCategory::Identifier:
        return HighlightCategory::Plain;
    case TokenCategory::IntegerLiteral:
        return HighlightCategory::IntegerLiteral;
    case TokenCategory::BooleanLiteral:
        return HighlightCategory::BooleanLiteral;
    case TokenCategory::CharLiteral:
        return HighlightCategory::CharLiteral;
    case TokenCategory::StringLiteral:
        return HighlightCategory::StringLiteral;
    case TokenCategory::Operator:
        return HighlightCategory::Operator;
    case TokenCategory::Delimiter:
        return HighlightCategory::Punctuation;
    case TokenCategory::Comment:
        return HighlightCategory::Comment;
    case TokenCategory::Invalid:
    case TokenCategory::EndOfFile:
        return HighlightCategory::Invalid;
    }
    return HighlightCategory::Plain;
}

std::vector<ClassifiedToken> classifyTokens(const std::vector<Token>& tokens, const Program& program,
                                            const Diagnostics& diagnostics) {
    IdentifierRoleCollector collector;
    program.accept(collector);

    std::unordered_map<std::size_t, std::string> errorMessages;
    for (const Diagnostic& diagnostic : diagnostics.sorted()) {
        std::string& message = errorMessages[diagnostic.location.offset];
        if (!message.empty()) {
            message += "\n";
        }
        message += formatDiagnostic(diagnostic);
    }

    std::vector<ClassifiedToken> result;
    result.reserve(tokens.size());
    for (const Token& token : tokens) {
        if (token.kind == TokenKind::EndOfFile) {
            continue;
        }
        ClassifiedToken classified;
        classified.offset = token.location.offset;
        classified.length = token.lexeme.size();
        classified.location = token.location;
        classified.lexeme = token.lexeme;
        classified.category = baseCategory(token.kind);
        if (token.kind == TokenKind::Identifier) {
            const auto role = collector.roles().find(token.location.offset);
            if (role != collector.roles().end()) {
                classified.category = role->second.category;
                classified.isDeclaration = role->second.isDeclaration;
            }
        }
        const auto error = errorMessages.find(token.location.offset);
        if (error != errorMessages.end()) {
            classified.hasError = true;
            classified.errorMessage = error->second;
        } else if (token.hasError || token.kind == TokenKind::Invalid) {
            classified.hasError = true;
        }
        result.push_back(std::move(classified));
    }
    return result;
}

}
