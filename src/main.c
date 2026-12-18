/*
 * File: main.c
 * Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
 * Purpose: Command-line setup, timed polling, terminal diagnostics and cleanup.
 * References: calculator.h; io.h; POSIX sigaction(2), nanosleep(2), strtoul(3).
 * Release 4 defaults to FPGA_ADDER_STUB; optional PIO requires explicit maps.
 */
#include "app_config.h"
#include "calculator.h"
#include "io.h"
#include "adder.h"
#include "fpga_adder.h"
#include "hardware_map.h"
#include <errno.h>
#include <signal.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    bool board;
    bool clear_pressed;
    bool simulation_argument;
    bool a_set;
    bool b_set;
    bool iterations_set;
    bool fpga_provider;
    bool provider_set;
    bool verify_sum;
    bool explain;
    bool check_config;
    bool reference_map_confirmed;
    bool operand_offset_set;
    bool result_offset_set;
    FpgaAdderConfig adder_config;
    uint8_t a;
    uint8_t b;
    unsigned long iterations;
} Options;
static volatile sig_atomic_t stop_requested = 0;
/*
 * Function: request_stop
 * Input: interrupt, termination, hangup or broken-pipe signal. Output: signal-safe stop flag only.
 * The polling loop performs all I/O cleanup outside the signal handler.
 */
static void request_stop(int signal_number)
{
    // No stdio, allocation, MMIO, or resource cleanup is signal-safe here.
    (void)signal_number;
    stop_requested = 1;
}
/*
 * Function: print_usage
 * Input: executable name. Output: usage text describing both explicit modes.
 */
static void print_usage(const char *program)
{
    // Keep the simulation and physical-board prerequisites visible.
    printf("Usage: %s [--sim] [--a 0..3] [--b 0..3] [--clear] "
           "[--iterations N] [--explain]\n", program);
    printf("       %s --board --confirm-reference-map [--iterations N] [--explain]\n", program);
    puts("Default: simulation, A=0, B=0, clear released, two samples.");
    puts("Simulation N must be positive; board N=0 polls until Ctrl+C.");
    puts("--board requires Linux ARM HPS, the compatible configured FPGA image,");
    puts("enabled bridges, exclusive I/O ownership and /dev/mem permission.");
    puts("Default --provider stub adds in C using the ARM processor in board mode.");
    puts("--explain shows the accepted equation and LED weights from left to right.");
    puts("--verify-sum checks any provider against a software arithmetic oracle.");
    puts("Optional --provider fpga requires --board, --confirm-adder-map,");
    puts("--operand-offset N and --result-offset N from the generated PIO map.");
    puts("Use distinct 16-byte PIO bases outside all reference devices.");
    puts("Offsets accept decimal or 0x hexadecimal. No offsets are assumed.");
    puts("Specify each operand and iteration count at most once.");
    puts("Map confirmations assert external checks; they do not configure hardware.");
    puts("--check-config validates option syntax/local bounds and exits without I/O.");
    puts("--version prints the release; --help prints this message.");
}
/*
 * Function: parse_number
 * Inputs: decimal string, inclusive upper limit, writable destination.
 * Output: true and parsed value; false for signs, spaces, overflow or junk.
 */
static bool parse_number(const char *text, unsigned long maximum,
                         unsigned long *value)
{
    char *end = NULL;
    unsigned long parsed;
    // Require a decimal digit first so negative values cannot wrap unsigned.
    if (text == NULL || text[0] < '0' || text[0] > '9') {
        return false;
    }
    errno = 0;
    parsed = strtoul(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || parsed > maximum) {
        return false;
    }
    *value = parsed;
    return true;
}
/*
 * Function: parse_offset
 * Input: unsigned decimal or 0x-prefixed hexadecimal string. Output: byte offset.
 * Reject signs, whitespace, overflow, empty prefixes and trailing characters.
 */
static bool parse_offset(const char *text, uint32_t *offset)
{
    char *end = NULL;
    unsigned long value;
    int base = 10;
    if (text == NULL || offset == NULL || text[0] < '0' || text[0] > '9') {
        return false;
    }
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        const char *digits = text + 2;
        base = 16;
        if (!((digits[0] >= '0' && digits[0] <= '9') ||
              (digits[0] >= 'a' && digits[0] <= 'f') ||
              (digits[0] >= 'A' && digits[0] <= 'F'))) {
            return false;
        }
    }
    // Decimal remains decimal even if the first digit is zero.
    errno = 0;
    value = strtoul(text, &end, base);
    if (errno == ERANGE || end == text || *end != '\0') {
        return false;
    }
#if ULONG_MAX > UINT32_MAX
    // On 32-bit ARM, strtoul already reports overflow via ERANGE.
    if (value > UINT32_MAX) {
        return false;
    }
#endif
    *offset = (uint32_t)value;
    return true;
}
/*
 * Function: parse_options
 * Inputs: command-line arguments and zeroed options destination.
 * Output: 0 to run, 1 after help/version, -1 for invalid options.
 */
static int parse_options(int argc, char **argv, Options *options)
{
    int index;
    bool mode_set = false;
    // Parse before opening any resources, including the board device.
    for (index = 1; index < argc; ++index) {
        const char *argument = argv[index];
        unsigned long value;
        if (strcmp(argument, "--help") == 0) {
            print_usage(argv[0]);
            return 1;
        }
        if (strcmp(argument, "--version") == 0) {
            puts("Simple Binary Addition Calculator " APP_VERSION);
            return 1;
        }
        if (strcmp(argument, "--sim") == 0 || strcmp(argument, "--board") == 0) {
            if (mode_set) {
                fputs("Choose one execution mode.\n", stderr);
                return -1;
            }
            options->board = strcmp(argument, "--board") == 0;
            mode_set = true;
        } else if (strcmp(argument, "--provider") == 0) {
            if (options->provider_set || ++index >= argc ||
                (strcmp(argv[index], "stub") != 0 && strcmp(argv[index], "fpga") != 0)) {
                fputs("Choose --provider stub or --provider fpga once.\n", stderr);
                return -1;
            }
            options->provider_set = true;
            options->fpga_provider = strcmp(argv[index], "fpga") == 0;
        } else if (strcmp(argument, "--explain") == 0) {
            options->explain = true;
        } else if (strcmp(argument, "--verify-sum") == 0) {
            options->verify_sum = true;
        } else if (strcmp(argument, "--check-config") == 0) {
            options->check_config = true;
        } else if (strcmp(argument, "--confirm-reference-map") == 0) {
            options->reference_map_confirmed = true;
        } else if (strcmp(argument, "--confirm-adder-map") == 0) {
            options->adder_config.generated_map_confirmed = true;
        } else if (strcmp(argument, "--operand-offset") == 0 ||
                   strcmp(argument, "--result-offset") == 0) {
            uint32_t offset;
            bool operand = strcmp(argument, "--operand-offset") == 0;
            if (++index >= argc || !parse_offset(argv[index], &offset) ||
                (operand ? options->operand_offset_set : options->result_offset_set)) {
                fputs("Supply each generated offset once as an unsigned number.\n", stderr);
                return -1;
            }
            if (operand) {
                options->adder_config.operand_offset = offset;
                options->operand_offset_set = true;
            } else {
                options->adder_config.result_offset = offset;
                options->result_offset_set = true;
            }
        } else if (strcmp(argument, "--clear") == 0) {
            options->clear_pressed = true;
            options->simulation_argument = true;
        } else if (strcmp(argument, "--a") == 0 ||
                   strcmp(argument, "--b") == 0 ||
                   strcmp(argument, "--iterations") == 0) {
            bool operand = strcmp(argument, "--iterations") != 0;
            unsigned long maximum = operand ? APP_OPERAND_MASK : APP_MAX_ITERATIONS;
            // A repeated value previously overwrote an earlier command silently.
            if ((strcmp(argument, "--a") == 0 && options->a_set) ||
                (strcmp(argument, "--b") == 0 && options->b_set) ||
                (!operand && options->iterations_set)) {
                fprintf(stderr, "Duplicate option: %s. Supply it once.\n", argument);
                return -1;
            }
            if (++index >= argc || !parse_number(argv[index], maximum, &value)) {
                fprintf(stderr, "Invalid or missing value for %s.\n", argument);
                return -1;
            }
            if (strcmp(argument, "--a") == 0) {
                options->a_set = true;
                options->a = (uint8_t)value;
                options->simulation_argument = true;
            } else if (strcmp(argument, "--b") == 0) {
                options->b_set = true;
                options->b = (uint8_t)value;
                options->simulation_argument = true;
            } else {
                options->iterations = value;
                options->iterations_set = true;
            }
        } else {
            fprintf(stderr, "Unknown option: %s\n", argument);
            return -1;
        }
    }
    if (options->board && options->simulation_argument) {
        fputs("Board mode reads physical controls; omit --a, --b and --clear.\n",
              stderr);
        return -1;
    }
    if (options->board && !options->reference_map_confirmed) {
        fputs("Board mode requires --confirm-reference-map after image/bridge checks.\n", stderr);
        return -1;
    }
    if (!options->board && options->reference_map_confirmed) {
        fputs("--confirm-reference-map is only valid with --board.\n", stderr);
        return -1;
    }
    options->adder_config.window_size = HW_REGISTER_WINDOW;
    if (options->fpga_provider) {
        if (!options->board || !options->operand_offset_set ||
            !options->result_offset_set || !fpga_adder_config_valid(&options->adder_config)) {
            fputs("FPGA provider requires board mode and confirmed, aligned, distinct "
                  "16-byte PIO slots within the window, outside reference devices.\n", stderr);
            return -1;
        }
    } else if (options->operand_offset_set || options->result_offset_set ||
               options->adder_config.generated_map_confirmed) {
        fputs("Custom PIO options require --provider fpga.\n", stderr);
        return -1;
    }
    if (!options->iterations_set) {
        options->iterations = options->board ? 0UL : APP_SIM_DEFAULT_ITERATIONS;
    }
    if (!options->board && options->iterations == 0UL) {
        fputs("Simulation requires at least one iteration.\n", stderr);
        return -1;
    }
    return 0;
}
/*
 * Function: wait_for_next_sample
 * Input: none. Output: true after the sampling interval or a requested stop.
 * Return false on an unexpected clock error; resume interrupted sleeps.
 */
static bool wait_for_next_sample(void)
{
    struct timespec remaining = {0, (long)APP_POLL_MS * 1000000L};
    // Use a monotonic relative interval; Linux scheduling adds variable delay.
    while (!stop_requested && nanosleep(&remaining, &remaining) != 0) {
        if (errno != EINTR) {
            return false;
        }
    }
    return true;
}
/*
 * Function: print_sample
 * Inputs: loop index, raw controls, calculated display state.
 * Output: readable terminal evidence of accepted operands and result bits.
 */
static void print_sample(unsigned long sample, uint16_t switches,
                         const CalculatorOutput *output)
{
    // Print bits in physical left-to-right LEDR2, LEDR1, LEDR0 order.
    printf("sample=%lu switches=0x%03X A=%u B=%u sum=%u leds=%u%u%u "
           "clear=%u stable=%u\n", sample, (unsigned int)switches,
           (unsigned int)output->a, (unsigned int)output->b,
           (unsigned int)output->sum,
           (unsigned int)((output->leds >> 2U) & 1U),
           (unsigned int)((output->leds >> 1U) & 1U),
           (unsigned int)(output->leds & 1U),
           (unsigned int)output->cleared, (unsigned int)output->stable);
    (void)fflush(stdout);
}
/*
 * Function: print_explanation
 * Input: accepted calculator output after a successful LED write.
 * Output: the equation and the command sent to each of the three LEDs.
 */
static void print_explanation(const CalculatorOutput *output)
{
    // Clear blanks the LEDs but preserves the sum. Decode the LED command itself.
    printf("%u + %u = %u | LEDs left to right: 4 %s, 2 %s, 1 %s%s\n",
           (unsigned int)output->a, (unsigned int)output->b,
           (unsigned int)output->sum,
           (output->leds & APP_LED_FOUR) ? "ON" : "OFF",
           (output->leds & APP_LED_TWO) ? "ON" : "OFF",
           (output->leds & APP_LED_ONE) ? "ON" : "OFF",
           output->cleared ? " | CLEAR held" : "");
    (void)fflush(stdout);
}
/*
 * Function: main
 * Inputs: CLI mode/operands/iteration count. Output: process status.
 * Opens I/O, clears LEDs, runs the timed loop, clears LEDs and releases memory.
 * A signal handler sets only a flag; normal control flow owns every resource.
 */
int main(int argc, char **argv)
{
    Options options;
    Io io = {IO_SIMULATION, NULL};
    CalculatorState state;
    FpgaAdder fpga_adder;
    AdderProvider provider;
    CalculatorOutput previous = {0U, 0U, 0U, 0U, false, false};
    uint16_t previous_switches = 0U;
    struct sigaction action;
    unsigned long sample = 0UL;
    int parse_status;
    int status = EXIT_SUCCESS;
    bool previous_valid = false;
    // Zero all numeric fields before parsing, including the nested PIO map.
    memset(&options, 0, sizeof(options));
    parse_status = parse_options(argc, argv, &options);
    if (parse_status != 0) {
        return parse_status > 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (options.check_config) {
        // This mode validates local configuration only and never opens hardware.
        printf("Configuration syntax valid: mode=%s provider=%s verify=%u\n",
               options.board ? "board" : "simulation",
               options.fpga_provider ? "fpga" : "stub", options.verify_sum ? 1U : 0U);
        if (options.fpga_provider) {
            printf("Custom offsets: operand=0x%08X result=0x%08X\n",
                   (unsigned int)options.adder_config.operand_offset,
                   (unsigned int)options.adder_config.result_offset);
        }
        puts("No hardware accessed; actual image, map and bridges remain unverified.");
        return EXIT_SUCCESS;
    }
    // Install handlers before opening hardware so Ctrl+C can request cleanup.
    memset(&action, 0, sizeof(action));
    action.sa_handler = request_stop;
    if (sigemptyset(&action.sa_mask) != 0 ||
        sigaction(SIGINT, &action, NULL) != 0 ||
        sigaction(SIGTERM, &action, NULL) != 0 ||
        sigaction(SIGHUP, &action, NULL) != 0 ||
        sigaction(SIGPIPE, &action, NULL) != 0) {
        perror("Cannot install signal handlers");
        return EXIT_FAILURE;
    }
    printf("Simple Binary Addition Calculator %s | mode=%s\n", APP_VERSION,
           options.board ? "board" : "simulation");
    puts(options.fpga_provider
         ? "Provider: FPGA_PIO - actual response requested from configured custom registers."
         : "Provider: FPGA_ADDER_STUB - operands added in C.");
    if (options.verify_sum) {
        puts("Verification: software arithmetic oracle enabled.");
    }
    if (!(options.board ? io_open_board(&io)
          : io_open_sim(&io, options.a, options.b, options.clear_pressed))) {
        perror("Cannot initialize I/O");
        if (options.board) {
            fputs("Check Linux HPS, /dev/mem access, matching FPGA image, "
                  "bridge and pin configuration.\n", stderr);
        }
        return EXIT_FAILURE;
    }
    provider = adder_stub_provider(options.verify_sum);
    if (options.fpga_provider) {
        if (!fpga_adder_init(&fpga_adder, &options.adder_config,
                             io_fpga_read32, io_fpga_write32, &io)) {
            perror("Cannot configure FPGA arithmetic transport");
            io_close(&io);
            return EXIT_FAILURE;
        }
        provider = (AdderProvider){fpga_adder_compute, &fpga_adder, options.verify_sum};
    }
    if (!calculator_init_with_provider(&state, &provider)) {
        fputs("Cannot initialize arithmetic provider.\n", stderr);
        io_close(&io);
        return EXIT_FAILURE;
    }
    if (!io_write_leds(&io, 0U)) {
        perror("Cannot clear LEDs at startup");
        status = EXIT_FAILURE;
    }
    // Sample twice to confirm a change. The nominal polling interval is 20 ms.
    while (status == EXIT_SUCCESS && !stop_requested &&
           (options.iterations == 0UL || sample < options.iterations)) {
        uint16_t switches;
        bool clear_pressed;
        CalculatorOutput output;
        if (!io_read(&io, &switches, &clear_pressed)) {
            perror("Cannot read controls");
            status = EXIT_FAILURE;
            break;
        }
        if (!calculator_step(&state, switches, clear_pressed, &output)) {
            fputs("Calculator/provider failure: transport, result range or oracle mismatch.\n", stderr);
            status = EXIT_FAILURE;
            break;
        }
        if (!io_write_leds(&io, output.leds)) {
            perror("Cannot write LEDs");
            status = EXIT_FAILURE;
            break;
        }
        ++sample;
        // Preserve the raw samples for diagnostics, including the first candidate.
        if (!options.board || !previous_valid || previous_switches != switches ||
            previous.a != output.a || previous.b != output.b ||
            previous.leds != output.leds || previous.cleared != output.cleared ||
            previous.stable != output.stable) {
            print_sample(sample, switches, &output);
            // Keep the existing log format. Explain only newly accepted states
            // on the board, even when the first raw change retains the old sum.
            if (options.explain && output.stable &&
                (!options.board || !previous.stable || output.a != previous.a ||
                 output.b != previous.b || output.leds != previous.leds ||
                 output.cleared != previous.cleared)) {
                print_explanation(&output);
            }
        }
        previous_switches = switches;
        previous = output;
        previous_valid = true;
        if ((options.iterations == 0UL || sample < options.iterations) &&
            !wait_for_next_sample()) {
            perror("Cannot wait for next sample");
            status = EXIT_FAILURE;
            break;
        }
    }
    io_close(&io);
    puts("Stopped; LEDs cleared and I/O resources released.");
    return status;
}
