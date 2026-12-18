/*
 * File: test_calculator.c
 * Author: Keny Beauzile
 * Course: SWE-350 Embedded Systems, Grand Canyon University
 * Instructor: Bill Hughes
 * Purpose: Exercise the Release 4 calculator using independent expected values
 *          and input sequences without accessing physical board registers.
 * References: Milestone 1 Simple Binary Addition Calculator proposal;
 *             calculator.h and adder_stub.h public interface contracts.
 * Limit: These are host tests. They do not establish physical-board behavior.
 */
#include "adder_stub.h"
#include "calculator.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned checks = 0U;
static unsigned scenarios = 0U;

#define CHECK(condition) do { \
    ++checks; \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/*
 * Verify the software adder response for every legal operand pair.
 * The explicit oracle table is independent of the implementation expression.
 */
static void test_all_stub_pairs(void)
{
    static const uint8_t expected[4][4] = {
        {0U, 1U, 2U, 3U}, {1U, 2U, 3U, 4U},
        {2U, 3U, 4U, 5U}, {3U, 4U, 5U, 6U}
    };
    uint8_t a;
    uint8_t b;

    // Check zero, intermediate sums, and carry preservation for all 16 pairs.
    for (a = 0U; a < 4U; ++a) {
        for (b = 0U; b < 4U; ++b) {
            uint8_t sum = 0xAAU;
            CHECK(fpga_adder_stub(a, b, &sum));
            CHECK(sum == expected[a][b]);
        }
    }
}

/*
 * Verify defensive handling of invalid adder arguments.
 * Rejected calls must preserve a caller-owned output value.
 */
static void test_stub_rejects_invalid_arguments(void)
{
    uint8_t sum = 0xAAU;

    // Invalid operands cannot be interpreted as a valid two-bit input.
    CHECK(!fpga_adder_stub(4U, 0U, &sum));
    CHECK(sum == 0xAAU);
    CHECK(!fpga_adder_stub(0U, 4U, &sum));
    CHECK(sum == 0xAAU);
    CHECK(!fpga_adder_stub(UINT8_MAX, UINT8_MAX, &sum));
    CHECK(sum == 0xAAU);
    CHECK(!fpga_adder_stub(0U, 0U, NULL));
}

/*
 * Verify every switch encoding through the stateful calculator interface.
 * Two equal samples represent the required 20 ms stability confirmation.
 */
static void test_all_calculator_pairs(void)
{
    static const uint8_t expected[16] = {
        0U, 1U, 2U, 3U, 1U, 2U, 3U, 4U,
        2U, 3U, 4U, 5U, 3U, 4U, 5U, 6U
    };
    uint16_t raw;

    // The table is indexed by the physical four-switch nibble.
    for (raw = 0U; raw < 16U; ++raw) {
        CalculatorState state;
        CalculatorOutput output;
        calculator_init(&state);
        CHECK(calculator_step(&state, raw, false, &output));
        CHECK(!output.stable);
        CHECK(output.leds == 0U);
        CHECK(calculator_step(&state, raw, false, &output));
        CHECK(output.stable);
        CHECK(output.a == (raw & 3U));
        CHECK(output.b == ((raw >> 2U) & 3U));
        CHECK(output.sum == expected[raw]);
        CHECK(output.leds == expected[raw]);
        CHECK(!output.cleared);
        CHECK((output.leds & 0xF8U) == 0U);
    }
}

/*
 * Verify that unused switch bits neither affect arithmetic nor restart
 * confirmation when the four operand switches remain unchanged.
 */
static void test_unused_switches_are_ignored(void)
{
    CalculatorState state;
    CalculatorOutput output;
    calculator_init(&state);

    // Upper switch changes must not prevent the maximum pair from settling.
    CHECK(calculator_step(&state, 0x03FFU, false, &output));
    CHECK(!output.stable);
    CHECK(calculator_step(&state, 0x000FU, false, &output));
    CHECK(output.stable);
    CHECK(output.a == 3U);
    CHECK(output.b == 3U);
    CHECK(output.sum == 6U);
    CHECK(output.leds == 6U);
    CHECK(calculator_step(&state, 0xFFFFU, false, &output));
    CHECK(output.leds == 6U);
}

/*
 * Verify that a single changed sample does not replace a stable display.
 * A second matching sample commits the changed operands.
 */
static void test_change_requires_confirmation(void)
{
    CalculatorState state;
    CalculatorOutput output;
    calculator_init(&state);

    // Establish 0 + 0, then change all four switches to the maximum pair.
    CHECK(calculator_step(&state, 0U, false, &output));
    CHECK(calculator_step(&state, 0U, false, &output));
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(output.stable);
    CHECK(output.leds == 0U);
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(output.leds == 6U);
}

/*
 * Verify that alternating switch values never masquerade as a stable pair.
 * A final repeated sample must then update the displayed value.
 */
static void test_bouncing_switch_sequence(void)
{
    static const uint16_t transitions[] = {0U, 15U, 8U, 4U, 8U, 4U};
    CalculatorState state;
    CalculatorOutput output;
    size_t index;
    calculator_init(&state);

    // Start with 1 + 1 = 2, then inject six different consecutive samples.
    CHECK(calculator_step(&state, 5U, false, &output));
    CHECK(calculator_step(&state, 5U, false, &output));
    CHECK(output.leds == 2U);
    for (index = 0U; index < sizeof transitions / sizeof transitions[0]; ++index) {
        CHECK(calculator_step(&state, transitions[index], false, &output));
        CHECK(output.leds == 2U);
    }
    CHECK(calculator_step(&state, 4U, false, &output));
    CHECK(output.leds == 1U);
}

/*
 * Verify immediate clear priority while a changed switch value is pending.
 * Stable inputs continue to be tracked while the clear button is held.
 */
static void test_clear_tracks_switches_and_release(void)
{
    CalculatorState state;
    CalculatorOutput output;
    calculator_init(&state);

    // Begin at six, clear immediately, settle at one, then release.
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(output.leds == 6U);
    CHECK(calculator_step(&state, 1U, true, &output));
    CHECK(output.cleared);
    CHECK(output.leds == 0U);
    CHECK(calculator_step(&state, 1U, true, &output));
    CHECK(output.sum == 1U);
    CHECK(output.leds == 0U);
    CHECK(calculator_step(&state, 1U, false, &output));
    CHECK(!output.cleared);
    CHECK(output.leds == 1U);
}

/*
 * Replay the demo with expected values from the switch and LED truth table.
 * One call represents one poll. A new nibble takes two polls to replace a sum.
 */
static void test_demo_sequence(void)
{
    static const struct {
        uint16_t switches;
        bool held;
        bool stable;
        uint8_t a, b, sum, leds;
    } trace[] = {
        // Establish zero, then enter two plus three and three plus three.
        { 0U, false, false, 0U, 0U, 0U, 0U},
        { 0U, false, true,  0U, 0U, 0U, 0U},
        {14U, false, true,  0U, 0U, 0U, 0U},
        {14U, false, true,  2U, 3U, 5U, 5U},
        {15U, false, true,  2U, 3U, 5U, 5U},
        {15U, false, true,  3U, 3U, 6U, 6U},
        // Hold clear, lower SW0, let five settle, then release the button.
        {15U, true,  true,  3U, 3U, 6U, 0U},
        {14U, true,  true,  3U, 3U, 6U, 0U},
        {14U, true,  true,  2U, 3U, 5U, 0U},
        {14U, false, true,  2U, 3U, 5U, 5U}
    };
    CalculatorState state;
    CalculatorOutput output;
    size_t i;
    calculator_init(&state);

    // Check the arithmetic and LED command independently on each poll.
    for (i = 0U; i < sizeof trace / sizeof trace[0]; ++i) {
        CHECK(calculator_step(&state, trace[i].switches, trace[i].held, &output));
        CHECK(output.stable == trace[i].stable);
        CHECK(output.cleared == trace[i].held);
        CHECK(output.a == trace[i].a);
        CHECK(output.b == trace[i].b);
        CHECK(output.sum == trace[i].sum);
        CHECK(output.leds == trace[i].leds);
    }
}

/*
 * Verify that starting with clear held never displays a nonzero value.
 * Releasing after stable input must restore the current result.
 */
static void test_startup_with_clear_held(void)
{
    CalculatorState state;
    CalculatorOutput output;
    calculator_init(&state);

    // Both unconfirmed and confirmed maximum inputs remain visually clear.
    CHECK(calculator_step(&state, 15U, true, &output));
    CHECK(output.leds == 0U);
    CHECK(output.cleared);
    CHECK(calculator_step(&state, 15U, true, &output));
    CHECK(output.stable);
    CHECK(output.sum == 6U);
    CHECK(output.leds == 0U);
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(output.leds == 6U);
}

/*
 * Verify the held-clear behavior at every operand combination.
 * Clear affects the LED presentation while preserving the current software sum.
 */
static void test_clear_for_all_pairs(void)
{
    static const uint8_t expected[16] = {
        0U, 1U, 2U, 3U, 1U, 2U, 3U, 4U,
        2U, 3U, 4U, 5U, 3U, 4U, 5U, 6U
    };
    uint16_t raw;

    // Every valid operand encoding must obey the same clear priority.
    for (raw = 0U; raw < 16U; ++raw) {
        CalculatorState state;
        CalculatorOutput output;
        calculator_init(&state);
        CHECK(calculator_step(&state, raw, true, &output));
        CHECK(calculator_step(&state, raw, true, &output));
        CHECK(output.sum == expected[raw]);
        CHECK(output.leds == 0U);
        CHECK(output.cleared);
        CHECK(calculator_step(&state, raw, false, &output));
        CHECK(output.leds == expected[raw]);
    }
}

/*
 * Verify that releasing clear does not bypass switch confirmation.
 * The previous stable result remains until the second changed sample.
 */
static void test_release_does_not_bypass_confirmation(void)
{
    CalculatorState state;
    CalculatorOutput output;
    calculator_init(&state);

    // A one-sample switch change coincident with release remains uncommitted.
    CHECK(calculator_step(&state, 5U, true, &output));
    CHECK(calculator_step(&state, 5U, true, &output));
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(output.leds == 2U);
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(output.leds == 6U);
}

/*
 * Verify that initialization discards prior candidate and stable inputs.
 * A reused object must obey the same two-sample startup rule.
 */
static void test_reinitialization(void)
{
    CalculatorState state;
    CalculatorOutput output;
    calculator_init(&state);
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(output.leds == 6U);

    // Reset the same object rather than relying on zeroed stack memory.
    calculator_init(&state);
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(!output.stable);
    CHECK(output.leds == 0U);
    CHECK(calculator_step(&state, 15U, false, &output));
    CHECK(output.leds == 6U);
}

/*
 * Verify null-pointer rejection at the public calculator boundary.
 * The initialization function accepts NULL as a harmless no-op.
 */
static void test_null_arguments(void)
{
    CalculatorState state;
    CalculatorOutput output;
    calculator_init(&state);

    // Public interfaces fail cleanly before dereferencing missing objects.
    calculator_init(NULL);
    CHECK(!calculator_step(NULL, 0U, false, &output));
    CHECK(!calculator_step(&state, 0U, false, NULL));
    CHECK(!calculator_step(NULL, 0U, false, NULL));
}

/*
 * Run one named scenario and print its completion for a readable test log.
 * Any failed check terminates the process before a PASS line is printed.
 */
static void run_scenario(const char *name, void (*test)(void))
{
    // Keep the names in the output aligned with the written test plan.
    test();
    ++scenarios;
    printf("PASS %s\n", name);
}

/*
 * Execute all host scenarios and report the actual completed check count.
 * Return EXIT_SUCCESS only when every expectation has been satisfied.
 */
int main(void)
{
    // These checks validate logic and contracts, not electrical connections.
    run_scenario("all 16 adder stub pairs", test_all_stub_pairs);
    run_scenario("invalid adder arguments", test_stub_rejects_invalid_arguments);
    run_scenario("all 16 calculator switch pairs", test_all_calculator_pairs);
    run_scenario("unused switch bits", test_unused_switches_are_ignored);
    run_scenario("two-sample confirmation", test_change_requires_confirmation);
    run_scenario("bouncing switch sequence", test_bouncing_switch_sequence);
    run_scenario("clear tracks changes and release", test_clear_tracks_switches_and_release);
    run_scenario("demo sequence with SW0 changing under clear", test_demo_sequence);
    run_scenario("startup with clear held", test_startup_with_clear_held);
    run_scenario("clear for all 16 pairs", test_clear_for_all_pairs);
    run_scenario("release preserves confirmation", test_release_does_not_bypass_confirmation);
    run_scenario("reinitialization", test_reinitialization);
    run_scenario("null calculator arguments", test_null_arguments);
    printf("PASS: %u scenarios, %u checks (host logic only)\n", scenarios, checks);
    return EXIT_SUCCESS;
}
