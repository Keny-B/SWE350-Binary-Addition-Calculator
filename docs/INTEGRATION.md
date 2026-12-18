# Future custom FPGA arithmetic

The December 16 milestone update defers programming the custom circuit.
Release 4 runs the arithmetic in C and uses the standard FPGA image for panel I/O.
The standalone VHDL core and wrapper require a complete board design before deployment.

1. Start with the course's compatible DE10-Standard Computer project. Confirm its
   device/tool version, boot image, switch/LED PIOs, and HPS bridge setup.
2. Add a four-bit HPS-controlled output PIO for packed operands and a three-bit
   input PIO for the result. Connect packed_adder using bits1..0=A,bits3..2=B.
3. Use compatible clocking/reset for the surrounding PIOs; the arithmetic is
   combinational. Verify the write/read timing contract and any clock crossing.
4. Generate the system and record the full generated address map. Reserve two complete, distinct, aligned 16-byte PIO slots within the first
   4 KiB, outside every existing peripheral. Preserve existing switch/LED resources.
5. Synthesize for the exact board and review timing. Generate/configure the
   image using the course procedure, including any required device-tree/boot
   configuration. Confirm bridges and GPIO pin mux.
6. Build the C program for the actual ARM Linux ABI. Check configuration without
   device access using --check-config, then perform verified target execution.
7. First check a known nonzero pair, then all 16 pairs with --verify-sum and the
   real FPGA provider. Execute clear/startup/shutdown and physical timing cases.

No Platform Designer project, pin constraints, bitstream, target device tree,
or physical integration result is included in this release. These depend on the
course FPGA project and the board's current boot setup.
