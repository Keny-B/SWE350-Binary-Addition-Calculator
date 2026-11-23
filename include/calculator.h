/*
 * File: calculator.h
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Public polling-state and display contracts independent of hardware.
 * References: Milestone 1 calculator requirements FR1-FR5; app_config.h.
 */
#ifndef CALCULATOR_H
#define CALCULATOR_H
#include <stdbool.h>
#include <stdint.h>
#include "adder.h"
typedef struct {
    uint8_t candidate_raw;
    uint8_t stable_raw;
    bool candidate_valid;
    bool stable_valid;
    AdderProvider provider;
} CalculatorState;
typedef struct {
    uint8_t a;
    uint8_t b;
    uint8_t sum;
    uint8_t leds;
    bool stable;
    bool cleared;
} CalculatorOutput;
/* Reset state with the documented software stub; NULL is a harmless no-op. */
void calculator_init(CalculatorState *state);
/* Reset state with a copied provider; false preserves state on invalid input. */
bool calculator_init_with_provider(CalculatorState *state,
                                   const AdderProvider *provider);
/*
 * Process one sample; call every APP_POLL_MS. Two equal adjacent masked samples
 * establish a stable value. Previous accepted data is retained during changes.
 * Clear affects LEDs immediately and sampling continues while it is held.
 * Return false for invalid arguments/provider failure; preserve state/output.
 */
bool calculator_step(CalculatorState *state, uint16_t raw_switches,
                     bool clear_pressed, CalculatorOutput *output);
#endif
