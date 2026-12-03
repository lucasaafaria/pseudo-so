// Minimal unit-test framework, written here because third-party libraries are not allowed.
//
// Usage, one binary per tests/*_test.cpp file:
//
//   #include "test_framework.hpp"
//
//   TEST(adds_two_numbers) {
//       CHECK_EQ(1 + 1, 2);
//   }
//
//   int main() { return test::run_all_tests(); }

#ifndef TEST_FRAMEWORK_HPP
#define TEST_FRAMEWORK_HPP

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace test {

struct TestCase {
    std::string name;
    std::function<void()> body;
};

// Function-local statics avoid depending on the initialization order of globals.
inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> test_cases;
    return test_cases;
}

inline int& failed_checks_in_current_test() {
    static int failed_checks = 0;
    return failed_checks;
}

// A global Registrar object per TEST adds the test to the registry before main() runs.
struct Registrar {
    Registrar(const std::string& name, std::function<void()> body) {
        registry().push_back({name, std::move(body)});
    }
};

inline void report_failure(const char* file, int line, const std::string& message) {
    ++failed_checks_in_current_test();
    std::cout << "    " << file << ":" << line << ": " << message << "\n";
}

// Runs every registered test and returns the process exit code (0 only if all passed).
inline int run_all_tests() {
    int failed_tests = 0;
    for (const TestCase& test_case : registry()) {
        failed_checks_in_current_test() = 0;
        test_case.body();
        const bool passed = failed_checks_in_current_test() == 0;
        std::cout << (passed ? "[ ok ] " : "[FAIL] ") << test_case.name << "\n";
        if (!passed) {
            ++failed_tests;
        }
    }
    const std::size_t total_tests = registry().size();
    std::cout << (total_tests - failed_tests) << "/" << total_tests << " tests passed\n";
    return failed_tests == 0 ? 0 : 1;
}

}  // namespace test

// Declares the test function, registers it, then opens its definition.
#define TEST(name)                                                  \
    static void name();                                             \
    static const test::Registrar registrar_##name(#name, name);     \
    static void name()

// A failed check is recorded and the test keeps running, so one run shows every failure.
#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            test::report_failure(__FILE__, __LINE__, "CHECK(" #condition ")");  \
        }                                                                       \
    } while (false)

#define CHECK_EQ(actual, expected)                                              \
    do {                                                                        \
        const auto& actual_value = (actual);                                    \
        const auto& expected_value = (expected);                                \
        if (!(actual_value == expected_value)) {                                \
            std::ostringstream message;                                         \
            message << "CHECK_EQ(" #actual ", " #expected "): got "             \
                    << actual_value << ", expected " << expected_value;         \
            test::report_failure(__FILE__, __LINE__, message.str());            \
        }                                                                       \
    } while (false)

#endif  // TEST_FRAMEWORK_HPP
