#include "parser/Parser.h"

#include <algorithm>
#include <memory>

namespace bminor {

namespace {

struct ParseError {
};

bool isAssignable(const Expr& expression) {
    return expression.kind == NodeKind::Identifier || expression.kind == NodeKind::IndexExpr;
}

std::string quoted(TokenKind kind) {
    return "'" + std::string(tokenSpelling(kind)) + "'";
}

}

Parser::NestingGuard::NestingGuard(Parser& parser) : parser_(parser) {
    if (++parser_.nestingDepth_ > maxNestingDepth) {
        --parser_.nestingDepth_;
        parser_.failAt(parser_.current(), "code is nested too deeply, the limit is " + std::to_string(maxNestingDepth) +
                                              " levels");
    }
}

Parser::NestingGuard::~NestingGuard() {
    --parser_.nestingDepth_;
}

Parser::Parser(const std::vector<Token>& tokens, Diagnostics& diagnostics) : diagnostics_(diagnostics) {
    for (const Token& token : tokens) {
        if (isComment(token.kind) || token.kind == TokenKind::Invalid || token.kind == TokenKind::EndOfFile) {
            continue;
        }
        tokens_.push_back(token);
    }
    Token endOfFile;
    endOfFile.kind = TokenKind::EndOfFile;
    if (!tokens.empty() && tokens.back().kind == TokenKind::EndOfFile) {
        endOfFile = tokens.back();
    }
    tokens_.push_back(endOfFile);
}

const Token& Parser::peek(std::size_t ahead) const {
    const std::size_t index = position_ + ahead;
    return index < tokens_.size() ? tokens_[index] : tokens_.back();
}

const Token& Parser::advance() {
    const Token& token = tokens_[position_];
    if (position_ + 1 < tokens_.size()) {
        ++position_;
    }
    return token;
}

bool Parser::match(TokenKind kind) {
    if (!check(kind)) {
        return false;
    }
    advance();
    return true;
}

const Token& Parser::expect(TokenKind kind, const std::string& context) {
    if (check(kind)) {
        return advance();
    }
    std::string message = "expected " + quoted(kind);
    if (!context.empty()) {
        message += " " + context;
    }
    failAt(current(), message + ", got " + tokenForMessage(current()));
}

void Parser::reportAt(const Token& token, const std::string& message) {
    if (token.location.offset == lastErrorOffset_) {
        return;
    }
    lastErrorOffset_ = token.location.offset;
    diagnostics_.report(DiagnosticKind::Syntax, token.location, message);
}

void Parser::failAt(const Token& token, const std::string& message) {
    reportAt(token, message);
    throw ParseError{};
}

ExprPtr Parser::parseStandaloneExpression() {
    try {
        ExprPtr expression = parseExpression();
        if (!atEnd()) {
            failAt(current(), "unexpected " + tokenForMessage(current()) + " after expression");
        }
        return expression;
    } catch (const ParseError&) {
        return nullptr;
    }
}

ExprPtr Parser::parseExpression() {
    return parseAssignment();
}

ExprPtr Parser::parseAssignment() {
    NestingGuard guard(*this);
    ExprPtr target = parseLogicalOr();
    if (!check(TokenKind::Assign)) {
        return target;
    }
    const Token& assign = advance();
    if (!isAssignable(*target)) {
        reportAt(assign, "the left side of '=' must be a variable or an array element");
    }
    ExprPtr value = parseAssignment();
    SourceLocation location = target->location;
    return std::make_unique<AssignExpr>(std::move(location), assign.location, std::move(target), std::move(value));
}

ExprPtr Parser::parseLeftAssociative(SubParser operand, BinaryOperatorTable operators) {
    ExprPtr left = (this->*operand)();
    while (true) {
        const Token& token = current();
        const auto found = std::find_if(operators.begin(), operators.end(),
                                        [&token](const auto& entry) { return entry.first == token.kind; });
        if (found == operators.end()) {
            return left;
        }
        advance();
        ExprPtr right = (this->*operand)();
        SourceLocation location = left->location;
        left = std::make_unique<BinaryExpr>(std::move(location), found->second, token.location, std::move(left),
                                            std::move(right));
    }
}

ExprPtr Parser::parseLogicalOr() {
    return parseLeftAssociative(&Parser::parseLogicalAnd, {{TokenKind::Or, BinaryOperator::Or}});
}

ExprPtr Parser::parseLogicalAnd() {
    return parseLeftAssociative(&Parser::parseEquality, {{TokenKind::And, BinaryOperator::And}});
}

ExprPtr Parser::parseEquality() {
    return parseLeftAssociative(&Parser::parseRelational, {{TokenKind::Equal, BinaryOperator::Equal},
                                                           {TokenKind::NotEqual, BinaryOperator::NotEqual}});
}

ExprPtr Parser::parseRelational() {
    return parseLeftAssociative(&Parser::parseAdditive, {{TokenKind::Less, BinaryOperator::Less},
                                                         {TokenKind::LessEqual, BinaryOperator::LessEqual},
                                                         {TokenKind::Greater, BinaryOperator::Greater},
                                                         {TokenKind::GreaterEqual, BinaryOperator::GreaterEqual}});
}

ExprPtr Parser::parseAdditive() {
    return parseLeftAssociative(&Parser::parseMultiplicative, {{TokenKind::Plus, BinaryOperator::Add},
                                                               {TokenKind::Minus, BinaryOperator::Subtract}});
}

ExprPtr Parser::parseMultiplicative() {
    return parseLeftAssociative(&Parser::parsePower, {{TokenKind::Star, BinaryOperator::Multiply},
                                                      {TokenKind::Slash, BinaryOperator::Divide},
                                                      {TokenKind::Percent, BinaryOperator::Modulo}});
}

ExprPtr Parser::parsePower() {
    NestingGuard guard(*this);
    ExprPtr base = parseUnary();
    if (!check(TokenKind::Caret)) {
        return base;
    }
    const Token& caret = advance();
    ExprPtr exponent = parsePower();
    SourceLocation location = base->location;
    return std::make_unique<BinaryExpr>(std::move(location), BinaryOperator::Power, caret.location, std::move(base),
                                        std::move(exponent));
}

ExprPtr Parser::parseUnary() {
    NestingGuard guard(*this);
    if (check(TokenKind::Minus) || check(TokenKind::Not)) {
        const Token& op = advance();
        const UnaryOperator unaryOperator = op.kind == TokenKind::Minus ? UnaryOperator::Negate : UnaryOperator::Not;
        ExprPtr operand = parseUnary();
        return std::make_unique<UnaryExpr>(op.location, unaryOperator, std::move(operand));
    }
    return parsePostfix();
}

ExprPtr Parser::parsePostfix() {
    ExprPtr operand = parseSubscript();
    while (check(TokenKind::Increment) || check(TokenKind::Decrement)) {
        const Token& op = advance();
        const PostfixOperator postfixOperator =
            op.kind == TokenKind::Increment ? PostfixOperator::Increment : PostfixOperator::Decrement;
        SourceLocation location = operand->location;
        operand = std::make_unique<PostfixExpr>(std::move(location), postfixOperator, op.location, std::move(operand));
    }
    return operand;
}

ExprPtr Parser::parseSubscript() {
    ExprPtr array = parsePrimary();
    while (match(TokenKind::LeftBracket)) {
        ExprPtr index = parseExpression();
        expect(TokenKind::RightBracket, "to close the array index");
        SourceLocation location = array->location;
        array = std::make_unique<IndexExpr>(std::move(location), std::move(array), std::move(index));
    }
    return array;
}

ExprPtr Parser::parsePrimary() {
    const Token& token = current();
    switch (token.kind) {
    case TokenKind::Identifier: {
        advance();
        if (!match(TokenKind::LeftParen)) {
            return std::make_unique<Identifier>(token.location, token.lexeme);
        }
        std::vector<ExprPtr> arguments = parseExpressionList(TokenKind::RightParen);
        expect(TokenKind::RightParen, "to close the argument list of '" + token.lexeme + "'");
        return std::make_unique<CallExpr>(token.location, token.lexeme, std::move(arguments));
    }
    case TokenKind::IntegerLiteral:
        advance();
        return std::make_unique<IntLiteral>(token.location, token.integerValue, token.lexeme);
    case TokenKind::CharLiteral:
        advance();
        return std::make_unique<CharLiteral>(token.location, static_cast<char>(token.integerValue), token.lexeme);
    case TokenKind::StringLiteral:
        advance();
        return std::make_unique<StringLiteral>(token.location, token.textValue, token.lexeme);
    case TokenKind::KwTrue:
    case TokenKind::KwFalse:
        advance();
        return std::make_unique<BoolLiteral>(token.location, token.kind == TokenKind::KwTrue);
    case TokenKind::LeftParen: {
        advance();
        ExprPtr inner = parseExpression();
        expect(TokenKind::RightParen, "to close the parenthesized expression");
        return inner;
    }
    default:
        failAt(token, "expected expression, got " + tokenForMessage(token));
    }
}

std::vector<ExprPtr> Parser::parseExpressionList(TokenKind terminator) {
    std::vector<ExprPtr> expressions;
    if (check(terminator)) {
        return expressions;
    }
    do {
        expressions.push_back(parseExpression());
    } while (match(TokenKind::Comma));
    return expressions;
}

}
