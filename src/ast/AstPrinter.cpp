#include "ast/AstPrinter.h"

#include "lexer/Token.h"

#include <ostream>
#include <sstream>
#include <utility>
#include <vector>

namespace bminor {

namespace {

class AstPrinter final : public AstVisitor {
public:
    explicit AstPrinter(std::ostream& out) : out_(out) {}

    void print(const Node& root) {
        root.accept(*this);
    }

    void visit(const Program& node) override {
        open(node, {});
        printList("declarations", node.declarations);
    }

    void visit(const VarDecl& node) override {
        open(node, {"name='" + node.name + "'"});
        child("type", node.type.get());
        child("initializer", node.initializer.get());
    }

    void visit(const FuncDecl& node) override {
        std::vector<std::string> attributes = {"name='" + node.name + "'"};
        if (node.isPrototype()) {
            attributes.push_back("prototype");
        }
        open(node, std::move(attributes));
        child("type", node.type.get());
        child("body", node.body.get());
    }

    void visit(const Param& node) override {
        open(node, {"name='" + node.name + "'"});
        child("type", node.type.get());
    }

    void visit(const PrimitiveType& node) override {
        open(node, {std::string(primitiveKindName(node.primitive))});
    }

    void visit(const ArrayType& node) override {
        open(node, {});
        child("size", node.size.get());
        child("element", node.element.get());
    }

    void visit(const FunctionType& node) override {
        open(node, {});
        child("returnType", node.returnType.get());
        printList("params", node.params);
    }

    void visit(const DeclStmt& node) override {
        open(node, {});
        child("decl", node.decl.get());
    }

    void visit(const ExprStmt& node) override {
        open(node, {});
        child("expr", node.expr.get());
    }

    void visit(const PrintStmt& node) override {
        open(node, {});
        printList("values", node.values);
    }

    void visit(const ReturnStmt& node) override {
        open(node, {});
        child("value", node.value.get());
    }

    void visit(const IfStmt& node) override {
        open(node, {});
        child("condition", node.condition.get());
        child("then", node.thenBranch.get());
        child("else", node.elseBranch.get());
    }

    void visit(const ForStmt& node) override {
        open(node, {});
        child("init", node.init.get());
        child("condition", node.condition.get());
        child("step", node.step.get());
        child("body", node.body.get());
    }

    void visit(const BlockStmt& node) override {
        open(node, {});
        printList("statements", node.statements);
    }

    void visit(const Identifier& node) override {
        open(node, {"name='" + node.name + "'"});
    }

    void visit(const IntLiteral& node) override {
        open(node, {"value=" + std::to_string(node.value)});
    }

    void visit(const BoolLiteral& node) override {
        open(node, {node.value ? "value=true" : "value=false"});
    }

    void visit(const CharLiteral& node) override {
        open(node, {"value=" + printableText(node.lexeme)});
    }

    void visit(const StringLiteral& node) override {
        open(node, {"value=" + printableText(node.lexeme)});
    }

    void visit(const BinaryExpr& node) override {
        open(node, {"op='" + std::string(binaryOperatorSpelling(node.op)) + "'"});
        child("left", node.left.get());
        child("right", node.right.get());
    }

    void visit(const UnaryExpr& node) override {
        open(node, {"op='" + std::string(unaryOperatorSpelling(node.op)) + "'"});
        child("operand", node.operand.get());
    }

    void visit(const PostfixExpr& node) override {
        open(node, {"op='" + std::string(postfixOperatorSpelling(node.op)) + "'"});
        child("operand", node.operand.get());
    }

    void visit(const AssignExpr& node) override {
        open(node, {});
        child("target", node.target.get());
        child("value", node.value.get());
    }

    void visit(const CallExpr& node) override {
        open(node, {"callee='" + node.callee + "'"});
        printList("args", node.arguments);
    }

    void visit(const IndexExpr& node) override {
        open(node, {});
        child("array", node.array.get());
        child("index", node.index.get());
    }

    void visit(const InitializerList& node) override {
        open(node, {});
        printList("elements", node.elements);
    }

private:
    void open(const Node& node, std::vector<std::string> attributes) {
        attributes.push_back("loc=" + node.location.lineColumn());
        if (node.typeAnnotation != nullptr) {
            attributes.push_back("type=" + describeType(*node.typeAnnotation));
        }
        out_ << std::string(static_cast<std::size_t>(depth_) * 2, ' ');
        if (!label_.empty()) {
            out_ << label_ << ": ";
        }
        out_ << nodeKindName(node.kind) << '(';
        for (std::size_t index = 0; index < attributes.size(); ++index) {
            if (index > 0) {
                out_ << ", ";
            }
            out_ << attributes[index];
        }
        out_ << ")\n";
    }

    void child(const std::string& label, const Node* node) {
        if (node == nullptr) {
            return;
        }
        const std::string savedLabel = std::exchange(label_, label);
        ++depth_;
        node->accept(*this);
        --depth_;
        label_ = savedLabel;
    }

    template <typename Pointer>
    void printList(const std::string& label, const std::vector<Pointer>& items) {
        for (std::size_t index = 0; index < items.size(); ++index) {
            child(label + "[" + std::to_string(index) + "]", items[index].get());
        }
    }

    std::ostream& out_;
    int depth_ = 0;
    std::string label_;
};

}

void printAst(const Node& root, std::ostream& out) {
    AstPrinter printer(out);
    printer.print(root);
}

std::string astToString(const Node& root) {
    std::ostringstream out;
    printAst(root, out);
    return out.str();
}

}
