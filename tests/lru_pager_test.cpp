#include <stdexcept>
#include <vector>

#include "lru_pager.hpp"
#include "test_framework.hpp"

using std::vector;

namespace {

int count_faults(int frame_count, const vector<int>& reference_string) {
  LruPager pager(frame_count);
  for (int page : reference_string) {
    pager.reference(page);
  }
  return pager.page_fault_count();
}

}  // namespace

TEST(spec_example_process_0_has_7_faults) {
  CHECK_EQ(count_faults(4, {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5}), 7);
}

TEST(spec_example_process_1_has_15_faults) {
  CHECK_EQ(count_faults(8, {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 1, 0,
                            2, 8, 9, 10, 11, 12, 9, 7, 8, 3, 0, 1, 15}),
           15);
}

TEST(first_page_is_preloaded_without_a_fault) {
  LruPager pager(2);
  CHECK(!pager.reference(5));
  CHECK(pager.is_loaded(5));
  CHECK_EQ(pager.page_fault_count(), 0);
}

TEST(new_page_faults_and_loaded_page_does_not) {
  LruPager pager(2);
  pager.reference(1);
  CHECK(pager.reference(2));
  CHECK(!pager.reference(2));
  CHECK(!pager.reference(1));
  CHECK_EQ(pager.page_fault_count(), 1);
}

TEST(evicts_the_least_recently_used_page) {
  LruPager pager(3);
  pager.reference(1);
  pager.reference(2);
  pager.reference(3);
  pager.reference(1);  // 2 is now the least recently used
  pager.reference(4);

  CHECK(!pager.is_loaded(2));
  CHECK(pager.is_loaded(1));
  CHECK(pager.is_loaded(3));
  CHECK(pager.is_loaded(4));
}

TEST(single_frame_faults_on_every_change_of_page) {
  CHECK_EQ(count_faults(1, {1, 1, 2, 2, 1}), 2);
}

TEST(empty_reference_string_has_no_faults) {
  CHECK_EQ(count_faults(4, {}), 0);
}

TEST(rejects_non_positive_frame_count) {
  CHECK_THROWS(LruPager(0), std::invalid_argument);
  CHECK_THROWS(LruPager(-3), std::invalid_argument);
}

int main() {
  return test::run_all_tests();
}
