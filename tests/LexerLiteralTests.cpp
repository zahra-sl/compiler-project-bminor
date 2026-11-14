#include "TestFramework.h"

#include "common/Diagnostics.h"
#include "common/SourceFile.h"
#include "lexer/Lexer.h"

#include <string>
#include <vector>

using bminor::Diagnostics;
using bminor::SourceFile;
using bminor::Token;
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

const std::string& firstMessage(const LexResult& result) {
    static const std::string none;
    return result.diagnostics.empty() ? none : result.diagnostics.all().front().message;
}

}

TEST_CASE(line_comment_runs_to_end_of_line) {
    const LexResult result = lex("a=5; // A C++ style comment\nb");
    CHECK_EQ(bminor::describeTokenStream(result.tokens),
             std::string("IDENT(a) ASSIGN INT(5) SEMI COMMENT(// A C++ style comment) IDENT(b) EOF"));
    CHECK(result.tokens[4].kind == TokenKind::LineComment);
    CHECK_EQ(result.tokens[4].location.lineColumn(), std::string("1:6"));
    CHECK_EQ(result.tokens[5].location.lineColumn(), std::string("2:1"));
    CHECK(result.diagnostics.empty());
}

TEST_CASE(line_comment_excludes_windows_line_ending) {
    const LexResult result = lex("// note\r\nx");
    CHECK_EQ(result.tokens[0].lexeme, std::string("// note"));
    CHECK_EQ(result.tokens[1].location.lineColumn(), std::string("2:1"));
}

TEST_CASE(line_comment_at_end_of_file) {
    CHECK_EQ(stream("x // last"), std::string("IDENT(x) COMMENT(// last) EOF"));
    CHECK_EQ(stream("//"), std::string("COMMENT(//) EOF"));
}

TEST_CASE(block_comment_single_and_multi_line) {
    CHECK_EQ(stream("/*A C-style comment */x"), std::string("COMMENT(/*A C-style comment */) IDENT(x) EOF"));
    const LexResult result = lex("a /* line one\n   line two */ b");
    REQUIRE(result.tokens.size() == 4);
    CHECK(result.tokens[1].kind == TokenKind::BlockComment);
    CHECK_EQ(result.tokens[1].lexeme, std::string("/* line one\n   line two */"));
    CHECK_EQ(result.tokens[2].location.lineColumn(), std::string("2:16"));
    CHECK(result.diagnostics.empty());
}

TEST_CASE(block_comments_do_not_nest) {
    CHECK_EQ(stream("/* a /* b */ c */"), std::string("COMMENT(/* a /* b */) IDENT(c) OP(*) OP(/) EOF"));
    CHECK_EQ(stream("/**/x/***/"), std::string("COMMENT(/**/) IDENT(x) COMMENT(/***/) EOF"));
}

TEST_CASE(comment_markers_inside_other_tokens) {
    CHECK_EQ(stream("\"// not /* a comment\""), std::string("STRING(\"// not /* a comment\") EOF"));
    CHECK_EQ(stream("// has /* inside\nx"), std::string("COMMENT(// has /* inside) IDENT(x) EOF"));
    CHECK_EQ(stream("/* has // inside */x"), std::string("COMMENT(/* has // inside */) IDENT(x) EOF"));
    CHECK_EQ(stream("a / b */ c"), std::string("IDENT(a) OP(/) IDENT(b) OP(*) OP(/) IDENT(c) EOF"));
}

TEST_CASE(unterminated_block_comment_is_reported_at_its_start) {
    const LexResult result = lex("x /* never closed\ny = 1;");
    REQUIRE(result.tokens.size() == 3);
    CHECK(result.tokens[1].kind == TokenKind::BlockComment);
    CHECK(result.tokens[1].hasError);
    CHECK_EQ(result.tokens[1].lexeme, std::string("/* never closed\ny = 1;"));
    CHECK(result.tokens[2].kind == TokenKind::EndOfFile);
    REQUIRE(result.diagnostics.count() == 1);
    CHECK_EQ(result.diagnostics.all()[0].location.lineColumn(), std::string("1:3"));
    CHECK(firstMessage(result).find("unterminated block comment") != std::string::npos);
}

TEST_CASE(string_literal_decodes_escape_sequences) {
    const LexResult result = lex("\"hello world\\n\"");
    REQUIRE(result.tokens.size() == 2);
    CHECK(result.tokens[0].kind == TokenKind::StringLiteral);
    CHECK_EQ(result.tokens[0].lexeme, std::string("\"hello world\\n\""));
    CHECK_EQ(result.tokens[0].textValue, std::string("hello world\n"));
    CHECK_EQ(bminor::describeTokenStream(result.tokens), std::string("STRING(\"hello world\\n\") EOF"));

    const LexResult escapes = lex("\"a\\0b\\\"c\\\\d\\qe\\'f\"");
    REQUIRE(escapes.tokens.size() == 2);
    CHECK_EQ(escapes.tokens[0].textValue, std::string("a\0b\"c\\dqe'f", 11));
    CHECK(escapes.diagnostics.empty());
}

TEST_CASE(string_literal_edge_cases) {
    const LexResult empty = lex("\"\"");
    CHECK(empty.tokens[0].kind == TokenKind::StringLiteral);
    CHECK(empty.tokens[0].textValue.empty());

    const LexResult unicode = lex("\"\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85\" x");
    CHECK(unicode.tokens[0].kind == TokenKind::StringLiteral);
    CHECK_EQ(unicode.tokens[1].location.column, 8);
    CHECK(unicode.diagnostics.empty());

    CHECK_EQ(stream("print \"a\", \"b\";"), std::string("KW(print) STRING(\"a\") COMMA STRING(\"b\") SEMI EOF"));
}

TEST_CASE(unterminated_string_stops_at_end_of_line) {
    const LexResult result = lex("s = \"abc;\ny = 1;");
    CHECK_EQ(bminor::describeTokenStream(result.tokens),
             std::string("IDENT(s) ASSIGN INVALID('\"abc;') IDENT(y) ASSIGN INT(1) SEMI EOF"));
    REQUIRE(result.diagnostics.count() == 1);
    CHECK_EQ(result.diagnostics.all()[0].location.lineColumn(), std::string("1:5"));
    CHECK(firstMessage(result).find("unterminated string literal") != std::string::npos);
    CHECK(result.tokens[2].hasError);
}

TEST_CASE(unterminated_string_at_end_of_file_and_after_backslash) {
    const LexResult atEof = lex("\"abc");
    CHECK_EQ(bminor::describeTokenStream(atEof.tokens), std::string("INVALID('\"abc') EOF"));
    CHECK_EQ(atEof.diagnostics.count(), static_cast<std::size_t>(1));

    const LexResult backslash = lex("\"abc\\\nx");
    CHECK_EQ(bminor::describeTokenStream(backslash.tokens), std::string("INVALID('\"abc\\') IDENT(x) EOF"));
    CHECK(firstMessage(backslash).find("unterminated string literal") != std::string::npos);

    const LexResult crlf = lex("\"abc\r\nx");
    CHECK_EQ(crlf.tokens[0].lexeme, std::string("\"abc"));
    CHECK_EQ(crlf.tokens[1].location.lineColumn(), std::string("2:1"));
}

TEST_CASE(string_length_limit_counts_decoded_characters) {
    const LexResult exact = lex("\"" + std::string(256, 'a') + "\"");
    CHECK(exact.diagnostics.empty());

    const LexResult escaped = lex("\"" + std::string(255, 'a') + "\\n\"");
    CHECK(escaped.diagnostics.empty());

    const LexResult tooLong = lex("\"" + std::string(257, 'a') + "\";");
    REQUIRE(tooLong.tokens.size() == 3);
    CHECK(tooLong.tokens[0].kind == TokenKind::StringLiteral);
    CHECK(tooLong.tokens[0].hasError);
    CHECK(tooLong.tokens[1].kind == TokenKind::Semicolon);
    CHECK(firstMessage(tooLong).find("limit is 256") != std::string::npos);
}

TEST_CASE(char_literals_and_values) {
    const LexResult result = lex("'q' '\\n' '\\0' '\\'' '\\\\' ' ' '\"' '\\a'");
    REQUIRE(result.tokens.size() == 9);
    for (std::size_t index = 0; index < 8; ++index) {
        CHECK(result.tokens[index].kind == TokenKind::CharLiteral);
    }
    CHECK_EQ(result.tokens[0].integerValue, static_cast<std::int64_t>('q'));
    CHECK_EQ(result.tokens[1].integerValue, static_cast<std::int64_t>(10));
    CHECK_EQ(result.tokens[2].integerValue, static_cast<std::int64_t>(0));
    CHECK_EQ(result.tokens[3].integerValue, static_cast<std::int64_t>('\''));
    CHECK_EQ(result.tokens[4].integerValue, static_cast<std::int64_t>('\\'));
    CHECK_EQ(result.tokens[5].integerValue, static_cast<std::int64_t>(' '));
    CHECK_EQ(result.tokens[6].integerValue, static_cast<std::int64_t>('"'));
    CHECK_EQ(result.tokens[7].integerValue, static_cast<std::int64_t>('a'));
    CHECK_EQ(bminor::describeToken(result.tokens[0]), std::string("CHAR('q')"));
    CHECK(result.diagnostics.empty());
}

TEST_CASE(char_literal_errors) {
    const LexResult empty = lex("c = '';");
    CHECK(empty.tokens[2].kind == TokenKind::Invalid);
    CHECK(firstMessage(empty).find("empty character literal") != std::string::npos);
    CHECK(empty.tokens[3].kind == TokenKind::Semicolon);

    const LexResult tooMany = lex("c = 'ab';");
    CHECK_EQ(tooMany.tokens[2].lexeme, std::string("'ab'"));
    CHECK(tooMany.tokens[2].kind == TokenKind::Invalid);
    CHECK(firstMessage(tooMany).find("exactly one character") != std::string::npos);

    const LexResult nonAscii = lex("c = '\xC3\xA9';");
    CHECK(nonAscii.tokens[2].kind == TokenKind::Invalid);
    CHECK(firstMessage(nonAscii).find("ASCII") != std::string::npos);

    const LexResult unterminated = lex("c = 'a;\nd = 'b';");
    CHECK_EQ(bminor::describeTokenStream(unterminated.tokens),
             std::string("IDENT(c) ASSIGN INVALID(''a;') IDENT(d) ASSIGN CHAR('b') SEMI EOF"));
    CHECK(firstMessage(unterminated).find("unterminated character literal") != std::string::npos);
}

TEST_CASE(spec_lexer_error_example_with_comments) {
    const std::string program = "x: integer = 5@;    /* '@' is not a valid B-Minor token:\n"
                                "                       INVALID('@') emitted at 1:15, then scan resumes */\n"
                                "y: integer = 10;    /* scanned correctly: INT(10) */\n";
    const LexResult result = lex(program);
    REQUIRE(result.diagnostics.count() == 1);
    CHECK_EQ(bminor::formatDiagnostic(result.diagnostics.all()[0]),
             std::string("test.bminor:1:15: lexical error: invalid character '@'"));
    REQUIRE(result.tokens.size() == 16);
    CHECK(result.tokens[7].kind == TokenKind::BlockComment);
    CHECK_EQ(result.tokens[8].location.lineColumn(), std::string("3:1"));
    CHECK_EQ(result.tokens[12].location.lineColumn(), std::string("3:14"));
    CHECK_EQ(result.tokens[12].integerValue, static_cast<std::int64_t>(10));
}

TEST_CASE(tokens_with_comments_and_strings_cover_source_exactly) {
    const std::string program = "/* header */\nmain: function integer () = {\n"
                                "\ts: string = \"a\\\"b\"; // trailing\r\n"
                                "  c: char = '\\n'; x = 'bad\n  @ \"open\n}\n";
    const LexResult result = lex(program);
    std::string rebuilt;
    std::size_t position = 0;
    for (const Token& token : result.tokens) {
        REQUIRE(token.location.offset >= position);
        for (std::size_t index = position; index < token.location.offset; ++index) {
            const char gap = program[index];
            CHECK(gap == ' ' || gap == '\t' || gap == '\n' || gap == '\r');
        }
        rebuilt += program.substr(position, token.location.offset - position);
        rebuilt += token.lexeme;
        position = token.endOffset();
    }
    rebuilt += program.substr(position);
    CHECK_EQ(rebuilt, program);
    CHECK_EQ(result.diagnostics.count(), static_cast<std::size_t>(3));
}
