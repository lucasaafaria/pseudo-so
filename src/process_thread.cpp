#include "process_thread.hpp"

#include <utility>

ProcessThread::ProcessThread(std::function<void()> execute_one_instruction)
    : execute_one_instruction_(std::move(execute_one_instruction)),
      thread_([this](std::stop_token stop_requested) {
        wait_for_cpu_and_execute(stop_requested);
      }) {}

ProcessThread::~ProcessThread() {
  thread_.request_stop();
  cpu_granted_.release();
}

void ProcessThread::run_one_instruction() {
  cpu_granted_.release();
  instruction_done_.acquire();

  if (instruction_failure_) {
    std::rethrow_exception(std::exchange(instruction_failure_, nullptr));
  }
}

void ProcessThread::wait_for_cpu_and_execute(std::stop_token stop_requested) {
  while (true) {
    cpu_granted_.acquire();
    if (stop_requested.stop_requested()) {
      return;
    }

    try {
      execute_one_instruction_();
    } catch (...) {
      instruction_failure_ = std::current_exception();
    }
    instruction_done_.release();
  }
}
