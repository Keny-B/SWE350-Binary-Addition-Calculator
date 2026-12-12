/*
 * File: hardware_map.h
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Reference-design physical addresses, separate from application logic.
 * References: Intel FPGA University Program, DE10-Standard Computer System
 * with ARM Cortex-A9 (May 2020), sections 2.3, 2.5, 2.10.
 * https://fpgacademy.org/Downloads/DE10-Standard_Computer_ARM.pdf
 * These addresses require that exact compatible FPGA system and enabled bridges.
 * Replace them using the generated system map if the FPGA system is changed.
 */
#ifndef HARDWARE_MAP_H
#define HARDWARE_MAP_H
#include <stdint.h>
#define HW_LW_BRIDGE_BASE UINT32_C(0xff200000)
#define HW_LED_OFFSET UINT32_C(0x00)
#define HW_SWITCH_OFFSET UINT32_C(0x40)
#define HW_GPIO1_BASE UINT32_C(0xff709000)
#define HW_GPIO_DDR_OFFSET UINT32_C(0x04)
#define HW_GPIO_EXT_OFFSET UINT32_C(0x50)
#define HW_HPS_KEY_MASK UINT32_C(0x02000000)
#define HW_REGISTER_WINDOW 4096U
// Section 7 of the DE10-Standard Computer manual. Each reserved slot is 16 B.
#define HW_PIO_SPAN 16U
#define HW_HEX_LO_OFFSET UINT32_C(0x20)
#define HW_HEX_HI_OFFSET UINT32_C(0x30)
#define HW_KEYS_OFFSET UINT32_C(0x50)
#define HW_JP1_OFFSET UINT32_C(0x60)
#define HW_PS2_PAIR_OFFSET UINT32_C(0x100)
#endif
