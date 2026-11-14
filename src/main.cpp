#include "cli/Application.h"
#include "cli/CommandLine.h"
#include "cli/ProgramArguments.h"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    bminor::prepareConsoleOutput();
    const std::vector<std::string> arguments = bminor::collectProgramArguments(argc, argv);
    const bminor::CommandLineOptions options = bminor::parseCommandLine(arguments);
    return bminor::runApplication(options, std::cout, std::cerr);
}
