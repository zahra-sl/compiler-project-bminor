#include "highlight/HtmlRenderer.h"

#include <algorithm>

namespace bminor {

namespace {

constexpr std::string_view styleSheet = R"(
:root {
  color-scheme: dark;
  --background: #1e1f24;
  --panel: #26282f;
  --border: #3a3d46;
  --text: #d7dae0;
  --muted: #7f848e;
}
* { box-sizing: border-box; }
body {
  margin: 0;
  padding: 24px;
  background: var(--background);
  color: var(--text);
  font-family: "Segoe UI", Arial, sans-serif;
}
h1 { font-size: 18px; font-weight: 600; margin: 0 0 12px; }
h2 { font-size: 15px; font-weight: 600; margin: 24px 0 8px; }
.source {
  display: flex;
  border: 1px solid var(--border);
  border-radius: 6px;
  background: var(--panel);
  overflow-x: auto;
}
pre {
  margin: 0;
  padding: 12px 16px;
  font-family: Consolas, "Cascadia Mono", "DejaVu Sans Mono", monospace;
  font-size: 14px;
  line-height: 1.5;
  tab-size: 4;
}
pre.gutter {
  color: var(--muted);
  text-align: right;
  border-right: 1px solid var(--border);
  user-select: none;
}
pre.code { flex: 1; }
.kw { color: #5c9cf5; font-weight: bold; }
.type { color: #4ec9b0; }
.var { color: #e6e6e6; }
.fn { color: #e5c07b; }
.decl { font-weight: bold; }
.lit.num, .lit.bool { color: #f0a35e; }
.lit.str, .lit.chr { color: #98c379; }
.op { color: #bfc4cc; }
.punc { color: #8b919c; }
.com { color: var(--muted); font-style: italic; }
.ident { color: var(--text); }
.invalid { color: #f05b5b; }
.err {
  color: #f05b5b;
  text-decoration: underline wavy #f05b5b;
  text-underline-offset: 3px;
}
ul.diagnostics { margin: 0; padding-left: 20px; font-family: Consolas, monospace; font-size: 13px; }
ul.diagnostics li { margin: 4px 0; color: #f0a0a0; }
p.clean { color: #98c379; margin: 0; }
.legend { display: flex; flex-wrap: wrap; gap: 8px 16px; font-family: Consolas, monospace; font-size: 13px; }
)";

int countVisibleLines(const std::string& source) {
    const int newlines = static_cast<int>(std::count(source.begin(), source.end(), '\n'));
    const bool endsWithNewline = !source.empty() && source.back() == '\n';
    return endsWithNewline ? newlines : newlines + 1;
}

}

std::string escapeHtml(std::string_view text) {
    std::string escaped;
    escaped.reserve(text.size());
    for (char character : text) {
        switch (character) {
        case '&':
            escaped += "&amp;";
            break;
        case '<':
            escaped += "&lt;";
            break;
        case '>':
            escaped += "&gt;";
            break;
        case '"':
            escaped += "&quot;";
            break;
        case '\'':
            escaped += "&#39;";
            break;
        default:
            escaped += character;
            break;
        }
    }
    return escaped;
}

std::string htmlClassFor(const ClassifiedToken& token) {
    std::string classes;
    if (isLiteralCategory(token.category)) {
        classes = "lit ";
    }
    classes += highlightCategoryName(token.category);
    if (token.isDeclaration) {
        classes += " decl";
    }
    if (token.hasError) {
        classes += " err";
    }
    return classes;
}

std::string renderHtml(const std::string& source, const std::vector<ClassifiedToken>& tokens, const std::string& title,
                       const std::vector<Diagnostic>& diagnostics) {
    std::string html;
    html.reserve(source.size() * 4 + styleSheet.size() + 1024);
    html += "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n";
    html += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n";
    html += "<title>" + escapeHtml(title) + "</title>\n<style>";
    html += styleSheet;
    html += "</style>\n</head>\n<body>\n";
    html += "<h1>" + escapeHtml(title) + "</h1>\n";

    html += "<div class=\"source\">\n<pre class=\"gutter\" aria-hidden=\"true\">\n";
    const int lines = countVisibleLines(source);
    for (int line = 1; line <= lines; ++line) {
        html += std::to_string(line);
        if (line < lines) {
            html += '\n';
        }
    }
    html += "</pre>\n<pre class=\"code\">\n";

    std::size_t position = 0;
    for (const ClassifiedToken& token : tokens) {
        if (token.offset < position || token.offset > source.size()) {
            continue;
        }
        html += escapeHtml(std::string_view(source).substr(position, token.offset - position));
        const std::size_t length = std::min(token.length, source.size() - token.offset);
        html += "<span class=\"" + htmlClassFor(token) + "\"";
        if (!token.errorMessage.empty()) {
            html += " title=\"" + escapeHtml(token.errorMessage) + "\"";
        }
        html += ">";
        html += escapeHtml(std::string_view(source).substr(token.offset, length));
        html += "</span>";
        position = token.offset + length;
    }
    html += escapeHtml(std::string_view(source).substr(std::min(position, source.size())));
    html += "</pre>\n</div>\n";

    html += "<h2>Diagnostics</h2>\n";
    if (diagnostics.empty()) {
        html += "<p class=\"clean\">No lexical or syntax errors.</p>\n";
    } else {
        html += "<ul class=\"diagnostics\">\n";
        for (const Diagnostic& diagnostic : diagnostics) {
            html += "<li>" + escapeHtml(formatDiagnostic(diagnostic)) + "</li>\n";
        }
        html += "</ul>\n";
    }

    html += "<h2>Legend</h2>\n<div class=\"legend\">"
            "<span class=\"kw\">keyword</span>"
            "<span class=\"type\">type</span>"
            "<span class=\"fn\">function</span>"
            "<span class=\"var\">variable</span>"
            "<span class=\"decl\">declaration</span>"
            "<span class=\"lit num\">integer</span>"
            "<span class=\"lit str\">string and char</span>"
            "<span class=\"lit bool\">boolean</span>"
            "<span class=\"op\">operator</span>"
            "<span class=\"com\">comment</span>"
            "<span class=\"err\">error</span>"
            "</div>\n";
    html += "</body>\n</html>\n";
    return html;
}

}
