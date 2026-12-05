#include "input_parser.hpp"

#include <utility>

using std::string;
using std::vector;

namespace {
  const size_t PROCESS_FIELD_COUNT = 8;
  const size_t SEGMENT_FIELD_COUNT = 3;
  const size_t CREATE_FIELD_COUNT = 4;
  const size_t DELETE_FIELD_COUNT = 3;

  ParseError parse_error(int line_number, const string& message) {
    return ParseError("Line " + std::to_string(line_number) + ": " + message);
  }

  string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
  }

  vector<string> split_fields(const string& line) {
    vector<string> fields;
    size_t start = 0;

    while (true) {
      size_t comma = line.find(',', start);
      if (comma == string::npos) {
        fields.push_back(trim(line.substr(start)));
        break;
      }

      fields.push_back(trim(line.substr(start, comma - start)));
      start = comma + 1;
    }

    return fields;
  }

  int to_int(const string& field, int line_number) {
    size_t parsed_length = 0;
    int value = 0;

    try {
      value = std::stoi(field, &parsed_length);
    } catch (const std::invalid_argument&) {
      throw parse_error(line_number, "invalid integer '" + field + "'");
    } catch (const std::out_of_range&) {
      throw parse_error(line_number, "integer out of range '" + field + "'");
    }

    // std::stoi stops at the first non-digit, so "2abc" would otherwise be accepted as 2.
    if (parsed_length != field.size()) {
      throw parse_error(line_number, "invalid integer '" + field + "'");
    }
    return value;
  }

  // Skips blank lines. Leaves the next line trimmed in `line`; returns false at end of input.
  bool read_next_line(std::istream& input, string& line, int& line_number) {
    while (std::getline(input, line)) {
      ++line_number;
      line = trim(line);
      if (!line.empty()) return true;
    }
    return false;
  }

  void require_line(std::istream& input, string& line, int& line_number, const string& expected) {
    if (!read_next_line(input, line, line_number)) {
      throw ParseError("Unexpected end of input: expected " + expected);
    }
  }

  void require_field_count(const vector<string>& fields, size_t expected_count, int line_number,
                           const string& record_name) {
    if (fields.size() != expected_count) {
      throw parse_error(line_number, "expected " + std::to_string(expected_count) + " fields for " +
                                         record_name + ", got " + std::to_string(fields.size()));
    }
  }

  string to_file_name(const string& field, int line_number) {
    if (field.empty()) {
      throw parse_error(line_number, "missing file name");
    }
    return field;
  }

  ProcessSpec parse_process(const vector<string>& fields, int line_number) {
    require_field_count(fields, PROCESS_FIELD_COUNT, line_number, "process");

    ProcessSpec process;
    process.arrival_time = to_int(fields[0], line_number);
    process.priority = to_int(fields[1], line_number);
    process.cpu_time = to_int(fields[2], line_number);
    process.max_working_set_frames = to_int(fields[3], line_number);
    process.printer_request = to_int(fields[4], line_number);
    process.scanner_request = to_int(fields[5], line_number);
    process.modem_request = to_int(fields[6], line_number);
    process.sata_request = to_int(fields[7], line_number);
    return process;
  }

  DiskSegment parse_segment(const vector<string>& fields, int line_number) {
    require_field_count(fields, SEGMENT_FIELD_COUNT, line_number, "occupied segment");

    DiskSegment segment;
    segment.file_name = to_file_name(fields[0], line_number);
    segment.first_block = to_int(fields[1], line_number);
    segment.block_count = to_int(fields[2], line_number);
    return segment;
  }

  FileOperation parse_operation(const vector<string>& fields, int line_number) {
    if (fields.size() < DELETE_FIELD_COUNT) {
      throw parse_error(line_number, "expected at least " + std::to_string(DELETE_FIELD_COUNT) +
                                         " fields for file operation, got " +
                                         std::to_string(fields.size()));
    }

    FileOperation operation;
    operation.process_id = to_int(fields[0], line_number);
    operation.file_name = to_file_name(fields[2], line_number);

    const int operation_code = to_int(fields[1], line_number);
    if (operation_code == static_cast<int>(FileOperationType::Create)) {
      require_field_count(fields, CREATE_FIELD_COUNT, line_number, "create operation");
      operation.type = FileOperationType::Create;
      operation.block_count = to_int(fields[3], line_number);
    } else if (operation_code == static_cast<int>(FileOperationType::Delete)) {
      require_field_count(fields, DELETE_FIELD_COUNT, line_number, "delete operation");
      operation.type = FileOperationType::Delete;
      operation.block_count = 0;
    } else {
      throw parse_error(line_number, "unknown operation code '" + fields[1] + "'");
    }
    return operation;
  }

  int read_header_value(std::istream& input, int& line_number, const string& value_name) {
    string line;
    require_line(input, line, line_number, value_name);
    return to_int(line, line_number);
  }
}

vector<ReferenceString> parse_reference_strings(std::istream& input) {
  vector<ReferenceString> reference_strings;
  string line;
  int line_number = 0;

  while (read_next_line(input, line, line_number)) {
    ReferenceString reference_string;
    for (const string& field : split_fields(line)) {
      reference_string.push_back(to_int(field, line_number));
    }
    reference_strings.push_back(std::move(reference_string));
  }

  return reference_strings;
}

vector<ProcessSpec> parse_processes(std::istream& input) {
  vector<ProcessSpec> processes;
  string line;
  int line_number = 0;

  while (read_next_line(input, line, line_number)) {
    processes.push_back(parse_process(split_fields(line), line_number));
  }

  return processes;
}

FileSystemSpec parse_file_system(std::istream& input) {
  FileSystemSpec file_system;
  string line;
  int line_number = 0;

  file_system.total_blocks = read_header_value(input, line_number, "total blocks");

  const int segment_count = read_header_value(input, line_number, "number of occupied segments");
  if (segment_count < 0) {
    throw parse_error(line_number, "number of occupied segments cannot be negative");
  }

  for (int i = 0; i < segment_count; ++i) {
    require_line(input, line, line_number, "occupied segment");
    file_system.occupied_segments.push_back(parse_segment(split_fields(line), line_number));
  }

  while (read_next_line(input, line, line_number)) {
    file_system.operations.push_back(parse_operation(split_fields(line), line_number));
  }

  return file_system;
}
