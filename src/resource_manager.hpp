#ifndef RESOURCE_MANAGER_HPP
#define RESOURCE_MANAGER_HPP

#include <array>
#include <map>

enum class DeviceType { Printer, Scanner, Modem, SataDrive };

// Which unit of each device type a process needs: 0 means none, n means unit number n
// (for example, printer 2). A process uses at most one unit of each type.
struct DeviceRequest {
  int printer = 0;
  int scanner = 0;
  int modem = 0;
  int sata_drive = 0;
};

// Owns the I/O devices and hands them out for exclusive use. A process gets everything it
// asked for in one step or nothing at all, and keeps it until release: since no process ever
// waits while holding a device, deadlock cannot occur.
class ResourceManager {
 public:
  static constexpr int DEVICE_TYPE_COUNT = 4;
  static constexpr int PRINTER_COUNT = 2;
  static constexpr int SCANNER_COUNT = 1;
  static constexpr int MODEM_COUNT = 1;
  static constexpr int SATA_DRIVE_COUNT = 2;

  ResourceManager();

  // False if the request names a unit that does not exist, such as scanner 2.
  static bool can_ever_satisfy(const DeviceRequest& request);

  // Returns false, changing nothing, if any requested device is busy right now. Throws
  // std::invalid_argument if the request can never be satisfied, std::logic_error if the
  // process already acquired its devices.
  bool acquire(int pid, const DeviceRequest& request);

  void release(int pid);

  // Throws std::invalid_argument if the unit does not exist.
  bool is_free(DeviceType type, int unit_number) const;

  DeviceRequest held_by(int pid) const;

 private:
  static constexpr int NO_OWNER = -1;
  static constexpr int MAX_UNITS_PER_TYPE = 2;

  // owner_[type][unit_number - 1] is the pid holding that unit.
  std::array<std::array<int, MAX_UNITS_PER_TYPE>, DEVICE_TYPE_COUNT> owner_;
  std::map<int, DeviceRequest> held_by_pid_;
};

#endif  // RESOURCE_MANAGER_HPP
