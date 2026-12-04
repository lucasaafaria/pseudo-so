// Minimal unit-test framework, written here because third-party libraries are not allowed.
// See sanity_test.cpp for usage.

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

// Function-local statics: Registrar objects in other files run before main(), and a plain
// global vector might not be constructed yet when they do.
inline std::vector<TestCase>& registry() {
  static std::vector<TestCase> test_cases;
  return test_cases;
}

inline int& failed_checks_in_current_test() {
  static int failed_checks = 0;
  return failed_checks;
}

struct Registrar {
  Registrar(const std::string& name, std::function<void()> body) {
    registry().push_back({name, std::move(body)});
  }
};

inline void report_failure(const char* file, int line, const std::string& message) {
  ++failed_checks_in_current_test();
  std::cout << "    " << file << ":" << line << ": " << message << "\n";
}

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

#define TEST(name)                                             \
  static void name();                                          \
  static const test::Registrar registrar_##name(#name, name);  \
  static void name()

// A failed check does not abort the test, so one run reports every failure.
#define CHECK(condition)                                                    \
  do {                                                                      \
    if (!(condition)) {                                                     \
      test::report_failure(__FILE__, __LINE__, "CHECK(" #condition ")");    \
    }                                                                       \
  } while (false)

// Like CHECK, but ends the test on failure. Use it before code that would crash if the
// condition were false, such as indexing a vector after checking its size.
#define REQUIRE(condition)                                                  \
  do {                                                                      \
    if (!(condition)) {                                                     \
      test::report_failure(__FILE__, __LINE__, "REQUIRE(" #condition ")");  \
      return;                                                               \
    }                                                                       \
  } while (false)

#define CHECK_EQ(actual, expected)                                          \
  do {                                                                      \
    const auto& actual_value = (actual);                                    \
    const auto& expected_value = (expected);                                \
    if (!(actual_value == expected_value)) {                                \
      std::ostringstream message;                                           \
      message << "CHECK_EQ(" #actual ", " #expected "): got "               \
              << actual_value << ", expected " << expected_value;           \
      test::report_failure(__FILE__, __LINE__, message.str());              \
    }                                                                       \
  } while (false)

#define CHECK_THROWS(expression, ExceptionType)                             \
  do {                                                                      \
    bool threw_expected_exception = false;                                  \
    try {                                                                   \
      (void)(expression);                                                   \
    } catch (const ExceptionType&) {                                        \
      threw_expected_exception = true;                                      \
    } catch (...) {                                                         \
    }                                                                       \
    if (!threw_expected_exception) {                                        \
      test::report_failure(__FILE__, __LINE__,                              \
                           "CHECK_THROWS(" #expression ", " #ExceptionType  \
                           "): expected exception was not thrown");         \
    }                                                                       \
  } while (false)

#endif  // TEST_FRAMEWORK_HPP
