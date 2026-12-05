#ifndef REPORT_WRITER_HPP
#define REPORT_WRITER_HPP

#include <ostream>
#include <string>
#include <vector>

#include "file_system.hpp"
#include "input_parser.hpp"
#include "process.hpp"

struct PageFaultCount {
  int pid;
  int page_faults;
};

// Writes everything the pseudo-OS shows on screen, in the layout of the spec's example. The
// file system and summary sections are in Portuguese because the spec defines them that way.
class ReportWriter {
 public:
  explicit ReportWriter(std::ostream& output);

  void process_rejected(int pid, const std::string& reason);

  // Call before every instruction. Prints the "dispatcher =>" block the first time a process
  // gets the CPU, and a "process N =>" header whenever the CPU changes hands.
  void cpu_given_to(const Process& process);
  void process_started(const Process& process);
  void instruction_executed(const Process& process);
  void process_finished(const Process& process);

  void file_system_section_started();
  void file_operation_performed(int operation_number, const FileOperation& operation,
                                const FileOperationResult& result);
  // For operations the file system never saw, such as one from a process that does not exist.
  void file_operation_refused(int operation_number, const std::string& explanation);

  void disk_map(const std::vector<std::string>& block_map);
  void page_fault_summary(const std::vector<PageFaultCount>& counts);

 private:
  void start_block();
  void write_dispatcher_block(const Process& process);
  void write_file_operation(int operation_number, bool succeeded, const std::string& explanation);

  std::ostream& output_;
  bool has_written_anything_ = false;
  bool has_written_file_operation_ = false;
  int last_pid_on_cpu_;
};

#endif  // REPORT_WRITER_HPP
