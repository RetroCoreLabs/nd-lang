#!/usr/bin/env bash
# simula100-oracle.sh - run SIMULA sources through the REAL TPH SIMULA compiler (ND 10058, level 4)
# under SINTRAN III on nd100x.
#
#   SINTRAN III (booted from a COPY of an SMD pack image)
#   SIMULA (N10-SIMULA:BPUN from floppy ND-10058O, made a reentrant subsystem with
#   DUMP-REENTRANT SIMULA 0 0, as the floppy's DRC-LOAD:MODE does)   source :SYMB -> listing, run
#
# The ND-100 twin of npl-oracle.sh for SIMULA. There is no SIMULA compiler of our own; this is
# the reference only (docs/measurements/simula-nd100-2026-12-14.md). The nd100x shell lane
# (--shell) cannot start this compiler: it is a :BPUN that does not start by itself, and the
# shell has no DUMP-REENTRANT, PLACE-BINARY or GOTO-USER (measured 2026-12-14).
#
# Usage:
#   simula100-oracle.sh <file.sim> [out-dir]              one source, one boot
#   simula100-oracle.sh --batch <out-root> <file.sim>...  many sources, ONE boot; results in <out-root>/<NAME>/
#   The source holds its own lines only; the compiler stops at its end of file.
#
# Environment (no machine path beyond ~):
#   ND100X, NDTOOL                 as in npl-oracle.sh
#   ND100_IMAGE     the pack (default: ~/repos/nd100x/BIGDISK0-K-100.IMG; only read, a copy is booted)
#   ND100_WORK      where the run directory is made (default: ~/npc-simula-oracle)
#   SIMULA_FLOPPY   the ND-10058O floppy image, plain or .gz
#                   (default: ~/repos/norskdata-software-archive/images/9835fd230b057293aa95307064e70ce3/NDDISK22.img.gz)
#   SIMULA_USER     the user whose folder holds the sources and the compiler BPUN (default: SIMU,
#                   added to the pack copy); the run logs in as SYSTEM for DUMP-REENTRANT, then as
#                   SIMULA_USER, and compiles (SIMULA_USER)NAME
#   SIMULA_SYSTEM_FILES  the floppy files that go under SYSTEM (default: SIMERC:DATA SIMRT3:SIM SIMBASE3:SIM);
#                   the others go under SIMULA_USER (see the note at the put below)
#   SIMULA_MACHINE  lane2 (default) or k. k: ND-100/CX booting ND100_IMAGE (SINTRAN III K). Its SYSTEM has room for 3
#                   files only, so programs that need SIMSET3, SIMULA3 or SIMMAT under SYSTEM do not load.
#                   lane2: the lane-2 machine of tools/image/lane2-lib.sh booting ~/repos/nd100x/ND5000.IMG
#                   (SINTRAN III VSX/500 L), every floppy file under SYSTEM as DRC-LOAD:MODE puts them
#   SIMULA_OPTIONS  letters for >SETOPT before each compile (default: SV = source listing, run after compile)
#   SIMULA_CMDS     compiler commands typed at > after SETOPT, before COMPILE, split by "|";
#                   @NAME is replaced by the source's name (example: "LIST (SIMU)@NAME:LIST")
#   SIMULA_PRE      commands typed at @ after log-in, before the install, split by "|" (default: none)
#   SIMULA_POST     commands typed at @ after each compile, split by "|", @NAME as in SIMULA_CMDS;
#                   their text goes to post.log (example: "(SIMU)@NAME" runs a saved :PROG)
#   SIMULA_PROG     1: an empty (SIMULA_USER)NAME:PROG is put on the pack for each source (for ">PROG")
#   SIMULA_TIMEOUT  seconds for one compile and run (default: 120)
#   SIMULA_INPUT    text typed at the program after COMPILE, "|" ends a line (default: none)
#   ND100_BOOT_TIMEOUT, ND100_BOOT_MARK, ND100_KEEP   as in npl-oracle.sh
#
# Each output directory receives:
#   NAME.SYMB     the source as given to the compiler (CR LF, 7-bit)
#   compile.log   console text from COMPILE to the next @ (listing, errors, program output)
#   commands.log  console text of SIMULA_CMDS, when given
#   status        0 the compiler came back to @, 2 it did not (ESCAPE was typed)
# The out-root (batch) or the output directory (one source) also gets setup.log: the text of
# SIMULA_PRE and of DUMP-REENTRANT.
# Exit status: 0 all came back, 1 some did not, 2 set-up fault.
#
# Lock: every run holds /tmp/simula100-oracle.lock (one SIMULA oracle at a time). The emulator is
# started once, its PID is recorded, and it is stopped by that PID only.

set -u

ND100X="${ND100X:-$HOME/repos/nd100x/build/bin/nd100x}"
NDTOOL="${NDTOOL:-ndtool}"
ND100_IMAGE="${ND100_IMAGE:-$HOME/repos/nd100x/BIGDISK0-K-100.IMG}"
ND100_WORK="${ND100_WORK:-$HOME/npc-simula-oracle}"
SIMULA_FLOPPY="${SIMULA_FLOPPY:-$HOME/repos/norskdata-software-archive/images/9835fd230b057293aa95307064e70ce3/NDDISK22.img.gz}"
SIMULA_USER="${SIMULA_USER:-SIMU}"
SIMULA_SYSTEM_FILES="${SIMULA_SYSTEM_FILES:-SIMERC:DATA SIMRT3:SIM SIMBASE3:SIM}"
SIMULA_OPTIONS="${SIMULA_OPTIONS-SV}"
SIMULA_CMDS="${SIMULA_CMDS:-}"
SIMULA_PRE="${SIMULA_PRE:-}"
SIMULA_POST="${SIMULA_POST:-}"
SIMULA_TIMEOUT="${SIMULA_TIMEOUT:-120}"
SIMULA_INPUT="${SIMULA_INPUT:-}"
ND100_BOOT_TIMEOUT="${ND100_BOOT_TIMEOUT:-180}"
ND100_BOOT_MARK="${ND100_BOOT_MARK-START COSMOS BASIC MODULE}"
ND100_KEEP="${ND100_KEEP:-0}"
SIMULA_MACHINE="${SIMULA_MACHINE:-lane2}"
HERE="$(cd "$(dirname "$0")" && pwd)"
if [ "$SIMULA_MACHINE" = "lane2" ]; then
    ND100_IMAGE="${ND100_IMAGE_LANE2:-$HOME/repos/nd100x/ND5000.IMG}"
    ND100_BOOT_MARK="${ND100_BOOT_MARK_LANE2:-MTAD server initiated}"
    SIMULA_SYSTEM_FILES="${SIMULA_SYSTEM_FILES_LANE2:-SIMERC:DATA SIMERR:DATA SIMRT3:SIM SIMBASE3:SIM SIMSET3:SIM SIMULA3:SIM SIMRAND3:SIM SIMMAT:SIM}"
fi
LOCK="${SIMULA_LOCK:-/tmp/simula100-oracle.lock}"

die() { echo "simula100-oracle: $*" >&2; exit 2; }

if [ -z "${SIMULA_ORACLE_LOCKED:-}" ]; then
    export SIMULA_ORACLE_LOCKED=1
    exec flock "$LOCK" "$0" "$@"
fi

BATCH=0
if [ "${1:-}" = "--batch" ]; then
    BATCH=1
    [ $# -ge 3 ] || die "usage: simula100-oracle.sh --batch <out-root> <file.sim>..."
    OUTROOT="$2"; shift 2
else
    [ $# -ge 1 ] && [ $# -le 2 ] || die "usage: simula100-oracle.sh <file.sim> [out-dir]"
fi
[ -x "$ND100X" ] || die "nd100x not found or not executable: $ND100X (set ND100X)"
command -v "$NDTOOL" >/dev/null 2>&1 || die "ndtool not found: $NDTOOL (set NDTOOL)"
[ -f "$ND100_IMAGE" ] || die "no such image: $ND100_IMAGE (set ND100_IMAGE)"
[ -f "$SIMULA_FLOPPY" ] || die "no SIMULA floppy: $SIMULA_FLOPPY (set SIMULA_FLOPPY)"

SRCS=(); NAMES=(); OUTS=()
if [ "$BATCH" -eq 1 ]; then SRCS=("$@"); else SRCS=("$1"); fi
for s in "${SRCS[@]}"; do
    [ -f "$s" ] || die "no such file: $s"
    b="$(basename "$s")"
    # SINTRAN file names: upper case, letters, digits and '-' only, at most 16 characters
    n="$(echo "${b%.*}" | tr '[:lower:]' '[:upper:]' | tr -c 'A-Z0-9-\n' '-')"
    [ ${#n} -le 16 ] || die "name $n is longer than 16 characters"
    for seen in "${NAMES[@]:-}"; do [ "$seen" = "$n" ] && die "two sources with the name $n"; done
    NAMES+=("$n")
    if [ "$BATCH" -eq 1 ]; then OUTS+=("$OUTROOT/$n"); else OUTS+=("${2:-./oracle-out/simula/$n}"); fi
done

mkdir -p "$ND100_WORK" || die "cannot create $ND100_WORK"
RUN="$ND100_WORK/run.$$"
mkdir -p "$RUN" || die "cannot create $RUN"
IMG="$RUN/pack.IMG"; LOG="$RUN/session.log"; FIFO="$RUN/keys.fifo"
PID=""; EMU=""

stop_emulator() {
    local p
    for p in $EMU $PID; do [ -n "$p" ] && kill "$p" 2>/dev/null; done
    [ -n "$PID" ] && wait "$PID" 2>/dev/null
    for p in $EMU $PID; do
        if [ -n "$p" ] && kill -0 "$p" 2>/dev/null; then sleep 1; kill -9 "$p" 2>/dev/null; fi
    done
    PID=""; EMU=""
}
cleanup() {
    stop_emulator
    exec 3>&- 2>/dev/null
    if [ "$ND100_KEEP" = "1" ]; then echo "simula100-oracle: run directory kept: $RUN" >&2; else rm -rf "$RUN"; fi
}
trap cleanup EXIT
trap 'exit 2' INT TERM

cp "$ND100_IMAGE" "$IMG" || die "cannot copy the image to $IMG"
chmod u+w "$IMG"

# The floppy's files onto the pack copy, with the names DRC-LOAD:MODE gives them (the -O dropped).
case "$SIMULA_FLOPPY" in *.gz) zcat "$SIMULA_FLOPPY" > "$RUN/floppy.img" ;; *) cp "$SIMULA_FLOPPY" "$RUN/floppy.img" ;; esac \
    || die "cannot read the floppy"
mkdir -p "$RUN/fl"
"$NDTOOL" -x -o "$RUN/fl" -F 'SYSTEM/*' "$RUN/floppy.img" < /dev/null > /dev/null 2>&1
[ -f "$RUN/fl/N10-SIMULA-O.BPUN" ] || die "the floppy has no (SYSTEM)N10-SIMULA-O:BPUN"
# SYSTEM on BIGDISK0-K-100 holds 253 files: room for 3 in its one object block. Files ndtool put
# into a second object block (--giveobjblocks) were not seen by SINTRAN K (measured 2026-12-14:
# LIST-FILES (SYSTEM)SIM showed only the two that fit, COMPILE answered NO SUCH FILE NAME), so only
# the files of SIMULA_SYSTEM_FILES go under SYSTEM; the compiler BPUN and the rest go under
# SIMULA_USER. The compiler opens (SYSTEM)SIMERC:DATA by name.
put() { "$NDTOOL" --put "$1" "$2" "$IMG" < /dev/null > "$RUN/put.log" 2>&1 || die "cannot put $2: $(tail -1 "$RUN/put.log")"; }
if ! "$NDTOOL" -u "$IMG" < /dev/null 2>/dev/null | grep -a -q -E "^ *\[[0-9]+\] +$SIMULA_USER +"; then
    "$NDTOOL" --useradd "$SIMULA_USER" 3000 "$IMG" < /dev/null > "$RUN/useradd.log" 2>&1 \
        || die "cannot add user $SIMULA_USER (see $RUN/useradd.log)"
fi
put "$RUN/fl/N10-SIMULA-O.BPUN" "$SIMULA_USER/N10-SIMULA:BPUN"
put "$RUN/fl/S-LOAD-O.PROG" "$SIMULA_USER/S-LOAD:PROG"
for f in SIMRT3:SIM SIMBASE3:SIM SIMSET3:SIM SIMULA3:SIM SIMRAND3:SIM SIMMAT:SIM SIMERR:DATA SIMERC:DATA; do
    case " $SIMULA_SYSTEM_FILES " in *" $f "*) u=SYSTEM ;; *) u="$SIMULA_USER" ;; esac
    put "$RUN/fl/${f%%:*}-O.${f##*:}" "$u/$f"
done

# Sources onto the pack: CR LF line ends, 7-bit, even parity in bit 7 (as SINTRAN keeps text), type :SYMB.
even() { python3 -I -c 'import sys
d = open(sys.argv[1], "rb").read()
open(sys.argv[2], "wb").write(bytes(b & 127 | (bin(b & 127).count("1") & 1) << 7 for b in d))' "$1" "$2"; }
i=0
for s in "${SRCS[@]}"; do
    n="${NAMES[$i]}"; o="${OUTS[$i]}"
    mkdir -p "$o" || die "cannot create $o"
    rm -f "$o/$n.SYMB" "$o/compile.log" "$o/commands.log" "$o/post.log" "$o/status" "$o/setup.log"
    tr -d '\r' < "$s" | sed 's/$/\r/' | tr -d '\200-\377' > "$o/$n.SYMB"
    even "$o/$n.SYMB" "$RUN/$n.SYMB" || die "python3 could not set the parity of $n:SYMB"
    put "$RUN/$n.SYMB" "$SIMULA_USER/$n:SYMB"
    # SIMULA_PROG=1: an empty NAME:PROG for ">PROG NAME", which wants the file to exist (ND-60.092.03 7.2);
    # CREATE-FILE (SIMU)NAME:PROG 0 typed as SYSTEM answered NOT DIRECTORY ACCESS (2026-12-14)
    if [ "${SIMULA_PROG:-0}" = "1" ]; then : > "$RUN/empty"; put "$RUN/empty" "$SIMULA_USER/$n:PROG"; fi
    i=$((i+1))
done

INI=oracle.ini
if [ "$SIMULA_MACHINE" = "lane2" ]; then
    # the lane-2 machine (tools/image/lane2-lib.sh): ND-120/CX with the ND-5000 parts, disk0 = ND5000.IMG
    . "$HERE/../image/lane2-lib.sh"
    mv "$IMG" "$RUN/ND5000.IMG" && IMG="$RUN/ND5000.IMG"
    lane2_machine_ini "$RUN"
    INI=machine.ini
fi
cat > "$RUN/oracle.ini" <<EOF
# Written by simula100-oracle.sh: an ND-100/CX with one SMD pack and nothing else (as npl-oracle.sh).
[machine]
cpu = ND100CX
mms = 2
fpp = 48
rtc = ticks

[controller.smd.0]
enabled = yes
disk0 = pack.IMG

[terminals]
enabled = 5, 6, 7, 8

[boot]
device = smd.0.0

[runtime]
memory = 4
EOF

mkfifo "$FIFO" || die "cannot create the fifo"
: > "$LOG"
exec 3<>"$FIFO"
TOTAL=$(( ND100_BOOT_TIMEOUT + ${#SRCS[@]} * (SIMULA_TIMEOUT + 60) + 180 ))
( cd "$RUN" && exec timeout "$TOTAL" "$ND100X" --config "$INI" --pipe < keys.fifo > session.log 2> emulator.err ) &
PID=$!
n=0
while [ -z "$EMU" ] && [ $n -lt 50 ]; do
    EMU="$(ps -o pid= --ppid "$PID" 2>/dev/null | tr -d ' ' | head -1)"
    [ -z "$EMU" ] && sleep 0.1
    n=$((n+1))
done

MARK=0
clean() { tr -d '\000\007\r' | sed 's/\x1b\[[0-9;]*[A-Za-z]//g'; }
logsize() { stat -c %s "$LOG"; }
since_mark() { tail -c +$((MARK+1)) "$LOG" | clean; }
send() { MARK=$(logsize); printf '%s\r' "$1" >&3; }
# wait_tail TEXT SECONDS: until the cleaned text since the last send ends with TEXT and stays so
wait_tail() {
    local p="$1" stable=0 deadline=$(( SECONDS + $2 )) txt
    while :; do
        txt="$(since_mark; printf x)"; txt="${txt%x}"
        case "$txt" in *"$p") stable=$((stable+1)); [ $stable -ge 3 ] && return 0 ;; *) stable=0 ;; esac
        [ $SECONDS -ge $deadline ] && return 1
        sleep 0.1
    done
}
# wait_either SECONDS: until the text since the last send ends with "\n@", "\n>" (the compiler's
# prompt) or ": " (a SINTRAN question such as OUTPUT FILE:)
wait_either() {
    local stable=0 deadline=$(( SECONDS + $1 )) txt
    while :; do
        txt="$(since_mark; printf x)"; txt="${txt%x}"
        case "$txt" in *$'\n@'|*$'\n>'|*': ') stable=$((stable+1)); [ $stable -ge 3 ] && return 0 ;; *) stable=0 ;; esac
        [ $SECONDS -ge $deadline ] && return 1
        sleep 0.1
    done
}

T0=$SECONDS
if [ -n "$ND100_BOOT_MARK" ]; then
    while [ $(( SECONDS - T0 )) -lt "$ND100_BOOT_TIMEOUT" ]; do
        clean < "$LOG" | grep -a -q "$ND100_BOOT_MARK" && break
        sleep 0.2
    done
fi
last=-1; same=0
while [ $(( SECONDS - T0 )) -lt "$ND100_BOOT_TIMEOUT" ]; do
    sz=$(logsize)
    if [ "$sz" -gt 0 ] && [ "$sz" = "$last" ]; then same=$((same+1)); else same=0; last=$sz; fi
    [ $same -ge 10 ] && break
    sleep 0.2
done
ok=0
while [ $(( SECONDS - T0 )) -lt "$ND100_BOOT_TIMEOUT" ]; do
    MARK=$(logsize); printf '\033' >&3; n=0
    while [ $n -lt 60 ]; do
        if since_mark | grep -a -q "ENTER"; then ok=1; break; fi
        sleep 0.05; n=$((n+1))
    done
    [ $ok -eq 1 ] && break
done
[ $ok -eq 1 ] || die "no ENTER prompt from SINTRAN"
MARK=$(logsize)
printf 'SYSTEM\r\r' >&3
wait_tail $'\n@' 30 || die "log in as SYSTEM failed"
# lane 2: the pack's start-up job (LOAD-MODE:BATC) runs after the first log-in; let it end
[ "$SIMULA_MACHINE" = "lane2" ] && sleep "${SIMULA_STARTUP_WAIT:-40}"

: > "$RUN/setup.log"
if [ -n "$SIMULA_PRE" ]; then
    IFS='|' read -r -a PRE <<< "$SIMULA_PRE"
    for c in "${PRE[@]}"; do
        send "$c"; wait_either 30 || { printf '\033' >&3; wait_tail $'\n@' 10; }
        since_mark >> "$RUN/setup.log"
    done
fi
send "DUMP-REENTRANT SIMULA 0 0 ($SIMULA_USER)N10-SIMULA:BPUN"
wait_tail $'\n@' 60 || die "DUMP-REENTRANT did not come back"
since_mark >> "$RUN/setup.log"
# The compiles run as SIMULA_USER: as SYSTEM, files in another user's folder answered
# NOT READ AND WRITE ACCESS to >PROG (2026-12-14). DUMP-REENTRANT needs SYSTEM, so log out and in.
send "LOGOUT"
n=0; while ! since_mark | grep -a -q -- "--EXIT--"; do [ $n -ge 300 ] && die "LOGOUT as SYSTEM did not end"; sleep 0.1; n=$((n+1)); done
sleep 2
ok=0; n=0
while [ $ok -eq 0 ] && [ $n -lt 20 ]; do
    MARK=$(logsize); printf '\033' >&3; k=0
    while [ $k -lt 40 ]; do since_mark | grep -a -q "ENTER" && { ok=1; break; }; sleep 0.05; k=$((k+1)); done
    n=$((n+1))
done
[ $ok -eq 1 ] || die "no ENTER prompt after LOGOUT"
MARK=$(logsize)
printf '%s\r\r' "$SIMULA_USER" >&3
wait_tail $'\n@' 30 || die "log in as $SIMULA_USER failed"

RC=0
i=0
for s in "${SRCS[@]}"; do
    n="${NAMES[$i]}"; o="${OUTS[$i]}"
    # one compile per start of the compiler: "only one >COMPILE or >LOAD per session" (ND-60.092.03 7.3.1)
    send "SIMULA"
    wait_tail $'\n>' 60 || { echo 2 > "$o/status"; RC=1; i=$((i+1)); continue; }
    if [ -n "$SIMULA_OPTIONS" ]; then send "SETOPT $SIMULA_OPTIONS"; wait_tail $'\n>' 30; fi
    if [ -n "$SIMULA_CMDS" ]; then
        IFS='|' read -r -a SC <<< "${SIMULA_CMDS//@NAME/$n}"
        for c in "${SC[@]}"; do send "$c"; wait_tail $'\n>' 30; since_mark >> "$o/commands.log"; done
    fi
    send "COMPILE ($SIMULA_USER)$n"
    MARKC=$MARK
    if [ -n "$SIMULA_INPUT" ]; then
        sleep 5
        IFS='|' read -r -a INP <<< "$SIMULA_INPUT"
        for l in "${INP[@]}"; do printf '%s\r' "$l" >&3; sleep 1; done
    fi
    MARK=$MARKC
    if wait_tail $'\n@' "$SIMULA_TIMEOUT"; then st=0; else st=2; fi
    since_mark > "$o/compile.log"
    if [ "$st" -ne 0 ]; then
        n2=0
        while [ $n2 -lt 5 ]; do printf '\033' >&3; wait_tail $'\n@' 10 && break; n2=$((n2+1)); done
        since_mark >> "$o/compile.log"
    fi
    if [ -n "$SIMULA_POST" ]; then
        IFS='|' read -r -a PO <<< "${SIMULA_POST//@NAME/$n}"
        for c in "${PO[@]}"; do
            send "$c"; wait_either "$SIMULA_TIMEOUT" || { printf '\033' >&3; wait_tail $'\n@' 10; }
            since_mark >> "$o/post.log"
        done
    fi
    echo "$st" > "$o/status"
    [ "$st" -eq 0 ] || RC=1
    i=$((i+1))
done
if [ "$BATCH" -eq 1 ]; then cp "$RUN/setup.log" "$OUTROOT/setup.log"; else cp "$RUN/setup.log" "${OUTS[0]}/setup.log"; fi
exit $RC
