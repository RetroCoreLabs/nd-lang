#!/usr/bin/env bash
# run-gates.sh - build the whole tree and run every gate, and say by name what was NOT RUN.
#
#   tools/run-gates.sh [--nd100] [BUILD_DIR]
#
# BUILD_DIR   an existing or new CMake build directory (default: ./build-gates beside the
#             sources). The sources are the directory this script lives in, one level up.
# --nd100     also run e2e_nd100 and tutorial_nd100 (about 14 minutes and one more boot;
#             both need nd100x and a pack image).
#
# The gates need files that are not in the repository (docs/setup-new-machine.md section 3). Each variable
# below has a default that fits the usual machine (docs/setup-new-machine.md section 3, the
# table of gate variables); a variable that is already set is kept. A gate whose file is missing is
# reported as NOT RUN with the variable that is missing - never as passed.
#
# Exit status: 0 when every gate that ran passed and none was skipped, 1 when one failed,
# 2 when all that ran passed but at least one was NOT RUN, 3 when the build failed.
set -u

with_nd100=0
if [ "${1:-}" = "--nd100" ]; then
    with_nd100=1
    shift
fi
here="$(cd "$(dirname "$0")" && pwd)"
src="$(cd "$here/.." && pwd)"
build="${1:-$src/build-gates}"

: "${NDLINK_MON_LIB:=$HOME/npc-oracle-root/SYSTEM/MON-CALL-LIB-A00.NRF}"
: "${NDLINK_PLANC_LIB:=$HOME/npc-oracle-root/SYSTEM/PLANC-LIB.NRF}"
: "${NDLINK_XMP_LIB:=$HOME/npc-chat/root/SYSTEM/XMP-500-B02.NRF}"
: "${NDLINK_INTERF_LIB:=$HOME/npc-chat/root/SYSTEM/INTERF.NRF}"
: "${NDLINK_SCREEN_LIB:=$HOME/npc-chat/root/SYSTEM/INTERF.NRF}"
: "${NDLINK_VTM_LIB:=$HOME/npc-chat/root/SYSTEM/COBOL-85-LIB.NRF}"
# (SYSTEM)PLANC-1BANK-F00:BRF from the ND-100 pack BIGDISK0-K-100.IMG (ndtool -x, md5
# c4ac723104dd31395c78312c51f819ca); ndlink_prog_tutorial links the ND-100 programs with it.
: "${NDLINK_PLANC1BANK_LIB:=$HOME/npc-oracle-root/SYSTEM/PLANC-1BANK-F00.BRF}"
: "${ND500X:=$HOME/repos/nd500x/build/bin/nd500x}"
: "${SINTRAN_ROOT:=$HOME/npc-oracle-root}"
: "${ORACLE_TIMEOUT:=60}"
: "${ND100X:=$HOME/repos/nd100x/build/bin/nd100x}"
: "${ND100_IMAGE:=$HOME/repos/nd100x/BIGDISK0-K-100.IMG}"
: "${VTM_TABLE:=$HOME/npc-chat/root/SYSTEM/DDBTABLES-E.VTM}"
export NDLINK_MON_LIB NDLINK_PLANC_LIB NDLINK_XMP_LIB NDLINK_INTERF_LIB NDLINK_SCREEN_LIB
export NDLINK_VTM_LIB NDLINK_PLANC1BANK_LIB ND500X SINTRAN_ROOT ORACLE_TIMEOUT ND100X ND100_IMAGE VTM_TABLE

missing=0
for v in NDLINK_MON_LIB NDLINK_PLANC_LIB NDLINK_XMP_LIB NDLINK_INTERF_LIB NDLINK_SCREEN_LIB \
         NDLINK_VTM_LIB NDLINK_PLANC1BANK_LIB ND500X; do
    eval "p=\${$v}"
    if [ ! -e "$p" ]; then
        echo "gates: $v names a file that is not there: $p (the gates that need it say NOT RUN)"
        missing=1
    fi
done
if [ ! -d "$SINTRAN_ROOT" ]; then
    echo "gates: SINTRAN_ROOT is not a directory: $SINTRAN_ROOT"
    missing=1
fi

echo "gates: sources $src"
echo "gates: build   $build"
if ! cmake -S "$src" -B "$build" -DCMAKE_BUILD_TYPE=Debug > "$build.configure.log" 2>&1; then
    echo "gates: cmake failed, see $build.configure.log"
    exit 3
fi
if ! cmake --build "$build" -j8 > "$build.build.log" 2>&1; then
    echo "gates: the build failed, see $build.build.log"
    exit 3
fi
echo "gates: the whole tree built (exit 0)"

cd "$build" || exit 3
filter='npl|mac'
if [ $with_nd100 -eq 0 ]; then
    filter="$filter|e2e_nd100|tutorial_nd100"
fi
log="$build.ctest.log"
ctest -E "$filter" -j3 -V </dev/null > "$log" 2>&1
rc=$?

grep -E "^ *[0-9]+/[0-9]+ Test +#[0-9]+:" "$log" | sed 's/^ *//'
echo "---"
skipped=$(grep -cE "Skipped" "$log")
grep -E "NOT RUN" "$log" | sed 's/^[0-9]*: *//' | sort -u
grep -E "tests passed|tests failed" "$log"
if [ $with_nd100 -eq 0 ]; then
    echo "gates: e2e_nd100 and tutorial_nd100 were NOT RUN (use --nd100; about 14 minutes and one more boot)"
fi
echo "gates: full log $log"
if [ $rc -ne 0 ]; then
    exit 1
fi
if [ "$skipped" -gt 0 ] || [ $with_nd100 -eq 0 ] || [ $missing -ne 0 ]; then
    exit 2
fi
exit 0
