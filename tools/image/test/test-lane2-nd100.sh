#!/usr/bin/env bash
# test-lane2-nd100.sh WORK-DIR - lane2-nd100.sh keeps everything a program printed in run.txt and
# in the transcript, also when keys were typed while it ran (RUN_KEYS / RUN_INPUT).
#
# The machine is fake-sintran.sh (a fixed console dialogue, no emulator), ndtool a stub that does
# nothing. The case is the MPAY run of 2026-12-14: the program printed "TIME UNIT:", ESCAPE was
# typed (RUN_KEYS), and run.txt held only "USER BREAK AT 2176B" - nd-session.sh's send and keys
# move the mark that "show" reads from, so a key typed during the run threw away what came before.
# Exit 0 passed, 1 failed.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
W="${1:?usage: test-lane2-nd100.sh WORK-DIR}"
mkdir -p "$W" || exit 1
W="$(cd "$W" && pwd)"
case "$W" in */lane2_nd100_test*|*/lane2-nd100-test*) ;; *) echo "refusing work dir $W" >&2; exit 1 ;; esac
rm -rf -- "$W/run" "$W/stub"
mkdir -p "$W/stub"
printf '#!/bin/sh\nexit 0\n' > "$W/stub/ndtool"; chmod +x "$W/stub/ndtool"
cp "$HERE/fake-sintran.sh" "$W/stub/fake-sintran"; chmod +x "$W/stub/fake-sintran"
: > "$W/stub/ND5000.IMG"
printf 'MPAY\tEQU 0\n' > "$W/stub/MPAY.MAC"

ND100X="$W/stub/fake-sintran" NDTOOL="$W/stub/ndtool" ND_BASE_IMAGE="$W/stub/ND5000.IMG" \
    RUN_KEYS='\033' RUN_TIMEOUT=15 \
    bash "$HERE/../lane2-nd100.sh" "$W/run" "$W/stub/MPAY.MAC" > "$W/out.txt" 2>&1 < /dev/null
fail=0
check() {
    if grep -a -q -- "$2" "$1"; then echo "ok:   $(basename "$1") has '$2'"
    else echo "FAIL: $(basename "$1") has no '$2'"; fail=1; fi
}
check "$W/run/MPAY/run.txt" "TIME UNIT:"
check "$W/run/MPAY/run.txt" "USER BREAK AT    2176B"
check "$W/run/MPAY/run.txt" "PMPAY"
check "$W/run/transcript.txt" "TIME UNIT:"
check "$W/run/MPAY/status" "run: back at @"
[ $fail -eq 0 ] || { echo "--- out.txt"; cat "$W/out.txt"; echo "--- run.txt"; cat "$W/run/MPAY/run.txt"; }
exit $fail
