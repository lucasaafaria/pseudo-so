#include "resource_manager.hpp"

#include <stdexcept>
#include <string>

namespace {

bool is_non_negative(const DeviceCounts& counts) {
  return counts.printers >= 0 && counts.scanners >= 0 && counts.modems >= 0 &&
         counts.sata_drives >= 0;
}

bool fits_within(const DeviceCounts& request, const DeviceCounts& limit) {
  return request.printers <= limit.printers && request.scanners <= limit.scanners &&
         request.modems <= limit.modems && request.sata_drives <= limit.sata_drives;
}

DeviceCounts add(const DeviceCounts& left, const DeviceCounts& right) {
  return {left.printers + right.printers, left.scanners + right.scanners,
          left.modems + right.modems, left.sata_drives + right.sata_drives};
}

DeviceCounts subtract(const DeviceCounts& left, const DeviceCounts& right) {
  return {left.printers - right.printers, left.scanners - right.scanners,
          left.modems - right.modems, left.sata_drives - right.sata_drives};
}

}  // namespace

bool ResourceManager::can_ever_satisfy(const DeviceCounts& request) {
  return is_non_negative(request) && fits_within(request, TOTAL_DEVICES);
}

bool ResourceManager::acquire(int pid, const DeviceCounts& request) {
  if (!can_ever_satisfy(request)) {
    throw std::invalid_argument("P" + std::to_string(pid) +
                                " requests devices that do not exist");
  }
  if (held_by_pid_.count(pid) > 0) {
    throw std::logic_error("P" + std::to_string(pid) + " already acquired its devices");
  }
  if (!fits_within(request, available_)) {
    return false;
  }

  available_ = subtract(available_, request);
  held_by_pid_[pid] = request;
  return true;
}

void ResourceManager::release(int pid) {
  const auto held = held_by_pid_.find(pid);
  if (held == held_by_pid_.end()) {
    throw std::logic_error("P" + std::to_string(pid) + " has no devices to release");
  }
  available_ = add(available_, held->second);
  held_by_pid_.erase(held);
}

DeviceCounts ResourceManager::held_by(int pid) const {
  const auto held = held_by_pid_.find(pid);
  return held == held_by_pid_.end() ? DeviceCounts{} : held->second;
}
