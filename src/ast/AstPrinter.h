#pragma once

#include "ast/Ast.h"

#include <iosfwd>
#include <string>

namespace bminor {

void printAst(const Node& root, std::ostream& out);
std::string astToString(const Node& root);

}
