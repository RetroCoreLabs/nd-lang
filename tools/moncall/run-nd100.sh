#!/usr/bin/env bash
# run-nd100.sh - lane 3b of docs/plan-moncall-tests.md: every ND-100 monitor-call probe
# (tests/moncall/nd100/M<n>.MAC) assembled by our MAC into a BPUN tape, run in nd100x --shell
# (no SINTRAN; the MON instruction is answered by ndmonlib through its generated ND-100 calling
# code, nd100x src/frontend/nd100x/nd100x_ndmon.c), and what it printed compared byte for byte
# with the golden of SINTRAN III (tests/moncall/golden/nd100/M<n>.out).
#
#   run-nd100.sh MAC WORK_DIR
#
# MAC is our assembler (src/mac, `mac -b TAPE -e START SOURCE`). Needs from outside the
# repository (environment):
#   ND100X  the nd100x program, built with ndmonlib (its external/ndmonlib checked out)
# When it is not set or not there it prints NOT RUN with the reason and exits 77, which ctest
# shows as "Skipped" - not as passed (the rule of src/ndlink/tests/e2e_nd500.c).
#
# What the program printed: the console text nd100x writes after its line "Starting at ... -
# handing control to the ND-100..." and the blank line after it, up to its line "Number of
# instructions run". As in run-host.sh, every carriage return is taken out and one line feed is
# added at the end (the golden ends with the line end SINTRAN's command processor writes after
# the program). Nothing else is changed. Why the run stopped (nd100x prints "[STOP] ..." on
# stderr: a call with no ND-100 calling form, or MON 0B) is kept in WORK_DIR/M<n>.stderr.
#
# A probe without a golden FAILS. Exit status: 0 all equal, 1 at least one not, 77 not run.
set -u
[ $# -eq 2 ] || { echo "usage: run-nd100.sh MAC WORK_DIR" >&2; exit 2; }
MAC="$1"
WORK="$2"
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
GOLD="$REPO/tests/moncall/golden/nd100"
notrun() { echo "NOT RUN moncall_nd100: $*"; exit 77; }
[ -n "${ND100X:-}" ] || notrun "ND100X is not set"
[ -x "$ND100X" ] || notrun "nd100x not found: $ND100X"
[ -x "$MAC" ] || { echo "FAIL: our MAC not found: $MAC"; exit 1; }
mkdir -p "$WORK" || exit 2
WORK="$(cd "$WORK" && pwd)"
fail=0; n=0
for src in "$REPO"/tests/moncall/nd100/M*.MAC; do
    name="$(basename "$src" .MAC)"
    n=$((n + 1))
    if [ ! -f "$GOLD/$name.out" ]; then
        echo "FAIL $name: no golden ($GOLD/$name.out)"; fail=1; continue
    fi
    root="$WORK/$name"
    rm -rf "$root"
    mkdir -p "$root/SYSTEM"
    # The root's user list: the users of the lane-2 pack, directory 0 and the slot of each
    # (docs/measurements/moncalls-m8-2026-11-30.md section 3; M8C 13B by probe MC31), as
    # run-host.sh writes it. The program runs as SYSTEM, slot 0, as on lane 2 (143B gave 0 for
    # SYSTEM, probe MC25; the M143 golden prints the index as T, machine-dependent). Without the
    # file 143B stops by name (ndmonlib mon_config.h, docs/users-json.md).
    # SYSTEM's page quota and used pages are those of the lane-2 base pack (ndtool -u on a copy
    # of ND5000.IMG, MD5 7fa5fbba..., 2026-12-02: Reserved 24750, Used 17091): 221B with a page
    # count charges them as SINTRAN III does (ndmonlib BUGS.md M23; M221 cases 03 and 06).
    printf '%s\n' '{ "users": [' \
        '  { "name": "SYSTEM", "directory_index": 0, "user_index": 0, "ndfs.pages_reserved": 24750, "ndfs.pages_used": 17091 },' \
        '  { "name": "FLOPPY-USER", "directory_index": 0, "user_index": 1 },' \
        '  { "name": "UTILITY", "directory_index": 0, "user_index": 2 },' \
        '  { "name": "BPUN-FILES", "directory_index": 0, "user_index": 3 },' \
        '  { "name": "SCRATCH", "directory_index": 0, "user_index": 4 },' \
        '  { "name": "RT", "directory_index": 0, "user_index": 5 },' \
        '  { "name": "DOMAIN-USER", "directory_index": 0, "user_index": 6 },' \
        '  { "name": "RONNY", "directory_index": 0, "user_index": 7 },' \
        '  { "name": "TEST", "directory_index": 0, "user_index": 8 },' \
        '  { "name": "LANE2", "directory_index": 0, "user_index": 9 },' \
        '  { "name": "M8C", "directory_index": 0, "user_index": 11 }' \
        '] }' > "$root/USERS.JSON"
    if ! "$MAC" -b "$root/$name.BPUN" -e START "$src" > "$WORK/$name.mac.log" 2>&1; then
        echo "FAIL $name: our MAC did not assemble it:"; cat "$WORK/$name.mac.log"; fail=1; continue
    fi
    # The shell reads its commands from stdin; nd100x ends when the program stops. The files
    # root is the probe's own folder (ndmonlib's SINTRAN root; the program runs as SYSTEM).
    ( cd "$root" && printf 'RUN-PROGRAM %s\n' "$name" |
        timeout 120 "$ND100X" --shell --nd100-root="$root" --no-boot-status \
        > "$WORK/$name.stdout" 2> "$WORK/$name.stderr" )
    rc=$?
    if [ $rc -eq 124 ]; then
        echo "FAIL $name: nd100x did not stop within 120 seconds"; fail=1; continue
    fi
    if ! grep -q 'handing control to the ND-100' "$WORK/$name.stdout"; then
        echo "FAIL $name: nd100x did not start the program:"; tail -5 "$WORK/$name.stdout"; fail=1; continue
    fi
    awk '
        /handing control to the ND-100\.\.\.$/ { on = 1; skip = 1; next }
        on && skip { skip = 0; if ($0 == "") next }
        /^Number of instructions run:/ { on = 0 }
        on { print }
    ' "$WORK/$name.stdout" | tr -d '\r' > "$WORK/$name.out"
    echo >> "$WORK/$name.out"
    if ! cmp -s "$WORK/$name.out" "$GOLD/$name.out"; then
        echo "FAIL $name: differs from SINTRAN III (golden first); nd100x stopped with:"
        grep '^\[STOP\]' "$WORK/$name.stderr" | head -1
        diff "$GOLD/$name.out" "$WORK/$name.out"
        fail=1
    else
        echo "PASS $name"
    fi
done
[ $n -gt 0 ] || { echo "FAIL: no probes in tests/moncall/nd100"; exit 1; }
echo "moncall_nd100: $n probes, $([ $fail -eq 0 ] && echo all equal || echo NOT all equal)"
exit $fail
