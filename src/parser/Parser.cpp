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

std::unique_ptr<Program> Parser::parseProgram() {
    SourceLocation location = current().location;
    std::vector<DeclPtr> declarations;
    try {
        while (!atEnd()) {
            declarations.push_back(parseDeclaration(Scope::Global));
        }
    } catch (const ParseError&) {
    }
    return std::make_unique<Program>(std::move(location), std::move(declarations));
}

DeclPtr Parser::parseDeclaration(Scope scope) {
    if (!check(TokenKind::Identifier)) {
        failAt(current(), "expected a declaration such as 'name: type;', got " + tokenForMessage(current()));
    }
    const Token& nameToken = advance();
    const std::string name = nameToken.lexeme;
    const SourceLocation nameLocation = nameToken.location;
    expect(TokenKind::Colon, "after the name '" + name + "'");

    if (check(TokenKind::KwFunction)) {
        if (scope == Scope::Local) {
            reportAt(current(), "function '" + name +
                                    "' cannot be declared inside another function, functions are only allowed at global scope");
        }
        std::shared_ptr<FunctionType> type = parseFunctionType();
        if (match(TokenKind::Semicolon)) {
            return std::make_unique<FuncDecl>(nameLocation, name, std::move(type), nullptr);
        }
        if (!match(TokenKind::Assign)) {
            failAt(current(), "expected ';' or '=' after the type of function '" + name + "', got " +
                                  tokenForMessage(current()));
        }
        std::unique_ptr<BlockStmt> body = parseBlock("the body of function '" + name + "'");
        return std::make_unique<FuncDecl>(nameLocation, name, std::move(type), std::move(body));
    }

    TypePtr type = parseValueType();
    ExprPtr initializer;
    if (match(TokenKind::Assign)) {
        initializer = parseInitializer();
    }
    expect(TokenKind::Semicolon, "after the declaration of '" + name + "'");
    return std::make_unique<VarDecl>(nameLocation, name, std::move(type), std::move(initializer));
}

TypePtr Parser::parseType() {
    if (check(TokenKind::KwFunction)) {
        return parseFunctionType();
    }
    return parseValueType();
}

TypePtr Parser::parseValueType() {
    NestingGuard guard(*this);
    const Token& token = current();
    switch (token.kind) {
    case TokenKind::KwInteger:
        advance();
        return std::make_shared<PrimitiveType>(token.location, PrimitiveKind::Integer);
    case TokenKind::KwBoolean:
        advance();
        return std::make_shared<PrimitiveType>(token.location, PrimitiveKind::Boolean);
    case TokenKind::KwChar:
        advance();
        return std::make_shared<PrimitiveType>(token.location, PrimitiveKind::Char);
    case TokenKind::KwString:
        advance();
        return std::make_shared<PrimitiveType>(token.location, PrimitiveKind::String);
    case TokenKind::KwVoid:
        advance();
        return std::make_shared<PrimitiveType>(token.location, PrimitiveKind::Void);
    case TokenKind::KwArray: {
        advance();
        expect(TokenKind::LeftBracket, "after 'array'");
        ExprPtr size;
        if (!check(TokenKind::RightBracket)) {
            size = parseExpression();
        }
        expect(TokenKind::RightBracket, "to close the array size");
        TypePtr element = parseType();
        return std::make_shared<ArrayType>(token.location, std::move(size), std::move(element));
    }
    default:
        failAt(token, "expected a type such as 'integer' or 'array [5] integer', got " + tokenForMessage(token));
    }
}

std::shared_ptr<FunctionType> Parser::parseFunctionType() {
    NestingGuard guard(*this);
    const SourceLocation location = expect(TokenKind::KwFunction, "").location;
    TypePtr returnType = parseType();
    expect(TokenKind::LeftParen, "to start the parameter list");
    std::vector<std::unique_ptr<Param>> params;
    if (!check(TokenKind::RightParen)) {
        do {
            params.push_back(parseParameter());
        } while (match(TokenKind::Comma));
    }
    expect(TokenKind::RightParen, "to close the parameter list");
    return std::make_shared<FunctionType>(location, std::move(returnType), std::move(params));
}

std::unique_ptr<Param> Parser::parseParameter() {
    if (!check(TokenKind::Identifier)) {
        failAt(current(), "expected a parameter such as 'x: integer', got " + tokenForMessage(current()));
    }
    const Token& nameToken = advance();
    const std::string name = nameToken.lexeme;
    const SourceLocation location = nameToken.location;
    expect(TokenKind::Colon, "after the parameter name '" + name + "'");
    TypePtr type = parseType();
    return std::make_unique<Param>(location, name, std::move(type));
}

ExprPtr Parser::parseInitializer() {
    if (check(TokenKind::LeftBrace)) {
        return parseInitializerList();
    }
    return parseExpression();
}

ExprPtr Parser::parseInitializerList() {
    NestingGuard guard(*this);
    const SourceLocation location = advance().location;
    std::vector<ExprPtr> elements;
    if (!check(TokenKind::RightBrace)) {
        do {
            elements.push_back(parseInitializer());
        } while (match(TokenKind::Comma));
    }
    expect(TokenKind::RightBrace, "to close the initializer list that starts at " + location.lineColumn());
    return std::make_unique<InitializerList>(location, std::move(elements));
}

std::unique_ptr<BlockStmt> Parser::parseBlock(const std::string& purpose) {
    const SourceLocation location = expect(TokenKind::LeftBrace, "to start " + purpose).location;
    std::vector<StmtPtr> statements;
    while (!check(TokenKind::RightBrace) && !atEnd()) {
        statements.push_back(parseStatement());
    }
    expect(TokenKind::RightBrace, "to close " + purpose + " that starts at " + location.lineColumn());
    return std::make_unique<BlockStmt>(location, std::move(statements));
}

StmtPtr Parser::parseStatement() {
    NestingGuard guard(*this);
    if (check(TokenKind::Identifier) && peek(1).kind == TokenKind::Colon) {
        const SourceLocation location = current().location;
        DeclPtr declaration = parseDeclaration(Scope::Local);
        return std::make_unique<DeclStmt>(location, std::move(declaration));
    }
    switch (current().kind) {
    case TokenKind::LeftBrace:
        return parseBlock("the block");
    case TokenKind::KwIf:
        return parseIfStatement();
    case TokenKind::KwFor:
        return parseForStatement();
    case TokenKind::KwWhile:
        return parseWhileAsError();
    case TokenKind::KwPrint:
        return parsePrintStatement();
    case TokenKind::KwReturn:
        return parseReturnStatement();
    case TokenKind::KwElse:
        failAt(current(), "'else' without a matching 'if'");
    default:
        return parseExpressionStatement();
    }
}

StmtPtr Parser::parseIfStatement() {
    const SourceLocation location = advance().location;
    expect(TokenKind::LeftParen, "after 'if'");
    ExprPtr condition = parseExpression();
    expect(TokenKind::RightParen, "after the if condition");
    StmtPtr thenBranch = parseStatement();
    StmtPtr elseBranch;
    if (match(TokenKind::KwElse)) {
        elseBranch = parseStatement();
    }
    return std::make_unique<IfStmt>(location, std::move(condition), std::move(thenBranch), std::move(elseBranch));
}

StmtPtr Parser::parseForStatement() {
    const SourceLocation location = advance().location;
    expect(TokenKind::LeftParen, "after 'for'");
    ExprPtr init;
    if (!check(TokenKind::Semicolon)) {
        init = parseExpression();
    }
    expect(TokenKind::Semicolon, "after the for initializer");
    ExprPtr condition;
    if (!check(TokenKind::Semicolon)) {
        condition = parseExpression();
    }
    expect(TokenKind::Semicolon, "after the for condition");
    ExprPtr step;
    if (!check(TokenKind::RightParen)) {
        step = parseExpression();
    }
    expect(TokenKind::RightParen, "to close the for header");
    StmtPtr body = parseStatement();
    return std::make_unique<ForStmt>(location, std::move(init), std::move(condition), std::move(step), std::move(body));
}

StmtPtr Parser::parseWhileAsError() {
    const Token& keyword = advance();
    const SourceLocation location = keyword.location;
    reportAt(keyword, "B-Minor has no while statement, write the loop as 'for ( ; condition ; )' instead");
    expect(TokenKind::LeftParen, "after 'while'");
    ExprPtr condition = parseExpression();
    expect(TokenKind::RightParen, "after the while condition");
    StmtPtr body = parseStatement();
    return std::make_unique<ForStmt>(location, nullptr, std::move(condition), nullptr, std::move(body));
}

StmtPtr Parser::parsePrintStatement() {
    const SourceLocation location = advance().location;
    std::vector<ExprPtr> values = parseExpressionList(TokenKind::Semicolon);
    expect(TokenKind::Semicolon, "after the print statement");
    return std::make_unique<PrintStmt>(location, std::move(values));
}

StmtPtr Parser::parseReturnStatement() {
    const SourceLocation location = advance().location;
    ExprPtr value;
    if (!check(TokenKind::Semicolon)) {
        value = parseExpression();
    }
    expect(TokenKind::Semicolon, "after the return statement");
    return std::make_unique<ReturnStmt>(location, std::move(value));
}

StmtPtr Parser::parseExpressionStatement() {
    ExprPtr expression = parseExpression();
    const SourceLocation location = expression->location;
    expect(TokenKind::Semicolon, "after the expression");
    return std::make_unique<ExprStmt>(location, std::move(expression));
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
