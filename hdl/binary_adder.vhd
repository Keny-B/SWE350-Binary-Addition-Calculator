-- File: binary_adder.vhd
-- Project: Simple Binary Addition Calculator, Release 2
-- Author: Keny Beauzile
-- Purpose: Add two unsigned two-bit operands and preserve the carry bit.
-- Interface: Combinational arithmetic; no clock, reset, or arithmetic state.
-- Reference: IEEE numeric_std unsigned arithmetic and resize operations.

library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity binary_adder is
    port (
        operand_a : in  std_logic_vector(1 downto 0);
        operand_b : in  std_logic_vector(1 downto 0);
        sum       : out std_logic_vector(2 downto 0)
    );
end entity binary_adder;

architecture rtl of binary_adder is
begin
    -- Extend before addition so that 3 + 3 produces 110 rather than 10.
    sum <= std_logic_vector(
        resize(unsigned(operand_a), sum'length) +
        resize(unsigned(operand_b), sum'length)
    );
end architecture rtl;
