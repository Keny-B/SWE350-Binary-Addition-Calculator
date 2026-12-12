/*
 * File: app_config.h
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Shared Release 3 constants for the Simple Binary Addition Calculator.
 * References: Milestone 1 proposal; DE10-Standard Computer System with ARM
 * Cortex-A9 (2020), sections 2.3, 2.5 and 2.10; see project README.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H
#include <stdint.h>
#define APP_VERSION "3.0.0"
#define APP_POLL_MS 20U
#define APP_SWITCH_MASK UINT16_C(0x000f)
#define APP_OPERAND_MASK UINT8_C(0x03)
#define APP_SUM_MASK UINT8_C(0x07)
#define APP_MAX_SUM (2U * APP_OPERAND_MASK)
#define APP_MAX_ITERATIONS 1000000000UL
#define APP_LED_MASK UINT16_C(0x03ff)
#define APP_SIM_DEFAULT_ITERATIONS 2UL
#endif
