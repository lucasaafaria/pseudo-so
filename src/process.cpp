#include "process.hpp"

#include <stdexcept>
#include <string>

using std::string;

namespace {

bool is_valid_priority(int priority) {
  return priority >= Process::REAL_TIME_PRIORITY && priority <= Process::LOWEST_USER_PRIORITY;
}

}  // namespace

Process::Process(int pid, const ProcessSpec& spec) : pid_(pid), spec_(spec), priority_(spec.priority) {
  const string label = "P" + std::to_string(pid);
  if (!is_valid_priority(spec.priority)) {
    throw std::invalid_argument(label + ": priority must be between 0 and 3");
  }
  if (spec.arrival_time < 0) {
    throw std::invalid_argument(label + ": arrival time cannot be negative");
  }
  if (spec.cpu_time <= 0) {
    throw std::invalid_argument(label + ": CPU time must be positive");
  }
}

void Process::admit() {
  require_state(ProcessState::New, "be admitted");
  state_ = ProcessState::Ready;
}

void Process::dispatch() {
  require_state(ProcessState::Ready, "be dispatched");
  state_ = ProcessState::Running;
}

void Process::execute_instruction() {
  require_state(ProcessState::Running, "execute");
  if (!has_remaining_work()) {
    throw std::logic_error("P" + std::to_string(pid_) + " has no CPU time left to execute");
  }
  ++executed_instructions_;
}

void Process::preempt() {
  require_state(ProcessState::Running, "be preempted");
  if (is_real_time()) {
    throw std::logic_error("P" + std::to_string(pid_) + " is real-time and cannot be preempted");
  }
  state_ = ProcessState::Ready;
}

void Process::terminate() {
  require_state(ProcessState::Running, "terminate");
  if (has_remaining_work()) {
    throw std::logic_error("P" + std::to_string(pid_) + " cannot terminate with CPU time left");
  }
  state_ = ProcessState::Finished;
}

void Process::change_priority(int new_priority) {
  if (is_real_time()) {
    throw std::logic_error("P" + std::to_string(pid_) + " is real-time and keeps priority 0");
  }
  if (new_priority < HIGHEST_USER_PRIORITY || new_priority > LOWEST_USER_PRIORITY) {
    throw std::invalid_argument("P" + std::to_string(pid_) + ": user priority must be 1, 2 or 3");
  }
  priority_ = new_priority;
}

void Process::require_state(ProcessState expected, const char* action) const {
  if (state_ != expected) {
    throw std::logic_error("P" + std::to_string(pid_) + " cannot " + action +
                           " in its current state");
  }
}
