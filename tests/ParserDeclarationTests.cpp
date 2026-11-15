#include "TestFramework.h"

#include "ast/AstPrinter.h"
#include "common/SourceFile.h"
#include "frontend/FrontEnd.h"

#include <string>

using namespace bminor;

namespace {

FrontEndResult parseText(const std::string& text) {
    const SourceFile source("decl.bminor", text);
    return runFrontEnd(source);
}

std::string firstError(const std::string& text) {
    const FrontEndResult result = parseText(text);
    return result.diagnostics.empty() ? std::string() : formatDiagnostic(result.diagnostics.sorted().front());
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

class AnnotationChecker final : public RecursiveAstVisitor {
public:
    using RecursiveAstVisitor::visit;
    int nodes = 0;
    int annotated = 0;

    void visit(const VarDecl& node) override { count(node); RecursiveAstVisitor::visit(node); }
    void visit(const FuncDecl& node) override { count(node); RecursiveAstVisitor::visit(node); }
    void visit(const Param& node) override { count(node); RecursiveAstVisitor::visit(node); }
    void visit(const BlockStmt& node) override { count(node); RecursiveAstVisitor::visit(node); }
    void visit(const DeclStmt& node) override { count(node); RecursiveAstVisitor::visit(node); }
    void visit(const ExprStmt& node) override { count(node); RecursiveAstVisitor::visit(node); }
    void visit(const Identifier& node) override { count(node); }
    void visit(const IntLiteral& node) override { count(node); }
    void visit(const CallExpr& node) override { count(node); RecursiveAstVisitor::visit(node); }

private:
    void count(const Node& node) {
        ++nodes;
        if (node.typeAnnotation != nullptr) {
            ++annotated;
        }
    }
};

}

TEST_CASE(declarations_global_variables_and_prototype_exact_ast) {
    const std::string program = "x: integer;\n"
                                "y: integer = 123;\n"
                                "puts: function void ( s: string );\n";
    const std::string expected = "Program(loc=1:1)\n"
                                 "  declarations[0]: VarDecl(name='x', loc=1:1)\n"
                                 "    type: PrimitiveType(integer, loc=1:4)\n"
                                 "  declarations[1]: VarDecl(name='y', loc=2:1)\n"
                                 "    type: PrimitiveType(integer, loc=2:4)\n"
                                 "    initializer: IntLiteral(value=123, loc=2:14)\n"
                                 "  declarations[2]: FuncDecl(name='puts', prototype, loc=3:1)\n"
                                 "    type: FunctionType(loc=3:7)\n"
                                 "      returnType: PrimitiveType(void, loc=3:16)\n"
                                 "      params[0]: Param(name='s', loc=3:23)\n"
                                 "        type: PrimitiveType(string, loc=3:26)\n";
    const FrontEndResult result = parseText(program);
    CHECK_EQ(astToString(*result.program), expected);
    CHECK(result.diagnostics.empty());
}

TEST_CASE(declarations_every_atomic_type_from_course_examples) {
    const FrontEndResult result = parseText("x: integer;\n"
                                            "y: integer = 123;\n"
                                            "b: boolean = false;\n"
                                            "c: char = 'q';\n"
                                            "s: string = \"hello world\\n\";\n");
    CHECK(result.diagnostics.empty());
    REQUIRE(result.program->declarations.size() == 5);
    const std::string text = astToString(*result.program);
    CHECK(contains(text, "PrimitiveType(boolean, loc=3:4)"));
    CHECK(contains(text, "initializer: BoolLiteral(value=false, loc=3:14)"));
    CHECK(contains(text, "initializer: CharLiteral(value='q', loc=4:11)"));
    CHECK(contains(text, "initializer: StringLiteral(value=\"hello world\\n\", loc=5:13)"));
}

TEST_CASE(declarations_arrays_and_initializer_lists) {
    const FrontEndResult result = parseText("a: array [5] integer;\n"
                                            "b: array [5] integer = {1,2,3,4,5};\n"
                                            "m: array [2] array [2] integer = {{1, 2}, {3, 4}};\n"
                                            "e: array [0] boolean = {};\n"
                                            "flags: array [2] boolean = {true,false};\n");
    CHECK(result.diagnostics.empty());
    REQUIRE(result.program->declarations.size() == 5);

    const auto& matrix = static_cast<const VarDecl&>(*result.program->declarations[2]);
    REQUIRE(matrix.type->kind == NodeKind::ArrayType);
    CHECK_EQ(describeType(*matrix.type), std::string("array [2] array [2] integer"));
    REQUIRE(matrix.initializer->kind == NodeKind::InitializerList);
    const auto& rows = static_cast<const InitializerList&>(*matrix.initializer);
    REQUIRE(rows.elements.size() == 2);
    CHECK(rows.elements[0]->kind == NodeKind::InitializerList);
    CHECK_EQ(rows.elements[1]->location.lineColumn(), std::string("3:43"));

    const auto& empty = static_cast<const VarDecl&>(*result.program->declarations[3]);
    CHECK(static_cast<const InitializerList&>(*empty.initializer).elements.empty());
    CHECK_EQ(empty.type->location.lineColumn(), std::string("4:4"));
}

TEST_CASE(declarations_function_definitions_with_parameters_and_body) {
    const std::string program = "printarray: function void\n"
                                "    ( a: array [] integer, size: integer ) = {\n"
                                "    i: integer;\n"
                                "    total: integer = 0;\n"
                                "    total = total + size;\n"
                                "    printnumber(total);\n"
                                "    { inner: boolean = true; }\n"
                                "}\n"
                                "main: function integer () = {\n"
                                "    puts(\"hello world\");\n"
                                "}\n";
    const FrontEndResult result = parseText(program);
    CHECK(result.diagnostics.empty());
    REQUIRE(result.program->declarations.size() == 2);

    const auto& printarray = static_cast<const FuncDecl&>(*result.program->declarations[0]);
    CHECK(!printarray.isPrototype());
    CHECK_EQ(describeType(*printarray.type), std::string("function void (a: array [] integer, size: integer)"));
    REQUIRE(printarray.body != nullptr);
    REQUIRE(printarray.body->statements.size() == 5);
    CHECK(printarray.body->statements[0]->kind == NodeKind::DeclStmt);
    CHECK(printarray.body->statements[1]->kind == NodeKind::DeclStmt);
    CHECK(printarray.body->statements[2]->kind == NodeKind::ExprStmt);
    CHECK(printarray.body->statements[3]->kind == NodeKind::ExprStmt);
    CHECK(printarray.body->statements[4]->kind == NodeKind::BlockStmt);
    CHECK_EQ(printarray.body->location.lineColumn(), std::string("2:46"));

    const auto& main = static_cast<const FuncDecl&>(*result.program->declarations[1]);
    CHECK_EQ(describeType(*main.type), std::string("function integer ()"));
    const std::string text = astToString(main);
    CHECK(contains(text, "expr: CallExpr(callee='puts', loc=10:5)"));
}

TEST_CASE(declarations_higher_order_types_are_syntactically_valid) {
    const FrontEndResult result = parseText("a: array [10] function integer ( x: integer );\n"
                                            "f: function function integer (x:integer) (y:integer);\n"
                                            "g: function array [10] function integer (x:integer) (y:integer);\n");
    CHECK(result.diagnostics.empty());
    REQUIRE(result.program->declarations.size() == 3);
    CHECK(result.program->declarations[0]->kind == NodeKind::VarDecl);
    CHECK(result.program->declarations[1]->kind == NodeKind::FuncDecl);
    const auto& f = static_cast<const FuncDecl&>(*result.program->declarations[1]);
    CHECK_EQ(describeType(*f.type), std::string("function function integer (x: integer) (y: integer)"));
}

TEST_CASE(declarations_main_with_argc_and_argv) {
    const FrontEndResult result = parseText("main: function integer ( argc: integer, argv: array [] string ) = {\n"
                                            "    return_code: integer = 0;\n"
                                            "}\n");
    CHECK(result.diagnostics.empty());
    REQUIRE(result.program->declarations.size() == 1);
}

TEST_CASE(declarations_nested_function_is_reported_but_kept_in_ast) {
    const FrontEndResult result = parseText("outer: function void () = {\n"
                                            "    inner: function void () = { }\n"
                                            "}\n");
    REQUIRE(result.diagnostics.count() == 1);
    CHECK_EQ(formatDiagnostic(result.diagnostics.all()[0]),
             std::string("decl.bminor:2:12: syntax error: function 'inner' cannot be declared inside another function, "
                         "functions are only allowed at global scope"));
    const auto& outer = static_cast<const FuncDecl&>(*result.program->declarations[0]);
    REQUIRE(outer.body->statements.size() == 1);
    const auto& statement = static_cast<const DeclStmt&>(*outer.body->statements[0]);
    CHECK(statement.decl->kind == NodeKind::FuncDecl);
}

TEST_CASE(declarations_type_annotations_start_empty) {
    const FrontEndResult result = parseText("f: function integer (n: integer) = { x: integer = n; g(x); }\n");
    AnnotationChecker checker;
    result.program->accept(checker);
    CHECK(checker.nodes > 8);
    CHECK_EQ(checker.annotated, 0);
}

TEST_CASE(declarations_empty_program) {
    const FrontEndResult result = parseText("// only a comment\n");
    CHECK(result.program->declarations.empty());
    CHECK(result.diagnostics.empty());
}

TEST_CASE(declarations_syntax_errors) {
    CHECK_EQ(firstError("x: integer"),
             std::string("decl.bminor:1:11: syntax error: expected ';' after the declaration of 'x', got end of file"));
    CHECK_EQ(firstError("x integer;"),
             std::string("decl.bminor:1:3: syntax error: expected ':' after the name 'x', got keyword 'integer'"));
    CHECK_EQ(firstError("x: int;"),
             std::string("decl.bminor:1:4: syntax error: expected a type such as 'integer' or 'array [5] integer', "
                         "got identifier 'int'"));
    CHECK_EQ(firstError("f: function void () = return;"),
             std::string("decl.bminor:1:23: syntax error: expected '{' to start the body of function 'f', got keyword "
                         "'return'"));
    CHECK_EQ(firstError("f: function void () {"),
             std::string("decl.bminor:1:21: syntax error: expected ';' or '=' after the type of function 'f', got '{'"));
    CHECK_EQ(firstError("f: function void () = {\n  x: integer;\n"),
             std::string("decl.bminor:3:1: syntax error: expected '}' to close the body of function 'f' that starts at "
                         "1:23, got end of file"));
    CHECK_EQ(firstError("a: array [3] integer = {1, 2,};"),
             std::string("decl.bminor:1:30: syntax error: expected expression, got '}'"));
    CHECK_EQ(firstError("f: function void (x, y: integer);"),
             std::string("decl.bminor:1:20: syntax error: expected ':' after the parameter name 'x', got ','"));
    CHECK_EQ(firstError("42;"),
             std::string("decl.bminor:1:1: syntax error: expected a declaration such as 'name: type;', got integer "
                         "literal 42"));
    CHECK_EQ(firstError("a: array 5 integer;"),
             std::string("decl.bminor:1:10: syntax error: expected '[' after 'array', got integer literal 5"));
}
