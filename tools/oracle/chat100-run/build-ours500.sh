#!/bin/bash
# build-ours500.sh OUTDIR - make the ND-500 chat CLIENT domain with OUR chain: planc (ND-500
# target), nd500-as -L, ndlink, from the chat sources of tests/corpus/ndinsight. Writes
# OUTDIR/OCHAT.DOM and prints its md5. The link line is the one of the real build for the client
# (CHAT, CHATARR, CHATLIB with the XMSG, screen, VTM, Monitor Call and PLANC libraries), the same
# as the real linker was given. Environment:
#   NPC_BUILD   the build folder with planc and src/ndtools/ndlink/ndlink   (default: build)
#   NPC_LIBS    the folder with XMP-500-B02.NRF INTERF.NRF COBOL-85-LIB.NRF MON-CALL-LIB-A00.NRF
#               PLANC-LIB.NRF (the SYSTEM user of an ND-500 root; there is no default)
# Written for the mixed run (docs/chat/status.md section 12).
set -eu
OUT=$1
S=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$S/../../.." && pwd)
B=${NPC_BUILD:-$REPO/build}
L=${NPC_LIBS:?NPC_LIBS is not set}
mkdir -p "$OUT"
cd "$REPO"
for NAME in CHAT CHATARR CHATLIB; do
  "$B/planc" -I tests/corpus/include tests/corpus/ndinsight/$NAME.PLNC -o "$OUT/$NAME.s" > "$OUT/$NAME.cc.log" 2>&1 < /dev/null
  echo "planc $NAME: exit $? ($(wc -l < "$OUT/$NAME.cc.log") lines of messages)"
  nd500-as -L -o "$OUT/$NAME.o" "$OUT/$NAME.s" > "$OUT/$NAME.as.log" 2>&1 < /dev/null
  echo "nd500-as $NAME: exit $?"
done
cd "$OUT"
"$B/src/ndtools/ndlink/ndlink" -v -o OCHAT.DOM CHAT.o CHATARR.o CHATLIB.o \
   -l "$L/XMP-500-B02.NRF" -l "$L/INTERF.NRF" -l "$L/COBOL-85-LIB.NRF" -l "$L/MON-CALL-LIB-A00.NRF" -l "$L/PLANC-LIB.NRF" \
   > OCHAT.link.log 2>&1 < /dev/null
echo "ndlink exit $?"
md5sum OCHAT.DOM
