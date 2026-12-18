# Simple Binary Addition Calculator

**Keny Beauzile** · SWE-350 Embedded Systems · Grand Canyon University
**Milestone 5** · Release 4.0.0 · Instructor Bill Hughes · December 2026

I used the four rightmost switches on a DE10-Standard to enter two numbers.
The three red LEDs above SW2, SW1 and SW0 display the sum. Each input can
reach three, so the largest answer is six. Three LEDs preserve the carry
when adding the two largest inputs.

## Try 2 + 3 on a computer

In a fresh copy of this directory, use GNU Make, a C99 compiler, and a POSIX
shell on macOS or Linux. Simulation is the default.

```sh
make all test
./build/binary_calculator --sim --a 2 --b 3 --verify-sum --explain
```

The first poll records a candidate. The next matching poll accepts it.
Release 4 adds the optional `--explain` line below the original diagnostic.

```text
sample=2 switches=0x00E A=2 B=3 sum=5 leds=101 clear=0 stable=1
2 + 3 = 5 | LEDs left to right: 4 ON, 2 OFF, 1 ON
```

Only the four and one LEDs are lit. The command `make explain` runs three
simulation examples, including a held button. The third example keeps five
as the sum while blanking all three LEDs.

## Read the controls

Face the board with the ports at the top. SW0 sits beside the four large
black pushbuttons. Each pair assigns two to the left switch and one to the
right. An up switch contributes its value. SW9 through SW4 do not enter
the addition.

| Switch positions, left to right | A (SW1, SW0) | B (SW3, SW2) | Sum | LEDR2, LEDR1, LEDR0 |
| --- | ---: | ---: | ---: | --- |
| 0000 | 0 | 0 | 0 | 000 |
| 0101 | 1 | 1 | 2 | 010 |
| 1110 | 2 | 3 | 5 | 101 |
| 1111 | 3 | 3 | 6 | 110 |
| 1111 while holding USER BUTTON | 3 | 3 | 6 | 000 |
| 1110 while still holding | 2 | 3 | 5 | 000 |
| 1110 after release | 2 | 3 | 5 | 101 |

Board mode reports changes to the raw switches and accepted outputs. A raw
change may briefly appear alongside the previous accepted answer. The
`stable` field means an answer has been established. Two matching low
nibbles confirm any replacement. The program requests a 20 ms interval
between polls. Scheduling, processing and serial output add time. The
200 ms physical response target requires a separate measurement.

## Build in Eclipse CDT

1. Use a separate source directory for each platform. Import the directory
   containing `.project` through **Existing Projects into Workspace** in
   Eclipse CDT. Alternatively, choose **Makefile Project with Existing Code**
   and point it at the same source directory.
2. Use the project root as the build directory and the supplied Makefile.
   Choose the local compiler and turn off automatic Makefile generation if
   prompted. Set the build target to `all` and the clean target to `clean`.
3. Run **Build Project**. Add `test`, `explain` and `debug` under Make Targets
   to repeat the command-line workflow.
4. For a debug session, build `debug` and select
   `build-debug/binary_calculator` in a C/C++ application launch. Use
   `--sim --a 2 --b 3 --explain` as arguments and inspect `calculator_step`
   during the first and second calls.

The command-line builds were tested. The Eclipse interface was not exercised.

## Run on the course board

Copy the sources into a clean directory on the ARM Linux board. Leave
Mac-generated build directories behind. The 21 files listed in
`SOURCE_SHA256.txt` include the Makefile, Eclipse descriptor, application
sources, headers, tests and VHDL files. On a Mac, use
`shasum -a 256 -c SOURCE_SHA256.txt` to verify them. From the project
directory on the board, run the following software checks.

```sh
make CC=gcc all test
./build/binary_calculator --version
./build/binary_calculator --sim --a 2 --b 3 --explain --verify-sum
```

For physical I/O, verify that the loaded DE10-Standard Computer course
image matches `include/hardware_map.h`, that the lightweight bridge is
enabled, that the HPS key uses the documented GPIO assignment and that no
other driver owns the panel. The FPGA manager should report user mode.
The status alone cannot identify a bitstream. The application requires
authorized access to `/dev/mem`. Skip the board command if any of these
conditions is uncertain.

```sh
cat /sys/class/fpga/fpga0/status
cat /sys/class/fpga-bridge/lwhps2fpga/enable
./build/binary_calculator --board --confirm-reference-map --provider stub --verify-sum --explain
```

Begin with the switches down. Raise SW1, SW2 and SW3, then raise SW0.
Look for five and then six. Hold the small HPS USER BUTTON by the lower
right screw and lower SW0. While the LEDs are dark, the console should
report a sum of five. Release the button to see the two outside LEDs.
Keep both reset buttons untouched. Press Control-C to stop the application.
The program clears the LEDs and releases its register mappings. Linux
continues to run.

## Implementation and evidence

The December 16 course update deferred programming the custom FPGA
circuit. In this demonstration the ARM processor adds in C. The standard
FPGA image supplies the switch and LED interfaces. The standalone VHDL
adder has separate simulation evidence.

| Question | File or command |
| --- | --- |
| How are options, polling and LED explanations handled? | [main.c](src/main.c) |
| What qualifies as a stable change, and how does clear work? | [calculator.c](src/calculator.c) |
| How does the program read and write the panel? | [io.c](src/io.c) and [hardware_map.h](include/hardware_map.h) |
| Where does the sum come from? | [adder.c](src/adder.c), [adder_stub.c](src/adder_stub.c) and [provider design](docs/STUB_DESIGN.md) |
| What would future custom hardware need? | [fpga_adder.c](src/fpga_adder.c) and [integration notes](docs/INTEGRATION.md) |
| What happened on the DE10-Standard? | [Release 4 ARM build and board test](docs/RELEASE4_BOARD.txt) |
| Which software tests passed? | [Host summary](docs/HOST_VALIDATION.txt) and [build output](docs/C_RELEASE_VALIDATION.txt) |
| What is the separate VHDL result? | [Circuit and testbench](hdl/README.md), [GHDL results](docs/HDL_VALIDATION.txt) and [waveform](docs/HDL_WAVEFORM.vcd) |

On December 18 I built Release 4 on the DE10-Standard and ran the 896
software checks there. All passed. I then exercised all 16 input pairs
with the switches. Holding the USER BUTTON kept the three LEDs dark
as I lowered SW0. Releasing it showed five. Raising and lowering SW4
left that result unchanged.

The Release 4 Mac suite passed 469 calculator checks, 213 provider checks
and 214 command-line checks. Run `make debug` and `make sanitize` with a
compatible compiler to repeat the same 896 checks in those configurations.
Use `make hdl-test` with GHDL to run the separate 34 VHDL assertions.
Run `make clean` to remove generated build directories.

The [December 12 ARM build](docs/ARM_VALIDATION.txt),
[compiler correction](docs/BUILD_RETEST.txt),
[16 board combinations](docs/BOARD_IO.txt) and
[December 17 change under clear](docs/DE10-Dec17-Readiness.txt) document
the Release 3 baseline. They identify earlier firmware and test counts
separately from Release 4.

The board addresses follow the [DE10-Standard Computer System with ARM
Cortex-A9](https://fpgacademy.org/Downloads/DE10-Standard_Computer_ARM.pdf),
especially sections 2.3, 2.5, 2.10 and 7.
