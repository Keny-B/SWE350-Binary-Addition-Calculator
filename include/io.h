/*
 * File: io.h
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Public simulation and Linux board I/O interface.
 * References: hardware_map.h and the DE10-Standard Computer ARM manual.
 */
#ifndef IO_H
#define IO_H
#include <stdbool.h>
#include <stdint.h>
typedef enum { IO_SIMULATION, IO_BOARD } IoKind;
typedef struct { IoKind kind; void *context; } Io;
/* Open allocated simulation state; io must point to a zero-initialized struct. */
bool io_open_sim(Io *io, uint8_t a, uint8_t b, bool clear_pressed);
/* Map /dev/mem and configure the HPS user button as input; errno on failure. */
bool io_open_board(Io *io);
/* Obtain the current 10-bit switch value and active-low clear-button state. */
bool io_read(Io *io, uint16_t *switches, bool *clear_pressed);
/* Write only the low three result bits; force every other red LED off. */
bool io_write_leds(Io *io, uint8_t leds);
/*
 * Ordered custom-PIO callbacks for the configured adder transport. Context is
 * an open board Io*. Validate local word bounds; never infer physical validity.
 */
bool io_fpga_read32(void *context, uint32_t offset, uint32_t *value);
bool io_fpga_write32(void *context, uint32_t offset, uint32_t value);
/* Clear LEDs, release mappings and allocation; NULL and repeated close are safe. */
void io_close(Io *io);
#endif
