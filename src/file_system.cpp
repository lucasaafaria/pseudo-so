#include "file_system.hpp"

#include <stdexcept>

using std::string;
using std::vector;

namespace {

const string FREE_BLOCK = "";

}  // namespace

FileSystem::FileSystem(int total_blocks, const vector<DiskSegment>& initial_segments) {
  if (total_blocks <= 0) {
    throw std::invalid_argument("disk must have at least one block");
  }
  block_map_.assign(total_blocks, FREE_BLOCK);

  for (const DiskSegment& segment : initial_segments) {
    const bool is_in_bounds = segment.first_block >= 0 && segment.block_count > 0 &&
                              segment.first_block + segment.block_count <= total_blocks;
    if (segment.file_name.empty() || !is_in_bounds) {
      throw std::invalid_argument("file '" + segment.file_name + "' does not fit on the disk");
    }
    if (files_.count(segment.file_name) > 0) {
      throw std::invalid_argument("file '" + segment.file_name + "' appears twice on the disk");
    }
    for (int block = segment.first_block; block < segment.first_block + segment.block_count;
         ++block) {
      if (block_map_[block] != FREE_BLOCK) {
        throw std::invalid_argument("file '" + segment.file_name + "' overlaps file '" +
                                    block_map_[block] + "'");
      }
    }
    store(segment.file_name, {segment.first_block, segment.block_count, NO_OWNER});
  }
}

FileOperationResult FileSystem::create_file(int pid, const string& file_name, int block_count) {
  if (file_name.empty()) {
    throw std::invalid_argument("a file needs a name");
  }
  if (block_count <= 0) {
    return {FileOperationStatus::InvalidSize};
  }
  if (files_.count(file_name) > 0) {
    return {FileOperationStatus::FileAlreadyExists};
  }

  const int first_block = find_first_fit(block_count);
  if (first_block == NO_FIT) {
    return {FileOperationStatus::NoSpace};
  }

  store(file_name, {first_block, block_count, pid});
  return {FileOperationStatus::Created, first_block, block_count};
}

FileOperationResult FileSystem::delete_file(int pid, bool is_real_time, const string& file_name) {
  const auto file = files_.find(file_name);
  if (file == files_.end()) {
    return {FileOperationStatus::FileNotFound};
  }

  const FileEntry entry = file->second;
  if (!is_real_time && entry.owner_pid != pid) {
    return {FileOperationStatus::PermissionDenied};
  }

  for (int block = entry.first_block; block < entry.first_block + entry.block_count; ++block) {
    block_map_[block] = FREE_BLOCK;
  }
  files_.erase(file);
  return {FileOperationStatus::Deleted, entry.first_block, entry.block_count};
}

int FileSystem::find_first_fit(int block_count) const {
  int run_start = 0;
  int run_length = 0;
  for (int block = 0; block < static_cast<int>(block_map_.size()); ++block) {
    if (block_map_[block] != FREE_BLOCK) {
      run_length = 0;
      continue;
    }
    if (run_length == 0) {
      run_start = block;
    }
    ++run_length;
    if (run_length == block_count) {
      return run_start;
    }
  }
  return NO_FIT;
}

void FileSystem::store(const string& file_name, const FileEntry& entry) {
  for (int block = entry.first_block; block < entry.first_block + entry.block_count; ++block) {
    block_map_[block] = file_name;
  }
  files_[file_name] = entry;
}
