#include <stdexcept>
#include <string>
#include <vector>

#include "file_system.hpp"
#include "test_framework.hpp"

using std::string;
using std::vector;

namespace {

const bool REAL_TIME = true;
const bool USER = false;

// The disk of the spec example: X X _ Y _ Z Z Z _ _
FileSystem spec_example_disk() {
  return FileSystem(10, {{"X", 0, 2}, {"Y", 3, 1}, {"Z", 5, 3}});
}

FileSystem empty_disk(int total_blocks) {
  return FileSystem(total_blocks, {});
}

vector<string> blocks(const vector<string>& names) {
  return names;
}

}  // namespace

TEST(initial_segments_appear_in_the_block_map) {
  const FileSystem disk = spec_example_disk();
  CHECK(disk.block_map() == blocks({"X", "X", "", "Y", "", "Z", "Z", "Z", "", ""}));
}

TEST(spec_example_operations) {
  FileSystem disk = spec_example_disk();

  // 7 blocks are free in total, but the longest contiguous run has only 2.
  CHECK(disk.create_file(0, "A", 5).status == FileOperationStatus::NoSpace);
  CHECK(disk.delete_file(0, REAL_TIME, "X").status == FileOperationStatus::Deleted);

  const FileOperationResult created_d = disk.create_file(0, "D", 3);
  CHECK(created_d.status == FileOperationStatus::Created);
  CHECK_EQ(created_d.first_block, 0);
  CHECK_EQ(created_d.block_count, 3);

  CHECK(disk.block_map() == blocks({"D", "D", "D", "Y", "", "Z", "Z", "Z", "", ""}));
}

TEST(first_fit_skips_holes_that_are_too_small) {
  FileSystem disk = spec_example_disk();
  const FileOperationResult result = disk.create_file(1, "B", 2);
  CHECK(result.succeeded());
  CHECK_EQ(result.first_block, 8);
}

TEST(first_fit_takes_the_first_hole_even_if_a_later_one_fits_exactly) {
  // _ _ _ K _ _
  FileSystem disk(6, {{"K", 3, 1}});
  CHECK_EQ(disk.create_file(1, "B", 2).first_block, 0);
  CHECK(disk.block_map() == blocks({"B", "B", "", "K", "", ""}));
}

TEST(file_can_fill_the_whole_disk_but_not_exceed_it) {
  FileSystem disk = empty_disk(4);
  CHECK(disk.create_file(1, "B", 5).status == FileOperationStatus::NoSpace);
  CHECK(disk.create_file(1, "B", 4).succeeded());
  CHECK(disk.create_file(1, "C", 1).status == FileOperationStatus::NoSpace);
}

TEST(deleting_reports_and_frees_the_blocks) {
  FileSystem disk = spec_example_disk();
  const FileOperationResult result = disk.delete_file(0, REAL_TIME, "Z");
  CHECK_EQ(result.first_block, 5);
  CHECK_EQ(result.block_count, 3);
  CHECK(disk.block_map() == blocks({"X", "X", "", "Y", "", "", "", "", "", ""}));
  CHECK(disk.create_file(1, "B", 6).succeeded());
}

TEST(user_process_deletes_only_its_own_files) {
  FileSystem disk = empty_disk(6);
  disk.create_file(1, "A", 2);
  disk.create_file(2, "B", 2);

  CHECK(disk.delete_file(1, USER, "B").status == FileOperationStatus::PermissionDenied);
  CHECK(disk.delete_file(1, USER, "A").status == FileOperationStatus::Deleted);
  CHECK(disk.block_map() == blocks({"", "", "B", "B", "", ""}));
}

TEST(user_process_cannot_delete_files_present_at_start) {
  FileSystem disk = spec_example_disk();
  CHECK(disk.delete_file(1, USER, "X").status == FileOperationStatus::PermissionDenied);
}

TEST(real_time_process_deletes_any_file) {
  FileSystem disk = empty_disk(4);
  disk.create_file(1, "A", 2);
  CHECK(disk.delete_file(0, REAL_TIME, "A").status == FileOperationStatus::Deleted);
}

TEST(deleting_a_missing_file_fails) {
  FileSystem disk = spec_example_disk();
  CHECK(disk.delete_file(0, REAL_TIME, "E").status == FileOperationStatus::FileNotFound);
}

TEST(creating_a_file_that_already_exists_fails) {
  FileSystem disk = spec_example_disk();
  CHECK(disk.create_file(1, "Y", 1).status == FileOperationStatus::FileAlreadyExists);
  CHECK(disk.block_map() == blocks({"X", "X", "", "Y", "", "Z", "Z", "Z", "", ""}));
}

TEST(a_deleted_name_can_be_reused) {
  FileSystem disk = empty_disk(4);
  disk.create_file(1, "A", 2);
  disk.delete_file(1, USER, "A");
  CHECK(disk.create_file(2, "A", 1).succeeded());
}

TEST(non_positive_size_is_rejected) {
  FileSystem disk = empty_disk(4);
  CHECK(disk.create_file(1, "A", 0).status == FileOperationStatus::InvalidSize);
  CHECK(disk.create_file(1, "A", -2).status == FileOperationStatus::InvalidSize);
}

TEST(failed_operations_report_no_blocks) {
  FileSystem disk = empty_disk(2);
  const FileOperationResult result = disk.create_file(1, "A", 3);
  CHECK(!result.succeeded());
  CHECK_EQ(result.first_block, 0);
  CHECK_EQ(result.block_count, 0);
}

TEST(invalid_initial_disk_is_rejected) {
  CHECK_THROWS(FileSystem(0, {}), std::invalid_argument);
  CHECK_THROWS(FileSystem(4, {{"X", 3, 2}}), std::invalid_argument);
  CHECK_THROWS(FileSystem(4, {{"X", -1, 2}}), std::invalid_argument);
  CHECK_THROWS(FileSystem(4, {{"X", 0, 0}}), std::invalid_argument);
  CHECK_THROWS(FileSystem(4, {{"X", 0, 2}, {"Y", 1, 2}}), std::invalid_argument);
  CHECK_THROWS(FileSystem(4, {{"X", 0, 1}, {"X", 2, 1}}), std::invalid_argument);
}

int main() {
  return test::run_all_tests();
}
