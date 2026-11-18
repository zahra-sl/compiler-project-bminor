#include "TestFramework.h"

#include "common/SourceFile.h"
#include "frontend/FrontEnd.h"
#include "highlight/AnsiRenderer.h"
#include "highlight/HtmlRenderer.h"
#include "highlight/SemanticClassifier.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace bminor;

namespace {

std::filesystem::path examplesDirectory() {
    return std::filesystem::u8path(BMINOR_EXAMPLES_DIR);
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
}

std::vector<std::filesystem::path> sourcesIn(const std::string& folder) {
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::directory_iterator(examplesDirectory() / folder)) {
        if (entry.path().extension() == ".bminor") {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

std::string stripAnsi(const std::string& text) {
    std::string plain;
    for (std::size_t index = 0; index < text.size(); ++index) {
        if (text[index] == '\x1b') {
            index = text.find('m', index);
            continue;
        }
        plain += text[index];
    }
    return plain;
}

}

TEST_CASE(examples_folders_are_present) {
    CHECK(sourcesIn("valid").size() >= 8);
    CHECK(sourcesIn("invalid").size() >= 5);
}

TEST_CASE(examples_valid_programs_have_no_errors_and_render_exactly) {
    for (const std::filesystem::path& path : sourcesIn("valid")) {
        const std::string name = path.filename().u8string();
        const std::string text = readFile(path);
        const SourceFile source(name, text);
        const FrontEndResult result = runFrontEnd(source);
        if (!result.diagnostics.empty()) {
            minitest::recordFailure(__FILE__, __LINE__, name + ": " + formatDiagnostic(result.diagnostics.sorted()[0]));
        }
        CHECK(!result.program->declarations.empty());
        const std::vector<ClassifiedToken> tokens = classifyTokens(result.tokens, *result.program, result.diagnostics);
        CHECK_EQ(stripAnsi(renderAnsi(text, tokens)), text);
        const std::string html = renderHtml(text, tokens, name, result.diagnostics.sorted());
        CHECK(html.find("No lexical or syntax errors.") != std::string::npos);
    }
}

TEST_CASE(examples_invalid_programs_report_expected_diagnostics) {
    for (const std::filesystem::path& path : sourcesIn("invalid")) {
        const std::string name = path.filename().u8string();
        const SourceFile source(name, readFile(path));
        const FrontEndResult result = runFrontEnd(source);
        std::string actual;
        for (const Diagnostic& diagnostic : result.diagnostics.sorted()) {
            actual += formatDiagnostic(diagnostic) + "\n";
        }
        std::filesystem::path expectedPath = path;
        expectedPath.replace_extension(".expected");
        REQUIRE(std::filesystem::exists(expectedPath));
        std::string expected = readFile(expectedPath);
        expected.erase(std::remove(expected.begin(), expected.end(), '\r'), expected.end());
        CHECK(!actual.empty());
        if (actual != expected) {
            minitest::recordFailure(__FILE__, __LINE__, name + " diagnostics differ\n--- actual ---\n" + actual +
                                                            "--- expected ---\n" + expected);
        }
    }
}
