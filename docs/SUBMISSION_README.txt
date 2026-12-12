SWE-350    Milestone 4    Embedded Application Release 3
Simple Binary Addition Calculator, version 3.0.0
Keny Beauzile, Grand Canyon University
Instructor Bill Hughes, December 12, 2026

Private Git repository and release branch
https://github.com/Keny-B/SWE350-Binary-Addition-Calculator/tree/milestone-4-release-3

Screencast, captioned source walkthrough and DE10-Standard demonstration
https://github.com/Keny-B/SWE350-Binary-Addition-Calculator/blob/milestone-4-release-3/docs/SWE350_Release3_Walkthrough.mp4

Sign in with an account that has access to the private repository.
Select Download raw file on the MP4 page to play the video locally.
The accompanying MP4 has the same content. The board demonstration
replays USB console output recorded on the ARM processor.

0:00  Switches, build and fixes
0:42  Reading controls, validating input and calculating the sum
2:08  VHDL core, wrapper and simulation
2:53  LED output, application loop and regression tests
3:58  Board demonstration with all 16 operand pairs
4:46  HPS user button and upper switches
5:11  Shutdown and observations

Build the application
Extract the source ZIP and open the directory that contains Makefile.
Run make all test. For a simulated example, run
./build/binary_calculator --sim --a 2 --b 3 --verify-sum
The second sample should report sum=5 and leds=101.

The source README.md covers Eclipse CDT, the native ARM build and
board mode. The physical demonstration uses the course FPGA image
for peripheral access and the C stub for arithmetic. The custom VHDL
adder passed standalone simulation and awaits board integration.

Evidence
docs/ARM_VALIDATION.txt    Native compilation and 729 software checks
docs/BOARD_IO.txt          Console samples and physical LED observations
docs/BUILD_RETEST.txt      Compiler error and correction
docs/HDL_VALIDATION.txt    16 VHDL pairs and 34 assertions
