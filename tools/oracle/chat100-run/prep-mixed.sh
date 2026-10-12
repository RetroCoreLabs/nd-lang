#!/bin/bash
# prep-mixed.sh RUNDIR - a fresh run folder for the MIXED chat run: the chat CLIENT is an ND-500
# domain (:DOM, run by the ND-5000) and the chat SERVER is an ND-100 program (:PROG, run on the
# ND-100). A COPY of ND-PLANC.IMG becomes RUNDIR/pack.IMG with its own configuration mine.ini,
# and four files are put on user SYSTEM of the copy with ndtool:
#   RCHAT:DOM   the ND-500 client made by the real PLANC-500 G and the real ND Linker
#   OCHAT:DOM   the ND-500 client made by ours (plancc, nd500-as -L, ndlink)
#   RCHATSV:PROG  the ND-100 server loaded by the real BRF-LINKER from the real compiler's objects
#   OCHATSV:PROG  the ND-100 server loaded by the real BRF-LINKER from OUR objects
# Nothing outside RUNDIR is written; the image itself is only read. Written for the mixed run
# (docs/chat/status.md section 12). Environment (no defaults for the first two files, since
# the domains are made outside the repository, by the scripts named in section 11 of the status):
#   R500DOM  O500DOM  the two client domains
#   RSVPROG  OSVPROG  the two server program files (default for RSVPROG: tests/nd100-golden/CHATSV.PROG)
#   ND100_IMAGE_DIR   the folder with ND-PLANC.IMG and machine.ini (default ~/nd-planc-image)
set -eu
RUN=$1
S=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$S/../../.." && pwd)
IMGDIR=${ND100_IMAGE_DIR:-$HOME/nd-planc-image}
RSVPROG=${RSVPROG:-$REPO/tests/nd100-golden/CHATSV.PROG}
for v in R500DOM O500DOM OSVPROG; do
  eval "f=\${$v:-}"
  [ -n "$f" ] && [ -f "$f" ] || { echo "$v is not set or is not a file"; exit 1; }
done
[ -f "$RSVPROG" ] || { echo "RSVPROG $RSVPROG is not a file"; exit 1; }
mkdir -p "$RUN"
cp "$IMGDIR/ND-PLANC.IMG" "$RUN/pack.IMG"; chmod u+w "$RUN/pack.IMG"
sed 's/ND-PLANC.IMG/pack.IMG/' "$IMGDIR/machine.ini" > "$RUN/mine.ini"
grep -n 'disk0' "$RUN/mine.ini"
ndtool --put "$R500DOM" "SYSTEM/RCHAT:DOM" "$RUN/pack.IMG" < /dev/null | tail -1
ndtool --put "$O500DOM" "SYSTEM/OCHAT:DOM" "$RUN/pack.IMG" < /dev/null | tail -1
ndtool --put "$RSVPROG" "SYSTEM/RCHATSV:PROG" "$RUN/pack.IMG" < /dev/null | tail -1
ndtool --put "$OSVPROG" "SYSTEM/OCHATSV:PROG" "$RUN/pack.IMG" < /dev/null | tail -1
ndtool -t "$RUN/pack.IMG" < /dev/null | grep -a -E 'CHAT' | head
