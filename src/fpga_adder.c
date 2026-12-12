/*
 * File: fpga_adder.c
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Optional packed-operand MMIO transport with no guessed addresses.
 * References: fpga_adder.h; hardware_map.h; hdl/packed_adder.vhd.
 * Physical integration requires a separately generated, verified FPGA system.
 */
#include "fpga_adder.h"
#include "app_config.h"
#include "hardware_map.h"
#include <errno.h>
/*
 * Function: offset_valid
 * Inputs: offset and window size. Output: safe local word position only.
 * This check cannot establish that the physical device at an offset is valid.
 */
static bool offset_valid(uint32_t offset, size_t window_size)
{
    // The two 8-byte PS/2 ports together occupy one slot. A word in the
    // middle of a PIO can be its direction or interrupt register, not data.
    if (window_size < HW_PIO_SPAN || offset % HW_PIO_SPAN != 0U ||
        (size_t)offset > window_size - HW_PIO_SPAN) {
        return false;
    }
    switch (offset) {
    case HW_LED_OFFSET:
    case HW_HEX_LO_OFFSET:
    case HW_HEX_HI_OFFSET:
    case HW_SWITCH_OFFSET:
    case HW_KEYS_OFFSET:
    case HW_JP1_OFFSET:
    case HW_PS2_PAIR_OFFSET:
        return false;
    default:
        return true;
    }
}
/*
 * Function: fpga_adder_config_valid
 * Input: proposed generated map. Output: true only with all local safeguards.
 */
bool fpga_adder_config_valid(const FpgaAdderConfig *config)
{
    // Demand an affirmative map check and two distinct 16-byte PIO bases.
    return config != NULL && config->generated_map_confirmed &&
           config->window_size <= HW_REGISTER_WINDOW &&
           offset_valid(config->operand_offset, config->window_size) &&
           offset_valid(config->result_offset, config->window_size) &&
           config->operand_offset != config->result_offset;
}
/*
 * Function: fpga_adder_init
 * Inputs: destination, verified config, ordered I/O callbacks and context.
 * Output: initialized non-owning transport; no hardware access during binding.
 */
bool fpga_adder_init(FpgaAdder *adder, const FpgaAdderConfig *config,
                     FpgaRead32 read32, FpgaWrite32 write32, void *context)
{
    if (adder == NULL || !fpga_adder_config_valid(config) ||
        read32 == NULL || write32 == NULL || context == NULL) {
        errno = EINVAL;
        return false;
    }
    // Context lifetime belongs to the application, which closes I/O last.
    *adder = (FpgaAdder){*config, read32, write32, context};
    return true;
}
/*
 * Function: fpga_adder_compute
 * Inputs: initialized transport, operands, output. Output: actual PIO response.
 * Pseudocode: validate; pack/write operands; ordered read; validate/store sum.
 */
bool fpga_adder_compute(void *context, uint8_t a, uint8_t b, uint8_t *sum)
{
    FpgaAdder *adder = context;
    uint32_t result;
    if (adder == NULL || !fpga_adder_config_valid(&adder->config) ||
        adder->read32 == NULL || adder->write32 == NULL ||
        adder->context == NULL || sum == NULL ||
        a > APP_OPERAND_MASK || b > APP_OPERAND_MASK) {
        errno = EINVAL;
        return false;
    }
    // The device system must provide combinational sum visibility before read.
    if (!adder->write32(adder->context, adder->config.operand_offset,
                        (uint32_t)a | ((uint32_t)b << 2U)) ||
        !adder->read32(adder->context, adder->config.result_offset, &result)) {
        errno = EIO;
        return false;
    }
    if (result > APP_MAX_SUM) {
        errno = EIO;
        return false;
    }
    *sum = (uint8_t)result;
    return true;
}
