#include "memory_manager.hpp"

#include <stdexcept>
#include <string>

using std::vector;

namespace {

struct FrameRange {
  int first;
  int count;
};

FrameRange range_of(MemoryPartition partition) {
  if (partition == MemoryPartition::RealTime) {
    return {0, MemoryManager::REAL_TIME_FRAME_COUNT};
  }
  return {MemoryManager::REAL_TIME_FRAME_COUNT, MemoryManager::USER_FRAME_COUNT};
}

std::logic_error no_frames_error(int pid) {
  return std::logic_error("P" + std::to_string(pid) + " holds no memory frames");
}

}  // namespace

MemoryManager::MemoryManager() {
  frame_owner_.fill(NO_OWNER);
}

bool MemoryManager::fits_in_partition(MemoryPartition partition, int frame_count) {
  return frame_count > 0 && frame_count <= range_of(partition).count;
}

bool MemoryManager::allocate(int pid, MemoryPartition partition, int frame_count) {
  if (!fits_in_partition(partition, frame_count)) {
    throw std::invalid_argument("P" + std::to_string(pid) + " requests " +
                                std::to_string(frame_count) +
                                " frames, which its memory partition can never provide");
  }
  if (pager_by_pid_.count(pid) > 0) {
    throw std::logic_error("P" + std::to_string(pid) + " already holds memory frames");
  }
  if (free_frame_count(partition) < frame_count) {
    return false;
  }

  const FrameRange range = range_of(partition);
  int frames_still_needed = frame_count;
  for (int frame = range.first; frames_still_needed > 0; ++frame) {
    if (frame_owner_[frame] == NO_OWNER) {
      frame_owner_[frame] = pid;
      --frames_still_needed;
    }
  }

  pager_by_pid_.emplace(pid, LruPager(frame_count));
  page_faults_by_pid_[pid] = 0;
  return true;
}

void MemoryManager::release(int pid) {
  if (pager_by_pid_.erase(pid) == 0) {
    throw no_frames_error(pid);
  }
  for (int& owner : frame_owner_) {
    if (owner == pid) {
      owner = NO_OWNER;
    }
  }
}

bool MemoryManager::reference_page(int pid, int page) {
  const auto pager = pager_by_pid_.find(pid);
  if (pager == pager_by_pid_.end()) {
    throw no_frames_error(pid);
  }

  const bool page_fault = pager->second.reference(page);
  if (page_fault) {
    ++page_faults_by_pid_[pid];
  }
  return page_fault;
}

int MemoryManager::page_fault_count(int pid) const {
  const auto faults = page_faults_by_pid_.find(pid);
  return faults == page_faults_by_pid_.end() ? 0 : faults->second;
}

int MemoryManager::free_frame_count(MemoryPartition partition) const {
  const FrameRange range = range_of(partition);
  int free_frames = 0;
  for (int frame = range.first; frame < range.first + range.count; ++frame) {
    if (frame_owner_[frame] == NO_OWNER) {
      ++free_frames;
    }
  }
  return free_frames;
}

vector<int> MemoryManager::frames_of(int pid) const {
  vector<int> frames;
  for (int frame = 0; frame < TOTAL_FRAME_COUNT; ++frame) {
    if (frame_owner_[frame] == pid) {
      frames.push_back(frame);
    }
  }
  return frames;
}
