# Release 2 recording outline

RELEASE 2 TECHNICAL WALKTHROUGH ORDER

Purpose: cover every source/header/build/test file in a coherent technical recording. A host recording can show software and HDL simulation now. The assignment also requires an observed physical-board demonstration; that part remains pending until the DE10-Standard connection and course image are available.

1. Scope and build files
   Open Makefile, .project and .gitignore. Explain C11, warnings as errors, header dependency generation, native release/debug builds, ARM cross-compiler prefix (not yet executed), sanitizer target, and Eclipse existing-Makefile import (not yet executed). make board builds only; it never starts board access. Generated C and HDL build folders stay outside source control. The source revision/commit shown in the eventual recording must match the submitted archive.

2. Shared configuration and public contracts
   Open include/app_config.h and include/hardware_map.h: version 2.0.0; 20 ms polling; low four switch bits; two 2-bit operands; three result LEDs. Physical addresses apply only to the compatible DE10-Standard Computer image with enabled bridges. Open include/io.h, include/adder.h, include/adder_stub.h, include/fpga_adder.h and include/calculator.h. Explain owning Io context versus non-owning arithmetic-provider context, explicit generated offsets, result validation and candidate/accepted calculator state.

3. Application lifecycle in src/main.c
   Show numeric/offset parsing, mode validation, explicit map confirmations, and --check-config exit before any I/O. Explain provider selection, optional --verify-sum, signal handler setting only a sig_atomic_t flag, 20 ms sampling, change-only board diagnostics, error exits and cleanup. State that confirmation flags assert external checks; they neither configure nor detect FPGA hardware. Show that default simulation and default board arithmetic both use the clearly labeled C stub.

4. Board and simulation backends in src/io.c
   Show fixed simulation operands, Linux-only /dev/mem open, page-aligned windows, partial-failure cleanup, ordered 32-bit register reads/writes, preservation of unrelated GPIO direction bits, active-low HPS user KEY at GPIO1 bit 25, switch masking, LEDR2..0 result writes, and clear/unmap/close on normal shutdown. Custom read/write callbacks validate local bounds but cannot verify a physical register. Do not demonstrate valid MMIO access before image/bridge/map verification.

5. State machine in src/calculator.c
   Show initialization with an injected provider, candidate versus accepted samples, two matching samples required at startup and after a change, previous accepted operands retained while a new input settles, continued sampling while clear is held, and clear affecting only LEDs. Show transactional state/output commit: provider failure preserves caller state/output, then main exits through normal cleanup.

6. Arithmetic abstraction in src/adder.c and src/adder_stub.c
   Show the callback/context/provider structure, argument checks, output preservation, unconditional result-range check 0..6, optional software-oracle mismatch rejection, and the explicit fake provider that performs A+B in C. Explain that this retained stub is documented future physical integration, not evidence of a hardware adder running on the board.

7. Optional future transport in src/fpga_adder.c
   Show generated-map confirmation, distinct/aligned offsets,4 KiB window bounds, exclusion of LED/switch PIO blocks, no default custom addresses, packing (B<<2)|A, write-before-read ordering through the callbacks, and rejection of raw result 7/high bits/transport errors. The generated FPGA design must make the combinational sum visible to the subsequent ordered read. This optional path is implemented and mock-tested; physical integration is pending.

8. Standalone HDL files
   Open hdl/binary_adder.vhd: resize both unsigned 2-bit inputs to 3 bits before adding, preserving 3 + 3=110. Open hdl/packed_adder.vhd: A = bits 1:0, B = bits 3:2; wrapper contains no Avalon registers, HPS bridge, pin assignments or bitstream. Open hdl/tb_binary_adder.vhd: literal independent 16-entry oracle, direct core and packed wrapper, 10 ns settling, 32 pair assertions plus two explicit carry assertions, VHDL-2008 finish. Sum-only testing cannot distinguish whole-operand A/B swaps because addition is commutative; exact source binding is also reviewed. Simulation time is not board latency.

9. All automated test files
   Open tests/test_calculator.c: 12 regression scenarios / 399 checks, including all 16 pairs, unused bits, confirmation, bounce, held clear, release, reinitialization and null arguments.
   Open tests/test_providers.c: eight new scenarios / 192 checks using fake callbacks only; all 16 packed operand words, map/binding guards, write/read failures, invalid raw results, oracle mismatches, transaction rollback and non-board context rejection.
   Open tests/test_cli.sh: 100 checks, all 16 CLI operand pairs, labeling, version/help, invalid input, provider/map rejection, offline configuration checks and no I/O initialization on invalid commands.
   Run make test and show the actual three PASS summaries: 399 + 192 + 100 = 691 checks. Debug and AddressSanitizer/UBSan repeat those same checks; do not describe them as different physical test coverage.
   Run make hdl-test with an installed compatible GHDL or an absolute GHDL executable path. Show 16 legal pairs / 34 assertions and optional waveform. Recorded run used GHDL 6.0.0, completed at 160 ns; actual host linker deployment-version warnings are documented in docs/HDL_VALIDATION.txt.

10. Safe host functional segment
   ./build/binary_calculator --sim --provider stub --verify-sum --a 0 --b 0 --iterations 2
   ./build/binary_calculator --sim --provider stub --verify-sum --a 2 --b 3 --iterations 2
   ./build/binary_calculator --sim --provider stub --verify-sum --a 3 --b 3 --iterations 2
   ./build/binary_calculator --sim --provider stub --verify-sum --a 3 --b 3 --clear --iterations 2
   ./build/binary_calculator --check-config
   Explain first sample stable=0, second stable=1; 2 + 3 = 5 = 101; 3 + 3 = 6 = 110; clear leaves sum calculated but LEDs 000. Simulation operands are fixed during a run; changing inputs and bounce are demonstrated by unit-test sequences, not by pretending CLI controls are live hardware.

11. Required physical segment after setup
   Identify real DE10-Standard, active source revision, course Linux/FPGA image and terminal session. Build on actual ARM/Linux, show all 16 physical pairs against expected LEDs, unused LEDs off, HPS user KEY clear/release, switch changes while clear held, startup, Ctrl+C LED cleanup, and measured response-time tests. If using stub provider, say so explicitly; only claim actual custom FPGA arithmetic after the separately integrated image and real PIO provider pass. Record real observations in the Word test plan; currently physical/ARM/Eclipse/timing results remain Not Executed. Include genuine Git and screencast URLs when available.


Recording status: the physical-board demonstration has not yet been recorded.
Use actual observations and identify the selected provider throughout.
