#include "cli/ProgramArguments.h"
#include "common/SourceFile.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

void printUsage(std::ostream& out) {
    out << "usage: bminor <source-file>\n"
        << "       bminor --help\n";
}

}

int main(int argc, char** argv) {
    bminor::prepareConsoleOutput();
    const std::vector<std::string> arguments = bminor::collectProgramArguments(argc, argv);

    if (arguments.size() == 2 && (arguments[1] == "--help" || arguments[1] == "-h")) {
        printUsage(std::cout);
        return 0;
    }
    if (arguments.size() != 2) {
        printUsage(std::cerr);
        return 2;
    }

    std::string error;
    const auto source = bminor::SourceFile::load(arguments[1], error);
    if (!source) {
        std::cerr << "bminor: error: " << error << "\n";
        return 2;
    }

    std::cout << source->name() << ": " << source->lineCount() << " lines, " << source->text().size()
              << " bytes\n";
    return 0;
}
