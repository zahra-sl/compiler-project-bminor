#pragma once

#include <string>
#include <vector>

namespace bminor {

std::vector<std::string> collectProgramArguments(int argc, char** argv);
void prepareConsoleOutput();

}
