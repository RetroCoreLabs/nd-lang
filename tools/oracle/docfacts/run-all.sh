#!/usr/bin/env bash
# run-all.sh - repeat every doc-fact check of docs/ndlink/measurements.md section 17 on the REAL tools and
# print one PASS/FAIL line per fact (verdicts.py).
#
#   tools/oracle/docfacts/run-all.sh [WORKDIR]       (WSL side, stdin from /dev/null)
#
# Needs: ~/repos/nd500x/build/bin/nd500x and the vendor SINTRAN root ~/ND500USERS (the ND Linker
# B01 lane), ~/nd-planc-image/ND-PLANC.IMG + machine.ini and nd100x (the SINTRAN III lane;
# tools/image/make-nd-planc-img.sh builds the image), ndtool, python3, and in the NDInsight
# repository (a sibling of this one, or NDINSIGHT=...) the file SINTRAN/XMSG/XMSG-FIDO-L03.PROG.
# The image is never booted itself: every boot is on a copy that nd100-fact.sh deletes.
#
# Order and what each part makes (about 10 minutes together):
#   1  nrfmake.py       the hand-made NRF files, from the real PLANC-LIB-F00.NRF where needed
#   2  nd500-fact.sh    each NRF linked by the real ND Linker B01 under nd500x -> r500/NAME.txt
#                       (END checksum, AJS, LRF, FLAGS with and without SET-TRAP-CONDITION)
#   3  brfmake.py       the BRF objects and :PROG variants for the ND-100 lane
#   4  nd100-fact.sh    steps-nd100-a.txt: BRF-LINKER checksum and relative addresses -> outA
#   5  nd100-fact.sh    steps-nd100-b.txt: debug part, AFR/ARF/SRL, COPY-PROGFILE -> outB
#   6  progvariants.py  damaged copies of a :PROG the linker made (from outB)
#   7  nd100-fact.sh    steps-nd100-c.txt: SINTRAN starts those, the ND Linker on real SINTRAN
#                       links one object three times (LINKLOCK) -> outC
#   8  verdicts.py      PASS/FAIL per fact
# Processes: nd500x runs under timeout(1) and ends by itself; nd100x is started by
# tools/image/nd-session.sh, which records its PIDs and stops exactly those.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../../.." && pwd)"
NDINSIGHT="${NDINSIGHT:-$REPO/../../Ronny/NDInsight}"
W="${1:-$HOME/npc-docfacts/all}"
LIB="$HOME/ND500USERS/SYSTEM/PLANC-LIB-F00.NRF"
FIDO="$NDINSIGHT/SINTRAN/XMSG/XMSG-FIDO-L03.PROG"
[ -f "$FIDO" ] || { echo "no $FIDO (set NDINSIGHT)"; exit 2; }
[ -f "$LIB" ] || { echo "no $LIB"; exit 2; }
rm -rf "$W"; mkdir -p "$W/r500" "$W/files" "$W/files3"
export NRFDIR="$W/nrf" WORK="$W"

python3 "$HERE/nrfmake.py" "$W/nrf" "$LIB" > /dev/null || exit 2
run() { # run NAME [LOAD...]: one link, the output kept in r500/NAME.txt
  "$HERE/nd500-fact.sh" "$@" < /dev/null 2>&1 | grep -v '^NDL: \|^- N\|^____\|^Date' > "$W/r500/$1.txt"
}
for c in ENDPLAIN ENDTWOS ENDBAD ENDNONE AJSOK AJSNEG AJSSYM LRFDEF TRAPDEF; do run $c; done
run MODOK MAIN MODOK
run MODSUM MAIN MODSUM
run MODBYTE MAIN MODBYTE
run LRFZ LRFA DEFB
run REFZ REFA DEFB
mv "$W/r500/TRAPDEF.txt" "$W/r500/TRAPA.txt"
PRE_CLOSE="SET-TRAP-CONDITION OWN,DISABLE,ALL" run TRAPB TRAPDEF

python3 "$HERE/brfmake.py" "$W/files" "$REPO/tests/nd100-golden/HELLO.BRF" "$FIDO" > /dev/null || exit 2
STEP_TIMEOUT=60 "$HERE/nd100-fact.sh" "$W/files" "$HERE/steps-nd100-a.txt" "$W/outA" < /dev/null
STEP_TIMEOUT=60 "$HERE/nd100-fact.sh" "$W/files" "$HERE/steps-nd100-b.txt" "$W/outB" < /dev/null
python3 "$HERE/progvariants.py" "$W/outB/files/PDBGEXTENDED.PROG" "$W/files3" > /dev/null || exit 2
cp "$W/files/HELLOA.BRF" "$W/files3/"; cp "$W/nrf/AJSOK.NRF" "$W/files3/"
STEP_TIMEOUT=60 "$HERE/nd100-fact.sh" "$W/files3" "$HERE/steps-nd100-c.txt" "$W/outC" < /dev/null

python3 "$HERE/verdicts.py" "$W"
