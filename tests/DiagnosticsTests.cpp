#include "TestFramework.h"

#include "common/Diagnostics.h"
#include "common/SourceFile.h"

#include <string>

using bminor::Diagnostic;
using bminor::DiagnosticKind;
using bminor::Diagnostics;
using bminor::SourceFile;

TEST_CASE(diagnostic_format_matches_compiler_style) {
    SourceFile source("test.bminor", "x: integer = 5@;\n");
    Diagnostics diagnostics;
    diagnostics.report(DiagnosticKind::Lexical, source.locationAt(14), "invalid character '@'");
    REQUIRE(diagnostics.count() == 1);
    CHECK_EQ(bminor::formatDiagnostic(diagnostics.all().front()),
             std::string("test.bminor:1:15: lexical error: invalid character '@'"));
}

TEST_CASE(diagnostic_render_shows_source_line_and_caret) {
    SourceFile source("test.bminor", "x: integer = 5@;\n");
    Diagnostic diagnostic{DiagnosticKind::Lexical, source.locationAt(14), "invalid character '@'"};
    const std::string expected = "test.bminor:1:15: lexical error: invalid character '@'\n"
                                 " 1 | x: integer = 5@;\n"
                                 "   |               ^\n";
    CHECK_EQ(bminor::renderDiagnostic(diagnostic, source), expected);
}

TEST_CASE(diagnostic_render_keeps_tabs_for_caret_alignment) {
    SourceFile source("t.bminor", "\tif (x\n");
    Diagnostic diagnostic{DiagnosticKind::Syntax, source.locationAt(5), "expected ')'"};
    const std::string expected = "t.bminor:1:6: syntax error: expected ')'\n"
                                 " 1 | \tif (x\n"
                                 "   | \t    ^\n";
    CHECK_EQ(bminor::renderDiagnostic(diagnostic, source), expected);
}

TEST_CASE(diagnostics_sorted_by_position_and_counted_by_kind) {
    SourceFile source("s.bminor", "a\nbb\nccc\n");
    Diagnostics diagnostics;
    diagnostics.report(DiagnosticKind::Syntax, source.locationAt(5), "third");
    diagnostics.report(DiagnosticKind::Lexical, source.locationAt(0), "first");
    diagnostics.report(DiagnosticKind::Syntax, source.locationAt(3), "second");

    const auto ordered = diagnostics.sorted();
    REQUIRE(ordered.size() == 3);
    CHECK_EQ(ordered[0].message, std::string("first"));
    CHECK_EQ(ordered[1].message, std::string("second"));
    CHECK_EQ(ordered[2].message, std::string("third"));
    CHECK_EQ(diagnostics.count(DiagnosticKind::Lexical), static_cast<std::size_t>(1));
    CHECK_EQ(diagnostics.count(DiagnosticKind::Syntax), static_cast<std::size_t>(2));
    CHECK_EQ(bminor::summarizeDiagnostics(diagnostics), std::string("1 lexical error, 2 syntax errors"));
}

TEST_CASE(empty_diagnostics_summary) {
    Diagnostics diagnostics;
    CHECK(diagnostics.empty());
    CHECK_EQ(bminor::summarizeDiagnostics(diagnostics), std::string("0 lexical errors, 0 syntax errors"));
}
