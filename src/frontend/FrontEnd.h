#pragma once

#include "ast/Ast.h"
#include "common/Diagnostics.h"
#include "common/SourceFile.h"
#include "lexer/Token.h"

#include <memory>
#include <vector>

namespace bminor {

struct FrontEndResult {
    std::vector<Token> tokens;
    std::unique_ptr<Program> program;
    Diagnostics diagnostics;
};

FrontEndResult runFrontEnd(const SourceFile& source);

}
