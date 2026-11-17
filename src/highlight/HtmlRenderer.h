#pragma once

#include "common/Diagnostics.h"
#include "highlight/SemanticClassifier.h"

#include <string>
#include <string_view>
#include <vector>

namespace bminor {

std::string escapeHtml(std::string_view text);
std::string htmlClassFor(const ClassifiedToken& token);
std::string renderHtml(const std::string& source, const std::vector<ClassifiedToken>& tokens, const std::string& title,
                       const std::vector<Diagnostic>& diagnostics);

}
