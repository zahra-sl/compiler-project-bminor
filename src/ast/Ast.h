#pragma once

#include "common/SourceLocation.h"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace bminor {

enum class NodeKind {
    Program,
    VarDecl,
    FuncDecl,
    Param,
    PrimitiveType,
    ArrayType,
    FunctionType,
    DeclStmt,
    ExprStmt,
    PrintStmt,
    ReturnStmt,
    IfStmt,
    ForStmt,
    BlockStmt,
    Identifier,
    IntLiteral,
    BoolLiteral,
    CharLiteral,
    StringLiteral,
    BinaryExpr,
    UnaryExpr,
    PostfixExpr,
    AssignExpr,
    CallExpr,
    IndexExpr,
    InitializerList
};

std::string_view nodeKindName(NodeKind kind);

class AstVisitor;
struct TypeNode;

struct Node {
    virtual ~Node() = default;
    virtual void accept(AstVisitor& visitor) const = 0;

    const NodeKind kind;
    SourceLocation location;
    std::shared_ptr<TypeNode> typeAnnotation;

protected:
    Node(NodeKind nodeKind, SourceLocation nodeLocation) : kind(nodeKind), location(std::move(nodeLocation)) {}
};

struct Expr : Node {
protected:
    using Node::Node;
};

struct Stmt : Node {
protected:
    using Node::Node;
};

struct Decl : Node {
    std::string name;

protected:
    Decl(NodeKind nodeKind, SourceLocation nodeLocation, std::string declName)
        : Node(nodeKind, std::move(nodeLocation)), name(std::move(declName)) {}
};

struct TypeNode : Node {
protected:
    using Node::Node;
};

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using DeclPtr = std::unique_ptr<Decl>;
using TypePtr = std::shared_ptr<TypeNode>;

enum class PrimitiveKind {
    Integer,
    Boolean,
    Char,
    String,
    Void
};

std::string_view primitiveKindName(PrimitiveKind kind);

struct PrimitiveType final : TypeNode {
    PrimitiveType(SourceLocation nodeLocation, PrimitiveKind primitiveKind)
        : TypeNode(NodeKind::PrimitiveType, std::move(nodeLocation)), primitive(primitiveKind) {}
    void accept(AstVisitor& visitor) const override;

    PrimitiveKind primitive;
};

struct ArrayType final : TypeNode {
    ArrayType(SourceLocation nodeLocation, ExprPtr arraySize, TypePtr elementType)
        : TypeNode(NodeKind::ArrayType, std::move(nodeLocation)), size(std::move(arraySize)),
          element(std::move(elementType)) {}
    void accept(AstVisitor& visitor) const override;

    ExprPtr size;
    TypePtr element;
};

struct Param final : Node {
    Param(SourceLocation nodeLocation, std::string paramName, TypePtr paramType)
        : Node(NodeKind::Param, std::move(nodeLocation)), name(std::move(paramName)), type(std::move(paramType)) {}
    void accept(AstVisitor& visitor) const override;

    std::string name;
    TypePtr type;
};

struct FunctionType final : TypeNode {
    FunctionType(SourceLocation nodeLocation, TypePtr functionReturnType, std::vector<std::unique_ptr<Param>> functionParams)
        : TypeNode(NodeKind::FunctionType, std::move(nodeLocation)), returnType(std::move(functionReturnType)),
          params(std::move(functionParams)) {}
    void accept(AstVisitor& visitor) const override;

    TypePtr returnType;
    std::vector<std::unique_ptr<Param>> params;
};

struct Identifier final : Expr {
    Identifier(SourceLocation nodeLocation, std::string identifierName)
        : Expr(NodeKind::Identifier, std::move(nodeLocation)), name(std::move(identifierName)) {}
    void accept(AstVisitor& visitor) const override;

    std::string name;
};

struct IntLiteral final : Expr {
    IntLiteral(SourceLocation nodeLocation, std::int64_t literalValue, std::string sourceText)
        : Expr(NodeKind::IntLiteral, std::move(nodeLocation)), value(literalValue), lexeme(std::move(sourceText)) {}
    void accept(AstVisitor& visitor) const override;

    std::int64_t value;
    std::string lexeme;
};

struct BoolLiteral final : Expr {
    BoolLiteral(SourceLocation nodeLocation, bool literalValue)
        : Expr(NodeKind::BoolLiteral, std::move(nodeLocation)), value(literalValue) {}
    void accept(AstVisitor& visitor) const override;

    bool value;
};

struct CharLiteral final : Expr {
    CharLiteral(SourceLocation nodeLocation, char literalValue, std::string sourceText)
        : Expr(NodeKind::CharLiteral, std::move(nodeLocation)), value(literalValue), lexeme(std::move(sourceText)) {}
    void accept(AstVisitor& visitor) const override;

    char value;
    std::string lexeme;
};

struct StringLiteral final : Expr {
    StringLiteral(SourceLocation nodeLocation, std::string literalValue, std::string sourceText)
        : Expr(NodeKind::StringLiteral, std::move(nodeLocation)), value(std::move(literalValue)),
          lexeme(std::move(sourceText)) {}
    void accept(AstVisitor& visitor) const override;

    std::string value;
    std::string lexeme;
};

enum class BinaryOperator {
    Add,
    Subtract,
    Multiply,
    Divide,
    Modulo,
    Power,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,
    Equal,
    NotEqual,
    And,
    Or
};

std::string_view binaryOperatorSpelling(BinaryOperator op);

struct BinaryExpr final : Expr {
    BinaryExpr(SourceLocation nodeLocation, BinaryOperator binaryOperator, SourceLocation operatorAt, ExprPtr leftOperand,
               ExprPtr rightOperand)
        : Expr(NodeKind::BinaryExpr, std::move(nodeLocation)), op(binaryOperator),
          operatorLocation(std::move(operatorAt)), left(std::move(leftOperand)), right(std::move(rightOperand)) {}
    void accept(AstVisitor& visitor) const override;

    BinaryOperator op;
    SourceLocation operatorLocation;
    ExprPtr left;
    ExprPtr right;
};

enum class UnaryOperator {
    Negate,
    Not
};

std::string_view unaryOperatorSpelling(UnaryOperator op);

struct UnaryExpr final : Expr {
    UnaryExpr(SourceLocation nodeLocation, UnaryOperator unaryOperator, ExprPtr operandExpr)
        : Expr(NodeKind::UnaryExpr, std::move(nodeLocation)), op(unaryOperator), operand(std::move(operandExpr)) {}
    void accept(AstVisitor& visitor) const override;

    UnaryOperator op;
    ExprPtr operand;
};

enum class PostfixOperator {
    Increment,
    Decrement
};

std::string_view postfixOperatorSpelling(PostfixOperator op);

struct PostfixExpr final : Expr {
    PostfixExpr(SourceLocation nodeLocation, PostfixOperator postfixOperator, SourceLocation operatorAt, ExprPtr operandExpr)
        : Expr(NodeKind::PostfixExpr, std::move(nodeLocation)), op(postfixOperator),
          operatorLocation(std::move(operatorAt)), operand(std::move(operandExpr)) {}
    void accept(AstVisitor& visitor) const override;

    PostfixOperator op;
    SourceLocation operatorLocation;
    ExprPtr operand;
};

struct AssignExpr final : Expr {
    AssignExpr(SourceLocation nodeLocation, SourceLocation operatorAt, ExprPtr targetExpr, ExprPtr valueExpr)
        : Expr(NodeKind::AssignExpr, std::move(nodeLocation)), operatorLocation(std::move(operatorAt)),
          target(std::move(targetExpr)), value(std::move(valueExpr)) {}
    void accept(AstVisitor& visitor) const override;

    SourceLocation operatorLocation;
    ExprPtr target;
    ExprPtr value;
};

struct CallExpr final : Expr {
    CallExpr(SourceLocation nodeLocation, std::string calleeName, std::vector<ExprPtr> callArguments)
        : Expr(NodeKind::CallExpr, std::move(nodeLocation)), callee(std::move(calleeName)),
          arguments(std::move(callArguments)) {}
    void accept(AstVisitor& visitor) const override;

    std::string callee;
    std::vector<ExprPtr> arguments;
};

struct IndexExpr final : Expr {
    IndexExpr(SourceLocation nodeLocation, ExprPtr arrayExpr, ExprPtr indexExpr)
        : Expr(NodeKind::IndexExpr, std::move(nodeLocation)), array(std::move(arrayExpr)), index(std::move(indexExpr)) {}
    void accept(AstVisitor& visitor) const override;

    ExprPtr array;
    ExprPtr index;
};

struct InitializerList final : Expr {
    InitializerList(SourceLocation nodeLocation, std::vector<ExprPtr> listElements)
        : Expr(NodeKind::InitializerList, std::move(nodeLocation)), elements(std::move(listElements)) {}
    void accept(AstVisitor& visitor) const override;

    std::vector<ExprPtr> elements;
};

struct VarDecl final : Decl {
    VarDecl(SourceLocation nodeLocation, std::string varName, TypePtr varType, ExprPtr initialValue)
        : Decl(NodeKind::VarDecl, std::move(nodeLocation), std::move(varName)), type(std::move(varType)),
          initializer(std::move(initialValue)) {}
    void accept(AstVisitor& visitor) const override;

    TypePtr type;
    ExprPtr initializer;
};

struct DeclStmt final : Stmt {
    DeclStmt(SourceLocation nodeLocation, std::unique_ptr<VarDecl> variable)
        : Stmt(NodeKind::DeclStmt, std::move(nodeLocation)), decl(std::move(variable)) {}
    void accept(AstVisitor& visitor) const override;

    std::unique_ptr<VarDecl> decl;
};

struct ExprStmt final : Stmt {
    ExprStmt(SourceLocation nodeLocation, ExprPtr expression)
        : Stmt(NodeKind::ExprStmt, std::move(nodeLocation)), expr(std::move(expression)) {}
    void accept(AstVisitor& visitor) const override;

    ExprPtr expr;
};

struct PrintStmt final : Stmt {
    PrintStmt(SourceLocation nodeLocation, std::vector<ExprPtr> printedValues)
        : Stmt(NodeKind::PrintStmt, std::move(nodeLocation)), values(std::move(printedValues)) {}
    void accept(AstVisitor& visitor) const override;

    std::vector<ExprPtr> values;
};

struct ReturnStmt final : Stmt {
    ReturnStmt(SourceLocation nodeLocation, ExprPtr returnValue)
        : Stmt(NodeKind::ReturnStmt, std::move(nodeLocation)), value(std::move(returnValue)) {}
    void accept(AstVisitor& visitor) const override;

    ExprPtr value;
};

struct IfStmt final : Stmt {
    IfStmt(SourceLocation nodeLocation, ExprPtr conditionExpr, StmtPtr thenStmt, StmtPtr elseStmt)
        : Stmt(NodeKind::IfStmt, std::move(nodeLocation)), condition(std::move(conditionExpr)),
          thenBranch(std::move(thenStmt)), elseBranch(std::move(elseStmt)) {}
    void accept(AstVisitor& visitor) const override;

    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch;
};

struct ForStmt final : Stmt {
    ForStmt(SourceLocation nodeLocation, ExprPtr initExpr, ExprPtr conditionExpr, ExprPtr stepExpr, StmtPtr loopBody)
        : Stmt(NodeKind::ForStmt, std::move(nodeLocation)), init(std::move(initExpr)),
          condition(std::move(conditionExpr)), step(std::move(stepExpr)), body(std::move(loopBody)) {}
    void accept(AstVisitor& visitor) const override;

    ExprPtr init;
    ExprPtr condition;
    ExprPtr step;
    StmtPtr body;
};

struct BlockStmt final : Stmt {
    BlockStmt(SourceLocation nodeLocation, std::vector<StmtPtr> blockStatements)
        : Stmt(NodeKind::BlockStmt, std::move(nodeLocation)), statements(std::move(blockStatements)) {}
    void accept(AstVisitor& visitor) const override;

    std::vector<StmtPtr> statements;
};

struct FuncDecl final : Decl {
    FuncDecl(SourceLocation nodeLocation, std::string functionName, std::shared_ptr<FunctionType> functionType,
             std::unique_ptr<BlockStmt> functionBody)
        : Decl(NodeKind::FuncDecl, std::move(nodeLocation), std::move(functionName)), type(std::move(functionType)),
          body(std::move(functionBody)) {}
    void accept(AstVisitor& visitor) const override;

    bool isPrototype() const { return body == nullptr; }

    std::shared_ptr<FunctionType> type;
    std::unique_ptr<BlockStmt> body;
};

struct Program final : Node {
    Program(SourceLocation nodeLocation, std::vector<DeclPtr> programDeclarations)
        : Node(NodeKind::Program, std::move(nodeLocation)), declarations(std::move(programDeclarations)) {}
    void accept(AstVisitor& visitor) const override;

    std::vector<DeclPtr> declarations;
};

class AstVisitor {
public:
    virtual ~AstVisitor() = default;

    virtual void visit(const Program& node) = 0;
    virtual void visit(const VarDecl& node) = 0;
    virtual void visit(const FuncDecl& node) = 0;
    virtual void visit(const Param& node) = 0;
    virtual void visit(const PrimitiveType& node) = 0;
    virtual void visit(const ArrayType& node) = 0;
    virtual void visit(const FunctionType& node) = 0;
    virtual void visit(const DeclStmt& node) = 0;
    virtual void visit(const ExprStmt& node) = 0;
    virtual void visit(const PrintStmt& node) = 0;
    virtual void visit(const ReturnStmt& node) = 0;
    virtual void visit(const IfStmt& node) = 0;
    virtual void visit(const ForStmt& node) = 0;
    virtual void visit(const BlockStmt& node) = 0;
    virtual void visit(const Identifier& node) = 0;
    virtual void visit(const IntLiteral& node) = 0;
    virtual void visit(const BoolLiteral& node) = 0;
    virtual void visit(const CharLiteral& node) = 0;
    virtual void visit(const StringLiteral& node) = 0;
    virtual void visit(const BinaryExpr& node) = 0;
    virtual void visit(const UnaryExpr& node) = 0;
    virtual void visit(const PostfixExpr& node) = 0;
    virtual void visit(const AssignExpr& node) = 0;
    virtual void visit(const CallExpr& node) = 0;
    virtual void visit(const IndexExpr& node) = 0;
    virtual void visit(const InitializerList& node) = 0;
};

class RecursiveAstVisitor : public AstVisitor {
public:
    void visit(const Program& node) override;
    void visit(const VarDecl& node) override;
    void visit(const FuncDecl& node) override;
    void visit(const Param& node) override;
    void visit(const PrimitiveType& node) override;
    void visit(const ArrayType& node) override;
    void visit(const FunctionType& node) override;
    void visit(const DeclStmt& node) override;
    void visit(const ExprStmt& node) override;
    void visit(const PrintStmt& node) override;
    void visit(const ReturnStmt& node) override;
    void visit(const IfStmt& node) override;
    void visit(const ForStmt& node) override;
    void visit(const BlockStmt& node) override;
    void visit(const Identifier& node) override;
    void visit(const IntLiteral& node) override;
    void visit(const BoolLiteral& node) override;
    void visit(const CharLiteral& node) override;
    void visit(const StringLiteral& node) override;
    void visit(const BinaryExpr& node) override;
    void visit(const UnaryExpr& node) override;
    void visit(const PostfixExpr& node) override;
    void visit(const AssignExpr& node) override;
    void visit(const CallExpr& node) override;
    void visit(const IndexExpr& node) override;
    void visit(const InitializerList& node) override;

protected:
    void visitChild(const Node* child);
};

std::string describeType(const TypeNode& type);

}
