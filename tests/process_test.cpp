#include <stdexcept>

#include "process.hpp"
#include "test_framework.hpp"

namespace {

ProcessSpec spec_with(int priority, int cpu_time) {
  ProcessSpec spec{};
  spec.arrival_time = 2;
  spec.priority = priority;
  spec.cpu_time = cpu_time;
  spec.max_working_set_frames = 4;
  return spec;
}

Process running_process(int priority, int cpu_time) {
  Process process(0, spec_with(priority, cpu_time));
  process.admit();
  process.dispatch();
  return process;
}

}  // namespace

TEST(new_process_exposes_its_spec) {
  ProcessSpec spec = spec_with(2, 5);
  spec.printer_request = 1;
  spec.sata_request = 2;
  const Process process(7, spec);

  CHECK_EQ(process.pid(), 7);
  CHECK_EQ(process.arrival_time(), 2);
  CHECK_EQ(process.priority(), 2);
  CHECK_EQ(process.total_cpu_time(), 5);
  CHECK_EQ(process.remaining_cpu_time(), 5);
  CHECK_EQ(process.executed_instructions(), 0);
  CHECK_EQ(process.max_working_set_frames(), 4);
  CHECK_EQ(process.printer_request(), 1);
  CHECK_EQ(process.sata_request(), 2);
  CHECK(process.state() == ProcessState::New);
}

TEST(only_priority_zero_is_real_time) {
  CHECK(Process(0, spec_with(0, 1)).is_real_time());
  CHECK(!Process(1, spec_with(1, 1)).is_real_time());
  CHECK(!Process(2, spec_with(3, 1)).is_real_time());
}

TEST(full_lifecycle_runs_to_finished) {
  Process process(0, spec_with(0, 2));
  process.admit();
  CHECK(process.state() == ProcessState::Ready);
  process.dispatch();
  CHECK(process.state() == ProcessState::Running);

  process.execute_instruction();
  CHECK_EQ(process.executed_instructions(), 1);
  CHECK(process.has_remaining_work());
  process.execute_instruction();
  CHECK(!process.has_remaining_work());

  process.terminate();
  CHECK(process.state() == ProcessState::Finished);
}

TEST(preempted_user_process_keeps_its_progress) {
  Process process = running_process(1, 3);
  process.execute_instruction();
  process.preempt();

  CHECK(process.state() == ProcessState::Ready);
  CHECK_EQ(process.remaining_cpu_time(), 2);

  process.dispatch();
  process.execute_instruction();
  CHECK_EQ(process.executed_instructions(), 2);
}

TEST(real_time_process_cannot_be_preempted) {
  Process process = running_process(0, 3);
  CHECK_THROWS(process.preempt(), std::logic_error);
  CHECK(process.state() == ProcessState::Running);
}

TEST(transitions_out_of_order_are_rejected) {
  Process new_process(0, spec_with(1, 2));
  CHECK_THROWS(new_process.dispatch(), std::logic_error);
  CHECK_THROWS(new_process.execute_instruction(), std::logic_error);
  CHECK_THROWS(new_process.preempt(), std::logic_error);
  CHECK_THROWS(new_process.terminate(), std::logic_error);

  new_process.admit();
  CHECK_THROWS(new_process.admit(), std::logic_error);
}

TEST(cannot_execute_beyond_cpu_time) {
  Process process = running_process(1, 1);
  process.execute_instruction();
  CHECK_THROWS(process.execute_instruction(), std::logic_error);
  CHECK_EQ(process.executed_instructions(), 1);
}

TEST(cannot_terminate_with_cpu_time_left) {
  Process process = running_process(1, 2);
  process.execute_instruction();
  CHECK_THROWS(process.terminate(), std::logic_error);
}

TEST(finished_process_accepts_no_more_transitions) {
  Process process = running_process(1, 1);
  process.execute_instruction();
  process.terminate();
  CHECK_THROWS(process.dispatch(), std::logic_error);
  CHECK_THROWS(process.execute_instruction(), std::logic_error);
}

TEST(user_priority_can_change_within_one_to_three) {
  Process process(0, spec_with(1, 2));
  process.change_priority(3);
  CHECK_EQ(process.priority(), 3);
  CHECK_THROWS(process.change_priority(0), std::invalid_argument);
  CHECK_THROWS(process.change_priority(4), std::invalid_argument);
  CHECK_EQ(process.priority(), 3);
}

TEST(real_time_priority_never_changes) {
  Process process(0, spec_with(0, 2));
  CHECK_THROWS(process.change_priority(1), std::logic_error);
  CHECK_EQ(process.priority(), 0);
}

TEST(constructor_rejects_out_of_range_values) {
  CHECK_THROWS(Process(0, spec_with(4, 1)), std::invalid_argument);
  CHECK_THROWS(Process(0, spec_with(-1, 1)), std::invalid_argument);
  CHECK_THROWS(Process(0, spec_with(1, 0)), std::invalid_argument);

  ProcessSpec negative_arrival = spec_with(1, 1);
  negative_arrival.arrival_time = -1;
  CHECK_THROWS(Process(0, negative_arrival), std::invalid_argument);
}

int main() {
  return test::run_all_tests();
}
