#pragma once

#include <string>
#include <vector>

namespace bminor {

enum class Command {
    Help,
    Ansi,
    Html,
    Tokens,
    Ast,
    Check,
    Classify
};

struct CommandLineOptions {
    Command command = Command::Ansi;
    std::string inputPath;
    std::string outputPath;
    std::string errorMessage;

    bool valid() const { return errorMessage.empty(); }
};

CommandLineOptions parseCommandLine(const std::vector<std::string>& arguments);
std::string usageText();

}
