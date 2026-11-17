#include "TestFramework.h"

#include "common/SourceFile.h"
#include "frontend/FrontEnd.h"
#include "highlight/AnsiRenderer.h"
#include "highlight/SemanticClassifier.h"

#include <string>
#include <vector>

using namespace bminor;

namespace {

std::string renderText(const std::string& text) {
    const SourceFile source("ansi.bminor", text);
    const FrontEndResult result = runFrontEnd(source);
    return renderAnsi(text, classifyTokens(result.tokens, *result.program, result.diagnostics));
}

std::string stripAnsi(const std::string& text) {
    std::string plain;
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (text[index] == '\x1b' && index + 1 < text.size() && text[index + 1] == '[') {
            index += 2;
            while (index < text.size() && text[index] != 'm') {
                ++index;
            }
            continue;
        }
        plain += text[index];
    }
    return plain;
}

bool newlinesAreNeverStyled(const std::string& text) {
    bool styled = false;
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (text[index] == '\x1b') {
            const std::size_t end = text.find('m', index);
            if (end == std::string::npos) {
                return false;
            }
            styled = text.compare(index, end - index + 1, "\x1b[0m") != 0;
            index = end;
            continue;
        }
        if (text[index] == '\n' && styled) {
            return false;
        }
    }
    return !styled;
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

const std::string factorial = "factorial: function integer ( n: integer ) = {\n"
                              "    if (n <= 1) return 1;\n"
                              "    return n * factorial(n - 1);\n"
                              "}\n";

}

TEST_CASE(ansi_output_reproduces_source_exactly) {
    const std::vector<std::string> programs = {
        factorial,
        "",
        "   \n\t\n",
        "/* multi\n   line */ x: integer = 1; // tail\r\nmain: function integer () = { return x; }\r\n",
        "\xEF\xBB\xBFs: string = \"\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85\";\n",
        "x: integer = 5@;\ny: integer = ;\nz: string = \"open\n/* never closed\n",
        "no newline at end: integer",
    };
    for (const std::string& program : programs) {
        const std::string output = renderText(program);
        CHECK_EQ(stripAnsi(output), program);
        CHECK(newlinesAreNeverStyled(output));
    }
}

TEST_CASE(ansi_colors_follow_the_category_table) {
    const std::string output = renderText(factorial);
    CHECK(contains(output, "\x1b[1;34mfunction\x1b[0m"));
    CHECK(contains(output, "\x1b[1;34mif\x1b[0m"));
    CHECK(contains(output, "\x1b[1;34mreturn\x1b[0m"));
    CHECK(contains(output, "\x1b[36minteger\x1b[0m"));
    CHECK(contains(output, "\x1b[1;33mfactorial\x1b[0m"));
    CHECK(contains(output, "\x1b[33mfactorial\x1b[0m\x1b[38;5;246m(\x1b[0m"));
    CHECK(contains(output, "\x1b[38;5;208m1\x1b[0m"));
    CHECK(contains(output, "\x1b[38;5;250m<=\x1b[0m"));
    CHECK(contains(output, "\x1b[1mn\x1b[0m"));
    CHECK(contains(output, "(\x1b[0mn \x1b[38;5;250m<="));
}

TEST_CASE(ansi_function_and_variable_get_different_colors) {
    const std::string output = renderText("f: function void () = { g: integer = 1; print g; g(); }\n");
    CHECK(contains(output, "\x1b[1mg\x1b[0m"));
    CHECK(contains(output, "print\x1b[0m g"));
    CHECK(contains(output, "\x1b[33mg\x1b[0m\x1b[38;5;246m(\x1b[0m"));
}

TEST_CASE(ansi_literals_comments_and_errors) {
    const std::string output = renderText("s: string = \"hi\"; c: char = 'x'; b: boolean = true; // note\n"
                                          "bad: integer = 5@;\n");
    CHECK(contains(output, "\x1b[38;5;114m\"hi\"\x1b[0m"));
    CHECK(contains(output, "\x1b[38;5;114m'x'\x1b[0m"));
    CHECK(contains(output, "\x1b[38;5;208mtrue\x1b[0m"));
    CHECK(contains(output, "\x1b[2;3;37m// note\x1b[0m"));
    CHECK(contains(output, "\x1b[4;31m@\x1b[0m"));
}

TEST_CASE(ansi_multi_line_comment_closes_style_at_each_line) {
    const std::string output = renderText("/* one\ntwo\nthree */\n");
    CHECK_EQ(output, std::string("\x1b[2;3;37m/* one\x1b[0m\n\x1b[2;3;37mtwo\x1b[0m\n\x1b[2;3;37mthree */\x1b[0m\n"));
}

TEST_CASE(ansi_syntax_error_token_is_underlined) {
    const std::string output = renderText("y: integer = ;\n");
    CHECK(contains(output, "\x1b[4;31m;\x1b[0m"));
}
