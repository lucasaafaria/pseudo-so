#ifndef RESOURCE_MANAGER_HPP
#define RESOURCE_MANAGER_HPP

#include <map>

// How many devices of each type; used both for what a process asks for and for what is free.
struct DeviceCounts {
  int printers = 0;
  int scanners = 0;
  int modems = 0;
  int sata_drives = 0;
};

// Owns the I/O devices and hands them out for exclusive use. A process gets everything it
// asked for in one step or nothing at all, and keeps it until release: since no process ever
// waits while holding a device, deadlock cannot occur.
class ResourceManager {
 public:
  static constexpr DeviceCounts TOTAL_DEVICES = {2, 1, 1, 2};

  // False if the request is negative or exceeds the devices that exist.
  static bool can_ever_satisfy(const DeviceCounts& request);

  // Returns false, changing nothing, if any requested device is busy right now. Throws
  // std::invalid_argument if the request can never be satisfied, std::logic_error if the
  // process already acquired its devices.
  bool acquire(int pid, const DeviceCounts& request);

  void release(int pid);

  DeviceCounts available() const { return available_; }
  DeviceCounts held_by(int pid) const;

 private:
  DeviceCounts available_ = TOTAL_DEVICES;
  std::map<int, DeviceCounts> held_by_pid_;
};

#endif  // RESOURCE_MANAGER_HPP
