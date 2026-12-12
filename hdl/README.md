# Standalone FPGA addition circuit

Release 3 retains the standalone custom VHDL adder scheduled in the project proposal.
`binary_adder.vhd` adds unsigned operands A and B, each in the range 0 through 3.
The three-bit result ranges from 0 through 6. Both operands are resized to three
bits before addition, preserving the carry for 3 + 3 = binary 110.

The circuit is combinational. It requires no clock, reset, or arithmetic state.
The application's held-clear behavior belongs to the C display logic and does
not alter the arithmetic circuit.

`packed_adder.vhd` exposes the proposed PIO convention:

| Signal | Meaning |
| --- | --- |
| `packed_operands(1 downto 0)` | A, with bit 0 as its least significant bit |
| `packed_operands(3 downto 2)` | B, with bit 2 as its least significant bit |
| `sum(2 downto 0)` | Unsigned result, with bit 0 as its least significant bit |

The wrapper contains no memory-mapped registers, HPS bridge, device-tree entry,
board pin assignments, or FPGA configuration image. Later integration connects
the wrapper to a four-bit output PIO and a three-bit input PIO in the course
reference design. PIO offsets must come from that generated system. The existing
switch and LED design must remain available to the ARM application.

## Simulation

With GHDL installed, run from the project root:

```sh
make hdl-test
```

If GHDL is outside the normal command path:

```sh
make hdl-test GHDL=/absolute/path/to/ghdl
```

The target uses VHDL-2008, analyzes the core, wrapper, and testbench, then runs
`tb_binary_adder` with assertion failures treated as errors. Generated simulator
files and the waveform are kept in `build-hdl`.

The testbench covers all 16 legal operand pairs. A fixed, independent truth table
checks both the core and the packed wrapper. Two additional assertions explicitly
check the maximum-input result 110. A passing run therefore executes 34 assertions.
The testbench reports each vector and exits automatically on success.

The recorded Release 3 rerun passed all 16 pairs and 34 assertions under GHDL
6.0.0. See `docs/HDL_VALIDATION.txt` for the captured output, tool identity,
and host linker warnings, and `docs/HDL_WAVEFORM.vcd` for the simulated signals.

Simulation establishes the standalone circuit's logical behavior. It does not
establish Quartus synthesis, timing closure, an FPGA bitstream, HPS-to-FPGA
communication, physical LEDs, or the application's 200 ms response target.

GHDL command reference: <https://ghdl.github.io/ghdl/using/InvokingGHDL.html>.
