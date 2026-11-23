-- File: packed_adder.vhd
-- Project: Simple Binary Addition Calculator, Release 2
-- Author: Keny Beauzile
-- Purpose: Adapt the proposed four-bit operand PIO to the standalone adder.
-- Interface: Bits 1:0 carry A; bits 3:2 carry B; result is three bits.
-- Integration: Connect to generated PIO conduits in a verified FPGA system.
-- This wrapper does not implement PIO registers, an HPS bridge, or pin mapping.

library ieee;
use ieee.std_logic_1164.all;

entity packed_adder is
    port (
        packed_operands : in  std_logic_vector(3 downto 0);
        sum             : out std_logic_vector(2 downto 0)
    );
end entity packed_adder;

architecture rtl of packed_adder is
begin
    -- Preserve the C application's packed operand convention.
    arithmetic_core : entity work.binary_adder(rtl)
        port map (
            operand_a => packed_operands(1 downto 0),
            operand_b => packed_operands(3 downto 2),
            sum       => sum
        );
end architecture rtl;
