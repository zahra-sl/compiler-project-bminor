#pragma once

#include <sstream>
#include <string>
#include <vector>

namespace minitest {

using TestFunction = void (*)();

struct TestCase {
    std::string name;
    std::string file;
    TestFunction function;
};

std::vector<TestCase>& registry();

struct Registrar {
    Registrar(const char* name, const char* file, TestFunction function);
};

class RequirementFailed {
};

void recordFailure(const char* file, int line, const std::string& message);

template <typename T>
std::string describe(const T& value) {
    std::ostringstream stream;
    stream << value;
    return stream.str();
}

inline std::string describe(const std::string& value) {
    return "\"" + value + "\"";
}

inline std::string describe(const char* value) {
    return "\"" + std::string(value) + "\"";
}

inline std::string describe(bool value) {
    return value ? "true" : "false";
}

}

#define MINITEST_CONCAT_INNER(left, right) left##right
#define MINITEST_CONCAT(left, right) MINITEST_CONCAT_INNER(left, right)

#define TEST_CASE(name)                                                                             \
    static void name();                                                                             \
    static ::minitest::Registrar MINITEST_CONCAT(name, _registrar)(#name, __FILE__, &name);         \
    static void name()

#define CHECK(condition)                                                                            \
    do {                                                                                            \
        if (!(condition)) {                                                                         \
            ::minitest::recordFailure(__FILE__, __LINE__, "CHECK(" #condition ") failed");          \
        }                                                                                           \
    } while (false)

#define REQUIRE(condition)                                                                          \
    do {                                                                                            \
        if (!(condition)) {                                                                         \
            ::minitest::recordFailure(__FILE__, __LINE__, "REQUIRE(" #condition ") failed");        \
            throw ::minitest::RequirementFailed{};                                                  \
        }                                                                                           \
    } while (false)

#define CHECK_EQ(actual, expected)                                                                  \
    do {                                                                                            \
        const auto& minitestActual = (actual);                                                      \
        const auto& minitestExpected = (expected);                                                  \
        if (!(minitestActual == minitestExpected)) {                                                \
            ::minitest::recordFailure(__FILE__, __LINE__,                                           \
                "CHECK_EQ(" #actual ", " #expected ")\n      actual:   " +                          \
                    ::minitest::describe(minitestActual) + "\n      expected: " +                   \
                    ::minitest::describe(minitestExpected));                                        \
        }                                                                                           \
    } while (false)
