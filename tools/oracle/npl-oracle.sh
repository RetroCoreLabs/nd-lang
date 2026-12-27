#!/usr/bin/env bash
# npl-oracle.sh - run NPL (NORD PL) sources through the REAL NPL compiler under nd100x.
#
#   SINTRAN III (booted from a COPY of an SMD pack image, ND-100 oracle lane)
#   NPL (dumped reentrant on that pack, segment 110B)  source :NPL -> MAC text + listing
#
# The ND-100 twin of planc100-oracle.sh for the NPL track (docs/npl/plan.md, phase 0). The
# real compiler writes MAC assembly TEXT, not an object (measured 2026-10-12), so the first
# result of a probe is NAME.MAC, the text our own compiler must reproduce byte for byte.
#
# Usage:
#   npl-oracle.sh <file.npl> [out-dir]              one source, one boot
#   npl-oracle.sh --batch <out-root> <file.npl>...  many sources, ONE boot; results in <out-root>/<NAME>/
#   The source must hold its own lines only: NO @DEV line (the script writes it) and NO @EOF
#   line (the script ends the source with one).
#
# Environment (no machine path beyond ~):
#   ND100X, NDTOOL, ND100_IMAGE, ND100_WORK, ND100_USER, ND100_QUOTA, ND100_BOOT_TIMEOUT,
#   ND100_BOOT_MARK, ND100_KEEP    as in planc100-oracle.sh (same defaults)
#   NPL_PROGRAM     name that starts the compiler on the pack          (default: NPL)
#   NPL_TIMEOUT     seconds for one compile                             (default: 60)
#   MAC_QUIET       seconds of silence after )9ASSM before )9TSS is sent (default: 3). The real MAC is
#                   silent for longer than 3 s inside a large text (measured 2026-12-25 on a 52,224-word
#                   text), so raise it for big texts; NPL_TIMEOUT still caps the whole wait.
#   ORACLE_ASM      the assembler of the MAC stage (ORACLE_MAC=1 or 2)                  (default: MAC)
#                   MAC   the pack's MAC command (FMAC-1408D)
#                   DMAC  (SYSTEM)DMAC-1915F:BPUN, the assembler ND's SINTRAN generation job ran in
#                         (docs/measurements/nd-l07-marks-2026-12-27); LOAD-BINARY loads and starts it
#                   BPUN  the :BPUN file named by ORACLE_ASM_BPUN (a host file, e.g. DMAC-1915G taken from a
#                         floppy): put on the image copy as the user's NAME:BPUN and started the same way
#                   SDMAC the SINTRAN command DMAC (the copy on segment 7); allowed for users SYSTEM and RT only;
#                         on the K pack it is DMAC-1915F and its )9ASSM leaves NAME:BRF empty (0 bytes, measured)
#   ORACLE_ASM_BPUN host path of that :BPUN file (ORACLE_ASM=BPUN only); NAME is its base name, upper case
#
# Each output directory receives:
#   NAME.NPL     the source as given to the compiler (CR LF, 7-bit)
#   NAME.MAC     the MAC text the compiler wrote (CR LF turned to LF, parity bit cleared)
#   NAME.LIST    the listing file the compiler wrote
#   compile.log  console text of the compile
#   status       0 when the compile ended at the SINTRAN prompt and "- END OF COMPILATION" was
#                printed, 1 otherwise
# Exit status: 0 all compiled, 1 some did not, 2 set-up fault.
#
# The emulator is started once, its PID is recorded, and it is stopped by that PID only.

set -u

ND100X="${ND100X:-$HOME/repos/nd100x/build/bin/nd100x}"
NDTOOL="${NDTOOL:-ndtool}"
ND100_IMAGE="${ND100_IMAGE:-$HOME/repos/nd100x/BIGDISK0-K-100.IMG}"
ND100_WORK="${ND100_WORK:-$HOME/npc-npl-oracle}"
ND100_USER="${ND100_USER:-NPC}"
ND100_QUOTA="${ND100_QUOTA:-3000}"
ND100_BOOT_TIMEOUT="${ND100_BOOT_TIMEOUT:-180}"
ND100_BOOT_MARK="${ND100_BOOT_MARK-START COSMOS BASIC MODULE}"
ND100_KEEP="${ND100_KEEP:-0}"
NPL_PROGRAM="${NPL_PROGRAM:-NPL}"
NPL_TIMEOUT="${NPL_TIMEOUT:-60}"
MAC_QUIET="${MAC_QUIET:-3}"
case "${ORACLE_ASM:-MAC}" in
    MAC)  ASM_START="MAC" ;;
    DMAC) ASM_START="LOAD-BINARY (SYSTEM)DMAC-1915F" ;;
    SDMAC) ASM_START="DMAC" ;;
    BPUN) [ -f "${ORACLE_ASM_BPUN:-}" ] || { echo "npl-oracle: ORACLE_ASM=BPUN needs ORACLE_ASM_BPUN, a file" >&2; exit 2; }
          ASM_NAME="$(basename "${ORACLE_ASM_BPUN%.*}" | tr '[:lower:]' '[:upper:]')"
          ASM_START="LOAD-BINARY $ASM_NAME" ;;
    *)    echo "npl-oracle: ORACLE_ASM must be MAC, DMAC, SDMAC or BPUN, not ${ORACLE_ASM}" >&2; exit 2 ;;
esac

die() { echo "npl-oracle: $*" >&2; exit 2; }

BATCH=0
if [ "${1:-}" = "--batch" ]; then
    BATCH=1
    [ $# -ge 3 ] || die "usage: npl-oracle.sh --batch <out-root> <file.npl>..."
    OUTROOT="$2"; shift 2
else
    [ $# -ge 1 ] && [ $# -le 2 ] || die "usage: npl-oracle.sh <file.npl> [out-dir]"
fi
[ -x "$ND100X" ] || die "nd100x not found or not executable: $ND100X (set ND100X)"
command -v "$NDTOOL" >/dev/null 2>&1 || die "ndtool not found: $NDTOOL (set NDTOOL)"
[ -f "$ND100_IMAGE" ] || die "no such image: $ND100_IMAGE (set ND100_IMAGE)"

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
    if [ "$BATCH" -eq 1 ]; then OUTS+=("$OUTROOT/$n"); else OUTS+=("${2:-./oracle-out/npl/$n}"); fi
done
[ "${#SRCS[@]}" -le 256 ] || die "more than 256 sources for one boot"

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
    if [ "$ND100_KEEP" = "1" ]; then echo "npl-oracle: run directory kept: $RUN" >&2; else rm -rf "$RUN"; fi
}
trap cleanup EXIT
trap 'exit 2' INT TERM

cp "$ND100_IMAGE" "$IMG" || die "cannot copy the image to $IMG"
chmod u+w "$IMG"
if ! "$NDTOOL" -u "$IMG" < /dev/null 2>/dev/null | grep -a -q -E "^ *\[[0-9]+\] +$ND100_USER +"; then
    "$NDTOOL" --useradd "$ND100_USER" "$ND100_QUOTA" "$IMG" < /dev/null > "$RUN/useradd.log" 2>&1 \
        || die "cannot add user $ND100_USER (see $RUN/useradd.log)"
    "$NDTOOL" --giveobjblocks "$ND100_USER" 15 "$IMG" < /dev/null >> "$RUN/useradd.log" 2>&1 \
        || die "cannot raise the file limit of $ND100_USER (see $RUN/useradd.log)"
fi

# Sources onto the pack: CR LF line ends, 7-bit, even parity, type :NPL.
# The source ends with the @EOF line, which the compiler needs to finish and return to SINTRAN.
# ORACLE_MAC=2 (phase 5, the object check): the sources are MAC texts (ours or the real compiler's); each goes onto
# the pack as NAME:MAC between )9BEG and )9END )9EOF, NPL is not run, and MAC makes NAME:BRF from it.
# even FROM TO: the text with even parity in bit 7, as SINTRAN keeps it; plain FILE: the parity bits of FILE
# off again. ndtool's own parity option is not used.
even() { python3 -c 'import sys
d = open(sys.argv[1], "rb").read()
open(sys.argv[2], "wb").write(bytes(b & 127 | (bin(b & 127).count("1") & 1) << 7 for b in d))' "$1" "$2"; }
plain() { [ ! -f "$1" ] || { LC_ALL=C tr '\200-\377' '\000-\177' < "$1" > "$1.7" && mv "$1.7" "$1"; }; }
MACONLY=0; [ "${ORACLE_MAC:-0}" = "2" ] && MACONLY=1
# ORACLE_ASM=BPUN: the assembler's :BPUN goes onto the image copy byte for byte (no parity change)
if [ "${ORACLE_ASM:-MAC}" = "BPUN" ]; then
    "$NDTOOL" --put "$ORACLE_ASM_BPUN" "$ND100_USER/$ASM_NAME:BPUN" "$IMG" < /dev/null > "$RUN/put-asm.log" 2>&1 \
        || die "cannot copy $ASM_NAME:BPUN into the image copy (see $RUN/put-asm.log)"
fi
i=0
for s in "${SRCS[@]}"; do
    n="${NAMES[$i]}"; o="${OUTS[$i]}"
    mkdir -p "$o" || die "cannot create $o"
    rm -f "$o/$n.NPL" "$o/$n.MAC" "$o/$n.LIST" "$o/$n.BRF" "$o/compile.log" "$o/mac.log" "$o/status"
    if [ "$MACONLY" -eq 1 ]; then
        { echo ')9BEG'; tr -d '\r' < "$s"; echo ')9END'; echo ')9EOF'; } | sed 's/$/\r/' | tr -d '\200-\377' > "$o/$n.MAC"
        even "$o/$n.MAC" "$RUN/$n.MAC" || die "python3 could not set the parity of $n:MAC"
        "$NDTOOL" --put "$RUN/$n.MAC" "$ND100_USER/$n:MAC" "$IMG" < /dev/null > "$RUN/put-$n.log" 2>&1 \
            || die "cannot copy $n:MAC into the image copy (see $RUN/put-$n.log)"
    else
        { tr -d '\r' < "$s"; echo '@EOF'; } | sed 's/$/\r/' | tr -d '\200-\377' > "$o/$n.NPL"
        even "$o/$n.NPL" "$RUN/$n.NPL" || die "python3 could not set the parity of $n:NPL"
        "$NDTOOL" --put "$RUN/$n.NPL" "$ND100_USER/$n:NPL" "$IMG" < /dev/null > "$RUN/put-$n.log" 2>&1 \
            || die "cannot copy $n:NPL into the image copy (see $RUN/put-$n.log)"
    fi
    i=$((i+1))
done

cat > "$RUN/oracle.ini" <<EOF
# Written by npl-oracle.sh: an ND-100/CX with one SMD pack and nothing else.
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
TOTAL=$(( ND100_BOOT_TIMEOUT + ${#SRCS[@]} * (NPL_TIMEOUT + 30) + 120 ))
( cd "$RUN" && exec timeout "$TOTAL" "$ND100X" --config oracle.ini --pipe < keys.fifo > session.log 2> emulator.err ) &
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
printf '%s\r\r' "$ND100_USER" >&3
wait_tail $'\n@' 30 || die "log in as $ND100_USER failed"

RC=0
i=0
for s in "${SRCS[@]}"; do
    n="${NAMES[$i]}"; o="${OUTS[$i]}"
    if [ "$MACONLY" -eq 1 ]; then echo 0 > "$o/status"; i=$((i+1)); continue; fi
    send "$NPL_PROGRAM"
    # the compiler prints its banner and waits for @ commands; a command typed before the banner is lost
    # (measured: some probes came back empty), so the banner is waited for
    nb=0
    while [ $nb -lt 400 ]; do
        since_mark | grep -a -q "NORD PL" && break
        sleep 0.1; nb=$((nb+1))
    done
    sleep 0.3
    send "@DEV $n:NPL,\"$n:LIST\",\"$n:MAC\""
    if wait_tail $'\n@' "$NPL_TIMEOUT"; then st=0; else
        # The compiler did not come back (measured: some inputs make it loop). ESC aborts the
        # program under SINTRAN; the probe is marked 2 and the next one starts clean.
        st=2
        since_mark > "$o/compile.log"
        # First try what a user would do: the compiler may only be waiting for a command at the terminal
        # (after END OF FILE, or when the @EOF line was read as part of something else). @EOF closes its
        # files; the probe is then marked 3 (it waited for input) and its files are complete.
        send "@EOF;"
        if wait_tail $'
@' 20; then
            st=3
            since_mark >> "$o/compile.log"
        fi
        n2=0
        while [ "$st" -eq 2 ] && [ $n2 -lt 5 ]; do
            printf '\033' >&3
            wait_tail $'\n@' 10 && break
            n2=$((n2+1))
        done
    fi
    if [ "$st" -ne 2 ] && [ "$st" -ne 3 ]; then
        since_mark > "$o/compile.log"
        grep -a -q "END OF COMPILATION" "$o/compile.log" || st=1
    fi
    echo "$st" > "$o/status"
    [ "$st" -eq 0 ] || RC=1
    i=$((i+1))
done

# ORACLE_MAC=1: the MAC stage (phase 5 of docs/npl/plan.md, the object check). After every NPL run, each MAC text
# is given to the real MAC assembler: MAC, then )9ASSM NAME:MAC,"NAME:LST", for a listing (the probes carry no
# )9BEG/)9END, so no BRF yet), then )9TSS back to SINTRAN. What MAC prints and how it ends was not measured before
# 2026-10-14: the terminal text of each step goes to NAME/mac.log, and the waits are on silence, not on a prompt.
wait_quiet() {
    local secs="$1" deadline=$(( SECONDS + $2 )) last=-1 same=0 sz
    while [ $SECONDS -lt $deadline ]; do
        sz=$(logsize)
        if [ "$sz" = "$last" ]; then same=$((same+1)); else same=0; last=$sz; fi
        [ $same -ge $(( secs * 5 )) ] && return 0
        sleep 0.2
    done
    return 1
}
if [ "${ORACLE_MAC:-0}" = "1" ] || [ "$MACONLY" -eq 1 ]; then
    i=0
    for s in "${SRCS[@]}"; do
        n="${NAMES[$i]}"; o="${OUTS[$i]}"
        : > "$o/mac.log"
        send "$ASM_START"
        wait_quiet 2 20
        { echo "== $ASM_START"; since_mark; } >> "$o/mac.log"
        if [ "$MACONLY" -eq 1 ]; then send ")9ASSM $n:MAC,,\"$n:BRF\""; else send ")9ASSM $n:MAC,\"$n:LST\","; fi
        wait_quiet "$MAC_QUIET" "$NPL_TIMEOUT"
        { echo "== )9ASSM"; since_mark; } >> "$o/mac.log"
        send ")9TSS"
        if ! wait_tail $'\n@' 20; then
            printf '\033' >&3
            wait_tail $'\n@' 10 || true
        fi
        { echo "== )9TSS"; since_mark; } >> "$o/mac.log"
        i=$((i+1))
    done
fi

# Result files back out of the image copy. A running SINTRAN holds the file system in
# memory, so the emulator is stopped first and the image is read as it lies on disk.
sleep 2
stop_emulator
exec 3>&-
i=0
for s in "${SRCS[@]}"; do
    n="${NAMES[$i]}"; o="${OUTS[$i]}"
    mkdir -p "$RUN/x"
    if [ "$MACONLY" -eq 1 ]; then
        "$NDTOOL" -x -o "$RUN/x" -F "$ND100_USER/$n:BRF" "$IMG" < /dev/null > /dev/null 2>&1
        if [ -f "$RUN/x/$n.BRF" ]; then cp "$RUN/x/$n.BRF" "$o/$n.BRF"; else echo 1 > "$o/status"; RC=1; fi
        grep -a -q "000000 DIAGNOSTICS" "$o/mac.log" || { echo 1 > "$o/status"; RC=1; }
        i=$((i+1)); continue
    fi
    for t in MAC LIST $( [ "${ORACLE_MAC:-0}" = "1" ] && echo LST ); do
        "$NDTOOL" -x -o "$RUN/x" -F "$ND100_USER/$n:$t" "$IMG" < /dev/null > /dev/null 2>&1
        plain "$RUN/x/$n.$t"
        if [ -f "$RUN/x/$n.$t" ]; then
            tr -d '\r' < "$RUN/x/$n.$t" | tr -d '\000' > "$o/$n.$t"
        elif [ "$t" != "LST" ]; then
            echo 1 > "$o/status"; RC=1
        fi
    done
    i=$((i+1))
done
# ORACLE_ALL_FILES=1: a source that switches its own files with @DEV ,"A:LIST","A:MAC" leaves more files
# than the one named after it (tools/npl/make-session.py); every :MAC and :LIST of the user goes to the
# output directory of the first source.
if [ "${ORACLE_ALL_FILES:-0}" = "1" ]; then
    "$NDTOOL" -t "$IMG" < /dev/null 2>/dev/null | grep -a -o "($ND100_USER)[A-Z0-9-]*:\(MAC\|LIST\);" | tr -d '();' | sed "s/^$ND100_USER//" | sort -u | while read -r f; do
        nm="${f%%:*}"; ty="${f##*:}"
        "$NDTOOL" -x -o "$RUN/x" -F "$ND100_USER/$nm:$ty" "$IMG" < /dev/null > /dev/null 2>&1
        plain "$RUN/x/$nm.$ty"
        [ -f "$RUN/x/$nm.$ty" ] && tr -d '\r' < "$RUN/x/$nm.$ty" | tr -d '\000' > "${OUTS[0]}/$nm.$ty"
    done
fi
exit $RC
