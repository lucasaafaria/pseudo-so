#ifndef DISPATCHER_HPP
#define DISPATCHER_HPP

#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "file_system.hpp"
#include "input_parser.hpp"
#include "memory_manager.hpp"
#include "process.hpp"
#include "process_queues.hpp"
#include "process_thread.hpp"
#include "report_writer.hpp"
#include "resource_manager.hpp"

struct SimulationInput {
  std::vector<ProcessSpec> processes;
  FileSystemSpec file_system;
  std::vector<ReferenceString> reference_strings;
};

// The pseudo-OS itself. It creates every process, then advances a logical clock in which one
// tick is one quantum and one instruction. Each tick it receives arrivals, admits the waiting
// processes whose memory and devices are free, runs one instruction, and preempts or finishes
// the process that ran. Once every process is done it performs the file operations and prints
// the disk map and the page fault counts.
//
// Every admitted process executes its instructions on a thread of its own. The dispatcher
// hands the CPU to one process thread at a time and waits for it (see ProcessThread), so the
// simulation stays deterministic.
class Dispatcher {
 public:
  // Process IDs follow the order of input.processes. Throws std::invalid_argument if a
  // process or the initial disk description is invalid.
  Dispatcher(const SimulationInput& input, std::ostream& output);

  void run();

 private:
  void run_processes();
  void skip_idle_time();
  void receive_arrivals();
  void admit_waiting_processes();
  bool run_one_instruction();
  void execute_instruction_of(Process& process);
  void reference_pages_of_next_instruction(const Process& process);
  void settle_running_process();
  void finish(Process& process);
  void reject(const Process& process, const std::string& reason);

  void run_file_operations();
  void run_file_operation(int operation_number, const FileOperation& operation);
  void report_page_faults();

  bool has_unsettled_processes() const;
  bool has_pending_arrivals() const;
  Process& next_arrival();

  std::vector<Process> processes_;
  std::vector<ReferenceString> reference_strings_;
  std::vector<FileOperation> file_operations_;

  MemoryManager memory_;
  ResourceManager resources_;
  ProcessQueues queues_;
  FileSystem file_system_;
  ReportWriter report_;

  int clock_ = 0;
  Process* running_ = nullptr;
  std::vector<int> pids_by_arrival_;
  std::size_t arrivals_received_ = 0;
  std::vector<bool> was_rejected_;
  std::size_t settled_process_count_ = 0;  // finished or rejected

  // Declared last so the threads are joined before anything they use is destroyed.
  std::map<int, std::unique_ptr<ProcessThread>> thread_by_pid_;
};

#endif  // DISPATCHER_HPP
