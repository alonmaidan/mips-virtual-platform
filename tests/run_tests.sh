#!/usr/bin/env bash
# Runs the provided test programs against your simulator.
# Usage: tests/run_tests.sh <path-to-mipsvp> [A|B|C|D]
#   The second argument is the last Part you implemented (default: A).
#   For each test it compares stdout, stderr (error tests only) and the exit code.
set -u
BIN=${1:?"Usage: $0 <path-to-mipsvp> [A|B|C|D]"}
PART=${2:-A}
DIR="$(cd "$(dirname "$0")" && pwd)"
PROG="$DIR/programs"; EXP="$DIR/expected"
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
pass=0; fail=0

# name | part | expected exit code | extra args
TESTS="
01_arith|A|0|--regs
02_sum_loop|A|0|--regs
03_load_store|A|0|--regs
e1_illegal|A|2|
e2_unaligned|A|3|
e3_unmapped|A|4|
e4_run_off_end|A|5|
e5_infinite_loop|A|6|--max-steps 1000
04_hello_uart|B|0|
05_timer_irq|C|0|
03_load_store.cache_8x16|D|0|--cache 8 16
03_load_store.cache_4x16|D|0|--cache 4 16
02_sum_loop.cache_1x16|D|0|--cache 1 16
"

part_le() { [[ "$1" < "$2" || "$1" == "$2" ]]; }

while IFS='|' read -r name part code args; do
    [[ -z "$name" ]] && continue
    part_le "$part" "$PART" || continue
    prog="${name%%.*}"
    # shellcheck disable=SC2086
    "$BIN" "$PROG/$prog.hex" $args >"$TMP/out" 2>"$TMP/err"
    rc=$?
    ok=1; why=""
    if [[ $rc -ne $code ]]; then ok=0; why="exit code $rc, expected $code"; fi
    if ! diff -q "$TMP/out" "$EXP/$name.out" >/dev/null; then ok=0; why="$why stdout differs"; fi
    if [[ -f "$EXP/$name.err" ]] && ! diff -q "$TMP/err" "$EXP/$name.err" >/dev/null; then
        ok=0; why="$why stderr differs"; fi
    if [[ $ok -eq 1 ]]; then
        echo "PASS  $name"; pass=$((pass+1))
    else
        echo "FAIL  $name ($why)"; fail=$((fail+1))
        echo "      run: $BIN $PROG/$prog.hex $args"
        diff "$TMP/out" "$EXP/$name.out" | head -n 10 | sed 's/^/      /'
        [[ -f "$EXP/$name.err" ]] && diff "$TMP/err" "$EXP/$name.err" | head -n 4 | sed 's/^/      /'
    fi
done <<< "$TESTS"

echo "----"
echo "$pass passed, $fail failed"
[[ $fail -eq 0 ]]
