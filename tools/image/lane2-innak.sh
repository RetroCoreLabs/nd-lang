#!/usr/bin/env bash
# lane2-innak.sh - one lane-2 SINTRAN (system 100) linked to tools/xmsg-peer/xmsg_peer (system 901),
# which plays a script of SINTRAN frames and logs every LAPB frame both ways with its time.
# Made for docs/measurements/xmsg-innak-lane2-2026-12-12.md: when does SINTRAN answer a 19h with an
# INNAK (17h) instead of a 13h.
#
# Usage: lane2-innak.sh WORKDIR PEER_SCRIPT SETUP
#   SETUP  full    XMSG-COMMAND DEF-REMOTE,,D901 901 + START-LINK + DEFINE-FRIEND-SYSTEM D901
#          nofriend    the same without DEFINE-FRIEND-SYSTEM
#          noremote    START-LINK only
# Environment: ND100X (default ~/repos/nd100x/build/bin/nd100x), XMSG_PEER (the built peer, default
# /tmp/xm3/xmsg_peer), LANE2_PACK (only read). The peer's port is picked by lane2_pick_port.
# Output in WORKDIR: peer.log (the frames), M/ (the session), M.txt (the console).
set -u
[ $# -eq 3 ] || { echo "usage: $0 WORKDIR PEER_SCRIPT full|nofriend|noremote" >&2; exit 2; }
W="$1"; SCRIPT="$2"; SETUP="$3"
HERE="$(cd "$(dirname "$0")" && pwd)"
SES="$HERE/nd-session.sh"
export ND100X="${ND100X:-$HOME/repos/nd100x/build/bin/nd100x}"
PACK="${LANE2_PACK:-$HOME/repos/nd100x/ND5000.IMG}"
PEER="${XMSG_PEER:-/tmp/xm3/xmsg_peer}"
mkdir -p "$W/M" || exit 2
PEERPID=""
. "$HERE/lane2-lib.sh"
stop_all() {
    bash "$SES" stop "$W/M" < /dev/null 2>/dev/null
    [ -n "$PEERPID" ] && kill "$PEERPID" 2>/dev/null
    [ -n "${PORT:-}" ] && [ "$(cat "$LANE2_PORT_DIR/$PORT" 2>/dev/null)" = "$$" ] && rm -f "$LANE2_PORT_DIR/$PORT"
}
die() { echo "lane2-innak: $*" >&2; stop_all; exit 2; }
PORT="$(lane2_pick_port)" || die "no free port"
cp "$PACK" "$W/M/ND5000.IMG" || die "cannot copy the pack"
lane2_machine_ini "$W/M"
printf '\n[controller.hdlc.1]\nenabled = yes\nmode = client\nhost = 127.0.0.1\nport = %s\n' "$PORT" >> "$W/M/machine.ini"
"$PEER" "$PORT" 901 100 < "$SCRIPT" > "$W/peer.log" 2>&1 &
PEERPID=$!
OUT="$W/M"; T="$W/M.txt"; U=SYSTEM
lane2_boot_login
on() {
    local rc
    ses send "$OUT" "$1"; ses expect "$OUT" "$2" "$3"; rc=$?
    ses quiet "$OUT" 1 10; keep; [ $rc -eq 0 ] || note "no '$2' within $3 s after: $1"; return $rc
}
on "SET-AVAILABLE" "@" 30
on "XMSG-COMMAND" "." 30
[ "$SETUP" = noremote ] || on "DEF-REMOTE,,D901 901" "Ok|error" 30
# The friend is made before START-LINK: the peer's script starts as soon as LAPB is up.
if [ "$SETUP" = full ]; then on "DEFINE-FRIEND-SYSTEM" "System" 30; on "D901" "Ok|error" 30; fi
on "START-LINK,1360,,,-1,," "Ok" 30
note "set-up done $(date +%s.%N)"
# Let the peer play its script; it ends by itself (quit) or is stopped here.
wait "$PEERPID"; PEERPID=""
on "LIST-SYSTEMS" "XROUT system|\." 30; on "" "\." 30
ses all "$OUT" >> "$W/M.all.txt"
stop_all
echo "done: $W"
