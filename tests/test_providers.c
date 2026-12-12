/*
 * File: test_providers.c
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Independent Release 3 provider, protocol, failure and config checks.
 * References: adder.h; fpga_adder.h; calculator.h; io.h.
 * Limit: All PIO accesses here use a fake register bank, never physical hardware.
 */
#include "adder.h"
#include "calculator.h"
#include "fpga_adder.h"
#include "hardware_map.h"
#include "io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;
static unsigned scenarios;
#define CHECK(condition) do { \
    ++checks; \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

typedef struct {
    uint32_t written_offset;
    uint32_t written_value;
    uint32_t read_offset;
    uint32_t response;
    unsigned writes;
    unsigned reads;
    bool fail_write;
    bool fail_read;
} FakePio;

/*
 * Record a fake bus write. The test oracle supplies response independently.
 * No arithmetic implementation is copied into this transport callback.
 */
static bool fake_write(void *context, uint32_t offset, uint32_t value)
{
    FakePio *pio = context;
    // Capture attempted traffic, including transport errors.
    ++pio->writes;
    pio->written_offset = offset;
    pio->written_value = value;
    return !pio->fail_write;
}
/*
 * Return an explicit fake response and ensure write precedes read.
 */
static bool fake_read(void *context, uint32_t offset, uint32_t *value)
{
    FakePio *pio = context;
    // A read without its preceding write would violate the packed PIO protocol.
    CHECK(pio->writes == pio->reads + 1U);
    ++pio->reads;
    pio->read_offset = offset;
    if (pio->fail_read) {
        return false;
    }
    *value = pio->response;
    return true;
}
/*
 * Construct a mock-only map. These offsets are test data, not board addresses.
 */
static FpgaAdderConfig fake_config(void)
{
    // No default custom address is defined by production configuration.
    FpgaAdderConfig config = {0x200U, 0x210U, HW_REGISTER_WINDOW, true};
    return config;
}
/*
 * Check every packed operand encoding and result with an independent table.
 */
static void test_all_pio_pairs(void)
{
    static const uint8_t sums[16] = {
        0U, 1U, 2U, 3U, 1U, 2U, 3U, 4U,
        2U, 3U, 4U, 5U, 3U, 4U, 5U, 6U
    };
    FpgaAdderConfig config = fake_config();
    FakePio pio = {0U, 0U, 0U, 0U, 0U, 0U, false, false};
    FpgaAdder adder;
    AdderProvider provider = {fpga_adder_compute, &adder, true};
    unsigned packed;
    CHECK(fpga_adder_init(&adder, &config, fake_read, fake_write, &pio));
    for (packed = 0U; packed < 16U; ++packed) {
        uint8_t sum = UINT8_MAX;
        pio.response = sums[packed];
        CHECK(adder_calculate(&provider, packed & 3U, packed >> 2U, &sum));
        CHECK(sum == sums[packed]);
        CHECK(pio.written_value == packed);
        CHECK(pio.written_offset == config.operand_offset);
        CHECK(pio.read_offset == config.result_offset);
    }
    CHECK(pio.writes == 16U && pio.reads == 16U);
}
/*
 * Reject malformed, overlapping and unconfirmed generated maps before I/O.
 */
static void test_map_validation(void)
{
    static const uint32_t bad_offsets[] = {0U, 4U, 12U, 0x40U, 0x44U,
                                          0x4cU, 0x101U, 4096U, UINT32_MAX,
                                          0x20U, 0x30U, 0x50U, 0x60U, 0x100U,
                                          0x108U, 0x204U, 0x208U, 0x20cU, 4092U};
    FpgaAdderConfig config = fake_config();
    size_t index;
    CHECK(fpga_adder_config_valid(&config));
    CHECK(!fpga_adder_config_valid(NULL));
    config.generated_map_confirmed = false;
    CHECK(!fpga_adder_config_valid(&config));
    for (index = 0U; index < sizeof(bad_offsets) / sizeof(bad_offsets[0]); ++index) {
        config = fake_config();
        config.operand_offset = bad_offsets[index];
        CHECK(!fpga_adder_config_valid(&config));
        config = fake_config();
        config.result_offset = bad_offsets[index];
        CHECK(!fpga_adder_config_valid(&config));
    }
    config = fake_config();
    config.result_offset = config.operand_offset;
    CHECK(!fpga_adder_config_valid(&config));
    config = fake_config();
    config.window_size = 0U;
    CHECK(!fpga_adder_config_valid(&config));
    config.window_size = 4097U;
    CHECK(!fpga_adder_config_valid(&config));
    config = fake_config();
    config.result_offset = HW_REGISTER_WINDOW - HW_PIO_SPAN;
    config.window_size = HW_REGISTER_WINDOW - 1U;
    CHECK(!fpga_adder_config_valid(&config));
    config.window_size = HW_REGISTER_WINDOW;
    CHECK(fpga_adder_config_valid(&config));
}
/*
 * Reject invalid binding while preserving the prior configured transport.
 */
static void test_binding_arguments(void)
{
    FpgaAdderConfig config = fake_config();
    FakePio pio = {0U, 0U, 0U, 0U, 0U, 0U, false, false};
    FpgaAdder adder;
    FpgaAdder before;
    CHECK(fpga_adder_init(&adder, &config, fake_read, fake_write, &pio));
    memcpy(&before, &adder, sizeof(before));
    CHECK(!fpga_adder_init(NULL, &config, fake_read, fake_write, &pio));
    CHECK(!fpga_adder_init(&adder, NULL, fake_read, fake_write, &pio));
    CHECK(!fpga_adder_init(&adder, &config, NULL, fake_write, &pio));
    CHECK(!fpga_adder_init(&adder, &config, fake_read, NULL, &pio));
    CHECK(!fpga_adder_init(&adder, &config, fake_read, fake_write, NULL));
    CHECK(memcmp(&before, &adder, sizeof(adder)) == 0);
    CHECK(pio.reads == 0U && pio.writes == 0U);
}
/*
 * Observe fail-closed read/write handling and preserve output on every failure.
 */
static void test_transport_failures(void)
{
    FpgaAdderConfig config = fake_config();
    FakePio pio = {0U, 0U, 0U, 0U, 0U, 0U, false, false};
    FpgaAdder adder;
    uint8_t sum = 0xa5U;
    CHECK(fpga_adder_init(&adder, &config, fake_read, fake_write, &pio));
    pio.fail_write = true;
    CHECK(!fpga_adder_compute(&adder, 1U, 2U, &sum));
    CHECK(sum == 0xa5U && pio.reads == 0U && pio.writes == 1U);
    pio = (FakePio){0U, 0U, 0U, 0U, 0U, 0U, false, false};
    pio.fail_read = true;
    CHECK(!fpga_adder_compute(&adder, 1U, 2U, &sum));
    CHECK(sum == 0xa5U && pio.reads == 1U && pio.writes == 1U);
    pio = (FakePio){0U, 0U, 0U, 0U, 0U, 0U, false, false};
    CHECK(!fpga_adder_compute(NULL, 1U, 2U, &sum));
    CHECK(!fpga_adder_compute(&adder, 4U, 0U, &sum));
    CHECK(!fpga_adder_compute(&adder, 0U, 4U, &sum));
    CHECK(!fpga_adder_compute(&adder, 0U, 0U, NULL));
    CHECK(sum == 0xa5U && pio.reads == 0U && pio.writes == 0U);
}
/*
 * Detect impossible/high-bit responses and an optional in-range wrong result.
 */
static void test_response_validation(void)
{
    static const uint32_t invalid[] = {7U, 8U, 0x105U, UINT32_MAX};
    FpgaAdderConfig config = fake_config();
    FakePio pio = {0U, 0U, 0U, 0U, 0U, 0U, false, false};
    FpgaAdder adder;
    AdderProvider provider = {fpga_adder_compute, &adder, true};
    uint8_t sum = 0xa5U;
    size_t index;
    CHECK(fpga_adder_init(&adder, &config, fake_read, fake_write, &pio));
    for (index = 0U; index < sizeof(invalid) / sizeof(invalid[0]); ++index) {
        pio.response = invalid[index];
        CHECK(!adder_calculate(&provider, 2U, 3U, &sum));
        CHECK(sum == 0xa5U);
    }
    pio.response = 5U;
    CHECK(!adder_calculate(&provider, 3U, 3U, &sum));
    CHECK(sum == 0xa5U);
    provider.verify_result = false;
    CHECK(adder_calculate(&provider, 3U, 3U, &sum));
    CHECK(sum == 5U);
}
/*
 * Reject missing providers/arguments without invoking a transport callback.
 */
static void test_provider_arguments(void)
{
    AdderProvider provider = adder_stub_provider(true);
    AdderProvider invalid = {NULL, NULL, false};
    uint8_t sum = 0xa5U;
    CHECK(!adder_calculate(NULL, 0U, 0U, &sum));
    CHECK(!adder_calculate(&invalid, 0U, 0U, &sum));
    CHECK(!adder_calculate(&provider, 4U, 0U, &sum));
    CHECK(!adder_calculate(&provider, 0U, 4U, &sum));
    CHECK(!adder_calculate(&provider, 0U, 0U, NULL));
    CHECK(sum == 0xa5U);
    CHECK(adder_calculate(&provider, 3U, 3U, &sum));
    CHECK(sum == 6U);
}
/*
 * A failed arithmetic sample must not commit debounce state or display output.
 */
static void test_calculator_failure_transaction(void)
{
    FpgaAdderConfig config = fake_config();
    FakePio pio = {0U, 0U, 0U, 0U, 0U, 0U, false, false};
    FpgaAdder adder;
    AdderProvider provider = {fpga_adder_compute, &adder, true};
    CalculatorState state;
    CalculatorState before;
    CalculatorOutput output = {0U, 0U, 0U, 0U, false, false};
    CalculatorOutput previous;
    CHECK(fpga_adder_init(&adder, &config, fake_read, fake_write, &pio));
    CHECK(calculator_init_with_provider(&state, &provider));
    CHECK(calculator_step(&state, 14U, false, &output));
    memcpy(&before, &state, sizeof(before));
    memcpy(&previous, &output, sizeof(previous));
    pio.fail_write = true;
    CHECK(!calculator_step(&state, 14U, false, &output));
    CHECK(memcmp(&before, &state, sizeof(state)) == 0);
    CHECK(memcmp(&previous, &output, sizeof(output)) == 0);
    pio = (FakePio){0U, 0U, 0U, 0U, 0U, 0U, false, false};
    pio.response = 5U;
    CHECK(calculator_step(&state, 14U, false, &output));
    CHECK(output.a == 2U && output.b == 3U && output.leds == 5U);
    CHECK(calculator_step(&state, 14U, true, &output));
    CHECK(output.sum == 5U && output.leds == 0U && output.cleared);
    memcpy(&before, &state, sizeof(before));
    CHECK(!calculator_init_with_provider(&state, NULL));
    CHECK(memcmp(&before, &state, sizeof(state)) == 0);
    CHECK(calculator_init_with_provider(&state, &state.provider));
    CHECK(state.provider.compute == fpga_adder_compute && state.provider.context == &adder);
    CHECK(!state.stable_valid && !state.candidate_valid);
}
/*
 * Reject custom-PIO calls on an unopened context or simulation backend.
 */
static void test_io_guards(void)
{
    Io io = {IO_SIMULATION, NULL};
    uint32_t value = 0xa5a5U;
    CHECK(!io_fpga_read32(NULL, 0x100U, &value));
    CHECK(!io_fpga_write32(&io, 0x100U, 0U));
    CHECK(io_open_sim(&io, 2U, 3U, false));
    CHECK(!io_fpga_read32(&io, 0x100U, &value));
    CHECK(!io_fpga_write32(&io, 0x100U, 0U));
    CHECK(value == 0xa5a5U);
    io_close(&io);
}
/*
 * Run a named host scenario; a failed expectation exits before PASS is printed.
 */
static void run(const char *name, void (*test)(void))
{
    // Counts describe assertions actually evaluated in this process.
    test();
    ++scenarios;
    printf("PASS %s\n", name);
}
/*
 * Execute Release 3 tests. Mock protocol success is not physical-board proof.
 */
int main(void)
{
    // Use separate output from the preserved Release 1 regression suite.
    run("all 16 mocked packed-PIO operand pairs", test_all_pio_pairs);
    run("generated map validation", test_map_validation);
    run("transport binding arguments", test_binding_arguments);
    run("transport errors preserve output", test_transport_failures);
    run("invalid results and oracle mismatch", test_response_validation);
    run("provider arguments and software oracle", test_provider_arguments);
    run("calculator failure transaction and clear", test_calculator_failure_transaction);
    run("custom PIO rejects non-board contexts", test_io_guards);
    printf("PASS: %u provider scenarios, %u checks (mocked I/O only)\n", scenarios, checks);
    return EXIT_SUCCESS;
}
