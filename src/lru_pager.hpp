#ifndef LRU_PAGER_HPP
#define LRU_PAGER_HPP

#include <list>

// Simulates demand paging for one process with a fixed number of frames and local LRU
// replacement: when the frames are full, the page unused for the longest time is evicted.
class LruPager {
 public:
  // The spec preloads one page per process: the first page loaded does not count as a fault.
  static constexpr int PRELOADED_PAGE_COUNT = 1;

  // Throws std::invalid_argument if frame_count is not positive.
  explicit LruPager(int frame_count);

  // Returns true if the reference caused a page fault.
  bool reference(int page);

  bool is_loaded(int page) const;
  int page_fault_count() const { return page_fault_count_; }
  int frame_count() const { return frame_count_; }

 private:
  int frame_count_;
  int page_fault_count_ = 0;
  int pages_loaded_so_far_ = 0;
  std::list<int> pages_by_recency_;  // front = most recently used, back = eviction candidate
};

#endif  // LRU_PAGER_HPP
