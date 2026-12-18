#!/bin/sh
# File: test_cli.sh
# Author: Keny Beauzile | SWE-350 | Instructor: Bill Hughes
# Purpose: Exercise public CLI modes and rejection paths on a simulation host.
# References: src/main.c usage contract; Milestone 1 calculator requirements.
# Usage: sh tests/test_cli.sh ./build/binary_calculator
set -eu
binary=${1:-./build/binary_calculator}
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT HUP INT TERM
checks=0

# Function: expect_failure
# Inputs: argument list. Require a rejected command and count the passed check.
expect_failure()
{
    # Never pass a valid board command; these cases fail during option parsing.
    if "$binary" "$@" >"$test_dir/out" 2>&1; then
        printf 'FAIL command was accepted: %s\n' "$*" >&2
        exit 1
    fi
    if grep -F 'Provider:' "$test_dir/out" >/dev/null; then
        printf 'FAIL invalid command reached I/O setup: %s\n' "$*" >&2
        exit 1
    fi
    checks=$((checks + 1))
}

# Function: require_text
# Input: a literal line fragment. Require it in the last captured command output.
require_text()
{
    # Match literal content so binary LED notation is checked exactly.
    if ! grep -F "$1" "$test_dir/out" >/dev/null; then
        printf 'FAIL missing output: %s\n' "$1" >&2
        cat "$test_dir/out" >&2
        exit 1
    fi
    checks=$((checks + 1))
}

# Function: require_equation
# Require an exact equation, including absence of a stale CLEAR marker.
require_equation()
{
    if ! grep -Fx "$1" "$test_dir/out" >/dev/null; then
        echo "FAIL expected equation $1" >&2
        cat "$test_dir/out" >&2
        exit 1
    fi
    checks=$((checks + 1))
}

# Function: expect_explanations
# Check the number of explanation lines, including the silent first poll.
expect_explanations()
{
    count=$(grep -cF 'LEDs left to right:' "$test_dir/out" || true)
    if [ "$count" -ne "$1" ]; then
        echo "FAIL expected $1 explanation lines, got $count" >&2
        exit 1
    fi
    checks=$((checks + 1))
}

# Check every public operand pair with an independent LED-bit lookup.
a=0
while [ "$a" -lt 4 ]; do
    b=0
    while [ "$b" -lt 4 ]; do
        answer=$((a + b))
        case "$answer" in
            0) bits=000 ;; 1) bits=001 ;; 2) bits=010 ;; 3) bits=011 ;;
            4) bits=100 ;; 5) bits=101 ;; 6) bits=110 ;;
        esac
        "$binary" --sim --a "$a" --b "$b" >"$test_dir/out" 2>&1
        require_text "A=$a B=$b sum=$answer leds=$bits clear=0 stable=1"
        require_text 'Provider: FPGA_ADDER_STUB'
        require_text 'Stopped; LEDs cleared and I/O resources released.'
        expect_explanations 0

        # The text and original sample must agree for all 16 settings.
        case "$bits" in
            000) lights='4 OFF, 2 OFF, 1 OFF' ;;
            001) lights='4 OFF, 2 OFF, 1 ON' ;;
            010) lights='4 OFF, 2 ON, 1 OFF' ;;
            011) lights='4 OFF, 2 ON, 1 ON' ;;
            100) lights='4 ON, 2 OFF, 1 OFF' ;;
            101) lights='4 ON, 2 OFF, 1 ON' ;;
            110) lights='4 ON, 2 ON, 1 OFF' ;;
        esac
        "$binary" --sim --a "$a" --b "$b" --explain --verify-sum >"$test_dir/out" 2>&1
        require_text "A=$a B=$b sum=$answer leds=$bits clear=0 stable=1"
        require_equation "$a + $b = $answer | LEDs left to right: $lights"
        expect_explanations 1
        "$binary" --a "$a" --b "$b" --clear --explain >"$test_dir/out" 2>&1
        require_equation "$a + $b = $answer | LEDs left to right: 4 OFF, 2 OFF, 1 OFF | CLEAR held"
        expect_explanations 1
        b=$((b + 1))
    done
    a=$((a + 1))
done

# The startup candidate alone cannot establish an equation.
"$binary" --a 2 --b 3 --iterations 1 --explain >"$test_dir/out" 2>&1
expect_explanations 0

# Verify the largest answer remains calculated while clear suppresses LEDs.
"$binary" --a 3 --b 3 --clear >"$test_dir/out" 2>&1
require_text 'A=3 B=3 sum=6 leds=000 clear=1 stable=1'

# Verify startup uses simulation without requiring hardware access.
"$binary" >"$test_dir/out" 2>&1
require_text 'mode=simulation'
require_text 'A=0 B=0 sum=0 leds=000 clear=0 stable=1'
"$binary" --help >"$test_dir/out" 2>&1
require_text 'Usage:'
"$binary" --version >"$test_dir/out" 2>&1
require_text '4.0.0'

# Exercise the new provider/oracle mode without physical I/O.
"$binary" --sim --provider stub --verify-sum --a 3 --b 3 >"$test_dir/out" 2>&1
require_text 'Verification: software arithmetic oracle enabled.'
require_text 'A=3 B=3 sum=6 leds=110 clear=0 stable=1'
"$binary" --check-config >"$test_dir/out" 2>&1
require_text 'Configuration syntax valid: mode=simulation provider=stub verify=0'
require_text 'No hardware accessed; actual image, map and bridges remain unverified.'

# Synthetic offsets are mock configuration data, never recommendations for a board.
"$binary" --board --confirm-reference-map --provider fpga --confirm-adder-map \
    --operand-offset 0x200 --result-offset 528 --verify-sum --check-config \
    >"$test_dir/out" 2>&1
require_text 'Configuration syntax valid: mode=board provider=fpga verify=1'
require_text 'operand=0x00000200 result=0x00000210'
require_text 'No hardware accessed; actual image, map and bridges remain unverified.'
"$binary" --board --confirm-reference-map --provider fpga --confirm-adder-map \
    --operand-offset 0512 --result-offset 0XFF0 --check-config >"$test_dir/out" 2>&1
require_text 'operand=0x00000200 result=0x00000FF0'
"$binary" --board --confirm-reference-map --check-config >"$test_dir/out" 2>&1
require_text 'Configuration syntax valid: mode=board provider=stub verify=0'

# Invalid input must fail before opening hardware or allocating an I/O context.
expect_failure --a 2 --a 3
expect_failure --b 2 --b 1
expect_failure --iterations 1 --iterations 3
expect_failure --a 4
expect_failure --a -1
expect_failure --b 2x
expect_failure --a ' 1'
expect_failure --a +1
expect_failure --a
expect_failure --iterations
expect_failure --iterations 0
expect_failure --iterations 1000000001
expect_failure --iterations 999999999999999999999999999999
expect_failure --sim --board
expect_failure --sim --sim
expect_failure --board --a 1
expect_failure --board --clear
expect_failure --unknown
expect_failure --provider
expect_failure --provider invalid
expect_failure --provider stub --provider stub
expect_failure --provider fpga
expect_failure --confirm-reference-map
expect_failure --board
expect_failure --operand-offset 512
expect_failure --confirm-adder-map
expect_failure --board --confirm-reference-map --provider fpga
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 512
expect_failure --board --confirm-reference-map --provider fpga --operand-offset 512 --result-offset 528
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 512 --result-offset 512
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 513 --result-offset 528
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 0 --result-offset 528
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 512 --result-offset 64
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 4096 --result-offset 528
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 0x --result-offset 528
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 0x+100 --result-offset 528
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 0x0x100 --result-offset 528
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset -1 --result-offset 528
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset ' 512' --result-offset 528
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 0x100000000 --result-offset 528
expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map --operand-offset 512 --operand-offset 260 --result-offset 528
# Regression: word-aligned addresses can point inside another PIO or device.
for bad in 0x20 0x30 0x50 0x60 0x100 0x108 0x204 0xFFC; do
    expect_failure --board --confirm-reference-map --provider fpga --confirm-adder-map \
        --operand-offset 0x200 --result-offset "$bad" --check-config
done

# Wait for the first flushed sample before signaling a live simulated process.
for sig in INT TERM HUP; do
    "$binary" --sim --iterations 150 >"$test_dir/out" 2>&1 &
    pid=$!
    tries=0
    until grep -q 'sample=1 ' "$test_dir/out"; do
        tries=$((tries+1))
        if [ "$tries" -gt 100 ]; then
            echo 'FAIL startup timeout' >&2
            wait "$pid" || true
            exit 1
        fi
        sleep 0.02
    done
    kill -"$sig" "$pid"
    wait "$pid"
    require_text 'Stopped; LEDs cleared and I/O resources released.'
    if grep -q 'sample=150 ' "$test_dir/out"; then
        echo "FAIL ignored $sig" >&2
        exit 1
    fi
    checks=$((checks+1))
done
printf 'PASS: CLI integration, 16 operand pairs, %s checks (simulation only)\n' "$checks"
