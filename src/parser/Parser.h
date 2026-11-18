#pragma once

#include "ast/Ast.h"
#include "common/Diagnostics.h"
#include "lexer/Token.h"

#include <cstddef>
#include <initializer_list>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace bminor {

inline constexpr int maxNestingDepth = 1000;

class Parser {
public:
    Parser(const std::vector<Token>& tokens, Diagnostics& diagnostics);

    std::unique_ptr<Program> parseProgram();
    ExprPtr parseStandaloneExpression();

private:
    enum class Scope {
        Global,
        Local
    };
    class NestingGuard {
    public:
        explicit NestingGuard(Parser& parser);
        ~NestingGuard();
        NestingGuard(const NestingGuard&) = delete;
        NestingGuard& operator=(const NestingGuard&) = delete;

    private:
        Parser& parser_;
    };

    using BinaryOperatorTable = std::initializer_list<std::pair<TokenKind, BinaryOperator>>;
    using SubParser = ExprPtr (Parser::*)();

    const Token& peek(std::size_t ahead = 0) const;
    const Token& current() const { return peek(0); }
    const Token& previous() const;
    bool check(TokenKind kind) const { return current().kind == kind; }
    bool atEnd() const { return check(TokenKind::EndOfFile); }
    const Token& advance();
    bool match(TokenKind kind);
    const Token& expect(TokenKind kind, const std::string& context);
    bool canInsertMissing(TokenKind kind) const;
    bool startsStatement() const;

    void reportAt(const Token& token, const std::string& message);
    [[noreturn]] void failAt(const Token& token, const std::string& message);

    int unmatchedSince(std::size_t start, TokenKind open, TokenKind close) const;
    void synchronizeDeclaration(std::size_t declarationStart);
    void synchronizeStatement(std::size_t statementStart);

    DeclPtr parseDeclaration(Scope scope);
    TypePtr parseType();
    TypePtr parseValueType();
    std::shared_ptr<FunctionType> parseFunctionType();
    std::unique_ptr<Param> parseParameter();
    ExprPtr parseInitializer();
    ExprPtr parseInitializerList();

    std::unique_ptr<BlockStmt> parseBlock(const std::string& purpose);
    StmtPtr parseStatement();
    StmtPtr parseIfStatement();
    StmtPtr parseForStatement();
    StmtPtr parseWhileAsError();
    StmtPtr parsePrintStatement();
    StmtPtr parseReturnStatement();
    StmtPtr parseExpressionStatement();

    ExprPtr parseExpression();
    ExprPtr parseAssignment();
    ExprPtr parseLeftAssociative(SubParser operand, BinaryOperatorTable operators);
    ExprPtr parseLogicalOr();
    ExprPtr parseLogicalAnd();
    ExprPtr parseEquality();
    ExprPtr parseRelational();
    ExprPtr parseAdditive();
    ExprPtr parseMultiplicative();
    ExprPtr parsePower();
    ExprPtr parseUnary();
    ExprPtr parsePostfix();
    ExprPtr parseSubscript();
    ExprPtr parsePrimary();
    std::vector<ExprPtr> parseExpressionList(TokenKind terminator);

    std::vector<Token> tokens_;
    std::vector<bool> followsDroppedToken_;
    std::size_t position_ = 0;
    Diagnostics& diagnostics_;
    int nestingDepth_ = 0;
    std::size_t lastErrorOffset_ = static_cast<std::size_t>(-1);
};

}
