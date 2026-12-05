#include "report_writer.hpp"

#include <stdexcept>

using std::string;
using std::vector;

namespace {

const int NO_PROCESS = -1;
const string FREE_BLOCK_LABEL = "0";

// "bloco 8", "blocos 8 e 9", "blocos 0, 1 e 2"
string block_list(int first_block, int block_count) {
  if (block_count == 1) {
    return "bloco " + std::to_string(first_block);
  }

  string text = "blocos ";
  for (int i = 0; i < block_count; ++i) {
    if (i > 0) {
      text += (i == block_count - 1) ? " e " : ", ";
    }
    text += std::to_string(first_block + i);
  }
  return text;
}

string explain(const FileOperation& operation, const FileOperationResult& result) {
  const string process = "O processo " + std::to_string(operation.process_id);
  const string file = "o arquivo " + operation.file_name;

  switch (result.status) {
    case FileOperationStatus::Created:
      return process + " criou " + file + " (" +
             block_list(result.first_block, result.block_count) + ").";
    case FileOperationStatus::Deleted:
      return process + " deletou " + file + ".";
    case FileOperationStatus::NoSpace:
      return process + " não pode criar " + file + " (falta de espaço).";
    case FileOperationStatus::FileAlreadyExists:
      return process + " não pode criar " + file + " porque ele já existe.";
    case FileOperationStatus::InvalidSize:
      return process + " não pode criar " + file + " (tamanho inválido).";
    case FileOperationStatus::FileNotFound:
      return process + " não pode deletar " + file + " porque ele não existe.";
    case FileOperationStatus::PermissionDenied:
      return process + " não pode deletar " + file + " porque não foi criado por ele.";
  }
  throw std::logic_error("unknown file operation status");
}

string page_fault_text(int page_faults) {
  return std::to_string(page_faults) + (page_faults == 1 ? " falta de página" : " faltas de páginas");
}

}  // namespace

ReportWriter::ReportWriter(std::ostream& output) : output_(output), last_pid_on_cpu_(NO_PROCESS) {}

void ReportWriter::process_rejected(int pid, const string& reason) {
  start_block();
  output_ << "dispatcher =>\n"
          << "    P" << pid << " rejected: " << reason << "\n";
  last_pid_on_cpu_ = NO_PROCESS;
}

void ReportWriter::cpu_given_to(const Process& process) {
  if (process.pid() == last_pid_on_cpu_) {
    return;
  }
  last_pid_on_cpu_ = process.pid();

  const bool is_first_time_on_cpu = process.executed_instructions() == 0;
  if (is_first_time_on_cpu) {
    write_dispatcher_block(process);
  }

  start_block();
  output_ << "process " << process.pid() << " =>\n";
}

void ReportWriter::process_started(const Process& process) {
  output_ << "P" << process.pid() << " STARTED\n";
}

void ReportWriter::instruction_executed(const Process& process) {
  output_ << "P" << process.pid() << " instruction " << process.executed_instructions() << "\n";
}

void ReportWriter::process_finished(const Process& process) {
  output_ << "P" << process.pid() << " return SIGINT\n";
}

void ReportWriter::file_system_section_started() {
  start_block();
  output_ << "Sistema de arquivos =>\n";
}

void ReportWriter::file_operation_performed(int operation_number, const FileOperation& operation,
                                            const FileOperationResult& result) {
  write_file_operation(operation_number, result.succeeded(), explain(operation, result));
}

void ReportWriter::file_operation_refused(int operation_number, const string& explanation) {
  write_file_operation(operation_number, false, explanation);
}

void ReportWriter::disk_map(const vector<string>& block_map) {
  start_block();
  output_ << "Mapa de ocupação do disco:\n";
  for (std::size_t block = 0; block < block_map.size(); ++block) {
    if (block > 0) {
      output_ << " ";
    }
    output_ << (block_map[block].empty() ? FREE_BLOCK_LABEL : block_map[block]);
  }
  output_ << "\n";
}

void ReportWriter::page_fault_summary(const vector<PageFaultCount>& counts) {
  start_block();
  output_ << "Número de Faltas de Páginas por processo:\n";
  for (const PageFaultCount& count : counts) {
    output_ << "P" << count.pid << " = " << page_fault_text(count.page_faults) << "\n";
  }
}

void ReportWriter::start_block() {
  if (has_written_anything_) {
    output_ << "\n";
  }
  has_written_anything_ = true;
}

void ReportWriter::write_dispatcher_block(const Process& process) {
  start_block();
  output_ << "dispatcher =>\n"
          << "    PID: " << process.pid() << "\n"
          << "    frames: " << process.max_working_set_frames() << "\n"
          << "    priority: " << process.initial_priority() << "\n"
          << "    time: " << process.total_cpu_time() << "\n"
          << "    printers: " << process.printer_request() << "\n"
          << "    scanners: " << process.scanner_request() << "\n"
          << "    modems: " << process.modem_request() << "\n"
          << "    drives: " << process.sata_request() << "\n";
}

void ReportWriter::write_file_operation(int operation_number, bool succeeded,
                                        const string& explanation) {
  if (has_written_file_operation_) {
    output_ << "\n";
  }
  has_written_file_operation_ = true;
  output_ << "Operação " << operation_number << " => " << (succeeded ? "Sucesso" : "Falha") << "\n"
          << explanation << "\n";
}
