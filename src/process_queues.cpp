#include "process_queues.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

using std::deque;
using std::vector;

bool ProcessQueues::submit(Process& process) {
  if (queued_process_count() >= MAX_QUEUED_PROCESSES) {
    return false;
  }
  global_queue_.push_back(&process);
  return true;
}

vector<Process*> ProcessQueues::awaiting_admission() const {
  return vector<Process*>(global_queue_.begin(), global_queue_.end());
}

void ProcessQueues::admit(Process& process) {
  const auto position = std::find(global_queue_.begin(), global_queue_.end(), &process);
  if (position == global_queue_.end()) {
    throw std::logic_error("P" + std::to_string(process.pid()) + " is not in the global queue");
  }
  process.admit();
  global_queue_.erase(position);
  enqueue_ready(process);
}

Process* ProcessQueues::dispatch_next() {
  Process* next = nullptr;

  if (!real_time_queue_.empty()) {
    next = real_time_queue_.front();
    real_time_queue_.pop_front();
  } else {
    for (deque<WaitingProcess>& queue : user_queues_) {
      if (!queue.empty()) {
        next = queue.front().process;
        queue.pop_front();
        break;
      }
    }
  }

  if (next != nullptr) {
    next->dispatch();
  }
  return next;
}

void ProcessQueues::preempt(Process& process) {
  process.preempt();
  if (process.priority() < Process::LOWEST_USER_PRIORITY) {
    process.change_priority(process.priority() + 1);
  }
  enqueue_ready(process);
}

void ProcessQueues::age_waiting_processes() {
  // Ascending order matters: a process promoted from queue 3 lands in queue 2 only after
  // queue 2 was handled, so it cannot be promoted twice in the same tick.
  for (int priority = Process::HIGHEST_USER_PRIORITY + 1; priority <= Process::LOWEST_USER_PRIORITY;
       ++priority) {
    for (WaitingProcess& waiting : user_queue_for(priority)) {
      ++waiting.ticks_waiting;
    }
    promote_aged_processes(priority);
  }
}

bool ProcessQueues::has_ready_process() const {
  if (!real_time_queue_.empty()) {
    return true;
  }
  return std::any_of(user_queues_.begin(), user_queues_.end(),
                     [](const deque<WaitingProcess>& queue) { return !queue.empty(); });
}

int ProcessQueues::queued_process_count() const {
  std::size_t count = global_queue_.size() + real_time_queue_.size();
  for (const deque<WaitingProcess>& queue : user_queues_) {
    count += queue.size();
  }
  return static_cast<int>(count);
}

deque<ProcessQueues::WaitingProcess>& ProcessQueues::user_queue_for(int priority) {
  return user_queues_[priority - Process::HIGHEST_USER_PRIORITY];
}

void ProcessQueues::enqueue_ready(Process& process) {
  if (process.is_real_time()) {
    real_time_queue_.push_back(&process);
  } else {
    user_queue_for(process.priority()).push_back({&process, 0});
  }
}

void ProcessQueues::promote_aged_processes(int priority) {
  deque<WaitingProcess>& queue = user_queue_for(priority);
  deque<WaitingProcess> still_waiting;

  for (const WaitingProcess& waiting : queue) {
    if (waiting.ticks_waiting >= AGING_THRESHOLD_TICKS) {
      waiting.process->change_priority(priority - 1);
      enqueue_ready(*waiting.process);
    } else {
      still_waiting.push_back(waiting);
    }
  }
  queue = std::move(still_waiting);
}
