#!/usr/bin/env bash
# nd500-fact.sh - link hand-made NRF files with the REAL ND Linker B01 (under nd500x) in a
# private SINTRAN root, and print what the linker said and what it wrote.
#
#   nd500-fact.sh NAME [LOAD...]     NAME.NRF (and every LOAD.NRF) from the folder NRFDIR
#                                    (default: ./nrf-cases). The domain is called NAME; the
#                                    LOAD commands are NAME, or the given names in that order.
#
# What it does: a private root in WORK (default ~/npc-docfacts) = a symlink SYSTEM to the
# vendor root's SYSTEM (only read) and an empty user GUEST; the NRF files are copied into
# GUEST; the linker is driven as docs/ndlink/measurements.md says: LINKER-B01, OPEN-DOMAIN,
# LOAD, CLOSE YES,NO, EXIT. It prints the linker's console text (escape codes removed), then
# program bytes 0 to 31 of the domain file (the program segment starts at file byte 402000H,
# docs/ndlink/measurements.md section 3) and the first bytes of the link information area
# (202000H). The emulator is started by this script and stopped by its PID (timeout(1)).
#
# PRE_CLOSE: extra linker lines typed before CLOSE (for example SET-TRAP-CONDITION ...).
# Environment: ND500X, VENDOR_ROOT (default ~/ND500USERS), WORK, NRFDIR, KEEP=1 keeps the domain.
set -u
NAME="${1:?usage: nd500-fact.sh NAME [LOAD...]}"; shift
LOADS="${*:-$NAME}"
ND500X="${ND500X:-$HOME/repos/nd500x/build/bin/nd500x}"
VENDOR_ROOT="${VENDOR_ROOT:-$HOME/ND500USERS}"
WORK="${WORK:-$HOME/npc-docfacts}"
NRFDIR="${NRFDIR:-./nrf-cases}"
R="$WORK/root"
rm -rf "$R"; mkdir -p "$R/GUEST"
ln -s "$VENDOR_ROOT/SYSTEM" "$R/SYSTEM"
for f in $LOADS; do cp "$NRFDIR/$f.NRF" "$R/GUEST/$f.NRF" || exit 2; done
{
  printf 'LINKER-B01\nOPEN-DOMAIN "%s"\n' "$NAME"
  for f in $LOADS; do printf 'LOAD %s\n' "$f"; done
  [ -n "${PRE_CLOSE:-}" ] && printf '%s
' "$PRE_CLOSE"
  printf 'CLOSE YES,NO
EXIT
'
} > "$WORK/in.$NAME"
timeout 120 "$ND500X" --monitor --user GUEST --sintran-root "$R" < "$WORK/in.$NAME" 2>&1 \
  | sed -e 's/\x1b\[[0-9;]*[A-Za-z]//g' -e 's/\r//g' -e 's/  */ /g' | sed -n '/ND LINKER, Version/,$p'
echo "--- domain header, bytes 0-15 (VERSION 04H, REVISION 05H, FLAGS 06H, LINKLOCK 00H-03H):"
xxd -l 16 "$R/GUEST/$NAME.DOM"
echo "--- program segment, bytes 0-31 (file byte 402000H):"
xxd -s $((0x402000)) -l 32 "$R/GUEST/$NAME.DOM"
echo "--- link information area, first 64 bytes (file byte 202000H):"
xxd -s $((0x202000)) -l 64 "$R/GUEST/$NAME.DOM"
[ "${KEEP:-0}" = 1 ] && cp "$R/GUEST/$NAME.DOM" "$WORK/$NAME.DOM"
rm -rf "$R" "$WORK/in.$NAME"
