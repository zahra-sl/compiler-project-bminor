#include "TestFramework.h"

#include "ast/AstPrinter.h"
#include "common/Diagnostics.h"
#include "common/SourceFile.h"
#include "lexer/Lexer.h"
#include "parser/Parser.h"

#include <string>
#include <vector>

using namespace bminor;

namespace {

class ShapePrinter final : public AstVisitor {
public:
    std::string text;

    void visit(const Program&) override { text += "?"; }
    void visit(const VarDecl&) override { text += "?"; }
    void visit(const FuncDecl&) override { text += "?"; }
    void visit(const Param&) override { text += "?"; }
    void visit(const PrimitiveType&) override { text += "?"; }
    void visit(const ArrayType&) override { text += "?"; }
    void visit(const FunctionType&) override { text += "?"; }
    void visit(const DeclStmt&) override { text += "?"; }
    void visit(const ExprStmt&) override { text += "?"; }
    void visit(const PrintStmt&) override { text += "?"; }
    void visit(const ReturnStmt&) override { text += "?"; }
    void visit(const IfStmt&) override { text += "?"; }
    void visit(const ForStmt&) override { text += "?"; }
    void visit(const BlockStmt&) override { text += "?"; }
    void visit(const InitializerList&) override { text += "?"; }

    void visit(const Identifier& node) override { text += node.name; }
    void visit(const IntLiteral& node) override { text += std::to_string(node.value); }
    void visit(const BoolLiteral& node) override { text += node.value ? "true" : "false"; }
    void visit(const CharLiteral& node) override { text += node.lexeme; }
    void visit(const StringLiteral& node) override { text += node.lexeme; }

    void visit(const BinaryExpr& node) override {
        text += "(" + std::string(binaryOperatorSpelling(node.op)) + " ";
        node.left->accept(*this);
        text += " ";
        node.right->accept(*this);
        text += ")";
    }

    void visit(const UnaryExpr& node) override {
        text += "(" + std::string(unaryOperatorSpelling(node.op)) + " ";
        node.operand->accept(*this);
        text += ")";
    }

    void visit(const PostfixExpr& node) override {
        text += "(post" + std::string(postfixOperatorSpelling(node.op)) + " ";
        node.operand->accept(*this);
        text += ")";
    }

    void visit(const AssignExpr& node) override {
        text += "(= ";
        node.target->accept(*this);
        text += " ";
        node.value->accept(*this);
        text += ")";
    }

    void visit(const CallExpr& node) override {
        text += "(call " + node.callee;
        for (const ExprPtr& argument : node.arguments) {
            text += " ";
            argument->accept(*this);
        }
        text += ")";
    }

    void visit(const IndexExpr& node) override {
        text += "([] ";
        node.array->accept(*this);
        text += " ";
        node.index->accept(*this);
        text += ")";
    }
};

struct ParseResult {
    ExprPtr expression;
    Diagnostics diagnostics;
};

ParseResult parse(const std::string& text) {
    ParseResult result;
    SourceFile source("expr.bminor", text);
    const std::vector<Token> tokens = tokenizeSource(source, result.diagnostics);
    Parser parser(tokens, result.diagnostics);
    result.expression = parser.parseStandaloneExpression();
    return result;
}

std::string shape(const std::string& text) {
    const ParseResult result = parse(text);
    if (result.expression == nullptr) {
        return "<error>";
    }
    ShapePrinter printer;
    result.expression->accept(printer);
    return printer.text;
}

std::string firstError(const std::string& text) {
    const ParseResult result = parse(text);
    return result.diagnostics.empty() ? std::string() : formatDiagnostic(result.diagnostics.sorted().front());
}

}

TEST_CASE(expression_primary_forms) {
    CHECK_EQ(shape("x"), std::string("x"));
    CHECK_EQ(shape("42"), std::string("42"));
    CHECK_EQ(shape("true"), std::string("true"));
    CHECK_EQ(shape("false"), std::string("false"));
    CHECK_EQ(shape("'a'"), std::string("'a'"));
    CHECK_EQ(shape("\"hi\\n\""), std::string("\"hi\\n\""));
    CHECK_EQ(shape("(((y)))"), std::string("y"));
}

TEST_CASE(expression_function_calls) {
    CHECK_EQ(shape("f()"), std::string("(call f)"));
    CHECK_EQ(shape("f(1, g(2), x + 1)"), std::string("(call f 1 (call g 2) (+ x 1))"));
    CHECK_EQ(shape("f(x)[2]"), std::string("([] (call f x) 2)"));
}

TEST_CASE(expression_multiplicative_binds_tighter_than_additive) {
    CHECK_EQ(shape("1 + 2 * 3"), std::string("(+ 1 (* 2 3))"));
    CHECK_EQ(shape("1 * 2 + 3"), std::string("(+ (* 1 2) 3)"));
    CHECK_EQ(shape("a + b % c - d / e"), std::string("(- (+ a (% b c)) (/ d e))"));
    CHECK_EQ(shape("(1 + 2) * 3"), std::string("(* (+ 1 2) 3)"));
}

TEST_CASE(expression_comparison_and_logical_precedence) {
    CHECK_EQ(shape("a < b + c"), std::string("(< a (+ b c))"));
    CHECK_EQ(shape("a == b < c"), std::string("(== a (< b c))"));
    CHECK_EQ(shape("a != b >= c"), std::string("(!= a (>= b c))"));
    CHECK_EQ(shape("a || b && c"), std::string("(|| a (&& b c))"));
    CHECK_EQ(shape("a && b == c"), std::string("(&& a (== b c))"));
    CHECK_EQ(shape("x <= 1 || y > 2 && !z"), std::string("(|| (<= x 1) (&& (> y 2) (! z)))"));
}

TEST_CASE(expression_binary_operators_are_left_associative) {
    CHECK_EQ(shape("1 - 2 - 3"), std::string("(- (- 1 2) 3)"));
    CHECK_EQ(shape("a / b / c"), std::string("(/ (/ a b) c)"));
    CHECK_EQ(shape("a < b < c"), std::string("(< (< a b) c)"));
    CHECK_EQ(shape("a && b && c"), std::string("(&& (&& a b) c)"));
    CHECK_EQ(shape("a || b || c"), std::string("(|| (|| a b) c)"));
    CHECK_EQ(shape("a == b != c"), std::string("(!= (== a b) c)"));
}

TEST_CASE(expression_power_is_right_associative_and_below_unary) {
    CHECK_EQ(shape("2 ^ 3 ^ 2"), std::string("(^ 2 (^ 3 2))"));
    CHECK_EQ(shape("-2 ^ 2"), std::string("(^ (- 2) 2)"));
    CHECK_EQ(shape("2 ^ -3"), std::string("(^ 2 (- 3))"));
    CHECK_EQ(shape("2 * x ^ 2"), std::string("(* 2 (^ x 2))"));
}

TEST_CASE(expression_unary_postfix_and_subscript) {
    CHECK_EQ(shape("-x++"), std::string("(- (post++ x))"));
    CHECK_EQ(shape("!a[i]"), std::string("(! ([] a i))"));
    CHECK_EQ(shape("a[i]++"), std::string("(post++ ([] a i))"));
    CHECK_EQ(shape("a[i][j]"), std::string("([] ([] a i) j)"));
    CHECK_EQ(shape("- -x"), std::string("(- (- x))"));
    CHECK_EQ(shape("!!done"), std::string("(! (! done))"));
    CHECK_EQ(shape("i--"), std::string("(post-- i)"));
    CHECK_EQ(shape("n-1"), std::string("(- n 1)"));
}

TEST_CASE(expression_assignment_is_right_associative_and_lowest) {
    CHECK_EQ(shape("a = b = c"), std::string("(= a (= b c))"));
    CHECK_EQ(shape("x = y + 1"), std::string("(= x (+ y 1))"));
    CHECK_EQ(shape("a[i] = b || c"), std::string("(= ([] a i) (|| b c))"));
}

TEST_CASE(expression_spec_example_ast_and_locations) {
    const ParseResult result = parse("\n\n    return n * factorial(n - 1);");
    CHECK(result.expression == nullptr);

    const ParseResult value = parse("\n\n           n * factorial(n - 1)");
    REQUIRE(value.expression != nullptr);
    const std::string expected = "BinaryExpr(op='*', loc=3:12)\n"
                                 "  left: Identifier(name='n', loc=3:12)\n"
                                 "  right: CallExpr(callee='factorial', loc=3:16)\n"
                                 "    args[0]: BinaryExpr(op='-', loc=3:26)\n"
                                 "      left: Identifier(name='n', loc=3:26)\n"
                                 "      right: IntLiteral(value=1, loc=3:30)\n";
    CHECK_EQ(astToString(*value.expression), expected);
    const auto& product = static_cast<const BinaryExpr&>(*value.expression);
    CHECK_EQ(product.operatorLocation.lineColumn(), std::string("3:14"));
    CHECK(value.diagnostics.empty());
}

TEST_CASE(expression_syntax_errors_are_reported_with_location) {
    CHECK_EQ(firstError("1 +"), std::string("expr.bminor:1:4: syntax error: expected expression, got end of file"));
    CHECK_EQ(firstError("(1 + 2"),
             std::string("expr.bminor:1:7: syntax error: expected ')' to close the parenthesized expression, got end of file"));
    CHECK_EQ(firstError("f(1,)"), std::string("expr.bminor:1:5: syntax error: expected expression, got ')'"));
    CHECK_EQ(firstError("a[1"),
             std::string("expr.bminor:1:4: syntax error: expected ']' to close the array index, got end of file"));
    CHECK_EQ(firstError("x y"), std::string("expr.bminor:1:3: syntax error: unexpected identifier 'y' after expression"));
    CHECK_EQ(firstError(")"), std::string("expr.bminor:1:1: syntax error: expected expression, got ')'"));
    CHECK_EQ(firstError("--x"), std::string("expr.bminor:1:1: syntax error: expected expression, got '--'"));
    CHECK_EQ(firstError("if"), std::string("expr.bminor:1:1: syntax error: expected expression, got keyword 'if'"));
}

TEST_CASE(expression_invalid_assignment_target_is_reported) {
    const ParseResult result = parse("1 = 2");
    REQUIRE(result.expression != nullptr);
    REQUIRE(result.diagnostics.count() == 1);
    CHECK_EQ(formatDiagnostic(result.diagnostics.all()[0]),
             std::string("expr.bminor:1:3: syntax error: the left side of '=' must be a variable or an array element"));
    CHECK_EQ(shape("f(x) = 3"), std::string("(= (call f x) 3)"));
}

TEST_CASE(expression_parser_skips_comments_and_invalid_tokens) {
    const ParseResult result = parse("1 /* note */ + @ 2 // end");
    REQUIRE(result.expression != nullptr);
    CHECK_EQ(result.diagnostics.count(DiagnosticKind::Lexical), static_cast<std::size_t>(1));
    CHECK_EQ(result.diagnostics.count(DiagnosticKind::Syntax), static_cast<std::size_t>(0));
    CHECK_EQ(shape("1 /* note */ + @ 2 // end"), std::string("(+ 1 2)"));
}

TEST_CASE(expression_deep_nesting_is_rejected_without_crashing) {
    const std::string deep = std::string(100000, '(') + "1" + std::string(100000, ')');
    const ParseResult parens = parse(deep);
    CHECK(parens.expression == nullptr);
    REQUIRE(!parens.diagnostics.empty());
    CHECK(parens.diagnostics.all()[0].message.find("nested too deeply") != std::string::npos);

    const ParseResult negations = parse(std::string(100000, '-') + "x");
    CHECK(negations.expression == nullptr);

    const ParseResult powers = parse([] {
        std::string text = "2";
        for (int index = 0; index < 50000; ++index) {
            text += "^2";
        }
        return text;
    }());
    CHECK(powers.expression == nullptr);

    const std::string reasonable = std::string(200, '(') + "1" + std::string(200, ')');
    CHECK_EQ(shape(reasonable), std::string("1"));
}
