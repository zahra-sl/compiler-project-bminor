#include "common/Diagnostics.h"

#include "common/SourceFile.h"
#include "common/Utf8.h"

#include <algorithm>
#include <utility>

namespace bminor {

std::string_view diagnosticKindName(DiagnosticKind kind) {
    switch (kind) {
    case DiagnosticKind::Lexical:
        return "lexical error";
    case DiagnosticKind::Syntax:
        return "syntax error";
    }
    return "error";
}

void Diagnostics::report(DiagnosticKind kind, const SourceLocation& location, std::string message) {
    items_.push_back(Diagnostic{kind, location, std::move(message)});
}

std::vector<Diagnostic> Diagnostics::sorted() const {
    std::vector<Diagnostic> result = items_;
    std::stable_sort(result.begin(), result.end(), [](const Diagnostic& left, const Diagnostic& right) {
        return comesBefore(left.location, right.location);
    });
    return result;
}

std::size_t Diagnostics::count(DiagnosticKind kind) const {
    return static_cast<std::size_t>(std::count_if(items_.begin(), items_.end(), [kind](const Diagnostic& item) {
        return item.kind == kind;
    }));
}

std::string formatDiagnostic(const Diagnostic& diagnostic) {
    std::string text = diagnostic.location.fileName();
    text += ":";
    text += diagnostic.location.lineColumn();
    text += ": ";
    text += diagnosticKindName(diagnostic.kind);
    text += ": ";
    text += diagnostic.message;
    return text;
}

std::string renderDiagnostic(const Diagnostic& diagnostic, const SourceFile& source) {
    std::string text = formatDiagnostic(diagnostic);
    text += "\n";
    if (diagnostic.location.line < 1 || diagnostic.location.line > source.lineCount()) {
        return text;
    }
    const std::string_view line = source.lineText(diagnostic.location.line);
    const std::string number = std::to_string(diagnostic.location.line);
    const std::string gutter(number.size(), ' ');
    text += " " + number + " | ";
    text += line;
    text += "\n";
    text += " " + gutter + " | ";
    int column = 1;
    for (std::size_t index = 0; index < line.size() && column < diagnostic.location.column; ++index) {
        const unsigned char byte = static_cast<unsigned char>(line[index]);
        if (utf8::isContinuationByte(byte)) {
            continue;
        }
        text += byte == '\t' ? '\t' : ' ';
        ++column;
    }
    text += "^\n";
    return text;
}

std::string summarizeDiagnostics(const Diagnostics& diagnostics) {
    const std::size_t lexical = diagnostics.count(DiagnosticKind::Lexical);
    const std::size_t syntax = diagnostics.count(DiagnosticKind::Syntax);
    std::string text = std::to_string(lexical) + (lexical == 1 ? " lexical error" : " lexical errors");
    text += ", " + std::to_string(syntax) + (syntax == 1 ? " syntax error" : " syntax errors");
    return text;
}

}
