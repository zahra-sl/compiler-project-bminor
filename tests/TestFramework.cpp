#include "TestFramework.h"

#include <exception>
#include <iostream>

namespace minitest {

namespace {

int failuresInCurrentTest = 0;

}

std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

Registrar::Registrar(const char* name, const char* file, TestFunction function) {
    registry().push_back(TestCase{name, file, function});
}

void recordFailure(const char* file, int line, const std::string& message) {
    ++failuresInCurrentTest;
    std::cout << "    " << file << ":" << line << ": " << message << "\n";
}

}

int main(int argc, char** argv) {
    const std::string filter = argc > 1 ? argv[1] : "";
    int passed = 0;
    int failed = 0;

    for (const minitest::TestCase& test : minitest::registry()) {
        if (!filter.empty() && test.name.find(filter) == std::string::npos) {
            continue;
        }
        minitest::failuresInCurrentTest = 0;
        try {
            test.function();
        } catch (const minitest::RequirementFailed&) {
        } catch (const std::exception& error) {
            minitest::recordFailure(test.file.c_str(), 0, std::string("unexpected exception: ") + error.what());
        } catch (...) {
            minitest::recordFailure(test.file.c_str(), 0, "unexpected unknown exception");
        }
        if (minitest::failuresInCurrentTest == 0) {
            ++passed;
        } else {
            ++failed;
            std::cout << "[FAILED] " << test.name << "\n";
        }
    }

    std::cout << passed << " passed, " << failed << " failed, " << (passed + failed) << " total\n";
    return failed == 0 ? 0 : 1;
}
