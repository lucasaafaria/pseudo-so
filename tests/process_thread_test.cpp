#include <stdexcept>
#include <thread>
#include <vector>

#include "process_thread.hpp"
#include "test_framework.hpp"

using std::vector;

TEST(instruction_runs_on_a_different_thread) {
  std::thread::id instruction_thread_id;
  ProcessThread process_thread([&] { instruction_thread_id = std::this_thread::get_id(); });

  process_thread.run_one_instruction();
  CHECK(instruction_thread_id != std::thread::id());
  CHECK(instruction_thread_id != std::this_thread::get_id());
}

TEST(each_call_executes_exactly_one_instruction) {
  int executed_instructions = 0;
  ProcessThread process_thread([&] { ++executed_instructions; });

  CHECK_EQ(executed_instructions, 0);
  process_thread.run_one_instruction();
  CHECK_EQ(executed_instructions, 1);
  process_thread.run_one_instruction();
  process_thread.run_one_instruction();
  CHECK_EQ(executed_instructions, 3);
}

TEST(caller_resumes_only_after_the_instruction_finished) {
  // No lock protects `trace`: the hand-off itself guarantees one thread touches it at a time.
  vector<int> trace;
  ProcessThread first([&] { trace.push_back(1); });
  ProcessThread second([&] { trace.push_back(2); });

  for (int round = 0; round < 100; ++round) {
    first.run_one_instruction();
    trace.push_back(0);
    second.run_one_instruction();
    trace.push_back(0);
  }

  REQUIRE(trace.size() == 400);
  bool is_in_order = true;
  for (std::size_t i = 0; i < trace.size(); i += 4) {
    is_in_order = is_in_order && trace[i] == 1 && trace[i + 1] == 0 && trace[i + 2] == 2 &&
                  trace[i + 3] == 0;
  }
  CHECK(is_in_order);
}

TEST(exception_in_an_instruction_reaches_the_caller) {
  bool should_fail = true;
  int executed_instructions = 0;
  ProcessThread process_thread([&] {
    if (should_fail) {
      throw std::logic_error("instruction failed");
    }
    ++executed_instructions;
  });

  CHECK_THROWS(process_thread.run_one_instruction(), std::logic_error);

  should_fail = false;
  process_thread.run_one_instruction();
  CHECK_EQ(executed_instructions, 1);
}

TEST(thread_that_never_received_the_cpu_ends_cleanly) {
  int executed_instructions = 0;
  { ProcessThread process_thread([&] { ++executed_instructions; }); }
  CHECK_EQ(executed_instructions, 0);
}

int main() {
  return test::run_all_tests();
}
