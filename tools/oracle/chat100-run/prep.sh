#!/bin/bash
# prep.sh RUNDIR - a fresh run folder for a SINTRAN boot of the ND-100 chat: a COPY of
# ND-PLANC.IMG as pack.IMG, its own configuration mine.ini, and the four chat program files
# (ours O..., the real ones R...) put on user SYSTEM of the copy with ndtool. Nothing outside
# RUNDIR is written; the image itself is only read.
#
# Written in round eleven (docs/chat/status.md 11c). The program files are the ones the gate
# (e2e_nd100) made with the real BRF-LINKER: its run folder holds OCHAT/OCHAT.PROG,
# RCHAT/RCHAT.PROG and the same for CHATSV. Environment:
#   ND100_IMAGE_DIR  the folder with ND-PLANC.IMG and machine.ini   (default: ~/nd-planc-image)
#   E2E_RUN          the run folder of the gate        (default: build/src/planc/be-nd100/e2e/run)
# Then: start100.sh RUNDIR PORT, pair100.sh RUNDIR PORT SERVER CLIENT TAG, stop.sh RUNDIR.
set -eu
RUN=$1
IMGDIR=${ND100_IMAGE_DIR:-$HOME/nd-planc-image}
GATE=${E2E_RUN:-build/src/planc/be-nd100/e2e/run}
mkdir -p "$RUN"
cp "$IMGDIR/ND-PLANC.IMG" "$RUN/pack.IMG"
sed 's/ND-PLANC.IMG/pack.IMG/' "$IMGDIR/machine.ini" > "$RUN/mine.ini"
grep -n 'disk0' "$RUN/mine.ini"
for n in CHAT CHATSV; do
  for p in O R; do
    f="$GATE/$p$n/$p$n.PROG"
    [ -f "$f" ] || { echo "missing $f (run the gate first)"; exit 1; }
    cp "$f" "$RUN/$p$n.PROG"
    ndtool --put "$RUN/$p$n.PROG" "SYSTEM/$p$n:PROG" "$RUN/pack.IMG" < /dev/null
  done
done
ndtool -t "$RUN/pack.IMG" < /dev/null | grep -a -E 'CHAT' | head
