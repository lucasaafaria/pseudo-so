// Checks that the build and the test framework themselves work.

#include <string>

#include "test_framework.hpp"

TEST(check_accepts_a_true_condition) {
    CHECK(1 + 1 == 2);
}

TEST(check_eq_compares_values_of_the_same_type) {
    CHECK_EQ(std::string("dispatcher"), std::string("dispatcher"));
    CHECK_EQ(2 * 3, 6);
}

int main() {
    return test::run_all_tests();
}
