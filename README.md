# Simple Binary Addition Calculator

Keny Beauzile, Grand Canyon University, SWE-350 Embedded Systems

Milestone 4, Embedded Application Release 3, version 3.0.0

Instructor Bill Hughes, December 12, 2026

[Release 3 branch](https://github.com/Keny-B/SWE350-Binary-Addition-Calculator/tree/milestone-4-release-3) · [Captioned walkthrough and board demonstration](https://github.com/Keny-B/SWE350-Binary-Addition-Calculator/blob/milestone-4-release-3/docs/SWE350_Release3_Walkthrough.mp4)

Select **Download raw file** on the video page to view the MP4. The physical
demonstration starts at 3:58 and replays the DE10-Standard USB console.

## Release 3 results

The ARM executable passed 729 software checks. Every one of the 16 physical
input pairs produced the expected LED pattern. With the switches set to 1110,
the result stayed at 101 as each upper switch moved. The HPS user button
blanked the display at sums 5 and 6. Release restored each sum. SIGINT cleared
the panel and a restart at 1111 produced 110.

In the second session, SW0 moved after the HPS button had been released. The continuous hold across a switch change passed the software test and remains open on the board.
The 200 ms physical response target requires timed LED observations.
[Board samples and operator observations](docs/BOARD_IO.txt) cover the physical runs.
[Native test results](docs/ARM_VALIDATION.txt) cover the Makefile build.

## What the user sees

The four low switches supply two unsigned numbers. SW1 and SW0 represent A.
SW3 and SW2 represent B. The three low red LEDs show the sum, with weights
4, 2 and 1. A raised switch represents 1. Hold the HPS user KEY to blank
the display. New stable switch values are still accepted while the key is down.

| SW3 through SW0 | A | B | Sum | LEDR2 through LEDR0 |
| --- | ---: | ---: | ---: | --- |
| 0000 | 0 | 0 | 0 | 000 |
| 0101 | 1 | 1 | 2 | 010 |
| 1110 | 2 | 3 | 5 | 101 |
| 1111 | 3 | 3 | 6 | 110 |
| 1111 with clear held | 3 | 3 | 6 | 000 |

The **I/O mode** determines where the controls and LEDs live. The **arithmetic
provider** determines where the sum comes from. The default provider is a
documented C stub in both modes. The supplied custom VHDL adder has passed a
standalone simulation. A custom FPGA image and the two generated PIOs remain
necessary for arithmetic in hardware.

## What changed since Release 2

- The Makefile selects C99 and POSIX with strict warnings. Explicit initializers
  compile on the GCC 4.6.3 toolchain included with the board.
- Repeated numeric arguments fail before I/O. Previously, later operands could
  silently overwrite earlier ones.
- Each optional PIO must occupy a separate, complete 16-byte slot within the
  4 KiB window. The validator also blocks both HEX slots, keys, JP1 and the two
  PS/2 ports in the reference map. Old mock offsets inside PS/2 are retired.
- The console prints raw switch changes even when the sum stays the same.
  The first line after a change may still show the last accepted result.
  Two matching low nibbles 20 ms apart confirm new operands.
- Ordinary exit clears LEDs and restores the key direction bit if it changed.
  SIGINT, SIGTERM, SIGHUP and SIGPIPE request cleanup through a signal-safe flag.
  Sudden power loss or a forced kill can prevent cleanup.

## Build and verify

Run these commands in the extracted project directory on the Mac or a POSIX
Linux system with Make and a C compiler. The test suite uses simulated inputs
and mock registers and does not open /dev/mem.

```sh
make all test
./build/binary_calculator --sim --verify-sum --a 2 --b 3
./build/binary_calculator --sim --verify-sum --a 3 --b 3 --clear
./build/binary_calculator --check-config
```

The first example prints 101 on sample 2. The second prints sum=6 and leds=000.
To reproduce the additional host checks, run the following on a development
machine with a compatible sanitizer runtime and GHDL.

```sh
make debug
make sanitize
make hdl-test
```

Each C suite checks 399 state-machine and stub assertions, 213 provider
assertions and 117 command-line expectations. The VHDL testbench exercises
16 operand pairs and 34 assertions. See the logs and VCD waveform in docs.
Use make clean to remove generated build folders.

### Eclipse CDT

Import the extracted folder as a Makefile Project with Existing Code. Use the
project root as the working directory. Select the compiler for that machine,
disable automatic Makefile generation if offered and build the all target.
Add test and debug as Make targets. In a C/C++ launch configuration choose
build-debug/binary_calculator, set arguments to --sim --a 2 --b 3 and break
at calculator_step. Inspect the candidate on the first call and the accepted
operands on the second. The .project descriptor is supplied. An Eclipse
debugging session has not been verified.

### Native ARM build

Copy the source tree to a new board folder without host build directories.
The DE10-Standard course image uses Linux 3.18.0, ARMv7, GNU Make 3.81 and
GCC 4.6.3. From the board's Linux console, run these commands.

```sh
make CC=gcc all test
file build/binary_calculator
./build/binary_calculator --version
./build/binary_calculator --sim --verify-sum --a 3 --b 3
```

The board must report an ARM executable. A Mac binary cannot run on this
image. For a cross-build only, set CROSS_COMPILE to the prefix of a toolchain
that matches the installed ABI, for example make CROSS_COMPILE=arm-linux-gnueabihf- all.
The cross-build uses build-arm. The native board build supplies the ARM evidence.

### Physical controls on the course image

Confirm the board, the loaded DE10-Standard Computer image, lightweight bridge,
GPIO assignment and exclusive ownership of the controls. The course reference
header must match include/hardware_map.h. The FPGA manager should report user
mode and the lightweight bridge should be enabled. A status flag alone cannot
identify a bitstream. Do not run with an unknown map or competing panel driver.
Use an authorized account with access to /dev/mem.

```sh
cat /sys/class/fpga/fpga0/status
cat /sys/class/fpga-bridge/lwhps2fpga/enable
./build/binary_calculator --board --confirm-reference-map --provider stub --verify-sum
```

Begin at 0000. Set 1110, then 1111. Hold the HPS user KEY for two seconds.
Move SW0 down while still holding it. Release the key and expect 101. Keep
the reset controls untouched. Ctrl+C requests a clean shutdown. The 200 ms
response target needs an independent timed observation.

### Optional custom FPGA arithmetic

Follow docs/INTEGRATION.md before using this path. The command below checks
syntax only. Supply the two actual byte offsets from the generated design.
No default addresses are assumed.

```sh
./build/binary_calculator --board --confirm-reference-map --provider fpga \
  --confirm-adder-map --operand-offset "${OPERAND_OFFSET:?use generated byte offset}" \
  --result-offset "${RESULT_OFFSET:?use generated byte offset}" --verify-sum --check-config
```

Remove --check-config only after the custom circuit is programmed and the map
is verified. The verification flag rejects incorrect arithmetic and never
substitutes a software answer for a failed read.

## Where to look

- src/main.c parses options, chooses the mode and provider, and runs the loop.
- src/calculator.c implements confirmation, decoding and held clear.
- src/io.c implements the simulation and Linux register backends.
- src/adder.c validates results. src/adder_stub.c supplies the C value.
- src/fpga_adder.c implements the optional ordered PIO exchange.
- include contains the public contracts, masks and address map.
- tests contains the C scenarios and the shell integration suite.
- hdl contains the unchanged Release 2 circuit, wrapper and testbench.
- docs contains design notes, diagrams, test output and the waveform.

[DE10-Standard Computer with ARM Cortex-A9, sections 2.3 and 7](https://fpgacademy.org/Downloads/DE10-Standard_Computer_ARM.pdf)
