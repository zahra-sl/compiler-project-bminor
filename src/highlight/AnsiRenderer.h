#pragma once

#include "highlight/SemanticClassifier.h"

#include <string>
#include <string_view>
#include <vector>

namespace bminor {

inline constexpr std::string_view ansiReset = "\x1b[0m";

std::string ansiStyleFor(const ClassifiedToken& token);
std::string renderAnsi(const std::string& source, const std::vector<ClassifiedToken>& tokens);

}
