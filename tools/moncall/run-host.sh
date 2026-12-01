#!/usr/bin/env bash
# run-host.sh - lane 4 of docs/plan-moncall-tests.md: every ND-500 monitor-call probe
# (tests/moncall/nd500/M<n>.PLNC) compiled to C by our planc, built with libplanc (which holds
# ndmonlib), run on the PC, and what it printed compared byte for byte with the golden of
# SINTRAN III (tests/moncall/golden/nd500/M<n>.out, made by tools/moncall/save-goldens.sh).
#
#   run-host.sh PLANC CC RUNTIME_INCLUDE RUNTIME_LIB WORK_DIR
#
# The ctest group moncall_host runs it with the paths of the build (tests/host/CMakeLists.txt).
# The comparison is the one of tests/host/e2e_host.c: every carriage return taken out of what
# the program printed and one line feed added at its end (the golden ends with the line end the
# SINTRAN command processor writes after the program). Nothing else is changed.
#
# A probe without a golden FAILS (it was never measured on SINTRAN III). Nothing is skipped.
# Exit status: 0 every probe printed its golden, 1 at least one did not, 2 bad arguments.
set -u
[ $# -eq 5 ] || { echo "usage: run-host.sh PLANC CC RUNTIME_INCLUDE RUNTIME_LIB WORK_DIR" >&2; exit 2; }
PLANC="$1"; CC="$2"; RTINC="$3"; RTLIB="$4"; WORK="$5"
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
GOLD="$REPO/tests/moncall/golden/nd500"
mkdir -p "$WORK" || exit 2
fail=0; n=0
for src in "$REPO"/tests/moncall/nd500/M*.PLNC; do
    name="$(basename "$src" .PLNC)"
    n=$((n + 1))
    w="$WORK/$name"
    rm -rf "$w" && mkdir -p "$w/run" || { echo "FAIL $name: cannot make $w"; fail=1; continue; }
    if [ ! -f "$GOLD/$name.out" ]; then
        echo "FAIL $name: no golden ($GOLD/$name.out) - run it on lane 2 and save-goldens.sh first"
        fail=1; continue
    fi
    if ! "$PLANC" --emit c "$src" -o "$w/$name.c" > "$w/planc.log" 2>&1; then
        echo "FAIL $name: planc --emit c refused it"; cat "$w/planc.log"; fail=1; continue
    fi
    if ! "$CC" -std=c99 -Wall -Wextra -Wpedantic -Werror "-I$RTINC" "$w/$name.c" "$RTLIB" -o "$w/$name" > "$w/cc.log" 2>&1; then
        echo "FAIL $name: the C compiler did not take the text"; cat "$w/cc.log"; fail=1; continue
    fi
    # the program runs in a directory of its own: the SINTRAN root ndmonlib works in. It runs
    # as the user lane 2 runs the ND-500 probes as (LANE2), and the root's user list gives
    # LANE2 the directory and user index 143B gave it on the lane-2 pack (0 and 11B = 9, probe
    # MC29 and the M143 lane-2 runs; the golden prints it as T, machine-dependent); without
    # the file 143B stops by name (ndmonlib mon_config.h, docs/users-json.md).
    # The other users are those of the lane-2 pack, directory 0 and the slot of each
    # (docs/measurements/moncalls-m8-2026-11-30.md section 3; M8C 13B by probe MC31): a call
    # naming another user's file (70B DELETE-FILE (RONNY)TEST:SYMB, M70 case 22) gets the
    # answer SINTRAN III gave only when the root knows that user, as the pack did.
    printf '%s\n' '{ "users": [' \
        '  { "name": "SYSTEM", "directory_index": 0, "user_index": 0 },' \
        '  { "name": "FLOPPY-USER", "directory_index": 0, "user_index": 1 },' \
        '  { "name": "UTILITY", "directory_index": 0, "user_index": 2 },' \
        '  { "name": "BPUN-FILES", "directory_index": 0, "user_index": 3 },' \
        '  { "name": "SCRATCH", "directory_index": 0, "user_index": 4 },' \
        '  { "name": "RT", "directory_index": 0, "user_index": 5 },' \
        '  { "name": "DOMAIN-USER", "directory_index": 0, "user_index": 6 },' \
        '  { "name": "RONNY", "directory_index": 0, "user_index": 7 },' \
        '  { "name": "TEST", "directory_index": 0, "user_index": 8 },' \
        '  { "name": "LANE2", "directory_index": 0, "user_index": 9, "ndfs.pages_reserved": 6000, "ndfs.pages_used": 0 },' \
        '  { "name": "M8C", "directory_index": 0, "user_index": 11 }' \
        '] }' > "$w/run/USERS.JSON"
    # LANE2's page quota is the one tools/image/lane2-probes.sh gives it (ndtool --useradd LANE2
    # 6000): 221B with a page count charges it as SINTRAN III does (ndmonlib BUGS.md M23).
    # The scratch file 100B is open when a program starts under SINTRAN III (43B closed it,
    # probe MONP5 test 2; 62B and 76B answer for it, M62 and M76 case 01); ndmonlib opens it
    # only when asked (PLANC_SCRATCH_FILE=1, runtime/planc_mon_ndmon.c planc_mon_start).
    ( cd "$w/run" && PLANC_SINTRAN_USER=LANE2 PLANC_SCRATCH_FILE=1 timeout 60 "../$name" < /dev/null > "../printed.raw" 2> "../stderr.txt" )
    rc=$?
    { tr -d '\r' < "$w/printed.raw"; printf '\n'; } > "$w/printed.txt"
    if [ $rc -ne 0 ]; then
        echo "FAIL $name: the program ended with status $rc"; fail=1; continue
    fi
    # the files the program made: NAME-<something> in the user's folder of the root
    mkdir -p "$w/files"
    for f in "$w/run/LANE2/$name"-*; do
        [ -f "$f" ] && cp -p "$f" "$w/files/"
    done
    if ! cmp -s "$w/printed.txt" "$GOLD/$name.out"; then
        echo "FAIL $name: differs from SINTRAN III (golden first):"
        diff "$GOLD/$name.out" "$w/printed.txt"
        fail=1
    elif ! bash "$REPO/tools/moncall/compare-files.sh" "$GOLD/$name.files" "$w/files" "$name"; then
        fail=1
    else
        echo "PASS $name"
    fi
done
[ $n -gt 0 ] || { echo "FAIL: no probes in tests/moncall/nd500"; exit 1; }
echo "moncall_host: $n probes, $([ $fail -eq 0 ] && echo all equal || echo NOT all equal)"
exit $fail
