SWE-350 MILESTONE 3 - EMBEDDED APPLICATION RELEASE 2
Simple Binary Addition Calculator
Keny Beauzile | Grand Canyon University | Instructor Bill Hughes
November 22, 2026 | Application 2.0.0 | Document revision 2.0

PROJECT LINKS
Private repository:
https://github.com/Keny-B/SWE350-Binary-Addition-Calculator
Clone URL:
https://github.com/Keny-B/SWE350-Binary-Addition-Calculator.git
Screencast:

DELIVERABLES
1. Keny_Beauzile_SWE350_Milestone3_Technical_Design.docx
2. Keny_Beauzile_SWE350_Milestone3_Test_Plan.docx
3. Keny_Beauzile_SWE350_Milestone3_Code.zip
4. This README.txt

RELEASE SCOPE
The C application preserves switch decoding, stable sampling, held clear,
three-bit LEDs, and controlled cleanup. Release 2 adds replaceable arithmetic
providers, a configured PIO transport, result verification, and offline option
checks. A custom VHDL adder and packed wrapper are included and simulated.
The default arithmetic provider remains an explicitly labeled C stub.

EXECUTED VERIFICATION
Release, debug, and sanitizer C suites each passed 691 checks:
399 core, 192 provider, and 100 command-line checks. No sanitizer diagnostics.
GHDL simulation passed all 16 input pairs and 34 assertions, including 3+3=110.
Actual logs and the HDL waveform are included in the source docs directory.

QUICK START
Extract the code ZIP and enter Simple_Binary_Addition_Calculator_Release2:
  make
  make test
  ./build/binary_calculator --sim --provider stub --verify-sum --a 2 --b 3 --iterations 2
With GHDL installed:
  make hdl-test

