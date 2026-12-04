#include <string>

#include "test_framework.hpp"

using std::string;

TEST(check_accepts_a_true_condition) {
  CHECK(1 + 1 == 2);
}

TEST(check_eq_compares_values_of_the_same_type) {
  CHECK_EQ(string("dispatcher"), string("dispatcher"));
  CHECK_EQ(2 * 3, 6);
}

int main() {
  return test::run_all_tests();
}
