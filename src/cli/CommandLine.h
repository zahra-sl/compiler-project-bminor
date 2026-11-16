#pragma once

#include <string>
#include <vector>

namespace bminor {

enum class Command {
    Help,
    Tokens,
    Ast,
    Check,
    Classify
};

struct CommandLineOptions {
    Command command = Command::Tokens;
    std::string inputPath;
    std::string errorMessage;

    bool valid() const { return errorMessage.empty(); }
};

CommandLineOptions parseCommandLine(const std::vector<std::string>& arguments);
std::string usageText();

}
