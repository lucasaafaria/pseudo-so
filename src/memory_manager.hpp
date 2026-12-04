#ifndef MEMORY_MANAGER_HPP
#define MEMORY_MANAGER_HPP

#include <array>
#include <map>
#include <vector>

#include "lru_pager.hpp"

enum class MemoryPartition { RealTime, User };

// Main memory of the pseudo-OS: 20 frames, of which frames 0-7 belong to real-time processes
// and frames 8-19 to user processes. A process reserves its whole working set up front, and
// every page reference goes through that process's own pager, so no process can reach frames
// or pages of another.
class MemoryManager {
 public:
  static constexpr int REAL_TIME_FRAME_COUNT = 8;
  static constexpr int USER_FRAME_COUNT = 12;
  static constexpr int TOTAL_FRAME_COUNT = REAL_TIME_FRAME_COUNT + USER_FRAME_COUNT;

  MemoryManager();

  // False if the request could never be satisfied, even with the partition empty.
  static bool fits_in_partition(MemoryPartition partition, int frame_count);

  // Reserves frame_count frames of the partition for the process. Returns false, changing
  // nothing, if not enough frames are free right now. Throws std::invalid_argument if the
  // request does not fit in the partition at all, std::logic_error if pid already holds frames.
  bool allocate(int pid, MemoryPartition partition, int frame_count);

  // Frees the frames of the process. Its page fault count is kept for the final report.
  void release(int pid);

  // Returns true if the reference caused a page fault.
  bool reference_page(int pid, int page);

  int page_fault_count(int pid) const;
  int free_frame_count(MemoryPartition partition) const;
  std::vector<int> frames_of(int pid) const;

 private:
  static constexpr int NO_OWNER = -1;

  std::array<int, TOTAL_FRAME_COUNT> frame_owner_;
  std::map<int, LruPager> pager_by_pid_;
  std::map<int, int> page_faults_by_pid_;
};

#endif  // MEMORY_MANAGER_HPP
