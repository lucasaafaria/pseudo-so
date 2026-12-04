#include "lru_pager.hpp"

#include <algorithm>
#include <stdexcept>

LruPager::LruPager(int frame_count) : frame_count_(frame_count) {
  if (frame_count <= 0) {
    throw std::invalid_argument("a pager needs at least one frame");
  }
}

bool LruPager::reference(int page) {
  const auto position = std::find(pages_by_recency_.begin(), pages_by_recency_.end(), page);
  if (position != pages_by_recency_.end()) {
    pages_by_recency_.splice(pages_by_recency_.begin(), pages_by_recency_, position);
    return false;
  }

  const bool frames_are_full = static_cast<int>(pages_by_recency_.size()) == frame_count_;
  if (frames_are_full) {
    pages_by_recency_.pop_back();
  }
  pages_by_recency_.push_front(page);

  const bool is_preload = pages_loaded_so_far_ < PRELOADED_PAGE_COUNT;
  ++pages_loaded_so_far_;
  if (is_preload) {
    return false;
  }

  ++page_fault_count_;
  return true;
}

bool LruPager::is_loaded(int page) const {
  return std::find(pages_by_recency_.begin(), pages_by_recency_.end(), page) !=
         pages_by_recency_.end();
}
