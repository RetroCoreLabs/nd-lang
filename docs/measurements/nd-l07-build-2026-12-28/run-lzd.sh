#!/usr/bin/env bash
# run-lzd.sh OUT-DIR NAME: one lane-2 boot (SINTRAN III VSX/500 L on a private copy of ND5000.IMG, whose segment 7
# is DMAC-1915G), logged in as SYSTEM; probes/NAME.mac goes on the pack as (SYSTEM)NAME:MAC and is assembled with
# the SINTRAN command DMAC: )9ASSM NAME:MAC,1,"NAME:BRF" (listing on the terminal), then )9TSS.
# The BRF comes back in OUT-DIR/back. One probe per boot, so no symbols are left from an earlier assembly.
# Run from the repository root.
set -u
D=docs/measurements/nd-l07-build-2026-12-28
OUT="$1"; N="$2"
mkdir -p "$OUT"
C="$OUT/$N.cmds"
printf 'DMAC-|PROTECTED|NOT\t30\tDMAC\nDIAGNOSTICS|ERROR\t120\t)9ASSM %s:MAC,1,"%s:BRF"\nIN:@\t30\t)9TSS\n' "$N" "$N" > "$C"
ND_WORK_USER=SYSTEM LANE2_FILES="$D/probes/$N.mac=SYSTEM/$N:MAC" bash tools/image/lane2-commands.sh "$OUT/run" "$C" </dev/null
echo "exit $?"
