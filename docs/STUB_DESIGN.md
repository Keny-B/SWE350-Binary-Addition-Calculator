# How the application gets a sum

## Software addition in the demonstration

In both simulation and board mode, `--provider stub` selects `fpga_adder_stub`.
It adds two unsigned inputs in C. The board still uses real switches, a real
HPS button and the three red LEDs. The name identifies the role of this
function in the eventual hardware interface.

1. Reject a null destination or either operand outside 0 through 3.
2. Add A and B. The largest possible answer is six.
3. Store the sum only on success.

## Optional register interface

The `fpga_adder_compute` function can use ordered callbacks for an FPGA
system with dedicated operand and result registers. The current automated
tests use a simulated register bank. The standard course image supplies
switch and LED I/O, with no new arithmetic registers added by this project.

1. Validate the map confirmation, window and two distinct 16-byte register
   blocks. Reject offsets reserved by the course reference design.
2. Write `(B << 2) | A` to the operand register.
3. Read the full result word in order. Reject I/O failures and values over six.
4. Store the result only after validation.

The common function `adder_calculate` applies range checks to either
provider. With `--verify-sum`, it compares the reported value with A + B and
rejects a mismatch. It never substitutes a fallback result after an error.
The independent truth tables in the tests help detect common arithmetic
mistakes even when both the provider and the check use C addition.
