#!/usr/bin/env bash
# run-nd500.sh - lane 3a of sintranx src/docs/plan-moncall-tests.md: every ND-500 monitor-call probe
# (tests/moncall/nd500/M<n>.PLNC) compiled by the REAL PLANC-500 G, linked by the REAL ND Linker
# B01 and run, all under nd500x --monitor with ndmonlib (tools/oracle/planc500-oracle.sh), and
# what it printed compared byte for byte with the golden of SINTRAN III
# (tests/moncall/golden/nd500/M<n>.out).
#
#   run-nd500.sh WORK_DIR
#
# Needs from outside the repository (environment):
#   ND500X        the nd500x program
#   SINTRAN_ROOT  its SINTRAN root (the lane-1 root, with PLANC-500-G00.DOM, LINKER-B01.DOM and
#                 the GUEST LINKER-AUTO-PLNC.JOB that loads MON-CALL-LIB-A00)
# When one is not set or not there it prints NOT RUN with the reason and exits 77, which ctest
# shows as "Skipped" - not as passed (the rule of src/ndtools/ndlink/tests/e2e_nd500.c).
#
# output.txt of planc500-oracle.sh already has its carriage returns taken out and the line end
# of the emulator shell at its end, the form of the goldens.
# A probe without a golden FAILS. Exit status: 0 all equal, 1 at least one not, 77 not run.
set -u
[ $# -eq 1 ] || { echo "usage: run-nd500.sh WORK_DIR" >&2; exit 2; }
WORK="$1"
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
GOLD="$REPO/tests/moncall/golden/nd500"
notrun() { echo "NOT RUN moncall_nd500: $*"; exit 77; }
[ -n "${ND500X:-}" ] || notrun "ND500X is not set"
[ -x "$ND500X" ] || notrun "nd500x not found: $ND500X"
[ -n "${SINTRAN_ROOT:-}" ] || notrun "SINTRAN_ROOT is not set"
[ -f "$SINTRAN_ROOT/SYSTEM/PLANC-500-G00.DOM" ] || notrun "no PLANC-500-G00.DOM under $SINTRAN_ROOT/SYSTEM"
mkdir -p "$WORK" || exit 2
WORK="$(cd "$WORK" && pwd)"
fail=0; n=0
for src in "$REPO"/tests/moncall/nd500/M*.PLNC; do
    name="$(basename "$src" .PLNC)"
    n=$((n + 1))
    if [ ! -f "$GOLD/$name.out" ]; then
        echo "FAIL $name: no golden ($GOLD/$name.out)"; fail=1; continue
    fi
    rm -rf "$WORK/$name"
    # the private SINTRAN root of the run goes under WORK too, and is removed by the script
    ORACLE_WORK="$WORK" "$REPO/tools/oracle/planc500-oracle.sh" "$src" "$WORK/$name" > "$WORK/$name.log" 2>&1
    if ! grep -q '^run: ok' "$WORK/$name/summary.txt" 2>/dev/null; then
        echo "FAIL $name: did not compile, link and run under nd500x:"; cat "$WORK/$name/summary.txt" 2>/dev/null
        fail=1; continue
    fi
    if ! cmp -s "$WORK/$name/output.txt" "$GOLD/$name.out"; then
        echo "FAIL $name: differs from SINTRAN III (golden first):"
        diff "$GOLD/$name.out" "$WORK/$name/output.txt"
        fail=1
    elif ! bash "$REPO/tools/moncall/compare-files.sh" "$GOLD/$name.files" "$WORK/$name/files" "$name"; then
        fail=1
    else
        echo "PASS $name"
    fi
done
[ $n -gt 0 ] || { echo "FAIL: no probes in tests/moncall/nd500"; exit 1; }
echo "moncall_nd500: $n probes, $([ $fail -eq 0 ] && echo all equal || echo NOT all equal)"
exit $fail
