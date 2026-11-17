#include "TestFramework.h"

#include "cli/Application.h"
#include "cli/CommandLine.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using bminor::Command;
using bminor::CommandLineOptions;

namespace {

class TemporarySource {
public:
    TemporarySource(const std::string& name, const std::string& content)
        : path_(std::filesystem::temp_directory_path() / name) {
        std::ofstream output(path_, std::ios::binary);
        output << content;
    }

    ~TemporarySource() {
        std::error_code ignored;
        std::filesystem::remove(path_, ignored);
    }

    std::string path() const { return path_.u8string(); }

private:
    std::filesystem::path path_;
};

struct RunResult {
    int exitCode;
    std::string out;
    std::string err;
};

RunResult run(const std::vector<std::string>& arguments) {
    std::vector<std::string> full = {"bminor"};
    full.insert(full.end(), arguments.begin(), arguments.end());
    std::ostringstream out;
    std::ostringstream err;
    const int exitCode = bminor::runApplication(bminor::parseCommandLine(full), out, err);
    return RunResult{exitCode, out.str(), err.str()};
}

bool hasLine(const std::string& text, const std::string& prefix, const std::string& suffix) {
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        const bool startsWith = line.compare(0, prefix.size(), prefix) == 0;
        const bool endsWith = line.size() >= suffix.size() &&
                              line.compare(line.size() - suffix.size(), suffix.size(), suffix) == 0;
        if (startsWith && endsWith) {
            return true;
        }
    }
    return false;
}

}

TEST_CASE(command_line_parses_tokens_option_and_file) {
    const CommandLineOptions options = bminor::parseCommandLine({"bminor", "--tokens", "a.bminor"});
    CHECK(options.valid());
    CHECK(options.command == Command::Tokens);
    CHECK_EQ(options.inputPath, std::string("a.bminor"));
}

TEST_CASE(command_line_reports_usage_errors) {
    CHECK(!bminor::parseCommandLine({"bminor"}).valid());
    CHECK(!bminor::parseCommandLine({"bminor", "--bogus", "a.bminor"}).valid());
    CHECK(!bminor::parseCommandLine({"bminor", "a.bminor", "b.bminor"}).valid());
    CHECK(bminor::parseCommandLine({"bminor", "--help"}).command == Command::Help);
}

TEST_CASE(application_prints_tokens_with_locations) {
    TemporarySource source("bminor_app_tokens.bminor", "x: integer = 5;\n");
    const RunResult result = run({"--tokens", source.path()});
    CHECK_EQ(result.exitCode, bminor::exitSuccess);
    CHECK(result.err.empty());
    CHECK(hasLine(result.out, source.path() + ":1:1 ", "IDENT(x)"));
    CHECK(hasLine(result.out, source.path() + ":1:4 ", "KW(integer)"));
    CHECK(hasLine(result.out, source.path() + ":1:14 ", "INT(5)"));
    CHECK(hasLine(result.out, source.path() + ":2:1 ", "EOF"));
}

TEST_CASE(application_reports_lexical_errors_and_still_lists_tokens) {
    TemporarySource source("bminor_app_invalid.bminor", "x: integer = 5@;\ny: integer = 10;\n");
    const RunResult result = run({"--tokens", source.path()});
    CHECK_EQ(result.exitCode, bminor::exitSourceErrors);
    CHECK(result.out.find("INVALID('@')") != std::string::npos);
    CHECK(result.out.find("INT(10)") != std::string::npos);
    CHECK(result.err.find(":1:15: lexical error: invalid character '@'") != std::string::npos);
    CHECK(result.err.find("1 lexical error, 0 syntax errors") != std::string::npos);
}

TEST_CASE(application_prints_ast) {
    TemporarySource source("bminor_app_ast.bminor", "x: integer = 5;\n");
    const RunResult result = run({"--ast", source.path()});
    CHECK_EQ(result.exitCode, bminor::exitSuccess);
    CHECK(result.err.empty());
    CHECK_EQ(result.out, std::string("Program(loc=1:1)\n"
                                     "  declarations[0]: VarDecl(name='x', loc=1:1)\n"
                                     "    type: PrimitiveType(integer, loc=1:4)\n"
                                     "    initializer: IntLiteral(value=5, loc=1:14)\n"));
}

TEST_CASE(application_ast_reports_syntax_errors) {
    TemporarySource source("bminor_app_ast_error.bminor", "x: integer = ;\n");
    const RunResult result = run({"--ast", source.path()});
    CHECK_EQ(result.exitCode, bminor::exitSourceErrors);
    CHECK(result.out.find("Program(") != std::string::npos);
    CHECK(result.err.find(":1:14: syntax error: expected expression, got ';'") != std::string::npos);
    CHECK(result.err.find("0 lexical errors, 1 syntax error") != std::string::npos);
}

TEST_CASE(application_check_reports_all_errors_or_success) {
    TemporarySource good("bminor_app_check_ok.bminor", "main: function integer () = { return 0; }\n");
    const RunResult success = run({"--check", good.path()});
    CHECK_EQ(success.exitCode, bminor::exitSuccess);
    CHECK(success.out.find("no errors found") != std::string::npos);
    CHECK(success.err.empty());

    TemporarySource bad("bminor_app_check_bad.bminor", "x: integer = ;\ny: integer = 1 +;\nz: integer = 2@;\n");
    const RunResult failure = run({"--check", bad.path()});
    CHECK_EQ(failure.exitCode, bminor::exitSourceErrors);
    CHECK(failure.out.empty());
    CHECK(failure.err.find(":1:14: syntax error") != std::string::npos);
    CHECK(failure.err.find(":2:17: syntax error") != std::string::npos);
    CHECK(failure.err.find(":3:15: lexical error") != std::string::npos);
    CHECK(failure.err.find("1 lexical error, 2 syntax errors") != std::string::npos);
}

TEST_CASE(application_classify_lists_categories) {
    TemporarySource source("bminor_app_classify.bminor", "f: function void () = { g(); }\n");
    const RunResult result = run({"--classify", source.path()});
    CHECK_EQ(result.exitCode, bminor::exitSuccess);
    CHECK(hasLine(result.out, source.path() + ":1:1 ", "f"));
    CHECK(result.out.find("fn decl") != std::string::npos);
    CHECK(hasLine(result.out, source.path() + ":1:25 ", "g"));
    CHECK(result.out.find("kw") != std::string::npos);
}

TEST_CASE(application_ansi_is_default_and_keeps_source_text) {
    const std::string content = "main: function integer () = {\n    return 0;\n}\n";
    TemporarySource source("bminor_app_ansi.bminor", content);
    const RunResult explicitAnsi = run({"--ansi", source.path()});
    const RunResult byDefault = run({source.path()});
    CHECK_EQ(explicitAnsi.exitCode, bminor::exitSuccess);
    CHECK_EQ(explicitAnsi.out, byDefault.out);
    CHECK(explicitAnsi.out.find("\x1b[1;34mreturn\x1b[0m") != std::string::npos);
    std::string plain;
    for (std::size_t index = 0; index < explicitAnsi.out.size(); ++index) {
        if (explicitAnsi.out[index] == '\x1b') {
            index = explicitAnsi.out.find('m', index);
            continue;
        }
        plain += explicitAnsi.out[index];
    }
    CHECK_EQ(plain, content);
}

TEST_CASE(application_writes_html_file) {
    TemporarySource source("bminor_app_html.bminor", "main: function integer () = { return 0; }\n");
    const std::filesystem::path output = std::filesystem::temp_directory_path() / "bminor_app_html_output.html";
    std::filesystem::remove(output);
    const RunResult result = run({"--html", source.path(), "-o", output.u8string()});
    CHECK_EQ(result.exitCode, bminor::exitSuccess);
    CHECK(result.out.find("wrote ") != std::string::npos);
    REQUIRE(std::filesystem::exists(output));
    std::ifstream file(output, std::ios::binary);
    const std::string html((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    CHECK(html.rfind("<!DOCTYPE html>", 0) == 0);
    CHECK(html.find("<span class=\"fn decl\">main</span>") != std::string::npos);
    std::filesystem::remove(output);

    const RunResult missingName = run({"--html", source.path(), "-o"});
    CHECK_EQ(missingName.exitCode, bminor::exitUsageError);
    CHECK(missingName.err.find("needs a file name") != std::string::npos);
}

TEST_CASE(application_handles_help_and_bad_input) {
    const RunResult help = run({"--help"});
    CHECK_EQ(help.exitCode, bminor::exitSuccess);
    CHECK(help.out.find("usage: bminor") != std::string::npos);

    const RunResult missing = run({"--tokens", "no_such_file.bminor"});
    CHECK_EQ(missing.exitCode, bminor::exitUsageError);
    CHECK(missing.err.find("cannot open file") != std::string::npos);

    const RunResult unknown = run({"--colour", "x.bminor"});
    CHECK_EQ(unknown.exitCode, bminor::exitUsageError);
    CHECK(unknown.err.find("unknown option '--colour'") != std::string::npos);
}
