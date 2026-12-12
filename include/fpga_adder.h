/*
 * File: fpga_adder.h
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Explicitly configured future Avalon PIO adder transport contract.
 * References: hdl/packed_adder.vhd; generated course Platform Designer map.
 * No default custom offsets exist; this interface does not program the FPGA.
 */
#ifndef FPGA_ADDER_H
#define FPGA_ADDER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef bool (*FpgaRead32)(void *context, uint32_t offset, uint32_t *value);
typedef bool (*FpgaWrite32)(void *context, uint32_t offset, uint32_t value);
typedef struct {
    uint32_t operand_offset;
    uint32_t result_offset;
    size_t window_size;
    bool generated_map_confirmed;
} FpgaAdderConfig;
typedef struct {
    FpgaAdderConfig config;
    FpgaRead32 read32;
    FpgaWrite32 write32;
    void *context;
} FpgaAdder;
/*
 * Accept distinct, complete 16-byte PIO slots outside the reference
 * peripheral blocks in this window. Confirmation means the caller checked the entire
 * generated hardware map and loaded bitstream; it is not automatic detection.
 */
bool fpga_adder_config_valid(const FpgaAdderConfig *config);
/* Bind explicit offsets and transport; preserve *adder on invalid arguments. */
bool fpga_adder_init(FpgaAdder *adder, const FpgaAdderConfig *config,
                     FpgaRead32 read32, FpgaWrite32 write32, void *context);
/*
 * Provider callback: write (B << 2) | A, then read the unmasked three-bit sum.
 * Reject invalid operands, callback errors, high bits and impossible result 7.
 * Context must be a valid initialized FpgaAdder; output changes only on success.
 */
bool fpga_adder_compute(void *context, uint8_t a, uint8_t b, uint8_t *sum);
#endif
