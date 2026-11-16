#include "TestFramework.h"

#include "ast/AstPrinter.h"
#include "common/SourceFile.h"
#include "frontend/FrontEnd.h"

#include <string>

using namespace bminor;

namespace {

FrontEndResult parseText(const std::string& text) {
    const SourceFile source("stmt.bminor", text);
    return runFrontEnd(source);
}

FrontEndResult parseBody(const std::string& body) {
    return parseText("f: function void () = {\n" + body + "\n}\n");
}

const BlockStmt& bodyOf(const FrontEndResult& result) {
    return *static_cast<const FuncDecl&>(*result.program->declarations.at(0)).body;
}

std::string firstError(const std::string& body) {
    const FrontEndResult result = parseBody(body);
    return result.diagnostics.empty() ? std::string() : formatDiagnostic(result.diagnostics.sorted().front());
}

}

TEST_CASE(statements_spec_factorial_program_exact_ast) {
    const std::string program = "factorial: function integer ( n: integer ) = {\n"
                                "    if (n <= 1) return 1;\n"
                                "    return n * factorial(n - 1);\n"
                                "}\n";
    const std::string expected = "Program(loc=1:1)\n"
                                 "  declarations[0]: FuncDecl(name='factorial', loc=1:1)\n"
                                 "    type: FunctionType(loc=1:12)\n"
                                 "      returnType: PrimitiveType(integer, loc=1:21)\n"
                                 "      params[0]: Param(name='n', loc=1:31)\n"
                                 "        type: PrimitiveType(integer, loc=1:34)\n"
                                 "    body: BlockStmt(loc=1:46)\n"
                                 "      statements[0]: IfStmt(loc=2:5)\n"
                                 "        condition: BinaryExpr(op='<=', loc=2:9)\n"
                                 "          left: Identifier(name='n', loc=2:9)\n"
                                 "          right: IntLiteral(value=1, loc=2:14)\n"
                                 "        then: ReturnStmt(loc=2:17)\n"
                                 "          value: IntLiteral(value=1, loc=2:24)\n"
                                 "      statements[1]: ReturnStmt(loc=3:5)\n"
                                 "        value: BinaryExpr(op='*', loc=3:12)\n"
                                 "          left: Identifier(name='n', loc=3:12)\n"
                                 "          right: CallExpr(callee='factorial', loc=3:16)\n"
                                 "            args[0]: BinaryExpr(op='-', loc=3:26)\n"
                                 "              left: Identifier(name='n', loc=3:26)\n"
                                 "              right: IntLiteral(value=1, loc=3:30)\n";
    const FrontEndResult result = parseText(program);
    CHECK_EQ(astToString(*result.program), expected);
    CHECK(result.diagnostics.empty());
}

TEST_CASE(statements_dangling_else_binds_to_nearest_if) {
    const FrontEndResult result = parseBody("if (a) if (b) x = 1; else x = 2;");
    CHECK(result.diagnostics.empty());
    const BlockStmt& body = bodyOf(result);
    REQUIRE(body.statements.size() == 1);
    const auto& outer = static_cast<const IfStmt&>(*body.statements[0]);
    CHECK(outer.elseBranch == nullptr);
    REQUIRE(outer.thenBranch->kind == NodeKind::IfStmt);
    const auto& inner = static_cast<const IfStmt&>(*outer.thenBranch);
    CHECK(inner.elseBranch != nullptr);
    CHECK_EQ(inner.elseBranch->location.lineColumn(), std::string("2:27"));
}

TEST_CASE(statements_braces_attach_else_to_outer_if) {
    const FrontEndResult result = parseBody("if (a) { if (b) x = 1; } else x = 2;");
    CHECK(result.diagnostics.empty());
    const auto& outer = static_cast<const IfStmt&>(*bodyOf(result).statements[0]);
    CHECK(outer.elseBranch != nullptr);
    CHECK(outer.thenBranch->kind == NodeKind::BlockStmt);
}

TEST_CASE(statements_else_if_chain) {
    const FrontEndResult result = parseBody("if (x < 0) { print \"neg\"; } else if (x == 0) { print \"zero\"; } "
                                            "else { print \"pos\"; }");
    CHECK(result.diagnostics.empty());
    const auto& first = static_cast<const IfStmt&>(*bodyOf(result).statements[0]);
    REQUIRE(first.elseBranch != nullptr);
    REQUIRE(first.elseBranch->kind == NodeKind::IfStmt);
    const auto& second = static_cast<const IfStmt&>(*first.elseBranch);
    REQUIRE(second.elseBranch != nullptr);
    CHECK(second.elseBranch->kind == NodeKind::BlockStmt);
}

TEST_CASE(statements_for_loop_forms) {
    const FrontEndResult result = parseBody("for (i = 0; i < 10; i++) print i;\n"
                                            "for (;;) { }\n"
                                            "for (; i < 10;) i = i + 1;\n"
                                            "for (i = 0;;) return;");
    CHECK(result.diagnostics.empty());
    const BlockStmt& body = bodyOf(result);
    REQUIRE(body.statements.size() == 4);

    const auto& full = static_cast<const ForStmt&>(*body.statements[0]);
    CHECK(full.init != nullptr && full.condition != nullptr && full.step != nullptr);
    CHECK(full.body->kind == NodeKind::PrintStmt);

    const auto& empty = static_cast<const ForStmt&>(*body.statements[1]);
    CHECK(empty.init == nullptr && empty.condition == nullptr && empty.step == nullptr);
    CHECK(empty.body->kind == NodeKind::BlockStmt);

    const auto& whileLike = static_cast<const ForStmt&>(*body.statements[2]);
    CHECK(whileLike.init == nullptr && whileLike.condition != nullptr && whileLike.step == nullptr);

    const auto& initOnly = static_cast<const ForStmt&>(*body.statements[3]);
    CHECK(initOnly.init != nullptr && initOnly.condition == nullptr && initOnly.step == nullptr);
}

TEST_CASE(statements_print_and_return_forms) {
    const FrontEndResult result = parseBody("print \"The temperature is: \", temp, \" degrees\\n\";\n"
                                            "print;\n"
                                            "return;\n"
                                            "return a[i] + 1;");
    CHECK(result.diagnostics.empty());
    const BlockStmt& body = bodyOf(result);
    REQUIRE(body.statements.size() == 4);
    CHECK_EQ(static_cast<const PrintStmt&>(*body.statements[0]).values.size(), static_cast<std::size_t>(3));
    CHECK(static_cast<const PrintStmt&>(*body.statements[1]).values.empty());
    CHECK(static_cast<const ReturnStmt&>(*body.statements[2]).value == nullptr);
    CHECK(static_cast<const ReturnStmt&>(*body.statements[3]).value != nullptr);
    CHECK_EQ(body.statements[3]->location.lineColumn(), std::string("5:1"));
}

TEST_CASE(statements_course_example_programs) {
    const std::string program = "square: function integer ( x: integer ) = {\n"
                                "    return x^2;\n"
                                "}\n"
                                "printarray: function void\n"
                                "    ( a: array [] integer, size: integer ) = {\n"
                                "    i: integer;\n"
                                "    for( i=0;i<size;i++) {\n"
                                "        print a[i], \"\\n\";\n"
                                "    }\n"
                                "}\n"
                                "puts: function void ( s: string );\n"
                                "main: function integer () = {\n"
                                "    puts(\"hello world\");\n"
                                "    b: boolean;\n"
                                "    x: integer = 3;\n"
                                "    y: integer = 5;\n"
                                "    b = x<y;\n"
                                "    f: integer = 0;\n"
                                "    if(f == 0) print \"zero\";\n"
                                "    c: char = 'a';\n"
                                "    if(c == 'a') print c;\n"
                                "    return 0;\n"
                                "}\n";
    const FrontEndResult result = parseText(program);
    CHECK(result.diagnostics.empty());
    REQUIRE(result.program->declarations.size() == 4);
    const auto& main = static_cast<const FuncDecl&>(*result.program->declarations[3]);
    CHECK_EQ(main.body->statements.size(), static_cast<std::size_t>(10));
}

TEST_CASE(statements_statement_bodies_can_be_any_statement) {
    const FrontEndResult result = parseBody("if (a) { } else ;");
    CHECK(!result.diagnostics.empty());

    const FrontEndResult nested = parseBody("for (;;) for (;;) if (a) { { print 1; } }");
    CHECK(nested.diagnostics.empty());
}

TEST_CASE(statements_while_is_reported_and_recovered_as_loop) {
    const FrontEndResult result = parseBody("while (i < 10) { i = i + 1; }\nprint i;");
    REQUIRE(result.diagnostics.count() == 1);
    CHECK_EQ(formatDiagnostic(result.diagnostics.all()[0]),
             std::string("stmt.bminor:2:1: syntax error: B-Minor has no while statement, write the loop as "
                         "'for ( ; condition ; )' instead"));
    const BlockStmt& body = bodyOf(result);
    REQUIRE(body.statements.size() == 2);
    CHECK(body.statements[0]->kind == NodeKind::ForStmt);
    CHECK(body.statements[1]->kind == NodeKind::PrintStmt);
}

TEST_CASE(statements_syntax_errors) {
    CHECK_EQ(firstError("if x > 0 return;"),
             std::string("stmt.bminor:2:4: syntax error: expected '(' after 'if', got identifier 'x'"));
    CHECK_EQ(firstError("if (x > 0 return;"),
             std::string("stmt.bminor:2:11: syntax error: expected ')' after the if condition, got keyword 'return'"));
    CHECK_EQ(firstError("for (i = 0; i < 10) x;"),
             std::string("stmt.bminor:2:19: syntax error: expected ';' after the for condition, got ')'"));
    CHECK_EQ(firstError("for (i = 0; i < 10; i++ x;"),
             std::string("stmt.bminor:2:25: syntax error: expected ')' to close the for header, got identifier 'x'"));
    CHECK_EQ(firstError("return 1\n}"),
             std::string("stmt.bminor:3:1: syntax error: expected ';' after the return statement, got '}'"));
    CHECK_EQ(firstError("print a b;"),
             std::string("stmt.bminor:2:9: syntax error: expected ';' after the print statement, got identifier 'b'"));
    CHECK_EQ(firstError("else x = 1;"), std::string("stmt.bminor:2:1: syntax error: 'else' without a matching 'if'"));
    CHECK_EQ(firstError("x = 1"), std::string("stmt.bminor:3:1: syntax error: expected ';' after the expression, got '}'"));
}
