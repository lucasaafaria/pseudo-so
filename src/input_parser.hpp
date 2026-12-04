#ifndef INPUT_PARSER_HPP
#define INPUT_PARSER_HPP

#include <istream>
#include <stdexcept>
#include <string>
#include <vector>

struct ProcessSpec {
  int arrival_time;
  int priority;
  int cpu_time;
  int max_working_set_frames;
  int printer_request;
  int scanner_request;
  int modem_request;
  int sata_request;
};

struct DiskSegment {
  std::string file_name;
  int first_block;
  int block_count;
};

// The numeric values are the operation codes used in the input file.
enum class FileOperationType { Create = 0, Delete = 1 };

struct FileOperation {
  int process_id;
  FileOperationType type;
  std::string file_name;
  int block_count;  // 0 for Delete, which carries no block count in the input
};

struct FileSystemSpec {
  int total_blocks;
  std::vector<DiskSegment> occupied_segments;
  std::vector<FileOperation> operations;
};

using ReferenceString = std::vector<int>;

// Thrown for malformed input; the message names the offending line when there is one.
struct ParseError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

// All parsers ignore blank lines and whitespace around fields (including a trailing '\r').
std::vector<ProcessSpec> parse_processes(std::istream& input);
FileSystemSpec parse_file_system(std::istream& input);
std::vector<ReferenceString> parse_reference_strings(std::istream& input);

#endif  // INPUT_PARSER_HPP
