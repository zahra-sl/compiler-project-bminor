#include "cli/Application.h"

#include "ast/AstPrinter.h"
#include "common/Diagnostics.h"
#include "common/SourceFile.h"
#include "frontend/FrontEnd.h"
#include "highlight/AnsiRenderer.h"
#include "highlight/HtmlRenderer.h"
#include "highlight/SemanticClassifier.h"
#include "lexer/Lexer.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <ostream>
#include <sstream>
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

void printClassification(const std::vector<ClassifiedToken>& tokens, std::ostream& out) {
    std::size_t width = 0;
    for (const ClassifiedToken& token : tokens) {
        width = std::max(width, token.location.fileName().size() + token.location.lineColumn().size() + 1);
    }
    for (const ClassifiedToken& token : tokens) {
        const std::string location = token.location.fileName() + ":" + token.location.lineColumn();
        std::string category(highlightCategoryName(token.category));
        if (token.isDeclaration) {
            category += " decl";
        }
        if (token.hasError) {
            category += " error";
        }
        out << location << std::string(width - location.size() + 2, ' ') << category
            << std::string(category.size() < 16 ? 16 - category.size() : 1, ' ') << printableText(token.lexeme) << '\n';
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

int produceOutput(Command command, const SourceFile& source, std::ostream& out, std::ostream& err) {
    if (command == Command::Tokens) {
        Diagnostics diagnostics;
        const std::vector<Token> tokens = tokenizeSource(source, diagnostics);
        printTokens(tokens, out);
        return reportDiagnostics(diagnostics, source, err);
    }

    const FrontEndResult result = runFrontEnd(source);
    switch (command) {
    case Command::Check:
        if (result.diagnostics.empty()) {
            out << source.name() << ": no errors found\n";
        }
        break;
    case Command::Ansi:
        out << renderAnsi(source.text(), classifyTokens(result.tokens, *result.program, result.diagnostics));
        break;
    case Command::Html:
        out << renderHtml(source.text(), classifyTokens(result.tokens, *result.program, result.diagnostics),
                          source.name(), result.diagnostics.sorted());
        break;
    case Command::Classify:
        printClassification(classifyTokens(result.tokens, *result.program, result.diagnostics), out);
        break;
    default:
        printAst(*result.program, out);
        break;
    }
    return reportDiagnostics(result.diagnostics, source, err);
}

bool writeFile(const std::string& utf8Path, const std::string& content) {
    std::ofstream file(std::filesystem::u8path(utf8Path), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!file) {
        return false;
    }
    file << content;
    return static_cast<bool>(file);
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

    if (options.outputPath.empty()) {
        return produceOutput(options.command, *source, out, err);
    }

    std::ostringstream produced;
    const int status = produceOutput(options.command, *source, produced, err);
    if (!writeFile(options.outputPath, produced.str())) {
        err << "bminor: error: cannot write file '" << options.outputPath << "'\n";
        return exitUsageError;
    }
    out << "wrote " << options.outputPath << '\n';
    return status;
}

}
