/*
 * File: adder_stub.h
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Public contract for the explicitly simulated future FPGA adder.
 * References: Milestone 1 development plan; milestone 2 permitted future stubs.
 */
#ifndef ADDER_STUB_H
#define ADDER_STUB_H
#include <stdbool.h>
#include <stdint.h>
/*
 * Return a fake future-circuit result for operands 0..3 through sum.
 * Return false for invalid operands or NULL sum without changing *sum.
 */
bool fpga_adder_stub(uint8_t a, uint8_t b, uint8_t *sum);
#endif
