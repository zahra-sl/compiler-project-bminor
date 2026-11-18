#include "TestFramework.h"

#include "common/SourceFile.h"
#include "frontend/FrontEnd.h"

#include <cstdint>
#include <string>
#include <vector>

using namespace bminor;

namespace {

FrontEndResult parseText(const std::string& text) {
    const SourceFile source("recover.bminor", text);
    return runFrontEnd(source);
}

std::vector<std::string> errorLines(const FrontEndResult& result) {
    std::vector<std::string> lines;
    for (const Diagnostic& diagnostic : result.diagnostics.sorted()) {
        lines.push_back(formatDiagnostic(diagnostic));
    }
    return lines;
}

const FuncDecl& functionAt(const FrontEndResult& result, std::size_t index) {
    return static_cast<const FuncDecl&>(*result.program->declarations.at(index));
}

}

TEST_CASE(recovery_spec_example_in_bminor_syntax) {
    const std::string program = "main: function integer () = {\n"
                                "    x: integer = ;\n"
                                "    y: integer = 42;\n"
                                "    if (y > 0\n"
                                "    {\n"
                                "        return y;\n"
                                "    }\n"
                                "    return 0;\n"
                                "}\n";
    const FrontEndResult result = parseText(program);
    const std::vector<std::string> errors = errorLines(result);
    REQUIRE(errors.size() == 2);
    CHECK_EQ(errors[0], std::string("recover.bminor:2:18: syntax error: expected expression, got ';'"));
    CHECK_EQ(errors[1],
             std::string("recover.bminor:5:5: syntax error: expected ')' after the if condition, got '{'"));

    const FuncDecl& main = functionAt(result, 0);
    REQUIRE(main.body->statements.size() == 3);
    CHECK(main.body->statements[0]->kind == NodeKind::DeclStmt);
    REQUIRE(main.body->statements[1]->kind == NodeKind::IfStmt);
    const auto& ifStatement = static_cast<const IfStmt&>(*main.body->statements[1]);
    REQUIRE(ifStatement.thenBranch->kind == NodeKind::BlockStmt);
    CHECK_EQ(static_cast<const BlockStmt&>(*ifStatement.thenBranch).statements.size(), static_cast<std::size_t>(1));
    CHECK(main.body->statements[2]->kind == NodeKind::ReturnStmt);
}

TEST_CASE(recovery_reports_many_errors_in_one_run) {
    const std::string program = "a: integer = 5\n"
                                "b: integer = 3 +;\n"
                                "c: function void ( x ) = {\n"
                                "    print x;\n"
                                "}\n"
                                "d: boolean = true;\n"
                                "f: function void () = {\n"
                                "    q = = 1;\n"
                                "    print q;\n"
                                "}\n";
    const FrontEndResult result = parseText(program);
    const std::vector<std::string> errors = errorLines(result);
    REQUIRE(errors.size() == 4);
    CHECK_EQ(errors[0], std::string("recover.bminor:2:1: syntax error: expected ';' after the declaration of 'a', got "
                                    "identifier 'b'"));
    CHECK_EQ(errors[1], std::string("recover.bminor:2:17: syntax error: expected expression, got ';'"));
    CHECK_EQ(errors[2], std::string("recover.bminor:3:22: syntax error: expected ':' after the parameter name 'x', got "
                                    "')'"));
    CHECK_EQ(errors[3], std::string("recover.bminor:8:9: syntax error: expected expression, got '='"));

    REQUIRE(result.program->declarations.size() == 3);
    CHECK_EQ(result.program->declarations[0]->name, std::string("a"));
    CHECK_EQ(result.program->declarations[1]->name, std::string("d"));
    CHECK_EQ(result.program->declarations[2]->name, std::string("f"));
    CHECK_EQ(functionAt(result, 2).body->statements.size(), static_cast<std::size_t>(1));
}

TEST_CASE(recovery_inserts_missing_semicolons_at_line_ends) {
    const FrontEndResult result = parseText("f: function void () = {\n"
                                            "    x = 1\n"
                                            "    y = 2\n"
                                            "    print x, y\n"
                                            "}\n");
    CHECK_EQ(result.diagnostics.count(), static_cast<std::size_t>(3));
    CHECK_EQ(functionAt(result, 0).body->statements.size(), static_cast<std::size_t>(3));
}

TEST_CASE(recovery_does_not_insert_semicolon_inside_a_line) {
    const FrontEndResult split = parseText("f: function void () = {\n    x = a\n        + b;\n}\n");
    CHECK(split.diagnostics.empty());

    const FrontEndResult sameLine = parseText("f: function void () = { x = 1 y = 2; print y; }\n");
    REQUIRE(sameLine.diagnostics.count() == 1);
    CHECK_EQ(functionAt(sameLine, 0).body->statements.size(), static_cast<std::size_t>(1));
}

TEST_CASE(recovery_skips_broken_initializer_lists) {
    const FrontEndResult global = parseText("a: array [3] integer = {1, , 2};\nb: integer = 1;\n");
    const std::vector<std::string> errors = errorLines(global);
    REQUIRE(errors.size() == 1);
    CHECK_EQ(errors[0], std::string("recover.bminor:1:28: syntax error: expected expression, got ','"));
    REQUIRE(global.program->declarations.size() == 1);
    CHECK_EQ(global.program->declarations[0]->name, std::string("b"));

    const FrontEndResult local = parseText("f: function void () = {\n"
                                           "    m: array [2] array [2] integer = {{1, 2}, {3 4}};\n"
                                           "    print m;\n"
                                           "}\n");
    CHECK_EQ(local.diagnostics.count(), static_cast<std::size_t>(1));
    REQUIRE(local.program->declarations.size() == 1);
    CHECK_EQ(functionAt(local, 0).body->statements.size(), static_cast<std::size_t>(1));
}

TEST_CASE(recovery_handles_stray_braces_and_else) {
    const FrontEndResult topLevel = parseText("}\nx: integer;\n");
    REQUIRE(topLevel.diagnostics.count() == 1);
    CHECK_EQ(topLevel.program->declarations.size(), static_cast<std::size_t>(1));

    const FrontEndResult strayElse = parseText("f: function void () = {\n    else x = 1;\n    print 2;\n}\n");
    REQUIRE(strayElse.diagnostics.count() == 1);
    CHECK_EQ(functionAt(strayElse, 0).body->statements.size(), static_cast<std::size_t>(1));
}

TEST_CASE(recovery_unclosed_block_reports_once) {
    const FrontEndResult result = parseText("f: function void () = {\n    if (x) {\n        print x;\n");
    const std::vector<std::string> errors = errorLines(result);
    REQUIRE(errors.size() == 1);
    CHECK(errors[0].find("expected '}' to close the block that starts at 2:12, got end of file") != std::string::npos);
}

TEST_CASE(recovery_bad_function_header_skips_its_body) {
    const FrontEndResult result = parseText("bad: function integer (x: integer y: integer) = {\n"
                                            "    z: integer = x;\n"
                                            "    return z;\n"
                                            "}\n"
                                            "good: function void () = { print 1; }\n");
    REQUIRE(result.diagnostics.count() == 1);
    REQUIRE(result.program->declarations.size() == 1);
    CHECK_EQ(result.program->declarations[0]->name, std::string("good"));
}

TEST_CASE(recovery_lexical_and_syntax_errors_together) {
    const FrontEndResult result = parseText("x: integer = 5@;\ny: integer = ;\nz: string = \"open;\nw: integer;\n");
    CHECK_EQ(result.diagnostics.count(DiagnosticKind::Lexical), static_cast<std::size_t>(2));
    CHECK_EQ(result.diagnostics.count(DiagnosticKind::Syntax), static_cast<std::size_t>(1));
    const std::vector<std::string> errors = errorLines(result);
    REQUIRE(errors.size() == 3);
    CHECK(errors[0].find(":1:15: lexical error") != std::string::npos);
    CHECK(errors[1].find(":2:14: syntax error") != std::string::npos);
    CHECK(errors[2].find(":3:13: lexical error: unterminated string literal") != std::string::npos);
    REQUIRE(result.program->declarations.size() == 3);
    CHECK_EQ(result.program->declarations[0]->name, std::string("x"));
    CHECK_EQ(result.program->declarations[1]->name, std::string("z"));
    CHECK_EQ(result.program->declarations[2]->name, std::string("w"));
}

TEST_CASE(recovery_no_syntax_error_right_after_an_invalid_character) {
    const FrontEndResult result = parseText("both: boolean = true & false;\nz: integer = 1 # 2;\nok: integer = 3;\n");
    CHECK_EQ(result.diagnostics.count(DiagnosticKind::Lexical), static_cast<std::size_t>(2));
    CHECK_EQ(result.diagnostics.count(DiagnosticKind::Syntax), static_cast<std::size_t>(0));
    REQUIRE(!result.program->declarations.empty());
    CHECK_EQ(result.program->declarations.back()->name, std::string("ok"));

    const FrontEndResult unrelated = parseText("a: integer = 1 @;\nb: integer = ;\n");
    CHECK_EQ(unrelated.diagnostics.count(DiagnosticKind::Syntax), static_cast<std::size_t>(1));
}

TEST_CASE(recovery_broken_char_literals_do_not_cascade) {
    const FrontEndResult result = parseText("f: function void () = {\n"
                                            "    a: char = '';\n"
                                            "    b: char = 'xy';\n"
                                            "    c: char = 'q;\n"
                                            "    print a, b;\n"
                                            "}\n");
    CHECK_EQ(result.diagnostics.count(DiagnosticKind::Lexical), static_cast<std::size_t>(3));
    CHECK_EQ(result.diagnostics.count(DiagnosticKind::Syntax), static_cast<std::size_t>(0));
    CHECK_EQ(functionAt(result, 0).body->statements.size(), static_cast<std::size_t>(4));
}

TEST_CASE(recovery_deep_block_nesting_stops_cleanly) {
    const FrontEndResult result = parseText("f: function void () = " + std::string(100000, '{'));
    REQUIRE(result.diagnostics.count() == 1);
    CHECK(result.diagnostics.all()[0].message.find("nested too deeply") != std::string::npos);
}

TEST_CASE(recovery_never_reports_two_errors_at_one_token) {
    const FrontEndResult result = parseText("f: function void () = { if (a b c d e f) ; }\n");
    const std::vector<Diagnostic> sorted = result.diagnostics.sorted();
    for (std::size_t index = 1; index < sorted.size(); ++index) {
        CHECK(sorted[index].location.offset != sorted[index - 1].location.offset);
    }
}

TEST_CASE(recovery_random_token_soup_always_terminates) {
    const std::vector<std::string> vocabulary = {
        "x",     "y",       "f",        "1",    "'c'",   "\"s\"", "true",  ":",     ";",     ",",
        "(",     ")",       "{",        "}",    "[",     "]",     "=",     "+",     "-",     "*",
        "^",     "!",       "++",       "<",    "==",    "&&",    "integer", "array", "function", "void",
        "if",    "else",    "for",      "while", "print", "return", "@",    "/*c*/", "\n",   "boolean",
    };
    std::uint32_t seed = 12345u;
    auto next = [&seed]() {
        seed = seed * 1664525u + 1013904223u;
        return seed >> 8;
    };
    for (int program = 0; program < 2000; ++program) {
        std::string text;
        const int length = 1 + static_cast<int>(next() % 160);
        for (int index = 0; index < length; ++index) {
            text += vocabulary[next() % vocabulary.size()];
            text += ' ';
        }
        const FrontEndResult result = parseText(text);
        REQUIRE(result.program != nullptr);
        CHECK(result.diagnostics.count() <= static_cast<std::size_t>(length) + 1);
    }
}
