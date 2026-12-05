#include "dispatcher.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>

using std::string;
using std::vector;

namespace {

const string ACCEPTED = "";

vector<Process> create_processes(const vector<ProcessSpec>& specs) {
  vector<Process> processes;
  processes.reserve(specs.size());
  for (std::size_t pid = 0; pid < specs.size(); ++pid) {
    processes.emplace_back(static_cast<int>(pid), specs[pid]);
  }
  return processes;
}

vector<int> sort_pids_by_arrival(const vector<Process>& processes) {
  vector<int> pids(processes.size());
  std::iota(pids.begin(), pids.end(), 0);
  std::stable_sort(pids.begin(), pids.end(), [&processes](int left, int right) {
    return processes[left].arrival_time() < processes[right].arrival_time();
  });
  return pids;
}

MemoryPartition partition_of(const Process& process) {
  return process.is_real_time() ? MemoryPartition::RealTime : MemoryPartition::User;
}

// Real-time processes do not use I/O devices, so any device listed for one is ignored.
DeviceRequest device_request_of(const Process& process) {
  if (process.is_real_time()) {
    return {};
  }
  return {process.printer_request(), process.scanner_request(), process.modem_request(),
          process.sata_request()};
}

// Why the process can never run, or ACCEPTED if it can.
string rejection_reason(const Process& process) {
  const int frames = process.max_working_set_frames();
  if (!MemoryManager::fits_in_partition(partition_of(process), frames)) {
    return "its working set of " + std::to_string(frames) +
           " frames does not fit in its memory partition";
  }
  if (!ResourceManager::can_ever_satisfy(device_request_of(process))) {
    return "it requests a device that does not exist";
  }
  return ACCEPTED;
}

}  // namespace

Dispatcher::Dispatcher(const SimulationInput& input, std::ostream& output)
    : processes_(create_processes(input.processes)),
      reference_strings_(input.reference_strings),
      file_operations_(input.file_system.operations),
      file_system_(input.file_system.total_blocks, input.file_system.occupied_segments),
      report_(output),
      pids_by_arrival_(sort_pids_by_arrival(processes_)),
      was_rejected_(processes_.size(), false) {}

void Dispatcher::run() {
  run_processes();
  run_file_operations();
  report_.disk_map(file_system_.block_map());
  report_page_faults();
}

void Dispatcher::run_processes() {
  while (has_unsettled_processes()) {
    skip_idle_time();
    receive_arrivals();
    admit_waiting_processes();

    const bool cpu_was_used = run_one_instruction();
    if (!cpu_was_used && !has_pending_arrivals() && has_unsettled_processes()) {
      throw std::logic_error("no process can run, although some have not finished");
    }

    // Aging comes before the running process is put back in a queue, so the tick it just
    // spent on the CPU is not counted as waiting time.
    queues_.age_waiting_processes();
    settle_running_process();
    ++clock_;
  }
}

void Dispatcher::skip_idle_time() {
  const bool is_idle = running_ == nullptr && queues_.queued_process_count() == 0;
  if (is_idle && has_pending_arrivals()) {
    clock_ = std::max(clock_, next_arrival().arrival_time());
  }
}

void Dispatcher::receive_arrivals() {
  while (has_pending_arrivals() && next_arrival().arrival_time() <= clock_) {
    Process& process = next_arrival();
    ++arrivals_received_;

    const string reason = rejection_reason(process);
    if (reason != ACCEPTED) {
      reject(process, reason);
    } else if (!queues_.submit(process)) {
      reject(process, "the process queues are full");
    }
  }
}

void Dispatcher::admit_waiting_processes() {
  for (Process* process : queues_.awaiting_admission()) {
    const MemoryPartition partition = partition_of(*process);
    const int frames = process->max_working_set_frames();

    if (memory_.free_frame_count(partition) < frames) {
      continue;
    }
    if (!resources_.acquire(process->pid(), device_request_of(*process))) {
      continue;
    }
    memory_.allocate(process->pid(), partition, frames);
    queues_.admit(*process);
    thread_by_pid_[process->pid()] = std::make_unique<ProcessThread>(
        [this, process] { execute_instruction_of(*process); });
  }
}

bool Dispatcher::run_one_instruction() {
  if (running_ == nullptr) {
    running_ = queues_.dispatch_next();
  }
  if (running_ == nullptr) {
    return false;
  }

  report_.cpu_given_to(*running_);
  thread_by_pid_.at(running_->pid())->run_one_instruction();
  return true;
}

// Runs on the thread of the process, while the dispatcher thread waits for it.
void Dispatcher::execute_instruction_of(Process& process) {
  if (process.executed_instructions() == 0) {
    report_.process_started(process);
  }

  reference_pages_of_next_instruction(process);
  process.execute_instruction();
  report_.instruction_executed(process);

  if (!process.has_remaining_work()) {
    report_.process_finished(process);
  }
}

// The reference string is spread evenly over the instructions of the process: with 12
// references and 3 instructions, each instruction references 4 pages.
void Dispatcher::reference_pages_of_next_instruction(const Process& process) {
  const std::size_t pid = process.pid();
  if (pid >= reference_strings_.size()) {
    return;
  }

  const ReferenceString& references = reference_strings_[pid];
  const std::size_t instruction = process.executed_instructions();
  const std::size_t instruction_count = process.total_cpu_time();
  const std::size_t first = instruction * references.size() / instruction_count;
  const std::size_t end = (instruction + 1) * references.size() / instruction_count;

  for (std::size_t i = first; i < end; ++i) {
    memory_.reference_page(process.pid(), references[i]);
  }
}

void Dispatcher::settle_running_process() {
  if (running_ == nullptr) {
    return;
  }

  if (!running_->has_remaining_work()) {
    finish(*running_);
    running_ = nullptr;
  } else if (!running_->is_real_time()) {
    queues_.preempt(*running_);
    running_ = nullptr;
  }
}

void Dispatcher::finish(Process& process) {
  thread_by_pid_.erase(process.pid());
  process.terminate();
  memory_.release(process.pid());
  resources_.release(process.pid());
  ++settled_process_count_;
}

void Dispatcher::reject(const Process& process, const string& reason) {
  report_.process_rejected(process.pid(), reason);
  was_rejected_[process.pid()] = true;
  ++settled_process_count_;
}

void Dispatcher::run_file_operations() {
  report_.file_system_section_started();
  int operation_number = 0;
  for (const FileOperation& operation : file_operations_) {
    ++operation_number;
    run_file_operation(operation_number, operation);
  }
}

void Dispatcher::run_file_operation(int operation_number, const FileOperation& operation) {
  const int pid = operation.process_id;
  const string process_label = "O processo " + std::to_string(pid);

  if (pid < 0 || pid >= static_cast<int>(processes_.size())) {
    report_.file_operation_refused(operation_number, process_label + " não existe.");
    return;
  }
  if (was_rejected_[pid]) {
    report_.file_operation_refused(operation_number,
                                   process_label + " foi rejeitado e não executou.");
    return;
  }

  const FileOperationResult result =
      operation.type == FileOperationType::Create
          ? file_system_.create_file(pid, operation.file_name, operation.block_count)
          : file_system_.delete_file(pid, processes_[pid].is_real_time(), operation.file_name);
  report_.file_operation_performed(operation_number, operation, result);
}

void Dispatcher::report_page_faults() {
  vector<PageFaultCount> counts;
  for (const Process& process : processes_) {
    if (!was_rejected_[process.pid()]) {
      counts.push_back({process.pid(), memory_.page_fault_count(process.pid())});
    }
  }
  report_.page_fault_summary(counts);
}

bool Dispatcher::has_unsettled_processes() const {
  return settled_process_count_ < processes_.size();
}

bool Dispatcher::has_pending_arrivals() const {
  return arrivals_received_ < pids_by_arrival_.size();
}

Process& Dispatcher::next_arrival() {
  return processes_[pids_by_arrival_[arrivals_received_]];
}
