#include "TestFramework.h"

#include "ast/Ast.h"
#include "ast/AstPrinter.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace bminor;

namespace {

SourceLocation at(int line, int column) {
    SourceLocation location;
    location.line = line;
    location.column = column;
    return location;
}

ExprPtr name(int line, int column, const std::string& text) {
    return std::make_unique<Identifier>(at(line, column), text);
}

ExprPtr integer(int line, int column, std::int64_t value) {
    return std::make_unique<IntLiteral>(at(line, column), value, std::to_string(value));
}

TypePtr primitive(int line, int column, PrimitiveKind kind) {
    return std::make_shared<PrimitiveType>(at(line, column), kind);
}

template <typename T>
std::vector<T> listOf(T item) {
    std::vector<T> items;
    items.push_back(std::move(item));
    return items;
}

class NameCollector final : public RecursiveAstVisitor {
public:
    using RecursiveAstVisitor::visit;

    void visit(const Identifier& node) override {
        names.push_back("var:" + node.name);
    }

    void visit(const CallExpr& node) override {
        names.push_back("call:" + node.callee);
        RecursiveAstVisitor::visit(node);
    }

    void visit(const FuncDecl& node) override {
        names.push_back("func:" + node.name);
        RecursiveAstVisitor::visit(node);
    }

    void visit(const VarDecl& node) override {
        names.push_back("decl:" + node.name);
        RecursiveAstVisitor::visit(node);
    }

    void visit(const Param& node) override {
        names.push_back("param:" + node.name);
        RecursiveAstVisitor::visit(node);
    }

    std::vector<std::string> names;
};

std::unique_ptr<ReturnStmt> specReturnExample() {
    auto inner = std::make_unique<BinaryExpr>(at(3, 26), BinaryOperator::Subtract, at(3, 28), name(3, 26, "n"),
                                              integer(3, 30, 1));
    auto call = std::make_unique<CallExpr>(at(3, 16), "factorial", listOf<ExprPtr>(std::move(inner)));
    auto product = std::make_unique<BinaryExpr>(at(3, 12), BinaryOperator::Multiply, at(3, 14), name(3, 12, "n"),
                                                std::move(call));
    return std::make_unique<ReturnStmt>(at(3, 5), std::move(product));
}

}

TEST_CASE(ast_printer_matches_spec_return_example) {
    const std::string expected = "ReturnStmt(loc=3:5)\n"
                                 "  value: BinaryExpr(op='*', loc=3:12)\n"
                                 "    left: Identifier(name='n', loc=3:12)\n"
                                 "    right: CallExpr(callee='factorial', loc=3:16)\n"
                                 "      args[0]: BinaryExpr(op='-', loc=3:26)\n"
                                 "        left: Identifier(name='n', loc=3:26)\n"
                                 "        right: IntLiteral(value=1, loc=3:30)\n";
    CHECK_EQ(astToString(*specReturnExample()), expected);
}

TEST_CASE(ast_nodes_keep_location_and_operator_location) {
    const auto statement = specReturnExample();
    REQUIRE(statement->value != nullptr);
    const auto& product = static_cast<const BinaryExpr&>(*statement->value);
    CHECK(product.kind == NodeKind::BinaryExpr);
    CHECK_EQ(product.location.lineColumn(), std::string("3:12"));
    CHECK_EQ(product.operatorLocation.lineColumn(), std::string("3:14"));
    CHECK(product.right->kind == NodeKind::CallExpr);
}

TEST_CASE(ast_type_annotation_is_empty_until_set) {
    auto statement = specReturnExample();
    CHECK(statement->typeAnnotation == nullptr);
    CHECK(statement->value->typeAnnotation == nullptr);

    statement->value->typeAnnotation = primitive(0, 0, PrimitiveKind::Integer);
    REQUIRE(statement->value->typeAnnotation != nullptr);
    const std::string text = astToString(*statement);
    CHECK(text.find("BinaryExpr(op='*', loc=3:12, type=integer)") != std::string::npos);
}

TEST_CASE(ast_printer_full_function) {
    std::vector<std::unique_ptr<Param>> params;
    params.push_back(std::make_unique<Param>(at(1, 22), "x", primitive(1, 25, PrimitiveKind::Integer)));
    auto signature = std::make_shared<FunctionType>(at(1, 7), primitive(1, 16, PrimitiveKind::Integer), std::move(params));

    std::vector<ExprPtr> values;
    values.push_back(integer(2, 30, 1));
    values.push_back(integer(2, 33, 2));
    auto arrayType = std::make_shared<ArrayType>(at(2, 8), integer(2, 15, 2), primitive(2, 18, PrimitiveKind::Integer));
    auto arrayDecl = std::make_unique<VarDecl>(at(2, 5), "a", arrayType,
                                               std::make_unique<InitializerList>(at(2, 29), std::move(values)));

    auto init = std::make_unique<AssignExpr>(at(3, 10), at(3, 12), name(3, 10, "i"), integer(3, 14, 0));
    auto condition = std::make_unique<BinaryExpr>(at(3, 17), BinaryOperator::Less, at(3, 19), name(3, 17, "i"),
                                                  integer(3, 21, 2));
    auto step = std::make_unique<PostfixExpr>(at(3, 24), PostfixOperator::Increment, at(3, 25), name(3, 24, "i"));
    std::vector<ExprPtr> printed;
    printed.push_back(std::make_unique<IndexExpr>(at(3, 35), name(3, 35, "a"), name(3, 37, "i")));
    printed.push_back(std::make_unique<StringLiteral>(at(3, 41), "\n", "\"\\n\""));
    auto loop = std::make_unique<ForStmt>(at(3, 5), std::move(init), std::move(condition), std::move(step),
                                          std::make_unique<PrintStmt>(at(3, 29), std::move(printed)));

    auto negated = std::make_unique<UnaryExpr>(at(4, 9), UnaryOperator::Not, name(4, 10, "done"));
    auto ifStatement = std::make_unique<IfStmt>(
        at(4, 5), std::move(negated),
        std::make_unique<ReturnStmt>(at(4, 16), std::make_unique<UnaryExpr>(at(4, 23), UnaryOperator::Negate, integer(4, 24, 1))),
        std::make_unique<ReturnStmt>(at(4, 32), name(4, 39, "x")));

    std::vector<StmtPtr> statements;
    statements.push_back(std::make_unique<DeclStmt>(at(2, 5), std::move(arrayDecl)));
    statements.push_back(std::move(loop));
    statements.push_back(std::move(ifStatement));
    auto body = std::make_unique<BlockStmt>(at(1, 32), std::move(statements));

    std::vector<DeclPtr> declarations;
    declarations.push_back(std::make_unique<FuncDecl>(at(1, 1), "f", signature, std::move(body)));
    const Program program(at(1, 1), std::move(declarations));

    const std::string expected = "Program(loc=1:1)\n"
                                 "  declarations[0]: FuncDecl(name='f', loc=1:1)\n"
                                 "    type: FunctionType(loc=1:7)\n"
                                 "      returnType: PrimitiveType(integer, loc=1:16)\n"
                                 "      params[0]: Param(name='x', loc=1:22)\n"
                                 "        type: PrimitiveType(integer, loc=1:25)\n"
                                 "    body: BlockStmt(loc=1:32)\n"
                                 "      statements[0]: DeclStmt(loc=2:5)\n"
                                 "        decl: VarDecl(name='a', loc=2:5)\n"
                                 "          type: ArrayType(loc=2:8)\n"
                                 "            size: IntLiteral(value=2, loc=2:15)\n"
                                 "            element: PrimitiveType(integer, loc=2:18)\n"
                                 "          initializer: InitializerList(loc=2:29)\n"
                                 "            elements[0]: IntLiteral(value=1, loc=2:30)\n"
                                 "            elements[1]: IntLiteral(value=2, loc=2:33)\n"
                                 "      statements[1]: ForStmt(loc=3:5)\n"
                                 "        init: AssignExpr(loc=3:10)\n"
                                 "          target: Identifier(name='i', loc=3:10)\n"
                                 "          value: IntLiteral(value=0, loc=3:14)\n"
                                 "        condition: BinaryExpr(op='<', loc=3:17)\n"
                                 "          left: Identifier(name='i', loc=3:17)\n"
                                 "          right: IntLiteral(value=2, loc=3:21)\n"
                                 "        step: PostfixExpr(op='++', loc=3:24)\n"
                                 "          operand: Identifier(name='i', loc=3:24)\n"
                                 "        body: PrintStmt(loc=3:29)\n"
                                 "          values[0]: IndexExpr(loc=3:35)\n"
                                 "            array: Identifier(name='a', loc=3:35)\n"
                                 "            index: Identifier(name='i', loc=3:37)\n"
                                 "          values[1]: StringLiteral(value=\"\\n\", loc=3:41)\n"
                                 "      statements[2]: IfStmt(loc=4:5)\n"
                                 "        condition: UnaryExpr(op='!', loc=4:9)\n"
                                 "          operand: Identifier(name='done', loc=4:10)\n"
                                 "        then: ReturnStmt(loc=4:16)\n"
                                 "          value: UnaryExpr(op='-', loc=4:23)\n"
                                 "            operand: IntLiteral(value=1, loc=4:24)\n"
                                 "        else: ReturnStmt(loc=4:32)\n"
                                 "          value: Identifier(name='x', loc=4:39)\n";
    CHECK_EQ(astToString(program), expected);
}

TEST_CASE(ast_prototype_and_literals_print) {
    std::vector<std::unique_ptr<Param>> params;
    params.push_back(std::make_unique<Param>(at(1, 22), "s", primitive(1, 25, PrimitiveKind::String)));
    auto signature = std::make_shared<FunctionType>(at(1, 7), primitive(1, 16, PrimitiveKind::Void), std::move(params));
    const FuncDecl prototype(at(1, 1), "puts", signature, nullptr);
    CHECK(prototype.isPrototype());
    CHECK(astToString(prototype).find("FuncDecl(name='puts', prototype, loc=1:1)") != std::string::npos);

    CHECK_EQ(astToString(BoolLiteral(at(1, 1), true)), std::string("BoolLiteral(value=true, loc=1:1)\n"));
    CHECK_EQ(astToString(CharLiteral(at(1, 1), 'q', "'q'")), std::string("CharLiteral(value='q', loc=1:1)\n"));
}

TEST_CASE(recursive_visitor_walks_children_in_source_order) {
    std::vector<std::unique_ptr<Param>> params;
    params.push_back(std::make_unique<Param>(at(1, 1), "n", primitive(1, 1, PrimitiveKind::Integer)));
    auto signature = std::make_shared<FunctionType>(at(1, 1), primitive(1, 1, PrimitiveKind::Integer), std::move(params));
    std::vector<StmtPtr> statements;
    statements.push_back(specReturnExample());
    std::vector<DeclPtr> declarations;
    declarations.push_back(std::make_unique<VarDecl>(at(1, 1), "total", primitive(1, 1, PrimitiveKind::Integer), nullptr));
    declarations.push_back(std::make_unique<FuncDecl>(at(1, 1), "factorial", signature,
                                                      std::make_unique<BlockStmt>(at(1, 1), std::move(statements))));
    const Program program(at(1, 1), std::move(declarations));

    NameCollector collector;
    program.accept(collector);
    const std::vector<std::string> expected = {"decl:total", "func:factorial", "param:n", "var:n", "call:factorial", "var:n"};
    CHECK_EQ(collector.names.size(), expected.size());
    for (std::size_t index = 0; index < expected.size() && index < collector.names.size(); ++index) {
        CHECK_EQ(collector.names[index], expected[index]);
    }
}

TEST_CASE(describe_type_text) {
    std::vector<std::unique_ptr<Param>> params;
    params.push_back(std::make_unique<Param>(at(1, 1), "s", primitive(1, 1, PrimitiveKind::String)));
    params.push_back(std::make_unique<Param>(at(1, 1), "c", primitive(1, 1, PrimitiveKind::Char)));
    const FunctionType function(at(1, 1), primitive(1, 1, PrimitiveKind::Integer), std::move(params));
    CHECK_EQ(describeType(function), std::string("function integer (s: string, c: char)"));

    const ArrayType sized(at(1, 1), integer(1, 1, 5), primitive(1, 1, PrimitiveKind::Integer));
    CHECK_EQ(describeType(sized), std::string("array [5] integer"));

    auto inner = std::make_shared<ArrayType>(at(1, 1), nullptr, primitive(1, 1, PrimitiveKind::Boolean));
    const ArrayType nested(at(1, 1), nullptr, inner);
    CHECK_EQ(describeType(nested), std::string("array [] array [] boolean"));
}

TEST_CASE(operator_and_kind_names) {
    CHECK_EQ(std::string(binaryOperatorSpelling(BinaryOperator::Power)), std::string("^"));
    CHECK_EQ(std::string(binaryOperatorSpelling(BinaryOperator::NotEqual)), std::string("!="));
    CHECK_EQ(std::string(unaryOperatorSpelling(UnaryOperator::Not)), std::string("!"));
    CHECK_EQ(std::string(postfixOperatorSpelling(PostfixOperator::Decrement)), std::string("--"));
    CHECK_EQ(std::string(nodeKindName(NodeKind::IfStmt)), std::string("IfStmt"));
    CHECK_EQ(std::string(primitiveKindName(PrimitiveKind::Void)), std::string("void"));
}
