#include <stdexcept>

#include "resource_manager.hpp"
#include "test_framework.hpp"

namespace {

DeviceRequest request(int printer, int scanner, int modem, int sata_drive) {
  return {printer, scanner, modem, sata_drive};
}

void check_request(const DeviceRequest& actual, const DeviceRequest& expected) {
  CHECK_EQ(actual.printer, expected.printer);
  CHECK_EQ(actual.scanner, expected.scanner);
  CHECK_EQ(actual.modem, expected.modem);
  CHECK_EQ(actual.sata_drive, expected.sata_drive);
}

bool all_devices_are_free(const ResourceManager& resources) {
  return resources.is_free(DeviceType::Printer, 1) && resources.is_free(DeviceType::Printer, 2) &&
         resources.is_free(DeviceType::Scanner, 1) && resources.is_free(DeviceType::Modem, 1) &&
         resources.is_free(DeviceType::SataDrive, 1) &&
         resources.is_free(DeviceType::SataDrive, 2);
}

}  // namespace

TEST(starts_with_every_device_free) {
  const ResourceManager resources;
  CHECK(all_devices_are_free(resources));
}

TEST(acquire_takes_exactly_the_requested_units) {
  ResourceManager resources;
  CHECK(resources.acquire(0, request(2, 1, 0, 1)));

  CHECK(!resources.is_free(DeviceType::Printer, 2));
  CHECK(!resources.is_free(DeviceType::Scanner, 1));
  CHECK(!resources.is_free(DeviceType::SataDrive, 1));
  CHECK(resources.is_free(DeviceType::Printer, 1));
  CHECK(resources.is_free(DeviceType::Modem, 1));
  CHECK(resources.is_free(DeviceType::SataDrive, 2));
  check_request(resources.held_by(0), request(2, 1, 0, 1));
}

TEST(two_processes_can_use_different_printers) {
  ResourceManager resources;
  CHECK(resources.acquire(0, request(1, 0, 0, 0)));
  CHECK(resources.acquire(1, request(2, 0, 0, 0)));
}

TEST(same_printer_cannot_be_shared_even_if_the_other_is_free) {
  ResourceManager resources;
  resources.acquire(0, request(1, 0, 0, 0));
  CHECK(!resources.acquire(1, request(1, 0, 0, 0)));
  CHECK(resources.is_free(DeviceType::Printer, 2));
}

TEST(failed_acquire_takes_nothing) {
  ResourceManager resources;
  resources.acquire(0, request(0, 0, 1, 0));

  // The printer and the drive are free, but the modem is not: P1 must get none of them.
  CHECK(!resources.acquire(1, request(1, 0, 1, 2)));
  CHECK(resources.is_free(DeviceType::Printer, 1));
  CHECK(resources.is_free(DeviceType::SataDrive, 2));
  check_request(resources.held_by(1), request(0, 0, 0, 0));
}

TEST(released_devices_become_available_again) {
  ResourceManager resources;
  resources.acquire(0, request(1, 1, 1, 1));
  CHECK(!resources.acquire(1, request(0, 1, 0, 0)));

  resources.release(0);
  CHECK(all_devices_are_free(resources));
  CHECK(resources.acquire(1, request(0, 1, 0, 0)));
}

TEST(release_frees_only_the_devices_of_that_process) {
  ResourceManager resources;
  resources.acquire(0, request(1, 0, 0, 0));
  resources.acquire(1, request(2, 0, 0, 0));
  resources.release(0);
  CHECK(resources.is_free(DeviceType::Printer, 1));
  CHECK(!resources.is_free(DeviceType::Printer, 2));
}

TEST(process_requesting_nothing_always_succeeds) {
  ResourceManager resources;
  resources.acquire(0, request(1, 1, 1, 1));
  CHECK(resources.acquire(1, request(0, 0, 0, 0)));
  resources.release(1);
  CHECK(!resources.is_free(DeviceType::Scanner, 1));
}

TEST(can_ever_satisfy_checks_that_the_unit_exists) {
  CHECK(ResourceManager::can_ever_satisfy(request(2, 1, 1, 2)));
  CHECK(ResourceManager::can_ever_satisfy(request(0, 0, 0, 0)));
  CHECK(!ResourceManager::can_ever_satisfy(request(3, 0, 0, 0)));
  CHECK(!ResourceManager::can_ever_satisfy(request(0, 2, 0, 0)));
  CHECK(!ResourceManager::can_ever_satisfy(request(0, 0, 2, 0)));
  CHECK(!ResourceManager::can_ever_satisfy(request(0, 0, 0, 3)));
  CHECK(!ResourceManager::can_ever_satisfy(request(-1, 0, 0, 0)));
}

TEST(impossible_or_repeated_acquire_is_rejected) {
  ResourceManager resources;
  CHECK_THROWS(resources.acquire(0, request(0, 2, 0, 0)), std::invalid_argument);

  resources.acquire(0, request(1, 0, 0, 0));
  CHECK_THROWS(resources.acquire(0, request(2, 0, 0, 0)), std::logic_error);
}

TEST(release_without_acquire_is_rejected) {
  ResourceManager resources;
  CHECK_THROWS(resources.release(0), std::logic_error);
}

TEST(is_free_rejects_units_that_do_not_exist) {
  const ResourceManager resources;
  CHECK_THROWS(resources.is_free(DeviceType::Scanner, 2), std::invalid_argument);
  CHECK_THROWS(resources.is_free(DeviceType::Printer, 0), std::invalid_argument);
}

int main() {
  return test::run_all_tests();
}
