# Pseudo-OS build file.
# Requirements: g++ >= 11 (C++20 with <semaphore>) and GNU Make. No third-party libraries.
#
#   make        builds ./dispatcher
#   make test   builds and runs every tests/*_test.cpp
#   make clean  removes all build products

CXX       := g++
CXXFLAGS  := -std=c++20 -Wall -Wextra -Wpedantic -pthread -Isrc
BUILD_DIR := build
TARGET    := dispatcher

SOURCES := $(wildcard src/*.cpp)
OBJECTS := $(SOURCES:src/%.cpp=$(BUILD_DIR)/%.o)

# Tests link against every module except main.cpp, because each test has its own main().
MODULE_OBJECTS := $(filter-out $(BUILD_DIR)/main.o,$(OBJECTS))
TEST_SOURCES   := $(wildcard tests/*_test.cpp)
TEST_BINARIES  := $(TEST_SOURCES:tests/%.cpp=$(BUILD_DIR)/tests/%)

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@

# -MMD -MP writes a .d file per object so that editing a header rebuilds its users.
$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/tests/%: tests/%.cpp tests/test_framework.hpp $(MODULE_OBJECTS) | $(BUILD_DIR)/tests
	$(CXX) $(CXXFLAGS) -Itests $< $(MODULE_OBJECTS) -o $@

# Runs every test binary even if one fails, then reports the overall result.
test: $(TEST_BINARIES)
	@failed=0; \
	for test_binary in $(TEST_BINARIES); do \
		echo "== $$test_binary"; \
		./$$test_binary || failed=1; \
	done; \
	if [ $$failed -ne 0 ]; then echo "SOME TESTS FAILED"; exit 1; fi; \
	echo "ALL TESTS PASSED"

$(BUILD_DIR) $(BUILD_DIR)/tests:
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

-include $(OBJECTS:.o=.d)
