#include "resource_manager.hpp"

#include <stdexcept>
#include <string>

namespace {

const int NOT_REQUESTED = 0;

// Indexed by DeviceType, so every device type can be handled by the same loop.
using PerDeviceType = std::array<int, ResourceManager::DEVICE_TYPE_COUNT>;

const PerDeviceType UNIT_COUNTS = {
    ResourceManager::PRINTER_COUNT,
    ResourceManager::SCANNER_COUNT,
    ResourceManager::MODEM_COUNT,
    ResourceManager::SATA_DRIVE_COUNT,
};

PerDeviceType requested_units(const DeviceRequest& request) {
  return {request.printer, request.scanner, request.modem, request.sata_drive};
}

bool unit_exists(int type, int unit_number) {
  return unit_number >= 1 && unit_number <= UNIT_COUNTS[type];
}

}  // namespace

ResourceManager::ResourceManager() {
  for (auto& units : owner_) {
    units.fill(NO_OWNER);
  }
}

bool ResourceManager::can_ever_satisfy(const DeviceRequest& request) {
  const PerDeviceType units = requested_units(request);
  for (int type = 0; type < DEVICE_TYPE_COUNT; ++type) {
    if (units[type] != NOT_REQUESTED && !unit_exists(type, units[type])) {
      return false;
    }
  }
  return true;
}

bool ResourceManager::acquire(int pid, const DeviceRequest& request) {
  if (!can_ever_satisfy(request)) {
    throw std::invalid_argument("P" + std::to_string(pid) +
                                " requests a device that does not exist");
  }
  if (held_by_pid_.count(pid) > 0) {
    throw std::logic_error("P" + std::to_string(pid) + " already acquired its devices");
  }

  const PerDeviceType units = requested_units(request);
  for (int type = 0; type < DEVICE_TYPE_COUNT; ++type) {
    if (units[type] != NOT_REQUESTED && owner_[type][units[type] - 1] != NO_OWNER) {
      return false;
    }
  }

  for (int type = 0; type < DEVICE_TYPE_COUNT; ++type) {
    if (units[type] != NOT_REQUESTED) {
      owner_[type][units[type] - 1] = pid;
    }
  }
  held_by_pid_[pid] = request;
  return true;
}

void ResourceManager::release(int pid) {
  if (held_by_pid_.erase(pid) == 0) {
    throw std::logic_error("P" + std::to_string(pid) + " has no devices to release");
  }
  for (auto& units : owner_) {
    for (int& owner : units) {
      if (owner == pid) {
        owner = NO_OWNER;
      }
    }
  }
}

bool ResourceManager::is_free(DeviceType type, int unit_number) const {
  const int type_index = static_cast<int>(type);
  if (!unit_exists(type_index, unit_number)) {
    throw std::invalid_argument("device unit " + std::to_string(unit_number) + " does not exist");
  }
  return owner_[type_index][unit_number - 1] == NO_OWNER;
}

DeviceRequest ResourceManager::held_by(int pid) const {
  const auto held = held_by_pid_.find(pid);
  return held == held_by_pid_.end() ? DeviceRequest{} : held->second;
}
