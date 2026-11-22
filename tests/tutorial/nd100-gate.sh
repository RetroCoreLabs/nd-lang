#!/usr/bin/env bash
# nd100-gate.sh - the gate tutorial_nd100: the tutorial programs run on the real PLANC-100 F
# (tests/tutorial/ND100), built by OUR tool chain and run under SINTRAN on nd100x.
#
#   nd100-gate.sh PLANC AOUT2BRF WORKDIR
#
# For every program of tests/tutorial/ND100 that has a NAME.out (the real F program compiled,
# loaded and ran; tools/oracle/run-probes100.sh wrote it):
#   1. planc --target 100, nd100-as -u, aout2brf: our object ONAME.BRF
#   2. the real BRF-LINKER with the real PLANC-1BANK library loads it and it is run, all
#      programs in one boot (tools/oracle/planc100-oracle.sh --batch, as e2e_nd100 does)
#   3. what it printed (output.txt) is compared byte for byte with NAME.out, and the run must
#      have ended well (the oracle's status file says 0, as it did for the real program).
# Objects and program files are NOT compared here: that is e2e_nd100's work.
#
# tests/tutorial/ND100-OPEN names the programs that do not pass yet, one a line: the path as in
# ND100, then the BUGS.md entry and the cause. A program that fails and is not on that list fails
# the gate; a program on it that passes fails the gate too, until its line is taken out; a line
# that cites no BUGS.md entry, or names no program with a .out, fails the gate.
#
# Programs of ND100 without a .out (the real compiler gave a message) are counted and named,
# not compared.
#
# NOT RUN: without ND100X and ND100_IMAGE in the environment, or without nd100-as (ND100_AS),
# ndtool (NDTOOL) or bash, it prints NOT RUN and exits with 77 (ctest: "Skipped").
# The oracle's own work files (pack copy, fifo) go below WORKDIR (ND100_WORK), so the gate does
# not share them with a hand run of the oracle.
#
# Exit status: 0 every program passed or failed as its open line says; 1 otherwise; 77 not run.
set -u
[ $# -eq 3 ] || { echo "usage: nd100-gate.sh PLANC AOUT2BRF WORKDIR" >&2; exit 1; }
planc="$1"; aout2brf="$2"; work="$3"
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/../.." && pwd)"
as="${ND100_AS:-nd100-as}"
ndtool="${NDTOOL:-ndtool}"

if [ -z "${ND100X:-}" ] || [ -z "${ND100_IMAGE:-}" ]; then
    echo "tutorial_nd100: NOT RUN - set ND100X (the nd100x binary) and ND100_IMAGE (a pack image" \
         "with SINTRAN, BRF-LINKER-C01 and PLANC-1BANK-F00; tools/oracle/README-ND100.md)"
    exit 77
fi
if ! command -v "$as" > /dev/null || ! command -v "$ndtool" > /dev/null; then
    echo "tutorial_nd100: NOT RUN - nd100-as (ND100_AS) or ndtool (NDTOOL) was not found"
    exit 77
fi

rm -rf "$work/run" "$work/oracle" "$work/session.log"
mkdir -p "$work/run" "$work/oracle" || exit 1
export ND100_WORK="$work/oracle"
export ORACLE_NO_LISTS=1

programs=$(tr -d '\r' < "$here/ND100" | awk '!/^#/ && NF {print $1}')
failed=0
passed=0
open=0
noout=0
noout_names=""
args=()
declare -A note

open_cause() {  # open_cause PROGRAM -> the rest of its ND100-OPEN line, or nothing
    tr -d '\r' < "$here/ND100-OPEN" |
        awk -v p="$1" '!/^#/ && $1 == p { $1 = ""; sub(/^ /, ""); print; exit }'
}

for p in $programs; do
    name="$(basename "$p")"
    src="$here/$p.PLNC"
    if [ ! -f "$here/$p.out" ]; then
        noout=$((noout + 1)); noout_names="$noout_names $name"
        continue
    fi
    if ! "$planc" --target 100 -I "$(dirname "$src")" -I "$repo/tests/oracle/be" "$src" -o "$work/$name.s" \
            > "$work/$name.planc.log" 2>&1; then
        note[$p]="planc refused it (see $name.planc.log)"; continue
    fi
    if ! "$as" -u -o "$work/$name.o" "$work/$name.s" > "$work/$name.as.log" 2>&1; then
        note[$p]="nd100-as failed (see $name.as.log)"; continue
    fi
    if ! "$aout2brf" "$work/$name.o" -o "$work/O$name.BRF" > "$work/$name.brf.log" 2>&1; then
        note[$p]="aout2brf failed (see $name.brf.log)"; continue
    fi
    # libs=LIB1,LIB2 on the program's ND100 line: loaded in front of PLANC-1BANK, as the real
    # program was (the oracle's "%LIB1,LIB2" field)
    libs="$(tr -d '\r' < "$here/ND100" | awk -v p="$p" '$1 == p { for (i = 2; i <= NF; i++)
        if (index($i, "libs=") == 1) print substr($i, 6) }')"
    args+=("$work/O$name.BRF${libs:+%$libs}")
done

if [ ${#args[@]} -gt 0 ]; then
    bash "$repo/tools/oracle/planc100-oracle.sh" --batch "$work/run" "${args[@]}" \
        > "$work/session.log" 2>&1 < /dev/null
    if [ $? -eq 2 ]; then
        echo "tutorial_nd100: FAILED - the session with the real BRF-LINKER could not be run" \
             "(see $work/session.log)"
        exit 1
    fi
fi

for p in $programs; do
    name="$(basename "$p")"
    [ -f "$here/$p.out" ] || continue
    d="$work/run/O$name"
    why="${note[$p]:-}"
    if [ -z "$why" ]; then
        if [ ! -f "$d/output.txt" ]; then
            why="it did not run (see $d/summary.txt)"
        elif ! cmp -s "$d/output.txt" "$here/$p.out"; then
            why="it does not print what the real program printed ($d/output.txt)"
        elif [ "$(cat "$d/status" 2>/dev/null)" != "0" ]; then
            why="it printed the right text but the run did not end well (see $d/summary.txt)"
        fi
    fi
    cause="$(open_cause "$p")"
    if [ -z "$why" ]; then
        if [ -n "$cause" ]; then
            echo "FAILED  $p: it is on tests/tutorial/ND100-OPEN and it passes now - take its line out"
            failed=$((failed + 1))
        else
            echo "passed  $p"
            passed=$((passed + 1))
        fi
    elif [ -n "$cause" ]; then
        case "$cause" in
            *BUGS.md*) echo "open    $p: $why [$cause]"; open=$((open + 1)) ;;
            *) echo "FAILED  $p: its line in tests/tutorial/ND100-OPEN cites no BUGS.md entry"
               failed=$((failed + 1)) ;;
        esac
    else
        echo "FAILED  $p: $why"
        failed=$((failed + 1))
    fi
done

# every line of the open list must name a program of ND100 that has a .out
for q in $(tr -d '\r' < "$here/ND100-OPEN" | awk '!/^#/ && NF {print $1}'); do
    if ! printf '%s\n' $programs | grep -qx "$q" || [ ! -f "$here/$q.out" ]; then
        echo "FAILED  a line of tests/tutorial/ND100-OPEN names no program of ND100 with a .out: $q"
        failed=$((failed + 1))
    fi
done

echo "tutorial_nd100: $passed passed, $open open (named in tests/tutorial/ND100-OPEN, not passed)," \
     "$failed failed, $noout have no output to compare (the real compiler gave a message):$noout_names"
[ $failed -eq 0 ]
