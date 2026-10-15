#!/usr/bin/env bash
# term-oracle.sh - a copy of npl-oracle.sh that types a script of terminal lines at the SINTRAN prompt
# instead of running NPL (used to learn how FMAC, MAC and NPL behave). Usage:
#   ORACLE_TERM=lines.txt term-oracle.sh --batch <out-root> <file>...
# The files are put on the pack of user NPC as NAME:NPL (the name is the file name without type) and may
# be named in the lines. After every line the script waits until the screen has been quiet for
# ORACLE_TERM_QUIET seconds (default 3), at most ORACLE_TERM_WAIT seconds (default 40). The text of each
# line goes to <out-root>/<first name>/term.log, and every file of the user is brought back to the same
# directory when the machine has stopped.
#
# (the rest of this header is the one of npl-oracle.sh)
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

# Sources onto the pack: CR LF line ends, 7-bit, even parity from ndtool -p, type :NPL.
# The source ends with the @EOF line, which the compiler needs to finish and return to SINTRAN.
# ORACLE_MAC=2 (phase 5, the object check): the sources are MAC texts (ours or the real compiler's); each goes onto
# the pack as NAME:MAC between )9BEG and )9END )9EOF, NPL is not run, and MAC makes NAME:BRF from it.
MACONLY=0; [ "${ORACLE_MAC:-0}" = "2" ] && MACONLY=1
i=0
for s in "${SRCS[@]}"; do
    n="${NAMES[$i]}"; o="${OUTS[$i]}"
    mkdir -p "$o" || die "cannot create $o"
    rm -f "$o/$n.NPL" "$o/$n.MAC" "$o/$n.LIST" "$o/$n.BRF" "$o/compile.log" "$o/mac.log" "$o/status"
    if [ "$MACONLY" -eq 1 ]; then
        { echo ')9BEG'; tr -d '\r' < "$s"; echo ')9END'; echo ')9EOF'; } | sed 's/$/\r/' | tr -d '\200-\377' > "$o/$n.MAC"
        cp "$o/$n.MAC" "$RUN/$n.MAC"
        "$NDTOOL" -p --put "$RUN/$n.MAC" "$ND100_USER/$n:MAC" "$IMG" < /dev/null > "$RUN/put-$n.log" 2>&1 \
            || die "cannot copy $n:MAC into the image copy (see $RUN/put-$n.log)"
    else
        { tr -d '\r' < "$s"; echo '@EOF'; } | sed 's/$/\r/' | tr -d '\200-\377' > "$o/$n.NPL"
        cp "$o/$n.NPL" "$RUN/$n.NPL"
        "$NDTOOL" -p --put "$RUN/$n.NPL" "$ND100_USER/$n:NPL" "$IMG" < /dev/null > "$RUN/put-$n.log" 2>&1 \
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
[ -n "${ORACLE_TERM:-}" ] && [ -f "$ORACLE_TERM" ] || die "set ORACLE_TERM to a file of terminal lines"
: > "${OUTS[0]}/term.log"
while IFS= read -r tline || [ -n "$tline" ]; do
    send "$tline"
    wait_quiet "${ORACLE_TERM_QUIET:-3}" "${ORACLE_TERM_WAIT:-40}"
    { echo "== $tline"; since_mark; } >> "${OUTS[0]}/term.log"
done < "$ORACLE_TERM"
sleep 2
stop_emulator
exec 3>&-
mkdir -p "$RUN/x"
"$NDTOOL" -t "$IMG" < /dev/null 2>/dev/null | grep -a -o "($ND100_USER)[A-Z0-9-]*:[A-Z0-9]*;" | tr -d '();' | sed "s/^$ND100_USER//" | sort -u | while read -r f; do
    nm="${f%%:*}"; ty="${f##*:}"
    "$NDTOOL" -x -p -o "$RUN/x" -F "$ND100_USER/$nm:$ty" "$IMG" < /dev/null > /dev/null 2>&1
    [ -f "$RUN/x/$nm.$ty" ] && tr -d '\r' < "$RUN/x/$nm.$ty" | tr -d '\000' > "${OUTS[0]}/$nm.$ty"
done
exit 0
