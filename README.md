# Simple Binary Addition Calculator

Keny Beauzile | SWE-350 Embedded Systems | Grand Canyon University  
Instructor Bill Hughes | Milestone 3 Embedded Application Release 2  
Version 2.0.0 | November 22, 2026

## Project links

- Private Git repository: https://github.com/Keny-B/SWE350-Binary-Addition-Calculator
- HTTPS clone URL: https://github.com/Keny-B/SWE350-Binary-Addition-Calculator.git
- Screencast: not yet recorded; physical board demonstration pending.

The instructor needs access to the private repository. The physical board has
not run this release; the host and standalone HDL results below are executed
results. See the Word test plan for remaining acceptance cases.

## Calculator behavior

SW1..SW0 select A; SW3..SW2 select B. Each number is 0 through 3. LEDR2..LEDR0
display the sum, 000 through 110, with every other red LED off. Holding the HPS
user KEY clears the display. Releasing it restores the result for the latest
accepted switch setting. The HPS user KEY is separate from the reset buttons.

Two consecutive matching low-four-bit samples establish stable input. The
application polls every 20 ms and retains the previous accepted input during an
unconfirmed change. Sampling continues while clear is held. The proposed 200 ms
response requires measurement on the actual board.

## Release 2 changes

- A standalone VHDL adder and packed-input wrapper preserve the three-bit carry.
- An arithmetic-provider interface separates the C stub from FPGA transport.
- The optional FPGA transport writes packed operands and validates the full
  result register. Generated offsets must be supplied explicitly.
- `--verify-sum` checks the provider result against a software oracle; a mismatch
  fails rather than silently substituting a software answer.
- `--check-config` checks local option/map rules without opening hardware.
- Provider failure preserves calculator state/output before normal cleanup.
- New mock-transport and CLI cases extend the existing regression suite.

The default `stub` provider calculates a fake FPGA result in C, even in board
mode. The VHDL circuit is independently simulated. Their physical connection,
Quartus build, and programmed FPGA image remain integration work. The optional
PIO provider is implemented and mock-tested; it is not evidence of a board run.

## Build and verify on a host

Requires a C11 compiler, POSIX interfaces, GNU Make, and a POSIX shell. macOS and
Linux can run the simulation. A native Windows compiler without these interfaces
is not supported by this Makefile.

```sh
make
make test
make debug
make BUILD_DIR=build-debug test
make sanitize
./build/binary_calculator --sim --provider stub --verify-sum --a 2 --b 3 --iterations 2
./build/binary_calculator --sim --a 3 --b 3 --clear --iterations 2
./build/binary_calculator --check-config
./build/binary_calculator --help
```

Release, debug, and sanitizer suites each passed 691 checks on macOS arm64 with
Apple clang 21.0.0: 399 core, 192 provider, and 100 CLI checks. No sanitizer
diagnostics occurred. See `docs/HOST_VALIDATION.txt` and the captured logs.

The first simulation sample remains blank; the second confirms the inputs.
For A=2/B=3, the confirmed sum is 5 and the LED word is 101. Simulation inputs
are fixed during a run; unit sequences cover changes over time.

## Standalone FPGA circuit

```sh
make hdl-test
# When GHDL is outside PATH:
make hdl-test GHDL=/absolute/path/to/ghdl
```

GHDL 6.0.0 analyzed, elaborated, and simulated all 16 pairs and 34 assertions
successfully. The actual log and waveform are `docs/HDL_VALIDATION.txt` and
`docs/HDL_WAVEFORM.vcd`. GHDL is a separate prerequisite and is not bundled in
this source archive. The normal C build does not require it.

The HDL core is combinational. `packed_adder.vhd` accepts A in bits 1..0 and B
in bits 3..2. `binary_adder.vhd` extends both operands before addition. Neither
file supplies PIO registers, a bridge, pin constraints, or a bitstream. See
`hdl/README.md` and `docs/INTEGRATION.md`.

## DE10-Standard prerequisites

Before hardware execution, verify all of these on the course setup:

1. DE10-Standard physical board, course Linux image, matching toolchain/ABI.
2. Loaded Intel FPGA University Program DE10-Standard Computer system for the
   reference switch/LED map, or a confirmed derivative retaining these ports.
3. Enabled lightweight HPS-to-FPGA bridge, correct pin mux, suitable device-memory
   attributes, and course-approved `/dev/mem` access.
4. LED address `0xFF200000`, switch address `0xFF200040`, HPS GPIO1 base
   `0xFF709000`, and KEY input at bit 25, assumed active-low.
5. Complete generated map for custom PIOs, if selecting the FPGA provider.
6. Exclusive ownership of these registers; no competing LED/GPIO application.

These addresses identify the cited Computer design, not arbitrary Terasic SD
images. A successful `mmap` or `--check-config` does not prove an address is valid.
An incorrect image or bridge state can cause a bus fault or stalled access.
`--confirm-reference-map` and `--confirm-adder-map` record caller confirmation;
they do not configure or discover the hardware.

## Native ARM build and reference I/O run

Use serial console or SSH with the actual course connection settings. Transfer
the entire source tree with SCP/SFTP when networking is available. If GCC and
Make are installed on the board, build there:

```sh
uname -a
gcc --version
make --version
make
make test
# Only after the verified board prerequisites:
sudo ./build/binary_calculator --board --confirm-reference-map --provider stub --verify-sum
```

The stub command checks physical I/O and application logic with software
arithmetic. It does not establish custom FPGA arithmetic. Press Ctrl+C for normal
LED clearing and cleanup. `--iterations 100` gives an automatically ending run.

A macOS executable cannot run on the ARM Linux board. With a matching installed
cross compiler, `make CROSS_COMPILE=arm-linux-gnueabihf-` builds into `build-arm`.
That prefix is an example; use the course compiler/ABI. Do not run cross-built
test executables on the Mac. ARM and cross builds are not claimed as executed.

## Optional real FPGA provider

Generate/program the PIO-connected design first. Obtain both offsets from its
generated system, measured from the lightweight bridge base. Supply the actual
values; the following angle-bracket terms are descriptions, not addresses:

```text
sudo ./build/binary_calculator --board --confirm-reference-map --provider fpga \
  --confirm-adder-map --operand-offset <actual-generated-operand-offset> \
  --result-offset <actual-generated-result-offset> --verify-sum
```

Before any hardware run, `--check-config` may be added to this command to validate
its options locally. It exits without accessing devices. The offsets must be
aligned, distinct, inside the 4 KiB window, and outside application LED/switch
blocks. Review the entire generated map; these checks cannot identify every
possible conflicting peripheral. The result register must contain only 0..6.

The protocol is an ordered write followed by a read, with no handshake. Generated
hardware must make the combinational result visible in time for that read and
must satisfy clock-domain requirements. No guessed custom offsets are supplied.

## Eclipse

Import **Makefile Project with Existing Code** in the course Eclipse CDT/SoC EDS
version. Select this folder and the matching native or ARM Linux toolchain. Use
the external Makefile with `all`, `debug`, and `test` as appropriate. Configure a
matching debugger and break in `calculator_step`, `adder_calculate`, and the
selected provider. Target debugging needs the course remote GDB configuration.

The `.project` descriptor supports Makefile import. An actual Eclipse build or
debug session has not been executed for this release.

## Source layout

- `src/main.c`: command line, provider selection, polling, signals, cleanup.
- `src/calculator.c`: candidate/accepted state and held-clear display behavior.
- `src/adder.c`: provider/result checks and optional oracle.
- `src/adder_stub.c`: explicitly fake C arithmetic provider.
- `src/fpga_adder.c`: configured and mock-testable packed PIO protocol.
- `src/io.c`: simulation and Linux memory-mapped board backends.
- `include/`: public interfaces, constants, masks, reference map.
- `tests/`: core, provider, and CLI tests.
- `hdl/`: custom core, packed wrapper, exhaustive testbench.
- `docs/`: design diagrams, actual validation evidence, integration and recording
  steps. Final Word reports are supplied alongside the source archive.

All generated builds are ignored by Git. `make clean` removes the known build
directories. No simulator binaries, host executables, or IDE workspace caches
are required in the source submission.

## Verification still to execute

ARM/Linux execution; loaded image/bridge/pin-mux checks; physical switches/LEDs
and HPS KEY polarity; measured response; Eclipse build/debug; Quartus synthesis
and programming; actual custom PIO exchange; physical screencast. The Word test
plan has the exact expected cases and records these as Not run.

The board backend is userspace `/dev/mem` polling, not a new Linux kernel driver.
The standalone adder follows the proposal's Milestone 3 schedule; physical HPS
integration remains separate. Future behavior is described in `docs/STUB_DESIGN.md`.

## References

- Intel FPGA University Program, DE10-Standard Computer System with ARM Cortex A9,
  May 2020: https://fpgacademy.org/Downloads/DE10-Standard_Computer_ARM.pdf
- Terasic, DE10-Standard User Manual, March 20, 2018:
  https://www.mouser.com/datasheet/3/996/1/DE10-Standard_User_manual.pdf
- Linux mmap(2): https://man7.org/linux/man-pages/man2/mmap.2.html
- GHDL commands: https://ghdl.github.io/ghdl/using/InvokingGHDL.html
- SWE-350 Milestone 3 directions/rubric, supplied report/test-case templates, and
  the prior project proposal/design/test plan.
