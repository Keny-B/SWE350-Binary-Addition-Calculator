/*
 * File: adder.h
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Replaceable arithmetic provider with defensive result validation.
 * References: Milestone 1 FR1-FR5; Release 2 application logic design.
 */
#ifndef ADDER_H
#define ADDER_H
#include <stdbool.h>
#include <stdint.h>
typedef bool (*AdderCompute)(void *context, uint8_t a, uint8_t b, uint8_t *sum);
typedef struct {
    AdderCompute compute;
    void *context;
    bool verify_result;
} AdderProvider;
/* Return the explicitly fake future-FPGA provider; no device access occurs. */
AdderProvider adder_stub_provider(bool verify_result);
/*
 * Validate operands/provider, call it, and accept only results 0..6. Optional
 * verification compares its result with a software oracle. Preserve *sum on
 * every failure. The provider and its context must outlive calculator use.
 */
bool adder_calculate(const AdderProvider *provider, uint8_t a, uint8_t b,
                     uint8_t *sum);
#endif
