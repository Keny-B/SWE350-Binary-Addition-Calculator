# Arithmetic providers and future functionality

## Current C stub

fpga_adder_stub returns a fake FPGA result computed in C. It validates operands
and the output pointer, returns A+B for the 16 legal pairs, and leaves caller output
unchanged on failure. It is the default provider in simulation and board modes.

```text
IF output is null OR A>3 OR B>3: RETURN failure
fake_sum = A+B
STORE fake_sum; RETURN success
```

## Implemented transport awaiting physical integration

fpga_adder_compute is a real write/read transport with injected callbacks. Host
tests use mock callbacks. Board callbacks perform ordered 32-bit accesses to
explicitly configured PIO offsets in an already mapped reference-system window.

```text
REQUIRE confirmed generated map and distinct aligned 16-byte slots outside all reserved devices
WRITE operand PIO = (B<<2)|A
ORDER write before read
READ full result PIO
REJECT callback failure OR result>6
UPDATE output; RETURN success
```

The provider validator optionally compares the returned result with A+B when
--verify-sum is selected. A mismatch is an error; it never becomes a substituted
software success. Physical acceptance requires the configured VHDL hardware to
supply every result. Source transport and standalone HDL tests do not prove that
communication has occurred on the board.
