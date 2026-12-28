#!/usr/bin/env bash
# lane2-commands.sh - put files on a private copy of the lane-2 pack, boot SINTRAN III VSX/500 L
# on nd100x with its emulated ND-5000, log in as the work user and type a list of commands,
# each followed by a wait for what SINTRAN or the program prints. For running a real ND program
# (a compiler, a tool) under SINTRAN III to see what it does there, the counterpart of the same
# run under nd500x --monitor.
#
#   lane2-commands.sh OUT-DIR COMMANDS-FILE
#
# COMMANDS-FILE: one command a line, three fields split by a TAB:
#     REGEX<TAB>SECONDS<TAB>TEXT
# TEXT is typed with RETURN, then the run waits up to SECONDS for REGEX (grep -E) in the
# console text since the typing. TEXT may be empty (a bare RETURN). A line "ESC<TAB>SECONDS<TAB>"
# types ESCAPE and waits for "@". Lines starting with # are skipped. A wait that times out is
# noted in the transcript and the run goes on. More forms:
#     KEYS<TAB>SECONDS<TAB>FORMAT   type what printf makes of FORMAT (no RETURN added; \033 is
#                                   ESCAPE), then wait until the console is quiet (2 s, at most SECONDS)
#     SLEEP<TAB>SECONDS<TAB>        wait SECONDS, typing nothing
#     WAITFLAG<TAB>SECONDS<TAB>NAME  wait until the file $LANE2_FLAG_DIR/NAME exists (the person running the boot
#                                   makes it once the debugger is attached and its stops are set), at most
#                                   SECONDS; a timeout, or no LANE2_FLAG_DIR, is noted and the run goes on
# A row whose REGEX is "@" is typed at the @ prompt: before it is typed the run looks whether the
# console ends in "@". If not (a program that asks a question of its own, or one still running, has
# eaten rows in boots 12, 14, 15 and 17 of 2026-12-25), it types ESCAPE up to twice, then EXIT,
# notes "ROW n: prompt not back, recovered" (or "not recovered") and goes on. A row meant to be
# typed INTO a program at a prompt that is not "@" yet waits for "@" afterwards (EXIT to a
# compiler) is written "IN:@": the same as "@" with no look before it.
# With LANE2_TELNET_PORT set, a first field that starts with "2:" types on a second terminal (a
# telnet client on that port, lane2-term2.py): "2:REGEX", "2:KEYS" as above, and "2:ESC" types
# ESCAPE and waits for TEXT as a REGEX ("@" when TEXT is empty). Terminal 2 is not logged in by
# the run: the commands file does it (2:ESC, then 2:KEYS with "USER\r\r"), and logs it out.
# FIRST type RETURN on terminal 2 ("2:KEYS<TAB>10<TAB>\r", then "SLEEP<TAB>5<TAB>"): nd100x's telnet
# server first shows a menu ("Select terminal (1-4), ENTER for next available, or Q to quit") and
# the first byte typed answers it. An ESCAPE typed first is used up by that menu, SINTRAN never
# sees it and terminal 2 stays silent (lane B, 2026-12-20, docs/measurements/
# p2-3-to-p2-7-lane2-2026-12-20.md). So: 2:KEYS \r, SLEEP, then 2:ESC or 2:KEYS \033.
# Terminal 2 connects at the first "2:" row, and nd100x drops it if no terminal is picked within
# 60 s, so that first RETURN must come within 60 s of the first "2:" row (it is that row).
# A typing on terminal 2 whose client has ended, or that nobody reads within 10 s, stops the
# machine and the run with "terminal 2: ..." (boot 662 waited for ever).
# Its text goes to the transcript under "[terminal 2]" and whole to OUT-DIR/term2.log.
# "2:DROP" drops terminal 2's line: the telnet client lane2_term2_start recorded (OUT-DIR/term2.pid)
# is killed by that PID, its log so far is kept as OUT-DIR/term2-dropN.log, and a new client connects
# to the same port, as a user hanging up and dialling in again. SECS is the wait before the new
# connection. The new connection answers nd100x's menu first again (2:KEYS \r, SLEEP).
# "MOUNT<TAB>SECONDS<TAB>UNIT" changes the floppy in UNIT (0-2) while the machine runs, as an operator
# does when an installer says "Remove floppy ... insert floppy ...": the next image of LANE2_FLOPPY_NEXT
# (the first MOUNT row takes the first, and so on) is copied to OUT-DIR/FLOPPY-NEXTn.IMG (unpacked when
# .gz) and mounted with nd100x's own --pipe control command (0xFF "mount UNIT PATH" 0x0A on the keyboard
# fifo, pipe_handle_control in nd100x src/frontend/nd100x/nd100x.c; tools/nd100x_expect.py mount() sends
# the same). The run waits up to SECONDS for nd100x's "[pipe-control] mount ..." answer in
# OUT-DIR/emulator.err and notes it ("-> ok", FILE NOT FOUND or BAD UNIT); nothing is typed.
#
# The pack: ND_BASE_IMAGE copied to OUT-DIR/ND5000.IMG (the base is only read), the work user
# added (ndtool --useradd), then the files of LANE2_FILES put on it. At the end the work user's
# files are taken off into OUT-DIR/back. The whole console text: OUT-DIR/transcript.txt.
#
# Environment:
#   ND_BASE_IMAGE  the pack            (default: ~/repos/nd100x/ND5000.IMG)
#   NDTOOL         the ndtool binary   (default: ndtool)
#   ND_WORK_USER   the work user       (default: LANE2)
#   LANE2_FILES    files to put, space separated HOSTFILE=USER/NAME:TYPE, put as they are; a file of
#                  type :C with a line that does not end in CR LF stops the run; a file of type :MAC
#                  must be a plain 7-bit source and is put through lane2-mac-text.sh
#   LANE2_TELNET_PORT  a private TCP port for the second terminal (machine.ini [runtime] telnet);
#                  never a port another machine or program uses
#   LANE2_MON_LOG  N: nd100x logs the first N ND-500 monitor calls of each CPU with their arguments
#                  (machine.ini [runtime] log = mms:info, MFBUS_MON_LOG=N) in OUT-DIR/emulator.err
#   LANE2_FLOPPY_NEXT  images (raw or .gz), space separated, for the MOUNT rows in their order
#   LANE2_DEBUGGER  a private TCP port: nd100x starts its DAP debugger there (machine.ini [runtime]
#                  debugger) and holds the CPU until a client attaches and continues
#   LANE2_TRACE_FLOAT  set (any value): nd100x logs every ND-100 float instruction (FAD FSB FMU FDV
#                  LDF STF NLZ DNZ) with its operands in OUT-DIR/float.log (machine.ini [runtime] trace_float)
#
# MAC diagnostics stop the run: when MAC prints "**** N DIAGNOSTICS ****" with N not 000000 after a
# command, the run notes it, stops the machine and exits 3. A probe that assembled with errors is void:
# MONMC (2026-12-11) used IOF, a MAC mnemonic, as a label, assembled with 2 diagnostics through this
# script, and its 122B rows were wrong (docs/measurements/moncall-122b-wait0-sweep-nd100-2026-12-23.md).
# lane2-nd100.sh had this check already.

set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
[ $# -eq 2 ] || { echo "usage: lane2-commands.sh OUT-DIR COMMANDS-FILE" >&2; exit 2; }
OUT="$1"; CMDS="$2"
ND_BASE_IMAGE="${ND_BASE_IMAGE:-$HOME/repos/nd100x/ND5000.IMG}"
NDTOOL="${NDTOOL:-ndtool}"
U="${ND_WORK_USER:-LANE2}"
LANE2_FILES="${LANE2_FILES:-}"
SES="$HERE/nd-session.sh"
T="$OUT/transcript.txt"
die() { echo "lane2-commands: $*" >&2; exit 2; }
. "$HERE/lane2-lib.sh"
# mac_check: stop the run when the text just kept holds a MAC diagnostics count other than 000000
mac_check() {
    if tail -c 3000 "$T" | tr -d '\r' | grep -a -E '\*\*\*\* [0-7]{6} DIAGNOSTICS' | grep -a -q -v ' 000000 DIAGNOSTICS'; then
        note "MAC reported diagnostics: the run is stopped (a probe that assembled with errors is void)"
        ses stop "$OUT" >> "$T"
        lane2_term2_stop "$OUT"
        echo "lane2-commands: MAC diagnostics, run stopped (see $T)" >&2
        exit 3
    fi
}

[ -f "$ND_BASE_IMAGE" ] || die "no base pack: $ND_BASE_IMAGE"
[ -f "$CMDS" ] || die "no commands file: $CMDS"
if [ -f "$OUT/pids" ]; then
    for p in $(cat "$OUT/pids"); do kill -0 "$p" 2>/dev/null && die "a session is running in $OUT (PID $p)"; done
fi
mkdir -p "$OUT" || die "cannot create $OUT"
: > "$T"
cp "$ND_BASE_IMAGE" "$OUT/ND5000.IMG" || die "cannot copy the base pack"
chmod u+w "$OUT/ND5000.IMG"
lane2_machine_ini "$OUT"
[ -n "${LANE2_TELNET_PORT:-}" ] && lane2_term2_ini "$OUT" "$LANE2_TELNET_PORT"
if [ -n "${LANE2_MON_LOG:-}" ]; then
    printf '\n[runtime]\nlog = mms:info\n' >> "$OUT/machine.ini"
    export MFBUS_MON_LOG="$LANE2_MON_LOG"
fi
[ -n "${LANE2_DEBUGGER:-}" ] && printf '\n[runtime]\ndebugger = %s\n' "$LANE2_DEBUGGER" >> "$OUT/machine.ini"
[ -n "${LANE2_TRACE_FLOAT:-}" ] && printf '\n[runtime]\ntrace_float = %s\n' "$OUT/float.log" >> "$OUT/machine.ini"
# A user the pack has already (SYSTEM, to run a program as SYSTEM) is not added again.
if "$NDTOOL" -u "$OUT/ND5000.IMG" < /dev/null 2>/dev/null | grep -Eq "^ +\[[0-9]+\] +$U( |$)"; then
    : > "$OUT/useradd.log"
else
    "$NDTOOL" --useradd "$U" 6000 "$OUT/ND5000.IMG" < /dev/null > "$OUT/useradd.log" 2>&1 \
        || die "ndtool could not add user $U: $(tail -1 "$OUT/useradd.log")"
fi
for spec in $LANE2_FILES; do
    # NC-A06 takes a C source with bare LF line ends and, when it has a # line, writes an object
    # with no program in it and "code generation : ok" (docs/measurements/stdio-fs-2026-12-01.md
    # section 7). ND's own EXAMPLE:C has CR LF.
    case "${spec#*=}" in
        *:C) grep -q -v "$(printf '\r')\$" "${spec%%=*}" \
                 && die "${spec%%=*}: a C source needs CR LF line ends (a line without CR was found)" ;;
    esac
    host="${spec%%=*}"
    # A MAC source is put as SINTRAN III keeps text (lane2-mac-text.sh: )9BEG ... )LINE, CR LF, even
    # parity); put as plain LF text, MAC prints "ILL. CHARACTER" on every line (boot 272).
    case "${spec#*=}" in
        *:MAC) mkdir -p "$OUT/mac"
               bash "$HERE/lane2-mac-text.sh" "$host" "$OUT/mac/$(basename "$host")" \
                   || die "could not make the MAC text of $host"
               host="$OUT/mac/$(basename "$host")" ;;
    esac
    "$NDTOOL" --put "$host" "${spec#*=}" "$OUT/ND5000.IMG" < /dev/null > "$OUT/put.log" 2>&1 \
        || die "ndtool could not put ${spec#*=}: $(tail -1 "$OUT/put.log")"
done

lane2_boot_login
# Terminal 2 connects at the first "2:" row, not here. nd100x's telnet server drops a connection
# that has not picked a terminal within 60 s (src/ndlib/telnetserver.c, TELNET_PENDING_TIMEOUT), and
# the row's first "2:KEYS \r" is what picks it. Connected here, a row whose first "2:" line came
# minutes later (boot 662, MHR-LED39: after an ND-500 compile) found the connection gone.

# t2fail WHAT: terminal 2 cannot be typed on; stop the machine and the run with a named error,
# never wait for ever (boot 662 hung 20 min on a write to term2.fifo that nobody read)
t2fail() {
    note "terminal 2: $1; the run is stopped"
    ses stop "$OUT" >> "$T"
    lane2_term2_stop "$OUT"
    die "terminal 2: $1"
}

# at_prompt: the console text so far ends in a line "@" (trailing blanks left out)
at_prompt() {
    local t
    t="$(ses all "$OUT")"
    t="${t%"${t##*[![:space:]]}"}"
    case "$t" in @|*$'\n'@) return 0 ;; esac
    return 1
}
# recover N: ESCAPE twice, then EXIT, until "@" is back; noted as row N
recover() {
    local i
    for i in 1 2; do
        ses keys "$OUT" '\033'
        if ses wait "$OUT" "@" 10; then keep; note "ROW $1: prompt not back, recovered"; return 0; fi
        keep
    done
    ses send "$OUT" "EXIT"
    if ses wait "$OUT" "@" 10; then keep; note "ROW $1: prompt not back, recovered"; return 0; fi
    keep; note "ROW $1: prompt not back, not recovered"; return 1
}

TAB="$(printf '\t')"
row=0
while IFS="$TAB" read -r rx secs text; do
    case "$rx" in ''|'#'*) continue ;; esac
    row=$((row+1))
    if [ "$rx" = "SLEEP" ]; then note "waited $secs s"; sleep "$secs"; continue; fi
    if [ "$rx" = "WAITFLAG" ]; then
        if [ -z "${LANE2_FLAG_DIR:-}" ]; then note "WAITFLAG $text: no LANE2_FLAG_DIR, not waited"; continue; fi
        w=0; while [ ! -e "$LANE2_FLAG_DIR/$text" ] && [ "$w" -lt "$secs" ]; do sleep 2; w=$((w+2)); done
        if [ -e "$LANE2_FLAG_DIR/$text" ]; then note "flag $text seen after $w s"; else note "flag $text NOT set after $secs s, going on"; fi
        continue
    fi
    if [ "$rx" = "MOUNT" ]; then
        mounts=$(( ${mounts:-0} + 1 ))
        img="$(printf '%s\n' ${LANE2_FLOPPY_NEXT:-} | sed -n "${mounts}p")"
        [ -n "$img" ] || { note "MOUNT row $row: LANE2_FLOPPY_NEXT has no image number $mounts, nothing mounted"; continue; }
        nf="$OUT/FLOPPY-NEXT$mounts.IMG"
        case "$img" in
            *.gz) gzip -dc -- "$img" > "$nf" ;;
            *) cp -- "$img" "$nf" ;;
        esac || { note "MOUNT row $row: cannot copy $img"; continue; }
        epos=$(wc -c < "$OUT/emulator.err" | tr -d ' ')
        printf '\377mount %s %s\n' "$text" "$nf" > "$OUT/keys.fifo"
        ans=""; end=$(( SECONDS + secs ))
        while [ -z "$ans" ] && [ $SECONDS -lt $end ]; do
            ans="$(tail -c +$(( epos + 1 )) "$OUT/emulator.err" | grep -a -m1 '\[pipe-control\] mount')"
            [ -z "$ans" ] && sleep 0.2
        done
        note "floppy unit $text changed to $img (md5 $(md5sum < "$nf" | cut -d' ' -f1)): ${ans:-no [pipe-control] answer within $secs s}"
        continue
    fi
    if [ "$rx" = "KEYS" ]; then
        note "typed keys: $text"; ses keys "$OUT" "$text"; ses quiet "$OUT" 2 "$secs"; keep; continue
    fi
    case "$rx" in
    2:*)
        [ -n "${LANE2_TELNET_PORT:-}" ] || { note "no second terminal (LANE2_TELNET_PORT): $rx $text"; continue; }
        rx="${rx#2:}"
        if [ ! -f "$OUT/term2.pid" ] && [ "$rx" != "DROP" ]; then
            lane2_term2_start "$OUT" "$LANE2_TELNET_PORT" || t2fail "no second terminal on port $LANE2_TELNET_PORT"
        fi
        if [ "$rx" = "DROP" ]; then
            drops=$(( ${drops:-0} + 1 ))
            note "terminal 2: line dropped (client PID $(cat "$OUT/term2.pid")), new connection in $secs s"
            kill "$(cat "$OUT/term2.pid")" 2>/dev/null
            cp "$OUT/term2.log" "$OUT/term2-drop$drops.log"
            rm -f "$OUT/term2.pid" "$OUT/term2.fifo"
            sleep "$secs"
            lane2_term2_start "$OUT" "$LANE2_TELNET_PORT" || { note "terminal 2: no new connection after the drop"; continue; }
            continue
        elif [ "$rx" = "ESC" ]; then
            note "terminal 2 typed: ESCAPE"; t2keys '\033' || t2fail "$T2WHY"
            t2expect "${text:-@}" "$secs" || note "terminal 2: no '${text:-@}' within $secs s after ESCAPE"
        elif [ "$rx" = "KEYS" ]; then
            note "terminal 2 typed keys: $text"; t2keys "$text" || t2fail "$T2WHY"; t2quiet 2 "$secs"
        else
            note "terminal 2 typed: $text"; t2send "$text" || t2fail "$T2WHY"
            t2expect "$rx" "$secs" || note "terminal 2: no '$rx' within $secs s after: $text"
            t2quiet 2 30
        fi
        t2keep; continue ;;
    esac
    if [ "$rx" = "ESC" ]; then
        note "typed: ESCAPE"; ses keys "$OUT" '\033'; ses wait "$OUT" "@" "$secs"; keep; continue
    fi
    if [ "$rx" = "IN:@" ]; then rx="@"
    elif [ "$rx" = "@" ] && ! at_prompt; then recover "$row" || true
    fi
    note "typed: $text"
    ses send "$OUT" "$text"
    ses expect "$OUT" "$rx" "$secs" || note "no '$rx' within $secs s after: $text"
    ses quiet "$OUT" 2 30
    keep
    mac_check
done < "$CMDS"

printf '\n==== stop ====\n' >> "$T"
ses send "$OUT" "LOGOUT"; ses expect "$OUT" "--EXIT--" 30; keep
ses stop "$OUT" >> "$T"
lane2_term2_stop "$OUT"
rm -rf "$OUT/back"; mkdir -p "$OUT/back"
"$NDTOOL" -x -o "$OUT/back" -F "$U/*" "$OUT/ND5000.IMG" < /dev/null > "$OUT/back.log" 2>&1
echo "transcript: $T"
