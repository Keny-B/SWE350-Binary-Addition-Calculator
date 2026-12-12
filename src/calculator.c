/*
 * File: calculator.c
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Stable switch sampling, operand decoding, and clear priority.
 * References: Milestone 1 requirements FR1-FR5; adder.h provider contract.
 */
#include "calculator.h"
#include "adder.h"
#include "app_config.h"
#include <stddef.h>
/*
 * Function: calculator_init
 * Input: optional state pointer. Output: reset state and explicit stub provider.
 * Side effects: changes only the supplied struct; NULL is accepted.
 */
void calculator_init(CalculatorState *state)
{
    // Require two samples after startup rather than accepting unknown state.
    if (state != NULL) {
        AdderProvider provider = adder_stub_provider(false);
        (void)calculator_init_with_provider(state, &provider);
    }
}
/*
 * Function: calculator_init_with_provider
 * Inputs: state and provider. Output: reset state using the selected provider.
 */
bool calculator_init_with_provider(CalculatorState *state,
                                   const AdderProvider *provider)
{
    AdderProvider selected;
    // Copy the provider value; the caller retains ownership of its context.
    if (state == NULL || provider == NULL || provider->compute == NULL) {
        return false;
    }
    selected = *provider;
    *state = (CalculatorState){0U, 0U, false, false, selected};
    return true;
}
/*
 * Function: calculator_step
 * Inputs: state, sampled switches, current held-clear condition, output.
 * Output: accepted operands, provider sum and LED mask; false preserves state.
 * Algorithm: retain a candidate; accept two matching samples; decode accepted
 * data; call the selected provider; apply held-clear with highest priority.
 */
bool calculator_step(CalculatorState *state, uint16_t raw_switches,
                     bool clear_pressed, CalculatorOutput *output)
{
    uint8_t raw;
    CalculatorState candidate;
    CalculatorOutput next = {0U, 0U, 0U, 0U, false, false};
    // Validate pointers before changing any persistent or caller-owned data.
    if (state == NULL || output == NULL) {
        return false;
    }
    candidate = *state;
    raw = (uint8_t)(raw_switches & APP_SWITCH_MASK);
    // Ignore unused switches and require two consecutive equal samples.
    if (candidate.candidate_valid && candidate.candidate_raw == raw) {
        candidate.stable_raw = raw;
        candidate.stable_valid = true;
    } else {
        candidate.candidate_raw = raw;
        candidate.candidate_valid = true;
    }
    next.stable = candidate.stable_valid;
    next.cleared = clear_pressed;
    if (candidate.stable_valid) {
        next.a = candidate.stable_raw & APP_OPERAND_MASK;
        next.b = (uint8_t)((candidate.stable_raw >> 2U) & APP_OPERAND_MASK);
        // Release 3 injects the provider and validates its response before commit.
        if (!adder_calculate(&candidate.provider, next.a, next.b, &next.sum)) {
            return false;
        }
    }
    // Clear stays active while held; accepted operands continue updating.
    next.leds = clear_pressed ? 0U : (uint8_t)(next.sum & APP_SUM_MASK);
    *state = candidate;
    *output = next;
    return true;
}
