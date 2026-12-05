#ifndef PROCESS_QUEUES_HPP
#define PROCESS_QUEUES_HPP

#include <array>
#include <deque>
#include <vector>

#include "process.hpp"

// The queue structure of the pseudo-OS:
//
//   global queue --admit--> real-time queue (FIFO, never preempted)
//                      \--> user queues 1, 2 and 3 (multilevel feedback)
//
// Arriving processes wait in the global queue until the dispatcher admits them. Among ready
// processes, real-time ones always run first; user processes run from the lowest-numbered
// non-empty queue. A user process that is preempted drops one level, and one that waits
// AGING_THRESHOLD_TICKS without running rises one level, so none can starve.
//
// The queues do not own the processes: they hold pointers to processes that must outlive them.
class ProcessQueues {
 public:
  static constexpr int MAX_QUEUED_PROCESSES = 1000;
  static constexpr int AGING_THRESHOLD_TICKS = 10;

  // Places a newly arrived process in the global queue. Returns false if the queues are full.
  bool submit(Process& process);

  // Processes in the global queue, oldest first.
  std::vector<Process*> awaiting_admission() const;

  // Moves a process from the global queue to the ready queue of its priority.
  void admit(Process& process);

  // Removes the next process to run from its queue and marks it Running; nullptr if none.
  Process* dispatch_next();

  // Takes the CPU from a running user process, demotes it one level (unless already at the
  // lowest) and places it at the back of its new queue.
  void preempt(Process& process);

  // Must be called once per clock tick, for the processes that stayed waiting during it.
  void age_waiting_processes();

  bool has_ready_process() const;
  int queued_process_count() const;

 private:
  static constexpr int USER_QUEUE_COUNT = 3;

  struct WaitingProcess {
    Process* process;
    int ticks_waiting;
  };

  std::deque<WaitingProcess>& user_queue_for(int priority);
  void enqueue_ready(Process& process);
  void promote_aged_processes(int priority);

  std::deque<Process*> global_queue_;
  std::deque<Process*> real_time_queue_;
  std::array<std::deque<WaitingProcess>, USER_QUEUE_COUNT> user_queues_;
};

#endif  // PROCESS_QUEUES_HPP
