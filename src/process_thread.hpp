#ifndef PROCESS_THREAD_HPP
#define PROCESS_THREAD_HPP

#include <exception>
#include <functional>
#include <semaphore>
#include <stop_token>
#include <thread>

// The thread on which one simulated process executes its instructions.
//
// The CPU is modelled as a baton passed with two binary semaphores, both starting at 0:
//
//   dispatcher thread                      process thread
//   -----------------                      --------------
//                                          cpu_granted_.acquire()      (blocks)
//   cpu_granted_.release()   -- baton -->  wakes up, runs one instruction
//   instruction_done_.acquire() (blocks)
//                            <-- baton --  instruction_done_.release()
//   wakes up and continues                 cpu_granted_.acquire()      (blocks again)
//
// Whoever holds the baton is the only thread running, so the dispatcher and the process
// threads never touch the shared managers at the same time, and the output is deterministic.
class ProcessThread {
 public:
  explicit ProcessThread(std::function<void()> execute_one_instruction);

  // Wakes the thread so it can leave its loop, then waits for it to end.
  ~ProcessThread();

  ProcessThread(const ProcessThread&) = delete;
  ProcessThread& operator=(const ProcessThread&) = delete;

  // Gives the CPU to the process thread and blocks until it has executed one instruction.
  // An exception thrown by the instruction is rethrown here, on the caller's thread.
  void run_one_instruction();

 private:
  void wait_for_cpu_and_execute(std::stop_token stop_requested);

  std::function<void()> execute_one_instruction_;
  std::binary_semaphore cpu_granted_{0};
  std::binary_semaphore instruction_done_{0};
  std::exception_ptr instruction_failure_;
  std::jthread thread_;  // declared last: it starts running as soon as it is constructed
};

#endif  // PROCESS_THREAD_HPP
