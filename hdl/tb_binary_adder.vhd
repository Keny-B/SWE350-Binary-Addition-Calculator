-- File: tb_binary_adder.vhd
-- Project: Simple Binary Addition Calculator, Release 2
-- Author: Keny Beauzile
-- Purpose: Check every legal input against an independent fixed truth table.
-- Coverage: All 16 operand pairs, core arithmetic, packed bit order, and carry.
-- Execution: VHDL-2008 simulation; testbench only, not synthesizable hardware.

library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

library std;
use std.env.all;

entity tb_binary_adder is
end entity tb_binary_adder;

architecture test of tb_binary_adder is
    signal operand_a       : std_logic_vector(1 downto 0) := "00";
    signal operand_b       : std_logic_vector(1 downto 0) := "00";
    signal packed_operands : std_logic_vector(3 downto 0) := "0000";
    signal direct_sum      : std_logic_vector(2 downto 0);
    signal packed_sum      : std_logic_vector(2 downto 0);

    type expected_table_t is array (0 to 15) of natural range 0 to 6;
    -- Index is the literal packed nibble B1 B0 A1 A0, not an adder expression.
    constant expected_sums : expected_table_t := (
        0, 1, 2, 3,
        1, 2, 3, 4,
        2, 3, 4, 5,
        3, 4, 5, 6
    );
begin
    direct_dut : entity work.binary_adder(rtl)
        port map (
            operand_a => operand_a,
            operand_b => operand_b,
            sum       => direct_sum
        );

    packed_dut : entity work.packed_adder(rtl)
        port map (
            packed_operands => packed_operands,
            sum             => packed_sum
        );

    -- Drive each legal setting, allow combinational propagation, then compare.
    stimulus : process
        variable expected : std_logic_vector(2 downto 0);
    begin
        for packed_value in expected_sums'range loop
            operand_a <= std_logic_vector(to_unsigned(packed_value mod 4, 2));
            operand_b <= std_logic_vector(to_unsigned(packed_value / 4, 2));
            packed_operands <= std_logic_vector(to_unsigned(packed_value, 4));
            expected := std_logic_vector(to_unsigned(expected_sums(packed_value), 3));
            wait for 10 ns;

            assert direct_sum = expected
                report "Core mismatch at packed input " & integer'image(packed_value)
                severity failure;
            assert packed_sum = expected
                report "Wrapper mismatch at packed input " & integer'image(packed_value)
                severity failure;

            report "PASS input=" & integer'image(packed_value) &
                   " A=" & integer'image(packed_value mod 4) &
                   " B=" & integer'image(packed_value / 4) &
                   " expected_sum=" & integer'image(expected_sums(packed_value))
                severity note;
        end loop;

        -- The last vector is A=3, B=3. Explicitly guard against carry loss.
        assert direct_sum = "110"
            report "Core failed maximum-input carry check" severity failure;
        assert packed_sum = "110"
            report "Wrapper failed maximum-input carry check" severity failure;

        report "PASS: 16 legal operand pairs; 34 assertions; core and wrapper verified"
            severity note;
        finish;
        wait;
    end process stimulus;
end architecture test;
