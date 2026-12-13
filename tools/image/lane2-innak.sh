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
    lane2_term2_stop "$W/M"
    bash "$SES" stop "$W/M" < /dev/null 2>/dev/null
    [ -n "$PEERPID" ] && kill "$PEERPID" 2>/dev/null
    [ -n "${PORT:-}" ] && [ "$(cat "$LANE2_PORT_DIR/$PORT" 2>/dev/null)" = "$$" ] && rm -f "$LANE2_PORT_DIR/$PORT"
}
die() { echo "lane2-innak: $*" >&2; stop_all; exit 2; }
PORT="$(lane2_pick_port)" || die "no free port"
cp "$PACK" "$W/M/ND5000.IMG" || die "cannot copy the pack"
# PUT_FILES="HOSTFILE=USER/NAME:TYPE;...": files put on the private pack copy before the boot (ndtool
# --put), e.g. a probe program built by lane2-nd100.sh, to be run by AT_AFTER.
if [ -n "${PUT_FILES:-}" ]; then
    readarray -d ';' -t puts < <(printf '%s' "$PUT_FILES")
    for p in "${puts[@]}"; do
        "${NDTOOL:-ndtool}" --put "${p%%=*}" "${p#*=}" "$W/M/ND5000.IMG" < /dev/null >> "$W/put.log" 2>&1 \
            || die "ndtool could not put $p"
    done
fi
lane2_machine_ini "$W/M"
# TWO="LINE1;LINE2": two letters at once. Terminal 2 (telnet, lane2-term2.py) logs in as SYSTEM and
# starts XMSG-COMMAND after the set-up; then LINE1 is typed on the console and LINE2 on terminal 2
# without waiting for an answer between them (e.g. "DEFINE-SYSTEM-ROUTE 901,903,100;DEFINE-SYSTEM-ROUTE
# 901,904,100", each a letter to 901's XROUT).
[ -n "${TWO:-}" ] && { lane2_term2_ini "$W/M" auto || die "no telnet port"; }
printf '\n[controller.hdlc.1]\nenabled = yes\nmode = client\nhost = 127.0.0.1\nport = %s\n' "$PORT" >> "$W/M/machine.ini"
"$PEER" ${PEER_ARGS:-} "$PORT" 901 100 < "$SCRIPT" > "$W/peer.log" 2>&1 &
PEERPID=$!
OUT="$W/M"; T="$W/M.txt"; U=SYSTEM
lane2_boot_login
on() {
    local rc
    ses send "$OUT" "$1"; ses expect "$OUT" "$2" "$3"; rc=$?
    # The wall time the answer was first seen: expect looks every 0.1 s, so the text came at most
    # about 0.1 s before this (the "answered at" note in type_lines comes after the quiet wait below,
    # 1-2 s later, and is only an upper bound).
    note "seen at $(date +%s.%N): $1"
    ses quiet "$OUT" 1 10; keep; [ $rc -eq 0 ] || note "no '$2' within $3 s after: $1"; return $rc
}
on "SET-AVAILABLE" "@" 30
# AT_LINES: commands typed at the @ prompt before XMSG-COMMAND, separated by ';' (e.g. START-TADADM,
# so the peer in --tad mode can log in); each waits up to 60 s for the next @.
if [ -n "${AT_LINES:-}" ]; then
    readarray -d ';' -t at_lines < <(printf '%s' "$AT_LINES")
    for line in "${at_lines[@]}"; do on "$line" "@" 60; done
fi
# PEER_ARGS: put in front of the peer's own arguments (--tad for a TAD session from the peer).
on "XMSG-COMMAND" "." 30
[ "$SETUP" = noremote ] || on "DEF-REMOTE,,D901 901" "Ok|error" 30
# The friend is made before START-LINK: the peer's script starts as soon as LAPB is up.
if [ "$SETUP" = full ]; then on "DEFINE-FRIEND-SYSTEM" "System" 30; on "D901" "Ok|error" 30; fi
on "START-LINK,1360,,,-1,," "Ok" 30
note "set-up done $(date +%s.%N)"
# AFTER_LINK: XMSG-COMMAND lines typed right after START-LINK, separated by ';' (e.g.
# "DEFINE-SYSTEM-ROUTE 901,903,100", which makes lane 2 send a letter to 901's XROUT).
# MID_AT / MID: MID_AT seconds after the set-up, the lines of MID are typed the same way
# (e.g. "LIST-SYSTEMS" for the State column while the peer still runs). Each line waits up to
# 120 s for Ok, error, a question or the X-C: prompt; a line that gets none is noted and the next goes.
# list_systems: LIST-SYSTEMS asks two questions, "XROUT system?" and then "System?"
# (xmsg-command-lane2-2026-12-09.md; lane2-drop.sh answers them the same way); RETURN to each gives
# every system, then the X-C: prompt. Each RETURN waits for its own question, so neither is taken
# as a new command line.
list_systems() {
    on "LIST-SYSTEMS" "XROUT system" 30 || return 1
    on "" "System" 30 || return 1
    on "" "X-C:" 60
}
type_lines() {
    # readarray keeps empty fields (an empty answer is a RETURN); a plain for over $1 drops them.
    # A line LIST-SYSTEMS is the whole dialog (list_systems), with its RETURN.
    local line lines=()
    readarray -d ';' -t lines < <(printf '%s' "$1")
    for line in "${lines[@]}"; do
        if [ "$line" = LIST-SYSTEMS ]; then list_systems; else on "$line" "Ok|error|\?|X-C:" 120; fi
        # the wall time of the answer, to set against the peer's log (its START line has the wall time)
        note "answered at $(date +%s.%N): $line"
    done
}
if [ -n "${TWO:-}" ]; then
    lane2_term2_start "$W/M" auto || die "no second terminal"
    # nd100x's telnet server first offers a menu of terminals; RETURN takes the next free one (boot S:
    # an ESCAPE at the menu connected terminal 39 and SINTRAN answered nothing to the log-in after it).
    t2expect "Select terminal" 20 || note "terminal 2: no terminal menu"
    t2keys '\r'; t2expect "Connected" 20 || note "terminal 2: not connected"; t2quiet 1 5
    t2keys '\033'; t2expect "ENTER" 30 || note "terminal 2: no ENTER after ESCAPE"
    t2keys 'SYSTEM\r\r'; t2expect "@" 30 || note "terminal 2: no @ after the log-in"; t2quiet 2 20
    t2send "XMSG-COMMAND"; t2expect "X-C:|\." 30 || note "terminal 2: no XMSG-COMMAND prompt"
    t2quiet 2 20
    note "terminal 2 so far: $(t2clean < "$W/M/term2.log" | tail -5 | tr '
' '|')"
    L1="${TWO%%;*}"; L2="${TWO#*;}"
    note "TWO at $(date +%s.%N): console $L1, terminal 2 $L2"
    # TWO_GAP: seconds between the console line and terminal 2's (default 0: both at once)
    ses send "$OUT" "$L1"; sleep "${TWO_GAP:-0}"; note "terminal 2 line at $(date +%s.%N)"; t2send "$L2"
fi
[ -n "${AFTER_LINK:-}" ] && type_lines "$AFTER_LINK"
if [ -n "${MID:-}" ]; then
    sleep "${MID_AT:-0}"; note "MID at $(date +%s.%N)"; type_lines "$MID"
fi
# AT_AFTER: lines typed after MID, separated by ';', each waiting up to 400 s for the @ prompt:
# EXIT first leaves XMSG-COMMAND, then e.g. a probe program put there by PUT_FILES.
if [ -n "${AT_AFTER:-}" ]; then
    readarray -d ';' -t at_after < <(printf '%s' "$AT_AFTER")
    for line in "${at_after[@]}"; do on "$line" "@" 400; note "answered at $(date +%s.%N): $line"; done
fi
# Let the peer play its script; it ends by itself (quit) or is stopped here.
wait "$PEERPID"; PEERPID=""
[ -z "${AT_AFTER:-}" ] && list_systems
[ -n "${TWO:-}" ] && t2clean < "$W/M/term2.log" > "$W/term2.txt"
ses all "$OUT" >> "$W/M.all.txt"
stop_all
echo "done: $W"
