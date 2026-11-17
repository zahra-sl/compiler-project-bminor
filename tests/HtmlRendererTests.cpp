#include "TestFramework.h"

#include "common/SourceFile.h"
#include "frontend/FrontEnd.h"
#include "highlight/HtmlRenderer.h"
#include "highlight/SemanticClassifier.h"

#include <string>
#include <vector>

using namespace bminor;

namespace {

std::string renderPage(const std::string& text, const std::string& title = "page.bminor") {
    const SourceFile source(title, text);
    const FrontEndResult result = runFrontEnd(source);
    return renderHtml(text, classifyTokens(result.tokens, *result.program, result.diagnostics), title,
                      result.diagnostics.sorted());
}

std::string unescape(const std::string& text) {
    std::string plain;
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (text[index] != '&') {
            plain += text[index];
            continue;
        }
        const std::size_t end = text.find(';', index);
        const std::string entity = text.substr(index, end - index + 1);
        if (entity == "&amp;") {
            plain += '&';
        } else if (entity == "&lt;") {
            plain += '<';
        } else if (entity == "&gt;") {
            plain += '>';
        } else if (entity == "&quot;") {
            plain += '"';
        } else if (entity == "&#39;") {
            plain += '\'';
        } else {
            plain += entity;
        }
        index = end;
    }
    return plain;
}

std::string preContent(const std::string& html, const std::string& openTag) {
    const std::size_t start = html.find(openTag);
    if (start == std::string::npos) {
        return "<missing>";
    }
    std::size_t begin = start + openTag.size();
    if (begin < html.size() && html[begin] == '\n') {
        ++begin;
    }
    const std::size_t end = html.find("</pre>", begin);
    return html.substr(begin, end - begin);
}

std::string visibleText(const std::string& markup) {
    std::string text;
    bool inTag = false;
    for (char character : markup) {
        if (character == '<') {
            inTag = true;
        } else if (character == '>') {
            inTag = false;
        } else if (!inTag) {
            text += character;
        }
    }
    return unescape(text);
}

std::size_t countOf(const std::string& text, const std::string& part) {
    std::size_t count = 0;
    for (std::size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + part.size())) {
        ++count;
    }
    return count;
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

const std::string factorial = "factorial: function integer ( n: integer ) = {\n"
                              "    if (n <= 1) return 1;\n"
                              "    return n * factorial(n - 1);\n"
                              "}\n";

}

TEST_CASE(html_is_a_standalone_page_without_javascript) {
    const std::string html = renderPage(factorial);
    CHECK(html.rfind("<!DOCTYPE html>\n<html lang=\"en\">", 0) == 0);
    CHECK(contains(html, "<meta charset=\"utf-8\">"));
    CHECK(contains(html, "<style>"));
    CHECK(contains(html, "<pre class=\"code\">"));
    CHECK(!contains(html, "<script"));
    CHECK(!contains(html, "<link"));
    CHECK(contains(html, "</body>\n</html>\n"));
    CHECK_EQ(countOf(html, "<span"), countOf(html, "</span>"));
    CHECK_EQ(countOf(html, "<pre"), countOf(html, "</pre>"));
}

TEST_CASE(html_code_block_reproduces_source_exactly) {
    const std::vector<std::string> programs = {
        factorial,
        "",
        "\n\nx: integer;\n",
        "s: string = \"<b> & \\\"quoted\\\" 'x'\"; // a < b && c > d\r\nc: char = '<';\r\n",
        "/* <script>alert(1)</script> */\nx: integer = 5@;\ny: integer = ;\nz: string = \"open\n",
        "\xEF\xBB\xBFs: string = \"\xD8\xB3\xD9\x84\xD8\xA7\xD9\x85\";",
    };
    for (const std::string& program : programs) {
        const std::string html = renderPage(program);
        CHECK_EQ(visibleText(preContent(html, "<pre class=\"code\">")), program);
        CHECK(!contains(preContent(html, "<pre class=\"code\">"), "<script"));
    }
}

TEST_CASE(html_uses_ast_based_classes) {
    const std::string html = renderPage(factorial);
    CHECK(contains(html, "<span class=\"kw\">function</span>"));
    CHECK(contains(html, "<span class=\"kw\">if</span>"));
    CHECK(contains(html, "<span class=\"type\">integer</span>"));
    CHECK(contains(html, "<span class=\"fn decl\">factorial</span>"));
    CHECK(contains(html, "<span class=\"fn\">factorial</span>"));
    CHECK(contains(html, "<span class=\"var decl\">n</span>"));
    CHECK(contains(html, "<span class=\"var\">n</span>"));
    CHECK(contains(html, "<span class=\"lit num\">1</span>"));
    CHECK(contains(html, "<span class=\"op\">&lt;=</span>"));
    CHECK(contains(html, "<span class=\"punc\">{</span>"));
}

TEST_CASE(html_literal_comment_and_error_classes) {
    const std::string html = renderPage("s: string = \"hi\"; c: char = 'x'; b: boolean = false; // note\n"
                                        "bad: integer = 5@;\n");
    CHECK(contains(html, "<span class=\"lit str\">&quot;hi&quot;</span>"));
    CHECK(contains(html, "<span class=\"lit chr\">&#39;x&#39;</span>"));
    CHECK(contains(html, "<span class=\"lit bool\">false</span>"));
    CHECK(contains(html, "<span class=\"com\">// note</span>"));
    CHECK(contains(html, "<span class=\"invalid err\" title=\"page.bminor:2:17: lexical error: invalid character "
                         "&#39;@&#39;\">@</span>"));
}

TEST_CASE(html_lists_diagnostics_or_reports_clean_source) {
    const std::string clean = renderPage(factorial);
    CHECK(contains(clean, "No lexical or syntax errors."));

    const std::string broken = renderPage("y: integer = ;\n");
    CHECK(contains(broken, "<li>page.bminor:1:14: syntax error: expected expression, got &#39;;&#39;</li>"));
    CHECK(contains(broken, "class=\"punc err\""));
}

TEST_CASE(html_line_gutter_matches_line_count) {
    const std::string gutterTag = "<pre class=\"gutter\" aria-hidden=\"true\">";
    CHECK_EQ(preContent(renderPage("a: integer;\nb: integer;\nc: integer;\n"), gutterTag), std::string("1\n2\n3"));
    CHECK_EQ(preContent(renderPage("a: integer;\nb: integer;"), gutterTag), std::string("1\n2"));
    CHECK_EQ(preContent(renderPage("a: integer;\n\n"), gutterTag), std::string("1\n2"));
    CHECK_EQ(preContent(renderPage(""), gutterTag), std::string("1"));
}

TEST_CASE(html_escapes_title_and_text) {
    CHECK_EQ(escapeHtml("<a href=\"x\">&'</a>"), std::string("&lt;a href=&quot;x&quot;&gt;&amp;&#39;&lt;/a&gt;"));
    const std::string html = renderPage("x: integer;", "<odd & name>.bminor");
    CHECK(contains(html, "<title>&lt;odd &amp; name&gt;.bminor</title>"));
    CHECK(!contains(html, "<odd"));
}
