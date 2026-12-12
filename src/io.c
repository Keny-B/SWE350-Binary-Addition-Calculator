/*
 * File: io.c
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Heap-owned simulation data and Linux memory-mapped board I/O.
 * References: hardware_map.h; Linux open(2), mmap(2), munmap(2), sysconf(3).
 * Board preconditions: exclusive I/O ownership, matching configured FPGA image,
 * enabled lightweight bridge, correct HPS GPIO pin mux, /dev/mem permission.
 */
#include "io.h"
#include "app_config.h"
#include "hardware_map.h"
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#ifdef __linux__
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

typedef struct {
    uint16_t switches;
    uint8_t leds;
    bool clear_pressed;
} SimContext;
#ifdef __linux__
typedef struct {
    void *mapping;
    size_t length;
    volatile uint8_t *registers;
} RegisterWindow;
typedef struct {
    int fd;
    RegisterWindow fpga;
    RegisterWindow gpio;
    bool key_was_output;
} BoardContext;
/*
 * Function: register_read
 * Input: mapped register window and aligned byte offset. Output: 32-bit value.
 * Full compiler/CPU barriers order device accesses around the volatile read.
 */
static uint32_t register_read(const RegisterWindow *window, size_t offset)
{
    uint32_t value;
    // /dev/mem mapping attributes must support device access on the course image.
    __sync_synchronize();
    value = *(volatile uint32_t *)(window->registers + offset);
    __sync_synchronize();
    return value;
}
/*
 * Function: register_write
 * Inputs: mapped window, aligned offset and value. Output: ordered MMIO write.
 */
static void register_write(RegisterWindow *window, size_t offset, uint32_t value)
{
    // Order prior device accesses and this write before subsequent device accesses.
    __sync_synchronize();
    *(volatile uint32_t *)(window->registers + offset) = value;
    __sync_synchronize();
}
/*
 * Function: map_window
 * Inputs: open /dev/mem fd, physical base, empty result window.
 * Output: page-aligned mapping with the register base adjusted for page offset.
 * Return false on system-call failure and preserve its errno.
 */
static bool map_window(int fd, uint32_t physical, RegisterWindow *window)
{
    long page_size = sysconf(_SC_PAGESIZE);
    uint64_t aligned;
    size_t delta;
    // Physical register addresses may not match the host's page size.
    if (page_size <= 0) {
        errno = EINVAL;
        return false;
    }
    aligned = (uint64_t)physical - ((uint64_t)physical % (uint64_t)page_size);
    delta = (size_t)((uint64_t)physical - aligned);
    window->length = delta + HW_REGISTER_WINDOW;
    window->mapping = mmap(NULL, window->length, PROT_READ | PROT_WRITE,
                           MAP_SHARED, fd, (off_t)aligned);
    if (window->mapping == MAP_FAILED) {
        window->mapping = NULL;
        return false;
    }
    window->registers = (volatile uint8_t *)window->mapping + delta;
    return true;
}
/*
 * Function: board_release
 * Input: partially or fully initialized board context. Output: resources freed.
 * This helper never touches MMIO, so it is safe during partial initialization.
 */
static void board_release(BoardContext *board)
{
    // Reverse acquisition order without reading possibly unconfigured devices.
    if (board->gpio.mapping != NULL) {
        (void)munmap(board->gpio.mapping, board->gpio.length);
    }
    if (board->fpga.mapping != NULL) {
        (void)munmap(board->fpga.mapping, board->fpga.length);
    }
    if (board->fd >= 0) {
        (void)close(board->fd);
    }
    free(board);
}
#endif
/*
 * Function: io_open_sim
 * Inputs: empty Io object, operands 0..3, simulated clear button.
 * Output: allocated simulation context; false sets errno for invalid input/heap.
 */
bool io_open_sim(Io *io, uint8_t a, uint8_t b, bool clear_pressed)
{
    SimContext *sim;
    // Reject double opens to avoid losing an existing allocation.
    if (io == NULL || io->context != NULL || a > APP_OPERAND_MASK || b > APP_OPERAND_MASK) {
        errno = EINVAL;
        return false;
    }
    sim = calloc(1U, sizeof(*sim));
    if (sim == NULL) {
        return false;
    }
    sim->switches = (uint16_t)(a | (uint8_t)(b << 2U));
    sim->clear_pressed = clear_pressed;
    io->kind = IO_SIMULATION;
    io->context = sim;
    return true;
}
/*
 * Function: io_open_board
 * Input: empty Io object. Output: mapped device state, initialized LEDs/button.
 * No device register is touched until both mappings succeed. Partial failure
 * releases only acquired resources and preserves the original errno.
 */
bool io_open_board(Io *io)
{
    if (io == NULL || io->context != NULL) {
        errno = EINVAL;
        return false;
    }
#ifdef __linux__
    {
        BoardContext *board = calloc(1U, sizeof(*board));
        uint32_t direction;
        int saved_errno;
        if (board == NULL) {
            return false;
        }
        board->fd = open("/dev/mem", O_RDWR | O_SYNC);
        if (board->fd < 0 ||
            !map_window(board->fd, HW_LW_BRIDGE_BASE, &board->fpga) ||
            !map_window(board->fd, HW_GPIO1_BASE, &board->gpio)) {
            saved_errno = errno;
            board_release(board);
            errno = saved_errno;
            return false;
        }
        // Preserve all unrelated direction bits; HPS_KEY is GPIO1 bit25 input.
        direction = register_read(&board->gpio, HW_GPIO_DDR_OFFSET);
        board->key_was_output = (direction & HW_HPS_KEY_MASK) != 0U;
        if (board->key_was_output) {
            register_write(&board->gpio, HW_GPIO_DDR_OFFSET,
                           direction & ~HW_HPS_KEY_MASK);
        }
        register_write(&board->fpga, HW_LED_OFFSET, 0U);
        io->kind = IO_BOARD;
        io->context = board;
        return true;
    }
#else
    // A macOS/Windows host can build and test the simulation only.
    errno = ENOTSUP;
    return false;
#endif
}
/*
 * Function: io_read
 * Inputs: open I/O context and two output pointers.
 * Output: current switch mask and clear condition; false on invalid arguments.
 */
bool io_read(Io *io, uint16_t *switches, bool *clear_pressed)
{
    if (io == NULL || io->context == NULL || switches == NULL ||
        clear_pressed == NULL) {
        errno = EINVAL;
        return false;
    }
    if (io->kind == IO_SIMULATION) {
        const SimContext *sim = io->context;
        // Fixed simulated controls make host runs deterministic.
        *switches = sim->switches;
        *clear_pressed = sim->clear_pressed;
        return true;
    }
#ifdef __linux__
    {
        const BoardContext *board = io->context;
        *switches = (uint16_t)(register_read(&board->fpga, HW_SWITCH_OFFSET)
                              & APP_LED_MASK);
        *clear_pressed = (register_read(&board->gpio, HW_GPIO_EXT_OFFSET)
                          & HW_HPS_KEY_MASK) == 0U;
        return true;
    }
#else
    errno = ENOTSUP;
    return false;
#endif
}
/*
 * Function: io_write_leds
 * Input: open I/O context and result mask. Output: simulated or physical LEDs.
 * The full register write guarantees LEDR9..3 remain off in normal execution.
 */
bool io_write_leds(Io *io, uint8_t leds)
{
    if (io == NULL || io->context == NULL) {
        errno = EINVAL;
        return false;
    }
    // Restrict every caller to the three documented result LEDs.
    leds &= APP_SUM_MASK;
    if (io->kind == IO_SIMULATION) {
        SimContext *sim = io->context;
        sim->leds = leds;
        return true;
    }
#ifdef __linux__
    {
        BoardContext *board = io->context;
        register_write(&board->fpga, HW_LED_OFFSET, leds);
        return true;
    }
#else
    errno = ENOTSUP;
    return false;
#endif
}
/*
 * Function: io_close
 * Input: optional open I/O object. Output: LEDs cleared and resources released.
 * Normal shutdown only: never call from a signal handler; repeated close is safe.
 */
void io_close(Io *io)
{
    if (io == NULL || io->context == NULL) {
        return;
    }
    // Finish hardware access before unmapping or freeing the owning object.
    (void)io_write_leds(io, 0U);
    if (io->kind == IO_SIMULATION) {
        free(io->context);
    }
#ifdef __linux__
    else {
        BoardContext *board = io->context;
        // Restore only the bit changed at open, preserving other GPIO users.
        if (board->key_was_output) {
            uint32_t direction = register_read(&board->gpio, HW_GPIO_DDR_OFFSET);
            register_write(&board->gpio, HW_GPIO_DDR_OFFSET,
                           direction | HW_HPS_KEY_MASK);
        }
        board_release(board);
    }
#endif
    io->context = NULL;
}
/*
 * Function: io_fpga_read32
 * Inputs: open board Io, aligned custom offset, destination.
 * Output: ordered raw register value. No access on invalid local arguments.
 */
bool io_fpga_read32(void *context, uint32_t offset, uint32_t *value)
{
    Io *io = context;
    if (io == NULL || io->kind != IO_BOARD || io->context == NULL ||
        value == NULL || offset % sizeof(uint32_t) != 0U ||
        offset > HW_REGISTER_WINDOW - sizeof(uint32_t)) {
        errno = EINVAL;
        return false;
    }
#ifdef __linux__
    // The generated hardware map and loaded image remain external preconditions.
    *value = register_read(&((BoardContext *)io->context)->fpga, offset);
    return true;
#else
    errno = ENOTSUP;
    return false;
#endif
}
/*
 * Function: io_fpga_write32
 * Inputs: open board Io, aligned custom offset, word.
 * Output: ordered register write. Caller must have confirmed the generated map.
 */
bool io_fpga_write32(void *context, uint32_t offset, uint32_t value)
{
    Io *io = context;
    if (io == NULL || io->kind != IO_BOARD || io->context == NULL ||
        offset % sizeof(uint32_t) != 0U ||
        offset > HW_REGISTER_WINDOW - sizeof(uint32_t)) {
        errno = EINVAL;
        return false;
    }
#ifdef __linux__
    // Register callbacks use the same CPU/compiler barriers as normal board I/O.
    register_write(&((BoardContext *)io->context)->fpga, offset, value);
    return true;
#else
    (void)value;
    errno = ENOTSUP;
    return false;
#endif
}
