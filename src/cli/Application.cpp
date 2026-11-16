#include "cli/Application.h"

#include "ast/AstPrinter.h"
#include "common/Diagnostics.h"
#include "common/SourceFile.h"
#include "frontend/FrontEnd.h"
#include "lexer/Lexer.h"

#include <algorithm>
#include <ostream>
#include <string>
#include <vector>

namespace bminor {

namespace {

std::string tokenLocationText(const Token& token) {
    return token.location.fileName() + ":" + token.location.lineColumn();
}

void printTokens(const std::vector<Token>& tokens, std::ostream& out) {
    std::size_t width = 0;
    for (const Token& token : tokens) {
        width = std::max(width, tokenLocationText(token).size());
    }
    for (const Token& token : tokens) {
        const std::string location = tokenLocationText(token);
        out << location << std::string(width - location.size() + 2, ' ') << describeToken(token) << '\n';
    }
}

int reportDiagnostics(const Diagnostics& diagnostics, const SourceFile& source, std::ostream& err) {
    if (diagnostics.empty()) {
        return exitSuccess;
    }
    for (const Diagnostic& diagnostic : diagnostics.sorted()) {
        err << renderDiagnostic(diagnostic, source);
    }
    err << summarizeDiagnostics(diagnostics) << '\n';
    return exitSourceErrors;
}

}

int runApplication(const CommandLineOptions& options, std::ostream& out, std::ostream& err) {
    if (!options.valid()) {
        err << "bminor: error: " << options.errorMessage << '\n' << usageText();
        return exitUsageError;
    }
    if (options.command == Command::Help) {
        out << usageText();
        return exitSuccess;
    }

    std::string loadError;
    const auto source = SourceFile::load(options.inputPath, loadError);
    if (!source) {
        err << "bminor: error: " << loadError << '\n';
        return exitUsageError;
    }

    if (options.command == Command::Tokens) {
        Diagnostics diagnostics;
        const std::vector<Token> tokens = tokenizeSource(*source, diagnostics);
        printTokens(tokens, out);
        return reportDiagnostics(diagnostics, *source, err);
    }

    const FrontEndResult result = runFrontEnd(*source);
    if (options.command == Command::Check) {
        if (result.diagnostics.empty()) {
            out << source->name() << ": no errors found\n";
        }
        return reportDiagnostics(result.diagnostics, *source, err);
    }
    printAst(*result.program, out);
    return reportDiagnostics(result.diagnostics, *source, err);
}

}
