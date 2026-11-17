#include "cli/CommandLine.h"

namespace bminor {

CommandLineOptions parseCommandLine(const std::vector<std::string>& arguments) {
    CommandLineOptions options;
    bool helpRequested = false;
    for (std::size_t index = 1; index < arguments.size(); ++index) {
        const std::string& argument = arguments[index];
        if (argument == "-h" || argument == "--help") {
            helpRequested = true;
        } else if (argument == "--ansi") {
            options.command = Command::Ansi;
        } else if (argument == "--html") {
            options.command = Command::Html;
        } else if (argument == "--tokens") {
            options.command = Command::Tokens;
        } else if (argument == "--ast") {
            options.command = Command::Ast;
        } else if (argument == "--check") {
            options.command = Command::Check;
        } else if (argument == "--classify") {
            options.command = Command::Classify;
        } else if (argument == "-o" || argument == "--output") {
            if (index + 1 >= arguments.size()) {
                options.errorMessage = "option '" + argument + "' needs a file name";
                return options;
            }
            options.outputPath = arguments[++index];
        } else if (argument.size() > 1 && argument[0] == '-') {
            options.errorMessage = "unknown option '" + argument + "'";
            return options;
        } else if (!options.inputPath.empty()) {
            options.errorMessage = "only one input file is allowed";
            return options;
        } else {
            options.inputPath = argument;
        }
    }
    if (helpRequested) {
        options.command = Command::Help;
        return options;
    }
    if (options.inputPath.empty()) {
        options.errorMessage = "no input file";
    }
    return options;
}

std::string usageText() {
    return "usage: bminor [option] <source-file> [-o <output-file>]\n"
           "\n"
           "options:\n"
           "  --ansi           print the source with ANSI colors (default)\n"
           "  --html           write a standalone HTML page with the highlighted source\n"
           "  --tokens         print the token stream with source locations\n"
           "  --ast            print the abstract syntax tree\n"
           "  --check          only report lexical and syntax errors\n"
           "  --classify       print the highlighting category of every token\n"
           "  -o, --output F   write the result to file F instead of the terminal\n"
           "  -h, --help       show this help\n";
}

}
