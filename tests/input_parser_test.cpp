#include <sstream>
#include <string>
#include <vector>

#include "input_parser.hpp"
#include "test_framework.hpp"

using std::string;
using std::vector;

namespace {

const string SPEC_FILE_SYSTEM =
    "10\n"
    "3\n"
    "X, 0, 2\n"
    "Y, 3, 1\n"
    "Z, 5, 3\n"
    "0, 0, A, 5\n"
    "0, 1, X\n"
    "2, 0, B, 2\n"
    "0, 0, D, 3\n"
    "1, 0, E, 2\n";

vector<ProcessSpec> processes_from(const string& text) {
  std::istringstream input(text);
  return parse_processes(input);
}

FileSystemSpec file_system_from(const string& text) {
  std::istringstream input(text);
  return parse_file_system(input);
}

vector<ReferenceString> reference_strings_from(const string& text) {
  std::istringstream input(text);
  return parse_reference_strings(input);
}

}  // namespace

// ---------- parse_reference_strings ----------

TEST(reference_strings_one_per_line) {
  const auto strings = reference_strings_from("1,2,3,4,1\n7,0,1\n");
  REQUIRE(strings.size() == 2);
  CHECK(strings[0] == ReferenceString({1, 2, 3, 4, 1}));
  CHECK(strings[1] == ReferenceString({7, 0, 1}));
}

TEST(reference_strings_ignore_spaces_blank_lines_and_carriage_returns) {
  const auto strings = reference_strings_from("1, 2 ,3\r\n\n  \n4,5\r\n");
  REQUIRE(strings.size() == 2);
  CHECK(strings[0] == ReferenceString({1, 2, 3}));
  CHECK(strings[1] == ReferenceString({4, 5}));
}

TEST(reference_strings_empty_input_gives_no_strings) {
  CHECK(reference_strings_from("").empty());
}

TEST(reference_strings_reject_non_numeric_page) {
  CHECK_THROWS(reference_strings_from("1,2,x\n"), ParseError);
  CHECK_THROWS(reference_strings_from("1,2abc,3\n"), ParseError);
}

TEST(reference_strings_reject_empty_field) {
  CHECK_THROWS(reference_strings_from("1,2,\n"), ParseError);
  CHECK_THROWS(reference_strings_from("1,,3\n"), ParseError);
}

// ---------- parse_processes ----------

TEST(processes_from_spec_example) {
  const auto processes = processes_from("2, 0, 3, 4, 0, 0, 0, 0\n8, 0, 2, 8, 0, 0, 0, 0\n");
  REQUIRE(processes.size() == 2);
  CHECK_EQ(processes[0].arrival_time, 2);
  CHECK_EQ(processes[0].priority, 0);
  CHECK_EQ(processes[0].cpu_time, 3);
  CHECK_EQ(processes[0].max_working_set_frames, 4);
  CHECK_EQ(processes[1].arrival_time, 8);
  CHECK_EQ(processes[1].cpu_time, 2);
  CHECK_EQ(processes[1].max_working_set_frames, 8);
}

TEST(processes_map_each_device_field) {
  const auto processes = processes_from("0, 3, 5, 6, 1, 2, 3, 4\n");
  REQUIRE(processes.size() == 1);
  CHECK_EQ(processes[0].priority, 3);
  CHECK_EQ(processes[0].printer_request, 1);
  CHECK_EQ(processes[0].scanner_request, 2);
  CHECK_EQ(processes[0].modem_request, 3);
  CHECK_EQ(processes[0].sata_request, 4);
}

TEST(processes_ignore_blank_lines_and_carriage_returns) {
  const auto processes = processes_from("\r\n1,1,1,1,0,0,0,0\r\n\n");
  REQUIRE(processes.size() == 1);
  CHECK_EQ(processes[0].arrival_time, 1);
}

TEST(processes_reject_wrong_field_count) {
  CHECK_THROWS(processes_from("2, 0, 3, 4, 0, 0, 0\n"), ParseError);
  CHECK_THROWS(processes_from("2, 0, 3, 4, 0, 0, 0, 0, 0\n"), ParseError);
}

TEST(processes_reject_non_numeric_field) {
  CHECK_THROWS(processes_from("2, zero, 3, 4, 0, 0, 0, 0\n"), ParseError);
}

// ---------- parse_file_system ----------

TEST(file_system_reads_disk_size_and_segments) {
  const auto file_system = file_system_from(SPEC_FILE_SYSTEM);
  CHECK_EQ(file_system.total_blocks, 10);
  REQUIRE(file_system.occupied_segments.size() == 3);
  CHECK_EQ(file_system.occupied_segments[0].file_name, string("X"));
  CHECK_EQ(file_system.occupied_segments[0].first_block, 0);
  CHECK_EQ(file_system.occupied_segments[0].block_count, 2);
  CHECK_EQ(file_system.occupied_segments[2].file_name, string("Z"));
  CHECK_EQ(file_system.occupied_segments[2].first_block, 5);
  CHECK_EQ(file_system.occupied_segments[2].block_count, 3);
}

TEST(file_system_reads_create_and_delete_operations) {
  const auto file_system = file_system_from(SPEC_FILE_SYSTEM);
  REQUIRE(file_system.operations.size() == 5);

  const FileOperation& create_a = file_system.operations[0];
  CHECK_EQ(create_a.process_id, 0);
  CHECK(create_a.type == FileOperationType::Create);
  CHECK_EQ(create_a.file_name, string("A"));
  CHECK_EQ(create_a.block_count, 5);

  const FileOperation& delete_x = file_system.operations[1];
  CHECK_EQ(delete_x.process_id, 0);
  CHECK(delete_x.type == FileOperationType::Delete);
  CHECK_EQ(delete_x.file_name, string("X"));
  CHECK_EQ(delete_x.block_count, 0);

  CHECK_EQ(file_system.operations[2].process_id, 2);
}

TEST(file_system_with_no_segments_and_no_operations) {
  const auto file_system = file_system_from("8\n0\n");
  CHECK_EQ(file_system.total_blocks, 8);
  CHECK(file_system.occupied_segments.empty());
  CHECK(file_system.operations.empty());
}

TEST(file_system_ignores_blank_lines_and_carriage_returns) {
  const auto file_system = file_system_from("\n10\r\n\n1\r\n\nX, 0, 2\r\n\n0, 1, X\r\n\n");
  CHECK_EQ(file_system.total_blocks, 10);
  CHECK_EQ(file_system.occupied_segments.size(), std::size_t{1});
  CHECK_EQ(file_system.operations.size(), std::size_t{1});
}

TEST(file_system_rejects_header_line_with_extra_fields) {
  CHECK_THROWS(file_system_from("10, 5\n0\n"), ParseError);
}

TEST(file_system_rejects_negative_segment_count) {
  CHECK_THROWS(file_system_from("10\n-1\n"), ParseError);
}

TEST(file_system_rejects_operation_with_too_few_fields) {
  CHECK_THROWS(file_system_from("10\n0\n0\n"), ParseError);
}

TEST(file_system_rejects_empty_file_name) {
  CHECK_THROWS(file_system_from("10\n1\n, 0, 2\n"), ParseError);
  CHECK_THROWS(file_system_from("10\n0\n0, 1, \n"), ParseError);
}

TEST(file_system_rejects_missing_header_lines) {
  CHECK_THROWS(file_system_from(""), ParseError);
  CHECK_THROWS(file_system_from("10\n"), ParseError);
}

TEST(file_system_rejects_fewer_segments_than_declared) {
  CHECK_THROWS(file_system_from("10\n2\nX, 0, 2\n"), ParseError);
}

TEST(file_system_rejects_create_without_block_count) {
  CHECK_THROWS(file_system_from("10\n0\n0, 0, A\n"), ParseError);
}

TEST(file_system_rejects_unknown_operation_code) {
  CHECK_THROWS(file_system_from("10\n0\n0, 7, A, 1\n"), ParseError);
}

int main() {
  return test::run_all_tests();
}
