#include "ast/Ast.h"

namespace bminor {

std::string_view nodeKindName(NodeKind kind) {
    switch (kind) {
    case NodeKind::Program:
        return "Program";
    case NodeKind::VarDecl:
        return "VarDecl";
    case NodeKind::FuncDecl:
        return "FuncDecl";
    case NodeKind::Param:
        return "Param";
    case NodeKind::PrimitiveType:
        return "PrimitiveType";
    case NodeKind::ArrayType:
        return "ArrayType";
    case NodeKind::FunctionType:
        return "FunctionType";
    case NodeKind::DeclStmt:
        return "DeclStmt";
    case NodeKind::ExprStmt:
        return "ExprStmt";
    case NodeKind::PrintStmt:
        return "PrintStmt";
    case NodeKind::ReturnStmt:
        return "ReturnStmt";
    case NodeKind::IfStmt:
        return "IfStmt";
    case NodeKind::ForStmt:
        return "ForStmt";
    case NodeKind::BlockStmt:
        return "BlockStmt";
    case NodeKind::Identifier:
        return "Identifier";
    case NodeKind::IntLiteral:
        return "IntLiteral";
    case NodeKind::BoolLiteral:
        return "BoolLiteral";
    case NodeKind::CharLiteral:
        return "CharLiteral";
    case NodeKind::StringLiteral:
        return "StringLiteral";
    case NodeKind::BinaryExpr:
        return "BinaryExpr";
    case NodeKind::UnaryExpr:
        return "UnaryExpr";
    case NodeKind::PostfixExpr:
        return "PostfixExpr";
    case NodeKind::AssignExpr:
        return "AssignExpr";
    case NodeKind::CallExpr:
        return "CallExpr";
    case NodeKind::IndexExpr:
        return "IndexExpr";
    case NodeKind::InitializerList:
        return "InitializerList";
    }
    return "Node";
}

std::string_view primitiveKindName(PrimitiveKind kind) {
    switch (kind) {
    case PrimitiveKind::Integer:
        return "integer";
    case PrimitiveKind::Boolean:
        return "boolean";
    case PrimitiveKind::Char:
        return "char";
    case PrimitiveKind::String:
        return "string";
    case PrimitiveKind::Void:
        return "void";
    }
    return "void";
}

std::string_view binaryOperatorSpelling(BinaryOperator op) {
    switch (op) {
    case BinaryOperator::Add:
        return "+";
    case BinaryOperator::Subtract:
        return "-";
    case BinaryOperator::Multiply:
        return "*";
    case BinaryOperator::Divide:
        return "/";
    case BinaryOperator::Modulo:
        return "%";
    case BinaryOperator::Power:
        return "^";
    case BinaryOperator::Less:
        return "<";
    case BinaryOperator::LessEqual:
        return "<=";
    case BinaryOperator::Greater:
        return ">";
    case BinaryOperator::GreaterEqual:
        return ">=";
    case BinaryOperator::Equal:
        return "==";
    case BinaryOperator::NotEqual:
        return "!=";
    case BinaryOperator::And:
        return "&&";
    case BinaryOperator::Or:
        return "||";
    }
    return "?";
}

std::string_view unaryOperatorSpelling(UnaryOperator op) {
    return op == UnaryOperator::Negate ? "-" : "!";
}

std::string_view postfixOperatorSpelling(PostfixOperator op) {
    return op == PostfixOperator::Increment ? "++" : "--";
}

void PrimitiveType::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void ArrayType::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void Param::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void FunctionType::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void Identifier::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void IntLiteral::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void BoolLiteral::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void CharLiteral::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void StringLiteral::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void BinaryExpr::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void UnaryExpr::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void PostfixExpr::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void AssignExpr::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void CallExpr::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void IndexExpr::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void InitializerList::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void VarDecl::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void FuncDecl::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void DeclStmt::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void ExprStmt::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void PrintStmt::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void ReturnStmt::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void IfStmt::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void ForStmt::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void BlockStmt::accept(AstVisitor& visitor) const { visitor.visit(*this); }
void Program::accept(AstVisitor& visitor) const { visitor.visit(*this); }

void RecursiveAstVisitor::visitChild(const Node* child) {
    if (child != nullptr) {
        child->accept(*this);
    }
}

void RecursiveAstVisitor::visit(const Program& node) {
    for (const DeclPtr& declaration : node.declarations) {
        visitChild(declaration.get());
    }
}

void RecursiveAstVisitor::visit(const VarDecl& node) {
    visitChild(node.type.get());
    visitChild(node.initializer.get());
}

void RecursiveAstVisitor::visit(const FuncDecl& node) {
    visitChild(node.type.get());
    visitChild(node.body.get());
}

void RecursiveAstVisitor::visit(const Param& node) {
    visitChild(node.type.get());
}

void RecursiveAstVisitor::visit(const PrimitiveType&) {}

void RecursiveAstVisitor::visit(const ArrayType& node) {
    visitChild(node.size.get());
    visitChild(node.element.get());
}

void RecursiveAstVisitor::visit(const FunctionType& node) {
    visitChild(node.returnType.get());
    for (const auto& param : node.params) {
        visitChild(param.get());
    }
}

void RecursiveAstVisitor::visit(const DeclStmt& node) {
    visitChild(node.decl.get());
}

void RecursiveAstVisitor::visit(const ExprStmt& node) {
    visitChild(node.expr.get());
}

void RecursiveAstVisitor::visit(const PrintStmt& node) {
    for (const ExprPtr& value : node.values) {
        visitChild(value.get());
    }
}

void RecursiveAstVisitor::visit(const ReturnStmt& node) {
    visitChild(node.value.get());
}

void RecursiveAstVisitor::visit(const IfStmt& node) {
    visitChild(node.condition.get());
    visitChild(node.thenBranch.get());
    visitChild(node.elseBranch.get());
}

void RecursiveAstVisitor::visit(const ForStmt& node) {
    visitChild(node.init.get());
    visitChild(node.condition.get());
    visitChild(node.step.get());
    visitChild(node.body.get());
}

void RecursiveAstVisitor::visit(const BlockStmt& node) {
    for (const StmtPtr& statement : node.statements) {
        visitChild(statement.get());
    }
}

void RecursiveAstVisitor::visit(const Identifier&) {}
void RecursiveAstVisitor::visit(const IntLiteral&) {}
void RecursiveAstVisitor::visit(const BoolLiteral&) {}
void RecursiveAstVisitor::visit(const CharLiteral&) {}
void RecursiveAstVisitor::visit(const StringLiteral&) {}

void RecursiveAstVisitor::visit(const BinaryExpr& node) {
    visitChild(node.left.get());
    visitChild(node.right.get());
}

void RecursiveAstVisitor::visit(const UnaryExpr& node) {
    visitChild(node.operand.get());
}

void RecursiveAstVisitor::visit(const PostfixExpr& node) {
    visitChild(node.operand.get());
}

void RecursiveAstVisitor::visit(const AssignExpr& node) {
    visitChild(node.target.get());
    visitChild(node.value.get());
}

void RecursiveAstVisitor::visit(const CallExpr& node) {
    for (const ExprPtr& argument : node.arguments) {
        visitChild(argument.get());
    }
}

void RecursiveAstVisitor::visit(const IndexExpr& node) {
    visitChild(node.array.get());
    visitChild(node.index.get());
}

void RecursiveAstVisitor::visit(const InitializerList& node) {
    for (const ExprPtr& element : node.elements) {
        visitChild(element.get());
    }
}

std::string describeType(const TypeNode& type) {
    switch (type.kind) {
    case NodeKind::PrimitiveType:
        return std::string(primitiveKindName(static_cast<const PrimitiveType&>(type).primitive));
    case NodeKind::ArrayType: {
        const auto& array = static_cast<const ArrayType&>(type);
        std::string text = "array [";
        if (array.size != nullptr) {
            text += array.size->kind == NodeKind::IntLiteral ? static_cast<const IntLiteral&>(*array.size).lexeme
                                                             : std::string("...");
        }
        text += "] ";
        text += array.element != nullptr ? describeType(*array.element) : std::string("?");
        return text;
    }
    case NodeKind::FunctionType: {
        const auto& function = static_cast<const FunctionType&>(type);
        std::string text = "function ";
        text += function.returnType != nullptr ? describeType(*function.returnType) : std::string("?");
        text += " (";
        for (std::size_t index = 0; index < function.params.size(); ++index) {
            const Param& param = *function.params[index];
            if (index > 0) {
                text += ", ";
            }
            text += param.name + ": ";
            text += param.type != nullptr ? describeType(*param.type) : std::string("?");
        }
        text += ")";
        return text;
    }
    default:
        return "?";
    }
}

}
