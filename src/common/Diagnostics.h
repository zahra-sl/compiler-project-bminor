#pragma once

#include "common/SourceLocation.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace bminor {

class SourceFile;

enum class DiagnosticKind {
    Lexical,
    Syntax
};

std::string_view diagnosticKindName(DiagnosticKind kind);

struct Diagnostic {
    DiagnosticKind kind;
    SourceLocation location;
    std::string message;
};

class Diagnostics {
public:
    void report(DiagnosticKind kind, const SourceLocation& location, std::string message);

    const std::vector<Diagnostic>& all() const { return items_; }
    std::vector<Diagnostic> sorted() const;

    bool empty() const { return items_.empty(); }
    std::size_t count() const { return items_.size(); }
    std::size_t count(DiagnosticKind kind) const;

private:
    std::vector<Diagnostic> items_;
};

std::string formatDiagnostic(const Diagnostic& diagnostic);
std::string renderDiagnostic(const Diagnostic& diagnostic, const SourceFile& source);
std::string summarizeDiagnostics(const Diagnostics& diagnostics);

}
