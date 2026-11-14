#pragma once

#include "cli/CommandLine.h"

#include <iosfwd>

namespace bminor {

inline constexpr int exitSuccess = 0;
inline constexpr int exitSourceErrors = 1;
inline constexpr int exitUsageError = 2;

int runApplication(const CommandLineOptions& options, std::ostream& out, std::ostream& err);

}
