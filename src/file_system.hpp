#ifndef FILE_SYSTEM_HPP
#define FILE_SYSTEM_HPP

#include <map>
#include <string>
#include <vector>

#include "input_parser.hpp"

enum class FileOperationStatus {
  Created,
  Deleted,
  NoSpace,            // no run of contiguous free blocks is long enough
  FileAlreadyExists,
  FileNotFound,
  PermissionDenied,   // a user process tried to delete a file it did not create
  InvalidSize,        // block count is not positive
};

struct FileOperationResult {
  FileOperationStatus status;
  // Blocks that were allocated or freed; both are 0 when the operation failed.
  int first_block = 0;
  int block_count = 0;

  bool succeeded() const {
    return status == FileOperationStatus::Created || status == FileOperationStatus::Deleted;
  }
};

// A disk with contiguous allocation. Each file occupies one run of adjacent blocks, chosen by
// first-fit: the first run of free blocks, searching from block 0, that is long enough.
// Files outlive the process that created them.
class FileSystem {
 public:
  // Throws std::invalid_argument if the disk size is not positive or a segment is out of
  // bounds, overlaps another, or repeats a file name.
  FileSystem(int total_blocks, const std::vector<DiskSegment>& initial_segments);

  FileOperationResult create_file(int pid, const std::string& file_name, int block_count);

  // Real-time processes may delete any file; user processes only files they created. Files
  // present on the disk at start have no owner, so only real-time processes can delete them.
  FileOperationResult delete_file(int pid, bool is_real_time, const std::string& file_name);

  // One entry per block: the name of the file stored there, or an empty string if free.
  const std::vector<std::string>& block_map() const { return block_map_; }

 private:
  static constexpr int NO_OWNER = -1;
  static constexpr int NO_FIT = -1;

  struct FileEntry {
    int first_block;
    int block_count;
    int owner_pid;
  };

  int find_first_fit(int block_count) const;
  void store(const std::string& file_name, const FileEntry& entry);

  std::vector<std::string> block_map_;
  std::map<std::string, FileEntry> files_;
};

#endif  // FILE_SYSTEM_HPP
