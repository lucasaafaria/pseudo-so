#include <stdexcept>
#include <vector>

#include "memory_manager.hpp"
#include "test_framework.hpp"

using std::vector;

namespace {

const MemoryPartition REAL_TIME = MemoryPartition::RealTime;
const MemoryPartition USER = MemoryPartition::User;

}  // namespace

TEST(starts_with_8_real_time_and_12_user_frames_free) {
  const MemoryManager memory;
  CHECK_EQ(memory.free_frame_count(REAL_TIME), 8);
  CHECK_EQ(memory.free_frame_count(USER), 12);
}

TEST(allocation_takes_frames_from_its_own_partition_only) {
  MemoryManager memory;
  CHECK(memory.allocate(0, REAL_TIME, 3));
  CHECK(memory.allocate(1, USER, 5));

  CHECK_EQ(memory.free_frame_count(REAL_TIME), 5);
  CHECK_EQ(memory.free_frame_count(USER), 7);
  CHECK(memory.frames_of(0) == vector<int>({0, 1, 2}));
  CHECK(memory.frames_of(1) == vector<int>({8, 9, 10, 11, 12}));
}

TEST(user_process_cannot_spill_into_free_real_time_frames) {
  MemoryManager memory;
  CHECK(memory.allocate(0, USER, 10));
  CHECK(!memory.allocate(1, USER, 3));

  CHECK_EQ(memory.free_frame_count(REAL_TIME), 8);
  CHECK_EQ(memory.free_frame_count(USER), 2);
  CHECK(memory.frames_of(1).empty());
}

TEST(real_time_process_cannot_spill_into_free_user_frames) {
  MemoryManager memory;
  CHECK(memory.allocate(0, REAL_TIME, 8));
  CHECK(!memory.allocate(1, REAL_TIME, 1));
  CHECK_EQ(memory.free_frame_count(USER), 12);
}

TEST(released_frames_can_be_reused) {
  MemoryManager memory;
  memory.allocate(0, USER, 12);
  CHECK(!memory.allocate(1, USER, 4));

  memory.release(0);
  CHECK_EQ(memory.free_frame_count(USER), 12);
  CHECK(memory.allocate(1, USER, 4));
}

TEST(freed_gaps_are_filled_first) {
  MemoryManager memory;
  memory.allocate(0, USER, 2);
  memory.allocate(1, USER, 2);
  memory.release(0);
  memory.allocate(2, USER, 3);
  CHECK(memory.frames_of(2) == vector<int>({8, 9, 12}));
}

TEST(page_faults_are_counted_per_process) {
  MemoryManager memory;
  memory.allocate(0, REAL_TIME, 2);
  memory.allocate(1, USER, 2);

  for (int page : {1, 2, 3}) {
    memory.reference_page(0, page);
  }
  memory.reference_page(1, 1);

  CHECK_EQ(memory.page_fault_count(0), 2);
  CHECK_EQ(memory.page_fault_count(1), 0);
}

TEST(same_page_number_in_two_processes_is_independent) {
  MemoryManager memory;
  memory.allocate(0, USER, 1);
  memory.allocate(1, USER, 1);
  memory.reference_page(0, 7);
  memory.reference_page(0, 8);

  // P1 loading its own page 8 is its preload, unaffected by P0 already having a page 8.
  CHECK(!memory.reference_page(1, 8));
  CHECK(memory.reference_page(1, 9));
}

TEST(page_fault_count_survives_release) {
  MemoryManager memory;
  memory.allocate(0, USER, 1);
  memory.reference_page(0, 1);
  memory.reference_page(0, 2);
  memory.release(0);
  CHECK_EQ(memory.page_fault_count(0), 1);
}

TEST(unknown_process_has_zero_faults) {
  const MemoryManager memory;
  CHECK_EQ(memory.page_fault_count(42), 0);
}

TEST(fits_in_partition_checks_the_partition_size) {
  CHECK(MemoryManager::fits_in_partition(REAL_TIME, 8));
  CHECK(!MemoryManager::fits_in_partition(REAL_TIME, 9));
  CHECK(MemoryManager::fits_in_partition(USER, 12));
  CHECK(!MemoryManager::fits_in_partition(USER, 13));
  CHECK(!MemoryManager::fits_in_partition(USER, 0));
}

TEST(impossible_or_repeated_allocation_is_rejected) {
  MemoryManager memory;
  CHECK_THROWS(memory.allocate(0, REAL_TIME, 9), std::invalid_argument);
  CHECK_THROWS(memory.allocate(0, USER, 0), std::invalid_argument);

  memory.allocate(0, USER, 2);
  CHECK_THROWS(memory.allocate(0, USER, 2), std::logic_error);
}

TEST(process_without_frames_cannot_reference_or_release) {
  MemoryManager memory;
  CHECK_THROWS(memory.reference_page(0, 1), std::logic_error);
  CHECK_THROWS(memory.release(0), std::logic_error);
}

int main() {
  return test::run_all_tests();
}
