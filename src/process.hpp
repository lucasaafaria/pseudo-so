#ifndef PROCESS_HPP
#define PROCESS_HPP

#include "input_parser.hpp"

enum class ProcessState {
  New,       // arrived, waiting to be admitted into a ready queue
  Ready,
  Running,
  Finished,
};

// One simulated process. It owns its own bookkeeping and refuses state changes that make no
// sense (std::logic_error), so a scheduler bug surfaces immediately instead of corrupting a run.
class Process {
 public:
  static constexpr int REAL_TIME_PRIORITY = 0;
  static constexpr int HIGHEST_USER_PRIORITY = 1;
  static constexpr int LOWEST_USER_PRIORITY = 3;

  // Throws std::invalid_argument if the priority, arrival time or CPU time is out of range.
  Process(int pid, const ProcessSpec& spec);

  int pid() const { return pid_; }
  int arrival_time() const { return spec_.arrival_time; }
  int priority() const { return priority_; }
  int initial_priority() const { return spec_.priority; }
  int total_cpu_time() const { return spec_.cpu_time; }
  int remaining_cpu_time() const { return spec_.cpu_time - executed_instructions_; }
  int executed_instructions() const { return executed_instructions_; }
  int max_working_set_frames() const { return spec_.max_working_set_frames; }
  int printer_request() const { return spec_.printer_request; }
  int scanner_request() const { return spec_.scanner_request; }
  int modem_request() const { return spec_.modem_request; }
  int sata_request() const { return spec_.sata_request; }
  ProcessState state() const { return state_; }

  bool is_real_time() const { return spec_.priority == REAL_TIME_PRIORITY; }
  bool has_remaining_work() const { return remaining_cpu_time() > 0; }

  void admit();                // New -> Ready
  void dispatch();             // Ready -> Running
  void execute_instruction();  // consumes one tick of CPU time while Running
  void preempt();              // Running -> Ready; user processes only
  void terminate();            // Running -> Finished; only once all CPU time is consumed

  // Used by the feedback queues. Real-time processes never change priority.
  void change_priority(int new_priority);

 private:
  void require_state(ProcessState expected, const char* action) const;

  int pid_;
  ProcessSpec spec_;
  int priority_;
  int executed_instructions_ = 0;
  ProcessState state_ = ProcessState::New;
};

#endif  // PROCESS_HPP
