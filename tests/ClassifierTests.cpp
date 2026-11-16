#include "TestFramework.h"

#include "common/SourceFile.h"
#include "frontend/FrontEnd.h"
#include "highlight/SemanticClassifier.h"

#include <string>
#include <vector>

using namespace bminor;

namespace {

std::string label(const ClassifiedToken& token) {
    std::string text(highlightCategoryName(token.category));
    if (token.isDeclaration) {
        text += " decl";
    }
    if (token.hasError) {
        text += " error";
    }
    return text;
}

struct Classified {
    FrontEndResult frontEnd;
    std::vector<ClassifiedToken> tokens;

    std::vector<std::string> labelsOf(const std::string& lexeme) const {
        std::vector<std::string> labels;
        for (const ClassifiedToken& token : tokens) {
            if (token.lexeme == lexeme) {
                labels.push_back(label(token));
            }
        }
        return labels;
    }

    const ClassifiedToken* find(const std::string& lexeme) const {
        for (const ClassifiedToken& token : tokens) {
            if (token.lexeme == lexeme) {
                return &token;
            }
        }
        return nullptr;
    }
};

Classified classify(const std::string& text) {
    const SourceFile source("hl.bminor", text);
    Classified result{runFrontEnd(source), {}};
    result.tokens = classifyTokens(result.frontEnd.tokens, *result.frontEnd.program, result.frontEnd.diagnostics);
    return result;
}

void checkLabels(const std::vector<std::string>& actual, const std::vector<std::string>& expected) {
    CHECK_EQ(actual.size(), expected.size());
    for (std::size_t index = 0; index < actual.size() && index < expected.size(); ++index) {
        CHECK_EQ(actual[index], expected[index]);
    }
}

}

TEST_CASE(classifier_spec_factorial_roles) {
    const Classified result = classify("factorial: function integer ( n: integer ) = {\n"
                                       "    if (n <= 1) return 1;\n"
                                       "    return n * factorial(n - 1);\n"
                                       "}\n");
    checkLabels(result.labelsOf("factorial"), {"fn decl", "fn"});
    checkLabels(result.labelsOf("n"), {"var decl", "var", "var", "var"});
    checkLabels(result.labelsOf("function"), {"kw"});
    checkLabels(result.labelsOf("integer"), {"type", "type"});
    checkLabels(result.labelsOf("if"), {"kw"});
    checkLabels(result.labelsOf("return"), {"kw", "kw"});
    checkLabels(result.labelsOf("<="), {"op"});
    checkLabels(result.labelsOf("*"), {"op"});
    checkLabels(result.labelsOf("1"), {"num", "num", "num"});
    checkLabels(result.labelsOf("{"), {"punc"});
}

TEST_CASE(classifier_uses_ast_role_not_spelling) {
    const Classified result = classify("f: function void () = {\n"
                                       "    g: integer = 1;\n"
                                       "    print g;\n"
                                       "    g();\n"
                                       "}\n");
    checkLabels(result.labelsOf("g"), {"var decl", "var", "fn"});
    checkLabels(result.labelsOf("f"), {"fn decl"});
}

TEST_CASE(classifier_function_names_and_variables_across_declarations) {
    const Classified result = classify("total: function integer (n: integer) = { return n; }\n"
                                       "puts: function void (s: string);\n"
                                       "main: function integer () = {\n"
                                       "    sum: integer = total(3);\n"
                                       "    copy: integer = sum;\n"
                                       "    puts(\"done\");\n"
                                       "    return copy;\n"
                                       "}\n");
    checkLabels(result.labelsOf("total"), {"fn decl", "fn"});
    checkLabels(result.labelsOf("puts"), {"fn decl", "fn"});
    checkLabels(result.labelsOf("main"), {"fn decl"});
    checkLabels(result.labelsOf("sum"), {"var decl", "var"});
    checkLabels(result.labelsOf("copy"), {"var decl", "var"});
    checkLabels(result.labelsOf("s"), {"var decl"});
}

TEST_CASE(classifier_literals_types_and_comments) {
    const Classified result = classify("s: string = \"a\"; c: char = 'b'; t: boolean = true; // done\n"
                                       "a: array [2] void; f: boolean = false; /* block */\n");
    checkLabels(result.labelsOf("\"a\""), {"str"});
    checkLabels(result.labelsOf("'b'"), {"chr"});
    checkLabels(result.labelsOf("true"), {"bool"});
    checkLabels(result.labelsOf("false"), {"bool"});
    checkLabels(result.labelsOf("// done"), {"com"});
    checkLabels(result.labelsOf("/* block */"), {"com"});
    checkLabels(result.labelsOf("string"), {"type"});
    checkLabels(result.labelsOf("char"), {"type"});
    checkLabels(result.labelsOf("boolean"), {"type", "type"});
    checkLabels(result.labelsOf("void"), {"type"});
    checkLabels(result.labelsOf("array"), {"kw"});
    CHECK(isLiteralCategory(HighlightCategory::BooleanLiteral));
    CHECK(!isLiteralCategory(HighlightCategory::Keyword));
}

TEST_CASE(classifier_marks_lexical_and_syntax_errors) {
    const Classified result = classify("x: integer = 5@;\n"
                                       "y: integer = ;\n"
                                       "/* never closed\n");
    checkLabels(result.labelsOf("@"), {"invalid error"});
    const ClassifiedToken* invalid = result.find("@");
    REQUIRE(invalid != nullptr);
    CHECK(invalid->errorMessage.find("invalid character '@'") != std::string::npos);

    checkLabels(result.labelsOf(";"), {"punc", "punc error"});
    std::size_t semicolons = 0;
    for (const ClassifiedToken& token : result.tokens) {
        if (token.lexeme == ";" && token.hasError) {
            ++semicolons;
            CHECK(token.errorMessage.find("hl.bminor:2:14: syntax error: expected expression, got ';'") !=
                  std::string::npos);
        }
    }
    CHECK_EQ(semicolons, static_cast<std::size_t>(1));
    checkLabels(result.labelsOf("/* never closed\n"), {"com error"});
}

TEST_CASE(classifier_identifiers_outside_the_ast_stay_plain) {
    const Classified result = classify("bad: function integer (x: integer y: integer) = {\n"
                                       "    z: integer = x;\n"
                                       "}\n");
    checkLabels(result.labelsOf("z"), {"ident"});
    checkLabels(result.labelsOf("bad"), {"ident"});
}

TEST_CASE(classifier_covers_every_token_once_in_order) {
    const std::string text = "/* c */ main: function integer () = {\n\tx: integer = 1 @ 2;\r\n  print \"s\", x;\n}\n";
    const Classified result = classify(text);
    REQUIRE(result.tokens.size() + 1 == result.frontEnd.tokens.size());
    std::size_t position = 0;
    for (std::size_t index = 0; index < result.tokens.size(); ++index) {
        const ClassifiedToken& token = result.tokens[index];
        CHECK(token.offset >= position);
        CHECK_EQ(token.offset, result.frontEnd.tokens[index].location.offset);
        CHECK_EQ(text.substr(token.offset, token.length), token.lexeme);
        position = token.offset + token.length;
    }
}
