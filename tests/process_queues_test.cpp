#include <deque>
#include <stdexcept>
#include <vector>

#include "process_queues.hpp"
#include "test_framework.hpp"

using std::vector;

namespace {

const int LONG_CPU_TIME = 100;

// Owns the processes of one test, so the pointers held by the queues stay valid.
class ProcessPool {
 public:
  Process& create(int priority) {
    ProcessSpec spec{};
    spec.priority = priority;
    spec.cpu_time = LONG_CPU_TIME;
    processes_.emplace_back(static_cast<int>(processes_.size()), spec);
    return processes_.back();
  }

 private:
  std::deque<Process> processes_;  // deque: growing it never moves existing elements
};

Process& create_ready(ProcessPool& pool, ProcessQueues& queues, int priority) {
  Process& process = pool.create(priority);
  queues.submit(process);
  queues.admit(process);
  return process;
}

void age(ProcessQueues& queues, int ticks) {
  for (int tick = 0; tick < ticks; ++tick) {
    queues.age_waiting_processes();
  }
}

vector<int> dispatch_order(ProcessQueues& queues) {
  vector<int> pids;
  while (Process* next = queues.dispatch_next()) {
    pids.push_back(next->pid());
  }
  return pids;
}

}  // namespace

TEST(submitted_processes_wait_in_arrival_order) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& first = pool.create(2);
  Process& second = pool.create(0);
  queues.submit(first);
  queues.submit(second);

  CHECK(queues.awaiting_admission() == vector<Process*>({&first, &second}));
  CHECK(!queues.has_ready_process());
  CHECK(first.state() == ProcessState::New);
}

TEST(admit_moves_the_process_to_a_ready_queue) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& process = pool.create(1);
  queues.submit(process);
  queues.admit(process);

  CHECK(queues.awaiting_admission().empty());
  CHECK(queues.has_ready_process());
  CHECK(process.state() == ProcessState::Ready);
}

TEST(admit_rejects_a_process_that_was_not_submitted) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& process = pool.create(1);
  CHECK_THROWS(queues.admit(process), std::logic_error);
}

TEST(dispatch_marks_the_process_running_and_removes_it) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& process = create_ready(pool, queues, 1);

  CHECK(queues.dispatch_next() == &process);
  CHECK(process.state() == ProcessState::Running);
  CHECK(queues.dispatch_next() == nullptr);
  CHECK_EQ(queues.queued_process_count(), 0);
}

TEST(real_time_runs_before_user_processes_admitted_earlier) {
  ProcessPool pool;
  ProcessQueues queues;
  create_ready(pool, queues, 1);
  create_ready(pool, queues, 0);
  CHECK(dispatch_order(queues) == vector<int>({1, 0}));
}

TEST(real_time_queue_is_fifo) {
  ProcessPool pool;
  ProcessQueues queues;
  create_ready(pool, queues, 0);
  create_ready(pool, queues, 0);
  create_ready(pool, queues, 0);
  CHECK(dispatch_order(queues) == vector<int>({0, 1, 2}));
}

TEST(user_queues_run_in_priority_order_and_fifo_within_a_level) {
  ProcessPool pool;
  ProcessQueues queues;
  create_ready(pool, queues, 3);
  create_ready(pool, queues, 2);
  create_ready(pool, queues, 1);
  create_ready(pool, queues, 2);
  CHECK(dispatch_order(queues) == vector<int>({2, 1, 3, 0}));
}

TEST(preempted_process_drops_one_level) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& process = create_ready(pool, queues, 1);

  queues.dispatch_next();
  queues.preempt(process);
  CHECK_EQ(process.priority(), 2);
  CHECK(process.state() == ProcessState::Ready);

  queues.dispatch_next();
  queues.preempt(process);
  CHECK_EQ(process.priority(), 3);
}

TEST(lowest_level_is_round_robin) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& first = create_ready(pool, queues, 3);
  Process& second = create_ready(pool, queues, 3);

  CHECK(queues.dispatch_next() == &first);
  queues.preempt(first);
  CHECK_EQ(first.priority(), 3);

  CHECK(queues.dispatch_next() == &second);
  queues.preempt(second);
  CHECK(queues.dispatch_next() == &first);
}

TEST(preempted_process_goes_behind_those_already_at_its_new_level) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& demoted = create_ready(pool, queues, 1);
  create_ready(pool, queues, 2);

  queues.dispatch_next();
  queues.preempt(demoted);
  CHECK(dispatch_order(queues) == vector<int>({1, 0}));
}

TEST(real_time_process_cannot_be_preempted) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& process = create_ready(pool, queues, 0);
  queues.dispatch_next();
  CHECK_THROWS(queues.preempt(process), std::logic_error);
}

TEST(process_is_promoted_after_waiting_the_aging_threshold) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& process = create_ready(pool, queues, 3);

  age(queues, ProcessQueues::AGING_THRESHOLD_TICKS - 1);
  CHECK_EQ(process.priority(), 3);

  age(queues, 1);
  CHECK_EQ(process.priority(), 2);
}

TEST(waiting_time_restarts_after_a_promotion) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& process = create_ready(pool, queues, 3);

  age(queues, ProcessQueues::AGING_THRESHOLD_TICKS + 1);
  CHECK_EQ(process.priority(), 2);

  age(queues, ProcessQueues::AGING_THRESHOLD_TICKS - 1);
  CHECK_EQ(process.priority(), 1);
}

TEST(aging_never_goes_above_the_highest_user_priority) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& user_process = create_ready(pool, queues, 1);
  Process& real_time_process = create_ready(pool, queues, 0);

  age(queues, ProcessQueues::AGING_THRESHOLD_TICKS * 5);
  CHECK_EQ(user_process.priority(), 1);
  CHECK_EQ(real_time_process.priority(), 0);
}

TEST(promoted_process_goes_behind_those_already_at_its_new_level) {
  ProcessPool pool;
  ProcessQueues queues;
  create_ready(pool, queues, 3);
  age(queues, ProcessQueues::AGING_THRESHOLD_TICKS - 1);
  create_ready(pool, queues, 2);
  age(queues, 1);

  CHECK(dispatch_order(queues) == vector<int>({1, 0}));
}

TEST(running_resets_the_waiting_time) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& process = create_ready(pool, queues, 3);

  age(queues, ProcessQueues::AGING_THRESHOLD_TICKS - 1);
  queues.dispatch_next();
  queues.preempt(process);
  age(queues, 1);

  CHECK_EQ(process.priority(), 3);
}

TEST(processes_in_the_global_queue_do_not_age) {
  ProcessPool pool;
  ProcessQueues queues;
  Process& process = pool.create(3);
  queues.submit(process);
  age(queues, ProcessQueues::AGING_THRESHOLD_TICKS * 2);
  CHECK_EQ(process.priority(), 3);
}

TEST(queues_hold_at_most_1000_processes) {
  ProcessPool pool;
  ProcessQueues queues;
  for (int i = 0; i < ProcessQueues::MAX_QUEUED_PROCESSES; ++i) {
    CHECK(queues.submit(pool.create(1)));
  }
  CHECK(!queues.submit(pool.create(1)));
  CHECK_EQ(queues.queued_process_count(), 1000);
}

int main() {
  return test::run_all_tests();
}
