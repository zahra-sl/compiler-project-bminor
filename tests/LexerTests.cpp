#include "TestFramework.h"

#include "common/Diagnostics.h"
#include "common/SourceFile.h"
#include "lexer/Lexer.h"

#include <string>
#include <vector>

using bminor::Diagnostics;
using bminor::DiagnosticKind;
using bminor::SourceFile;
using bminor::Token;
using bminor::TokenCategory;
using bminor::TokenKind;

namespace {

struct LexResult {
    std::vector<Token> tokens;
    Diagnostics diagnostics;
};

LexResult lex(const std::string& text) {
    SourceFile source("test.bminor", text);
    LexResult result;
    result.tokens = bminor::tokenizeSource(source, result.diagnostics);
    return result;
}

std::string stream(const std::string& text) {
    return bminor::describeTokenStream(lex(text).tokens);
}

std::vector<TokenKind> kinds(const std::string& text) {
    std::vector<TokenKind> result;
    for (const Token& token : lex(text).tokens) {
        result.push_back(token.kind);
    }
    return result;
}

}

TEST_CASE(lexer_recognizes_every_keyword) {
    const std::vector<std::pair<std::string, TokenKind>> keywords = {
        {"array", TokenKind::KwArray},     {"boolean", TokenKind::KwBoolean}, {"char", TokenKind::KwChar},
        {"else", TokenKind::KwElse},       {"false", TokenKind::KwFalse},     {"for", TokenKind::KwFor},
        {"function", TokenKind::KwFunction}, {"if", TokenKind::KwIf},         {"integer", TokenKind::KwInteger},
        {"print", TokenKind::KwPrint},     {"return", TokenKind::KwReturn},   {"string", TokenKind::KwString},
        {"true", TokenKind::KwTrue},       {"void", TokenKind::KwVoid},       {"while", TokenKind::KwWhile},
    };
    for (const auto& [text, kind] : keywords) {
        const LexResult result = lex(text);
        REQUIRE(result.tokens.size() == 2);
        CHECK(result.tokens[0].kind == kind);
        CHECK_EQ(result.tokens[0].lexeme, text);
        CHECK(result.diagnostics.empty());
    }
}

TEST_CASE(lexer_boolean_literals_have_their_own_category) {
    CHECK(bminor::tokenCategory(TokenKind::KwTrue) == TokenCategory::BooleanLiteral);
    CHECK(bminor::tokenCategory(TokenKind::KwFalse) == TokenCategory::BooleanLiteral);
    CHECK_EQ(stream("true false"), std::string("BOOL(true) BOOL(false) EOF"));
}

TEST_CASE(lexer_keywords_are_case_sensitive) {
    CHECK_EQ(stream("Return IF While"), std::string("IDENT(Return) IDENT(IF) IDENT(While) EOF"));
}

TEST_CASE(lexer_keyword_priority_only_applies_to_whole_words) {
    CHECK_EQ(stream("returnValue if1 _if iff forx printer whileTrue integer2"),
             std::string("IDENT(returnValue) IDENT(if1) IDENT(_if) IDENT(iff) IDENT(forx) IDENT(printer) "
                         "IDENT(whileTrue) IDENT(integer2) EOF"));
}

TEST_CASE(lexer_identifier_forms) {
    CHECK_EQ(stream("myVar _count x1 _ __a9 A_B BigLongName55"),
             std::string("IDENT(myVar) IDENT(_count) IDENT(x1) IDENT(_) IDENT(__a9) IDENT(A_B) "
                         "IDENT(BigLongName55) EOF"));
}

TEST_CASE(lexer_identifier_length_limit) {
    const LexResult exact = lex(std::string(256, 'a'));
    CHECK(exact.diagnostics.empty());
    CHECK(exact.tokens[0].kind == TokenKind::Identifier);

    const LexResult tooLong = lex(std::string(257, 'b') + " x");
    CHECK_EQ(tooLong.diagnostics.count(), static_cast<std::size_t>(1));
    CHECK(tooLong.tokens[0].kind == TokenKind::Identifier);
    CHECK(tooLong.tokens[1].kind == TokenKind::Identifier);
    CHECK(tooLong.diagnostics.all()[0].message.find("limit is 256") != std::string::npos);
}

TEST_CASE(lexer_integer_literals_and_values) {
    const LexResult result = lex("0 42 123 007 9223372036854775807");
    REQUIRE(result.tokens.size() == 6);
    CHECK_EQ(result.tokens[0].integerValue, static_cast<std::int64_t>(0));
    CHECK_EQ(result.tokens[1].integerValue, static_cast<std::int64_t>(42));
    CHECK_EQ(result.tokens[2].integerValue, static_cast<std::int64_t>(123));
    CHECK_EQ(result.tokens[3].integerValue, static_cast<std::int64_t>(7));
    CHECK_EQ(result.tokens[3].lexeme, std::string("007"));
    CHECK_EQ(result.tokens[4].integerValue, static_cast<std::int64_t>(9223372036854775807LL));
    CHECK(result.diagnostics.empty());
}

TEST_CASE(lexer_reports_integer_overflow_but_keeps_token) {
    const LexResult result = lex("x = 9223372036854775808;");
    CHECK_EQ(result.diagnostics.count(), static_cast<std::size_t>(1));
    REQUIRE(result.tokens.size() == 5);
    CHECK(result.tokens[2].kind == TokenKind::IntegerLiteral);
    CHECK_EQ(result.diagnostics.all()[0].location.column, 5);
    CHECK(result.diagnostics.all()[0].message.find("too large") != std::string::npos);
}

TEST_CASE(lexer_sign_is_not_part_of_integer_literal) {
    CHECK_EQ(stream("n-1"), std::string("IDENT(n) OP(-) INT(1) EOF"));
    CHECK_EQ(stream("-5"), std::string("OP(-) INT(5) EOF"));
    CHECK_EQ(stream("123abc"), std::string("INT(123) IDENT(abc) EOF"));
}

TEST_CASE(lexer_recognizes_every_operator) {
    const std::vector<TokenKind> expected = {
        TokenKind::Plus,    TokenKind::Minus,     TokenKind::Star,         TokenKind::Slash,
        TokenKind::Percent, TokenKind::Caret,     TokenKind::Increment,    TokenKind::Decrement,
        TokenKind::Not,     TokenKind::And,       TokenKind::Or,           TokenKind::Less,
        TokenKind::LessEqual, TokenKind::Greater, TokenKind::GreaterEqual, TokenKind::Equal,
        TokenKind::NotEqual, TokenKind::Assign,   TokenKind::EndOfFile,
    };
    const std::vector<TokenKind> actual = kinds("+ - * / % ^ ++ -- ! && || < <= > >= == != =");
    REQUIRE(actual.size() == expected.size());
    for (std::size_t index = 0; index < expected.size(); ++index) {
        CHECK(actual[index] == expected[index]);
    }
}

TEST_CASE(lexer_recognizes_every_delimiter) {
    CHECK_EQ(stream("( ) [ ] { } , ; :"),
             std::string("LPAREN RPAREN LBRACKET RBRACKET LBRACE RBRACE COMMA SEMI COLON EOF"));
}

TEST_CASE(lexer_applies_longest_match) {
    CHECK_EQ(stream("<="), std::string("OP(<=) EOF"));
    CHECK_EQ(stream("x<=y"), std::string("IDENT(x) OP(<=) IDENT(y) EOF"));
    CHECK_EQ(stream("a---b"), std::string("IDENT(a) OP(--) OP(-) IDENT(b) EOF"));
    CHECK_EQ(stream("==="), std::string("OP(==) ASSIGN EOF"));
    CHECK_EQ(stream("!=="), std::string("OP(!=) ASSIGN EOF"));
    CHECK_EQ(stream("+++"), std::string("OP(++) OP(+) EOF"));
    CHECK_EQ(stream("<=="), std::string("OP(<=) ASSIGN EOF"));
    CHECK_EQ(stream(">>="), std::string("OP(>) OP(>=) EOF"));
    CHECK_EQ(stream("i++<n"), std::string("IDENT(i) OP(++) OP(<) IDENT(n) EOF"));
}

TEST_CASE(lexer_reversed_comparison_is_two_tokens) {
    CHECK_EQ(stream("=<"), std::string("ASSIGN OP(<) EOF"));
    CHECK_EQ(stream("=>"), std::string("ASSIGN OP(>) EOF"));
}

TEST_CASE(lexer_single_ampersand_and_bar_are_invalid) {
    const LexResult result = lex("a & b | c &&& d");
    CHECK_EQ(bminor::describeTokenStream(result.tokens),
             std::string("IDENT(a) INVALID('&') IDENT(b) INVALID('|') IDENT(c) OP(&&) INVALID('&') IDENT(d) EOF"));
    REQUIRE(result.diagnostics.count() == 3);
    CHECK(result.diagnostics.all()[0].message.find("'&&'") != std::string::npos);
    CHECK(result.diagnostics.all()[1].message.find("'||'") != std::string::npos);
}

TEST_CASE(lexer_unknown_characters_become_invalid_tokens_and_scanning_continues) {
    const LexResult result = lex("@#$~?.`x");
    CHECK_EQ(bminor::describeTokenStream(result.tokens),
             std::string("INVALID('@') INVALID('#') INVALID('$') INVALID('~') INVALID('?') INVALID('.') "
                         "INVALID('`') IDENT(x) EOF"));
    CHECK_EQ(result.diagnostics.count(DiagnosticKind::Lexical), static_cast<std::size_t>(7));
}

TEST_CASE(lexer_spec_error_recovery_example) {
    const LexResult result = lex("x: integer = 5@;\ny: integer = 10;\n");
    CHECK_EQ(bminor::describeTokenStream(result.tokens),
             std::string("IDENT(x) COLON KW(integer) ASSIGN INT(5) INVALID('@') SEMI "
                         "IDENT(y) COLON KW(integer) ASSIGN INT(10) SEMI EOF"));
    REQUIRE(result.diagnostics.count() == 1);
    const bminor::Diagnostic& error = result.diagnostics.all()[0];
    CHECK_EQ(error.location.line, 1);
    CHECK_EQ(error.location.column, 15);
    CHECK_EQ(bminor::formatDiagnostic(error), std::string("test.bminor:1:15: lexical error: invalid character '@'"));
    CHECK_EQ(result.tokens[11].location.line, 2);
    CHECK_EQ(result.tokens[11].location.column, 14);
    CHECK_EQ(result.tokens[11].integerValue, static_cast<std::int64_t>(10));
}

TEST_CASE(lexer_non_ascii_character_is_one_invalid_token) {
    const LexResult result = lex("x = \xC3\xA9;");
    REQUIRE(result.tokens.size() == 5);
    CHECK(result.tokens[2].kind == TokenKind::Invalid);
    CHECK_EQ(result.tokens[2].lexeme, std::string("\xC3\xA9"));
    CHECK_EQ(result.tokens[3].location.column, 6);
    CHECK_EQ(result.diagnostics.count(), static_cast<std::size_t>(1));
}

TEST_CASE(lexer_control_characters_are_invalid) {
    const LexResult result = lex("a\x01" "b\fc");
    CHECK_EQ(bminor::describeTokenStream(result.tokens),
             std::string("IDENT(a) INVALID('\\x01') IDENT(b) INVALID('\\x0C') IDENT(c) EOF"));
}

TEST_CASE(lexer_tracks_lines_columns_and_offsets) {
    const LexResult result = lex("a\r\n\tbb  c\n  d");
    REQUIRE(result.tokens.size() == 5);
    CHECK_EQ(result.tokens[0].location.lineColumn(), std::string("1:1"));
    CHECK_EQ(result.tokens[1].location.lineColumn(), std::string("2:2"));
    CHECK_EQ(result.tokens[1].location.offset, static_cast<std::size_t>(4));
    CHECK_EQ(result.tokens[2].location.lineColumn(), std::string("2:6"));
    CHECK_EQ(result.tokens[3].location.lineColumn(), std::string("3:3"));
    CHECK_EQ(result.tokens[4].location.lineColumn(), std::string("3:4"));
    CHECK_EQ(result.tokens[0].location.fileName(), std::string("test.bminor"));
}

TEST_CASE(lexer_spec_factorial_token_stream) {
    const std::string program = "factorial: function integer ( n: integer ) = {\n"
                                "    if (n <= 1) return 1;\n"
                                "    return n * factorial(n - 1);\n"
                                "}\n";
    const LexResult result = lex(program);
    CHECK_EQ(bminor::describeTokenStream(result.tokens),
             std::string("IDENT(factorial) COLON KW(function) KW(integer) LPAREN IDENT(n) COLON KW(integer) "
                         "RPAREN ASSIGN LBRACE KW(if) LPAREN IDENT(n) OP(<=) INT(1) RPAREN KW(return) INT(1) "
                         "SEMI KW(return) IDENT(n) OP(*) IDENT(factorial) LPAREN IDENT(n) OP(-) INT(1) RPAREN "
                         "SEMI RBRACE EOF"));
    CHECK(result.diagnostics.empty());
    CHECK_EQ(result.tokens[21].location.lineColumn(), std::string("3:12"));
    CHECK_EQ(result.tokens[23].location.lineColumn(), std::string("3:16"));
    CHECK_EQ(result.tokens[25].location.lineColumn(), std::string("3:26"));
    CHECK_EQ(result.tokens[27].location.lineColumn(), std::string("3:30"));
}

TEST_CASE(lexer_empty_and_whitespace_only_input) {
    const LexResult empty = lex("");
    REQUIRE(empty.tokens.size() == 1);
    CHECK(empty.tokens[0].kind == TokenKind::EndOfFile);
    CHECK_EQ(empty.tokens[0].location.lineColumn(), std::string("1:1"));

    const LexResult blank = lex("  \n\t");
    REQUIRE(blank.tokens.size() == 1);
    CHECK_EQ(blank.tokens[0].location.lineColumn(), std::string("2:2"));
    CHECK(blank.diagnostics.empty());
}

TEST_CASE(lexer_skips_byte_order_mark) {
    const LexResult result = lex("\xEF\xBB\xBFx");
    REQUIRE(result.tokens.size() == 2);
    CHECK_EQ(result.tokens[0].lexeme, std::string("x"));
    CHECK_EQ(result.tokens[0].location.lineColumn(), std::string("1:1"));
    CHECK_EQ(result.tokens[0].location.offset, static_cast<std::size_t>(3));
    CHECK(result.diagnostics.empty());
}

TEST_CASE(lexer_tokens_cover_source_exactly) {
    const std::string program = "main: function integer () = {\n\tx: integer = 3 @ 4;\r\n  print x^2, -x;\n}\n";
    const LexResult result = lex(program);
    std::string rebuilt;
    std::size_t position = 0;
    for (const Token& token : result.tokens) {
        REQUIRE(token.location.offset >= position);
        rebuilt += program.substr(position, token.location.offset - position);
        rebuilt += token.lexeme;
        CHECK_EQ(program.substr(token.location.offset, token.lexeme.size()), token.lexeme);
        position = token.endOffset();
    }
    rebuilt += program.substr(position);
    CHECK_EQ(rebuilt, program);
}

TEST_CASE(token_spelling_and_keyword_lookup) {
    CHECK_EQ(std::string(bminor::tokenSpelling(TokenKind::RightParen)), std::string(")"));
    CHECK_EQ(std::string(bminor::tokenSpelling(TokenKind::LessEqual)), std::string("<="));
    CHECK_EQ(std::string(bminor::tokenSpelling(TokenKind::KwFunction)), std::string("function"));
    CHECK(bminor::tokenSpelling(TokenKind::Identifier).empty());
    CHECK(bminor::keywordKind("while") == TokenKind::KwWhile);
    CHECK(!bminor::keywordKind("While").has_value());
}
