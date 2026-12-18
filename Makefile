# File: Makefile
# Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
# Purpose: Reproducible native/cross builds, tests and debugging information.
# References: GNU Make manual; GCC options documentation; project README.
# Use CROSS_COMPILE=arm-linux-gnueabihf- for the course-compatible ARM toolchain.
ifneq ($(strip $(CROSS_COMPILE)),)
CC := $(CROSS_COMPILE)gcc
else ifeq ($(origin CC),default)
CC := cc
endif
# The course image has GCC 4.6.3. All sources fit ISO C99 plus POSIX.
CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L -D_FILE_OFFSET_BITS=64
CFLAGS ?= -std=c99 -O2 -g
CFLAGS += -Wall -Wextra -pedantic -Werror
BUILD_DIR ?= $(if $(strip $(CROSS_COMPILE)),build-arm,build)
TARGET := $(BUILD_DIR)/binary_calculator
SOURCES := src/main.c src/calculator.c src/adder.c src/adder_stub.c src/fpga_adder.c src/io.c
OBJECTS := $(SOURCES:src/%.c=$(BUILD_DIR)/%.o)
TEST_TARGET := $(BUILD_DIR)/test_calculator
TEST_SOURCES := tests/test_calculator.c src/calculator.c src/adder.c src/adder_stub.c
PROVIDER_TEST := $(BUILD_DIR)/test_providers
PROVIDER_SOURCES := tests/test_providers.c src/calculator.c src/adder.c src/adder_stub.c src/fpga_adder.c src/io.c
GHDL ?= ghdl
HDL_BUILD_DIR ?= build-hdl
HDL_SOURCES := hdl/binary_adder.vhd hdl/packed_adder.vhd hdl/tb_binary_adder.vhd
.PHONY: all sim explain board test clean debug sanitize hdl-test
all: $(TARGET)
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)
$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@
$(TEST_TARGET): $(TEST_SOURCES) $(wildcard include/*.h) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(TEST_SOURCES) $(LDLIBS) -o $@
$(PROVIDER_TEST): $(PROVIDER_SOURCES) $(wildcard include/*.h) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) $(PROVIDER_SOURCES) $(LDLIBS) -o $@
test: $(TEST_TARGET) $(PROVIDER_TEST) $(TARGET)
	./$(TEST_TARGET)
	./$(PROVIDER_TEST)
	sh tests/test_cli.sh ./$(TARGET)
sim: $(TARGET)
	./$(TARGET) --sim --a 2 --b 3
# Build only. Execute --board explicitly after the documented board checks.
# Rehearse the LED explanation and hold behavior without opening board I/O.
explain: $(TARGET)
	./$(TARGET) --sim --a 2 --b 3 --explain --verify-sum
	./$(TARGET) --sim --a 3 --b 3 --explain --verify-sum
	./$(TARGET) --sim --a 2 --b 3 --clear --explain --verify-sum
board: $(TARGET)
	@printf '%s\n' 'Built. After image/bridge/map checks on Linux HPS: sudo ./$(TARGET) --board --confirm-reference-map'
debug:
	$(MAKE) BUILD_DIR=build-debug CFLAGS='-std=c99 -O0 -g3 -Wall -Wextra -pedantic -Werror' test
sanitize:
	$(MAKE) BUILD_DIR=build-sanitize CFLAGS='-std=c99 -O1 -g -Wall -Wextra -pedantic -Werror -fno-omit-frame-pointer -fsanitize=address,undefined' test
hdl-test:
	@command -v "$(GHDL)" >/dev/null 2>&1 || { printf '%s\n' 'GHDL not found. Install a compatible simulator or set GHDL=/absolute/path/to/ghdl.' >&2; exit 1; }
	mkdir -p $(HDL_BUILD_DIR)
	cd "$(HDL_BUILD_DIR)" && "$(GHDL)" -a --std=08 $(foreach source,$(HDL_SOURCES),"$(abspath $(source))")
	cd "$(HDL_BUILD_DIR)" && "$(GHDL)" -e --std=08 tb_binary_adder
	cd "$(HDL_BUILD_DIR)" && "$(GHDL)" -r --std=08 tb_binary_adder --assert-level=error --vcd=binary_adder.vcd
clean:
	rm -rf build build-debug build-arm build-sanitize build-hdl
-include $(OBJECTS:.o=.d)
