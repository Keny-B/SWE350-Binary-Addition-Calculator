/*
 * File: adder_stub.c
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Add two unsigned operands in C using the same interface as the FPGA adder.
 * References: Milestone 1 proposal, development and verification plan.
 * This function does not communicate with an FPGA arithmetic circuit.
 */
#include "adder_stub.h"
#include "app_config.h"
#include <stddef.h>
/*
 * Function: fpga_adder_stub
 * Inputs: two 2-bit operands and a writable result pointer.
 * Output: true and a 3-bit sum, or false with no output change.
 * Pseudocode for this stub: reject invalid input; add A and B in software;
 * store the 3-bit result; return success.
 * Future implementation pseudocode: pack A in bits1:0 and B in bits3:2;
 * write generated operand PIO; enforce MMIO ordering; read generated result
 * PIO; validate the 3-bit response; return the real FPGA result or an error.
 * The future PIO offsets must come from the generated Platform Designer map.
 */
bool fpga_adder_stub(uint8_t a, uint8_t b, uint8_t *sum)
{
    // Reject bad requests before touching the caller's memory.
    if (sum == NULL || a > APP_OPERAND_MASK || b > APP_OPERAND_MASK) {
        return false;
    }
    // Both operands fit in two bits. The sum fits in three bits, including carry.
    *sum = (uint8_t)(a + b);
    return true;
}
