#!/usr/bin/env bash
# lane2-planc100-i.sh - install PLANC-100-I01 (two reentrant segments) under SINTRAN III VSX/500 L
# on nd100x (lane 2) the way the HENT-MODE text of the pack 1325.img does it, and compile sources
# with it. No real ND hardware.
#
#   lane2-planc100-i.sh OUT-DIR SOURCE.PLNC...
#
# The install (user SYSTEM), word for word from that text (1325.img, page 16070):
#   @DUMP-PROGRAM-REENTRANT PLANC-100-I01 (SYSTEM)PLANC-100-A-I01,XPLANC1
#   @LOAD-REENTRANT-SEGMENT (SYSTEM)PLANC-100-B-I01,XPLANC2
# A and B are one program on two segments. The names XPLANC1 and XPLANC2 stand in the program
# (inference: for 322B GetSegmentNo; no compile measured so far made that call).
#
# Steps: copy the base pack to OUT-DIR/ND5000.IMG (the base is only read), put the two :PROG files
# and the sources (CR LF, even parity) on SYSTEM, boot, log in as SYSTEM, install, LIST-REENTRANT,
# then for each source: PLANC-100-I01, COMPILE NAME:PLNC,"NAME:LIST","NAME:BRF", EXIT. At the end
# SYSTEM's files are taken off into OUT-DIR/back. Console text: OUT-DIR/transcript.txt.
#
# Environment:
#   PLANC_A, PLANC_B  PLANC-100-A-I01.PROG and PLANC-100-B-I01.PROG as ndtool -x takes them
#                     off c3/2024/c3-recovered.img (MD5 5545a832..., b5cd8969...; 397312 and 395264
#                     bytes). The copies on c3/1325.img are damaged and loop with no output.
#   ND_BASE_IMAGE     the pack            (default: ~/repos/nd100x/ND5000.IMG)
#   ND100X            the nd100x binary   (nd-session.sh); ND100X_GUEST_MON_TRACE=1 traces the calls
#   NDTOOL            the ndtool binary   (default: ndtool)
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
[ $# -ge 2 ] || { echo "usage: lane2-planc100-i.sh OUT-DIR SOURCE.PLNC..." >&2; exit 2; }
OUT="$1"; shift
ND_BASE_IMAGE="${ND_BASE_IMAGE:-$HOME/repos/nd100x/ND5000.IMG}"
NDTOOL="${NDTOOL:-ndtool}"
SES="$HERE/nd-session.sh"
T="$OUT/transcript.txt"
U=SYSTEM
die() { echo "lane2-planc100-i: $*" >&2; exit 2; }
. "$HERE/lane2-lib.sh"
[ -f "${PLANC_A:-}" ] && [ -f "${PLANC_B:-}" ] || die "set PLANC_A and PLANC_B to the two :PROG files"
[ -f "$ND_BASE_IMAGE" ] || die "no base pack: $ND_BASE_IMAGE"
if [ -f "$OUT/pids" ]; then
    for p in $(cat "$OUT/pids"); do kill -0 "$p" 2>/dev/null && die "a session is running in $OUT (PID $p)"; done
fi
mkdir -p "$OUT" || die "cannot create $OUT"
: > "$T"
cp "$ND_BASE_IMAGE" "$OUT/ND5000.IMG" || die "cannot copy the base pack"
chmod u+w "$OUT/ND5000.IMG"
lane2_machine_ini "$OUT"
put() { "$NDTOOL" "$@" "$OUT/ND5000.IMG" < /dev/null > "$OUT/put.log" 2>&1 || die "ndtool: $(tail -1 "$OUT/put.log")"; }
put --put "$PLANC_A" SYSTEM/PLANC-100-A-I01:PROG
put --put "$PLANC_B" SYSTEM/PLANC-100-B-I01:PROG
# even FROM TO: the text with even parity in bit 7, as SINTRAN keeps it; put as it is, because
# ndtool's own parity option is not used here.
even() { python3 -c 'import sys
d = open(sys.argv[1], "rb").read()
open(sys.argv[2], "wb").write(bytes(b & 127 | (bin(b & 127).count("1") & 1) << 7 for b in d))' "$1" "$2"; }
NAMES=()
for src in "$@"; do
    [ -f "$src" ] || die "no such source: $src"
    n="$(basename "$src" .PLNC)"
    tr -d '\r' < "$src" | sed 's/$/\r/' > "$OUT/$n.plain"
    even "$OUT/$n.plain" "$OUT/$n.PLNC" || die "python3 could not set the parity of $n"
    put --put "$OUT/$n.PLNC" "SYSTEM/$n:PLNC"
    NAMES+=("$n")
done

# Boot and log in as SYSTEM. The swapper of the ND-5000 is not started: the compiler runs on the
# ND-100 only, and START-SWAPPER is refused when a server of the pack has logged on the ND-500.
printf '\n==== boot ====\n' >> "$T"
ses start "$OUT" 3600 >> "$T" || die "the emulator did not start"
ses expect "$OUT" "SINTRAN III RUNNING" 180 || { ses all "$OUT" >> "$T"; ses stop "$OUT" >> "$T"; die "no SINTRAN III RUNNING in 180 s (see $T)"; }
ses expect "$OUT" "MTAD server initiated" 60 || note "no MTAD server message within 60 s"
ses quiet "$OUT" 3 60
n=0; ok=0
while [ $n -lt 10 ]; do ses keys "$OUT" '\033'; if ses expect "$OUT" "ENTER" 3; then ok=1; break; fi; n=$((n+1)); done
[ $ok -eq 1 ] || { ses stop "$OUT" >> "$T"; die "no ENTER prompt after ESCAPE"; }
ses keys "$OUT" 'SYSTEM\r\r'
ses wait "$OUT" "@" 30 "OK" || { keep; ses stop "$OUT" >> "$T"; die "no log in as SYSTEM"; }
keep

say "@" 120 "DUMP-PROGRAM-REENTRANT PLANC-100-I01 (SYSTEM)PLANC-100-A-I01,XPLANC1"
say "@" 120 "LOAD-REENTRANT-SEGMENT (SYSTEM)PLANC-100-B-I01,XPLANC2"
say "@" 30 "LIST-REENTRANT"
for n in "${NAMES[@]}"; do
    printf '\n==== %s ====\n' "$n" >> "$T"
    say "*" 60 "PLANC-100-I01"
    say "*" 300 "COMPILE $n:PLNC,\"$n:LIST\",\"$n:BRF\""
    say "@" 60 "EXIT" || { ses keys "$OUT" '\033'; ses wait "$OUT" "@" 20; keep; }
done

printf '\n==== stop ====\n' >> "$T"
ses send "$OUT" "LOGOUT"; ses expect "$OUT" "--EXIT--" 30; keep
ses stop "$OUT" >> "$T"
rm -rf "$OUT/back"; mkdir -p "$OUT/back"
"$NDTOOL" -x -o "$OUT/back" -F "SYSTEM/*" "$OUT/ND5000.IMG" < /dev/null > "$OUT/back.log" 2>&1
echo "transcript: $T"
