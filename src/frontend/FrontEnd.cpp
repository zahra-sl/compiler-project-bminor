#include "frontend/FrontEnd.h"

#include "lexer/Lexer.h"
#include "parser/Parser.h"

namespace bminor {

FrontEndResult runFrontEnd(const SourceFile& source) {
    FrontEndResult result;
    result.tokens = tokenizeSource(source, result.diagnostics);
    Parser parser(result.tokens, result.diagnostics);
    result.program = parser.parseProgram();
    return result;
}

}
