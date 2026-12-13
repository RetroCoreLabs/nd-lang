#!/usr/bin/env bash
# real-link-chat.sh - link the ND-500 chat client or server with the REAL ND Linker B01 under
# nd500x, from the REAL compiler's objects, with the same libraries the real build used.
#
#   tools/chat/real-link-chat.sh client|server OUT.DOM        (WSL side)
#
# This is how tests/ndlink/chat/CHAT.real-header and CHATSV.real-header (the reference of the
# test ndlink_chat, src/ndtools/ndlink/tests/e2e_chat.c) were made: the first 4096 bytes of OUT.DOM.
#   client: LOAD CHAT, CHATARR, CHATLIB; SPECIAL-LOAD XMP-500-B02, INTERF, COBOL-85-LIB,
#           MON-CALL-LIB-A00, PLANC-LIB (each LIBRARY)
#   server: LOAD CHATSV, CHATLIB; SPECIAL-LOAD XMP-500-B02, MON-CALL-LIB-A00, PLANC-LIB
# The objects are the PLANC-500 G NRF files in tests/bytes/golden.
#
# Environment:
#   ND500X       the emulator (default ~/repos/nd500x/build/bin/nd500x)
#   VENDOR_ROOT  a SINTRAN root whose SYSTEM folder holds LINKER-B01.DOM (default ~/ND500USERS)
#   NPC_LIBS     the folder with the five library NRF files named above (default:
#                VENDOR_ROOT/SYSTEM; XMP-500-B02.NRF and INTERF.NRF are not in every root)
#   WORK         where the private root is made and removed again (default /tmp)
#   ORACLE_TIMEOUT seconds (default 600)
# The private root has its own SYSTEM folder of links to VENDOR_ROOT/SYSTEM and NPC_LIBS, and
# tools/sintran-users.json as USERS.JSON (ndmonlib needs the user named there). The linker's
# console text is kept as OUT.DOM.log. Exit 0 when the domain was made.
set -u
ND500X="${ND500X:-$HOME/repos/nd500x/build/bin/nd500x}"
VENDOR_ROOT="${VENDOR_ROOT:-$HOME/ND500USERS}"
NPC_LIBS="${NPC_LIBS:-$VENDOR_ROOT/SYSTEM}"
WORK="${WORK:-/tmp}"
ORACLE_TIMEOUT="${ORACLE_TIMEOUT:-600}"
[ $# -eq 2 ] || { echo "usage: real-link-chat.sh client|server OUT.DOM" >&2; exit 2; }
[ -x "$ND500X" ] || { echo "no $ND500X (set ND500X)" >&2; exit 2; }
[ -f "$VENDOR_ROOT/SYSTEM/LINKER-B01.DOM" ] || { echo "no LINKER-B01.DOM under $VENDOR_ROOT/SYSTEM" >&2; exit 2; }
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
GOLD="$REPO/tests/bytes/golden"
case "$1" in
client)
  NAME=RCHAT; OBJS="CHAT CHATARR CHATLIB"
  LIBS="XMP-500-B02 INTERF COBOL-85-LIB MON-CALL-LIB-A00 PLANC-LIB" ;;
server)
  NAME=RCHATSV; OBJS="CHATSV CHATLIB"
  LIBS="XMP-500-B02 MON-CALL-LIB-A00 PLANC-LIB" ;;
*) echo "client or server" >&2; exit 2 ;;
esac
for l in $LIBS; do
  [ -f "$NPC_LIBS/$l.NRF" ] || { echo "no $l.NRF in $NPC_LIBS (set NPC_LIBS)" >&2; exit 2; }
done
OUTABS="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")"
R="$WORK/real-link-chat-$$"
rm -rf "$R"; mkdir -p "$R/GUEST" "$R/SYSTEM"
for f in "$VENDOR_ROOT"/SYSTEM/*; do ln -s "$f" "$R/SYSTEM/$(basename "$f")"; done
for l in $LIBS; do ln -sf "$NPC_LIBS/$l.NRF" "$R/SYSTEM/$l.NRF"; done
cp "$REPO/tools/sintran-users.json" "$R/USERS.JSON" || exit 2
cmds="$(printf 'LINKER-B01\nOPEN-DOMAIN "%s"\n' "$NAME")"
for o in $OBJS; do
  cp "$GOLD/$o.NRF" "$R/GUEST/$o.NRF" || exit 2
  cmds="$cmds
LOAD $o"
done
for l in $LIBS; do
  cmds="$cmds
SPECIAL-LOAD (SYSTEM)$l LIBRARY"
done
cmds="$cmds
LIST-ENTRIES UNDEFINED
CLOSE YES,NO
EXIT
EXIT"
printf '%s\n' "$cmds" | timeout "$ORACLE_TIMEOUT" "$ND500X" --monitor --user GUEST --sintran-root "$R" \
  2> "$OUTABS.log.err" | sed -e 's/\x1b\[[0-9;]*[A-Za-z]//g' -e 's/\r//g' > "$OUTABS.log"
status=1
if [ -s "$R/GUEST/$NAME.DOM" ]; then
  cp --sparse=always "$R/GUEST/$NAME.DOM" "$OUTABS"; status=0
else
  echo "real-link-chat: the real linker made no $NAME.DOM (see $OUTABS.log)" >&2
fi
rm -rf "$R"
exit $status
