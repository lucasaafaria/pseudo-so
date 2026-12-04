#include <stdexcept>

#include "resource_manager.hpp"
#include "test_framework.hpp"

namespace {

DeviceCounts devices(int printers, int scanners, int modems, int sata_drives) {
  return {printers, scanners, modems, sata_drives};
}

void check_counts(const DeviceCounts& actual, const DeviceCounts& expected) {
  CHECK_EQ(actual.printers, expected.printers);
  CHECK_EQ(actual.scanners, expected.scanners);
  CHECK_EQ(actual.modems, expected.modems);
  CHECK_EQ(actual.sata_drives, expected.sata_drives);
}

}  // namespace

TEST(starts_with_two_printers_one_scanner_one_modem_two_sata_drives) {
  const ResourceManager resources;
  check_counts(resources.available(), devices(2, 1, 1, 2));
}

TEST(acquire_removes_devices_from_the_available_pool) {
  ResourceManager resources;
  CHECK(resources.acquire(0, devices(1, 1, 0, 2)));
  check_counts(resources.available(), devices(1, 0, 1, 0));
  check_counts(resources.held_by(0), devices(1, 1, 0, 2));
}

TEST(two_processes_can_each_hold_one_printer) {
  ResourceManager resources;
  CHECK(resources.acquire(0, devices(1, 0, 0, 0)));
  CHECK(resources.acquire(1, devices(1, 0, 0, 0)));
  CHECK_EQ(resources.available().printers, 0);
}

TEST(busy_device_makes_acquire_fail) {
  ResourceManager resources;
  resources.acquire(0, devices(0, 1, 0, 0));
  CHECK(!resources.acquire(1, devices(0, 1, 0, 0)));
}

TEST(failed_acquire_takes_nothing) {
  ResourceManager resources;
  resources.acquire(0, devices(0, 0, 1, 0));

  // The printers and drives are free, but the modem is not: P1 must get none of them.
  CHECK(!resources.acquire(1, devices(2, 0, 1, 2)));
  check_counts(resources.available(), devices(2, 1, 0, 2));
  check_counts(resources.held_by(1), devices(0, 0, 0, 0));
}

TEST(released_devices_become_available_again) {
  ResourceManager resources;
  resources.acquire(0, devices(2, 1, 1, 2));
  CHECK(!resources.acquire(1, devices(1, 0, 0, 0)));

  resources.release(0);
  check_counts(resources.available(), devices(2, 1, 1, 2));
  CHECK(resources.acquire(1, devices(1, 0, 0, 0)));
}

TEST(process_requesting_nothing_always_succeeds) {
  ResourceManager resources;
  resources.acquire(0, devices(2, 1, 1, 2));
  CHECK(resources.acquire(1, devices(0, 0, 0, 0)));
  resources.release(1);
  check_counts(resources.available(), devices(0, 0, 0, 0));
}

TEST(can_ever_satisfy_checks_against_existing_devices) {
  CHECK(ResourceManager::can_ever_satisfy(devices(2, 1, 1, 2)));
  CHECK(!ResourceManager::can_ever_satisfy(devices(3, 0, 0, 0)));
  CHECK(!ResourceManager::can_ever_satisfy(devices(0, 2, 0, 0)));
  CHECK(!ResourceManager::can_ever_satisfy(devices(0, 0, 2, 0)));
  CHECK(!ResourceManager::can_ever_satisfy(devices(0, 0, 0, 3)));
  CHECK(!ResourceManager::can_ever_satisfy(devices(-1, 0, 0, 0)));
}

TEST(impossible_or_repeated_acquire_is_rejected) {
  ResourceManager resources;
  CHECK_THROWS(resources.acquire(0, devices(0, 2, 0, 0)), std::invalid_argument);

  resources.acquire(0, devices(1, 0, 0, 0));
  CHECK_THROWS(resources.acquire(0, devices(1, 0, 0, 0)), std::logic_error);
}

TEST(release_without_acquire_is_rejected) {
  ResourceManager resources;
  CHECK_THROWS(resources.release(0), std::logic_error);
}

int main() {
  return test::run_all_tests();
}
