#!/usr/bin/env bash
# lane2-cosmos-user.sh - the COSMOS User Guide (ND-60.163.4) items a user types, on lane 2: SINTRAN III
# VSX/500 L on nd100x, one machine, system 100 LANE2 (no link). Made for
# docs/measurements/cosmos-user-commands-lane2-2026-12-09.md; item ids as in sintranx src/docs/cosmos-coverage.md.
#
# Usage: lane2-cosmos-user.sh ct|rf OUT-DIR [CONNTO_PROG]
#   ct           CONNECT-TO: C-T: HELP,,, LIST-LOCAL-CHARACTER LIST-TIMEOUT-VALUES LIST-SYSTEMS, an unknown system,
#                command errors, EXIT, then CONNECT-TO LANE2 (itself), log in, one local character, WHO-IS-ON,
#                two local characters. Needs CONNTO_PROG, the host copy of (SYSTEM)COS-CONN-TO-E02:PROG.
#   g9           sintranx PLAN G9: CONNECT-TO by system number and with no name (CT2), SERVICE-PROGRAM and
#                CHANGE-LOCAL-CHARACTER (CT14), SCRIPT (CT15), a second CONNECT-TO inside a connection and from a
#                batch job (CT16). Needs CONNTO_PROG; the batch file CTB:BATC is written here.
#   rf           file commands given a name on another system (LIST-FILES, FILE-STATISTICS, CREATE-FILE,
#                DELETE-FILE, OPEN-FILE, COPY-FILE both ways, the .NAME and SYS.NAME forms, USER(PASSWORD)),
#                before and after the XMSG system is defined; SET-DEFAULT-REMOTE-SYSTEM, SET-REMOTE-MODE,
#                SET-LOCAL-MODE.
#   OUT-DIR      an empty work folder: the pack copy, OUT-DIR/session.log (raw console), OUT-DIR/transcript.txt
# Environment: ND100X (nd-session.sh), LANE2_PACK (default ~/repos/nd100x/ND5000.IMG, only read), NDTOOL.
# Every process started is stopped by its recorded PID at the end (nd-session.sh stop).

set -u
[ $# -ge 2 ] || { echo "usage: $0 ct|rf OUT-DIR [CONNTO_PROG]" >&2; exit 2; }
WHAT="$1"; OUT="$2"; PROG="${3:-}"
HERE="$(cd "$(dirname "$0")" && pwd)"
SES="$HERE/nd-session.sh"
PACK="${LANE2_PACK:-$HOME/repos/nd100x/ND5000.IMG}"
NDTOOL="${NDTOOL:-ndtool}"
T="$OUT/transcript.txt"; U=SYSTEM
die() { echo "lane2-cosmos-user: $*" >&2; bash "$SES" stop "$OUT" < /dev/null; exit 2; }
. "$HERE/lane2-lib.sh"
mkdir -p "$OUT" || exit 2
: > "$T"
cp "$PACK" "$OUT/ND5000.IMG" || die "cannot copy the pack"
chmod u+w "$OUT/ND5000.IMG"
lane2_machine_ini "$OUT"
if [ "$WHAT" = ct ] || [ "$WHAT" = g9 ]; then
    [ -f "$PROG" ] || die "ct needs CONNTO_PROG"
    "$NDTOOL" --put "$PROG" "SYSTEM/COS-CONN-TO-E02:PROG" "$OUT/ND5000.IMG" < /dev/null > "$OUT/put.log" 2>&1 \
        || die "ndtool could not put COS-CONN-TO-E02:PROG"
fi
if [ "$WHAT" = g9 ]; then
    # @ENTER SYSTEM,,, / @COS-CONN-TO-E02 LANE2 / @LOGOUT, CR line ends, even parity (as HLDB1:BATC)
    python3 -c '
import sys
t=b"@ENTER SYSTEM,,,\r@COS-CONN-TO-E02 LANE2\r@LOGOUT\r"
o=bytes(c|0x80 if bin(c).count("1")%2 else c for c in t)
open(sys.argv[1],"wb").write(o)' "$OUT/CTB.BATC"
    "$NDTOOL" --put "$OUT/CTB.BATC" "SYSTEM/CTB:BATC" "$OUT/ND5000.IMG" < /dev/null >> "$OUT/put.log" 2>&1 \
        || die "ndtool could not put CTB:BATC"
fi
lane2_boot_login

# on TEXT REGEX SECONDS: type TEXT and RETURN, wait for REGEX; k FORMAT QUIET: type exactly FORMAT (printf)
on() { ses send "$OUT" "$1"; ses expect "$OUT" "$2" "$3"; local rc=$?; ses quiet "$OUT" 2 20; note ">>> $1"; keep; return $rc; }
k() { ses keys "$OUT" "$1"; ses quiet "$OUT" "${2:-2}" 30; note ">>> keys $1"; keep; }
xmsg_system() {
    on "SET-AVAILABLE" "@" 30
    on "XMSG-COMMAND" "." 30
    on "DEFINE-LOCAL-SYSTEM 100" "Ok" 30
    on "DEFINE-REMOTE-NAME 100,LANE2,100" "Ok" 30
    on "EXIT" "@" 30
}
P='@ *$|[:?] *$'
rf_set() {
    on "LIST-FILES NOSUCH(SYSTEM).,," "$P" 60
    on "LIST-FILES LANE2(SYSTEM).,," "$P" 60
    on "LIST-FILES NOSUCH(SYSTEM).ABC:SYMB,," "$P" 60
    on "FILE-STATISTICS NOSUCH(SYSTEM).ABC:SYMB,," "$P" 60
    on "CREATE-FILE NOSUCH(SYSTEM).\"ABC:SYMB\",0" "$P" 60
    on "DELETE-FILE NOSUCH(SYSTEM).ABC:SYMB" "$P" 60
    on "COPY-FILE \"X1:SYMB\",NOSUCH(SYSTEM).ABC:SYMB" "$P" 60
    on "COPY-FILE NOSUCH(SYSTEM).\"ABC:SYMB\",X2:SYMB" "$P" 60
    on "OPEN-FILE NOSUCH(SYSTEM).ABC:SYMB,R" "$P" 60
    on "LIST-FILES .ABC,," "$P" 60
    on "LIST-FILES NOSUCH.ABC,," "$P" 60
    on "LIST-FILES NOSUCH(SYSTEM(PW)).ABC,," "$P" 60
}
case "$WHAT" in
ct)
    xmsg_system
    on "START-TADADM" "@" 30
    on "COS-CONN-TO-E02" "C-T:" 30
    on "HELP,,," "C-T:" 30
    on "LIST-LOCAL-CHARACTER" "C-T:" 30
    on "LIST-TIMEOUT-VALUES" "C-T:" 30
    on "LIST-SYSTEMS" "NAME" 30
    on "" "C-T:" 60
    on "LIST-SYSTEMS LANE2" "C-T:" 60
    on "CONNECT-TO NOSUCH" "C-T:" 60
    on "XYZZY" "C-T:" 30
    on "LIST" "C-T:" 30
    on "EXIT" "@" 30
    on "COS-CONN-TO-E02 LANE2" "idle" 60
    k '\033' 3
    k 'SYSTEM\r\r' 3
    k '\000' 1
    sleep 6
    on "WHO-IS-ON" "SYSTEM" 30
    k '\000' 0
    k '\000' 3
    ;;
g9)
    Q=': *$|> *$|\* *$|C-T: *$|@ *$|\? *$'
    xmsg_system
    on "START-TADADM" "@" 30
    note "==== CT2 by number ===="
    on "COS-CONN-TO-E02 100" "idle|C-T:|ERROR|rror" 60
    sleep 2; k '\000' 0; k '\000' 5
    note "==== CT2 no name ===="
    on "COS-CONN-TO-E02" "C-T:" 30
    on "CONNECT-TO" "$Q" 30
    on "" "$Q" 60
    on "CONNECT-TO 100" "idle|C-T:|ERROR|rror" 60
    sleep 2; k '\000' 0; k '\000' 5
    note "==== CT14 / CT15 ===="
    on "COS-CONN-TO-E02" "C-T:" 30
    on "SERVICE-PROGRAM" "$Q" 30
    on "HELP" "$Q" 30
    on "CHANGE-LOCAL-CHARACTER" "$Q" 30
    on "1" "$Q" 30
    on "LIST-LOCAL-CHARACTER" "$Q" 30
    on "SCRIPT" "$Q" 30
    on "" "$Q" 30
    on "EXIT" "$Q" 30
    on "LIST-LOCAL-CHARACTER" "$Q" 30
    on "SERVICE-PROGRAM" "$Q" 30
    on "CHANGE-LOCAL-CHARACTER 0" "$Q" 30
    on "EXIT" "$Q" 30
    on "EXIT" "@" 30
    note "==== CT16 inside a connection ===="
    on "COS-CONN-TO-E02 LANE2" "idle" 60
    k '\033' 3
    k 'SYSTEM\r\r' 5
    on "COS-CONN-TO-E02 LANE2" "$Q|idle" 60
    sleep 3; k '\000' 0; k '\000' 5
    on "" "$Q" 20
    on "LOGOUT" "$Q|ENTER" 30
    k '\000' 5
    on "" "@" 30
    note "==== CT16 batch ===="
    on "APPEND-BATCH 1,CTB:BATC,\"CTBO:SYMB\"" "@" 30
    sleep 40
    on "LIST-BATCH-PROCESS" "@" 30
    sleep 60
    on "LIST-BATCH-PROCESS" "@" 30
    ;;
rf)
    note "==== before XMSG system definitions ===="
    rf_set
    xmsg_system
    note "==== after DEFINE-LOCAL-SYSTEM 100 / DEFINE-REMOTE-NAME LANE2 ===="
    rf_set
    on "SET-DEFAULT-REMOTE-SYSTEM" "$P" 30
    on "NOSUCH" "$P" 30
    on "SYSTEM" "$P" 30
    on "" "$P" 30
    on "" "$P" 30
    on "LIST-FILES .ABC,," "$P" 60
    on "SET-REMOTE-MODE" "$P" 30
    on "SET-LOCAL-MODE" "$P" 30
    ;;
*) die "ct or rf" ;;
esac
bash "$SES" stop "$OUT" < /dev/null >> "$T"
echo "done: $T"
