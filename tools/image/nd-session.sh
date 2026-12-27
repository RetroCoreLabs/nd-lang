#!/usr/bin/env bash
# nd-session.sh - drive one nd100x machine from the shell, one command at a time.
#
# The machine is described by SESSION-DIR/machine.ini (disk paths in it are relative to that
# directory). The emulator is started detached with --pipe: its keyboard is a fifo, its console
# goes to SESSION-DIR/session.log. Every later call sends keys to that fifo or reads that log,
# so a session can be driven by a script or by hand over many shell commands.
#
# Usage:
#   nd-session.sh start  DIR [SECONDS]     start the emulator (it is stopped after SECONDS,
#                                          default 3600); prints the two PIDs it started
#   nd-session.sh send   DIR TEXT          type TEXT and RETURN
#   nd-session.sh keys   DIR FORMAT        type exactly what printf makes of FORMAT (\033 = ESCAPE)
#   nd-session.sh wait   DIR PROMPT SECONDS [REGEX]
#                                          wait until the console text since the last send ENDS
#                                          with a new line and PROMPT and stands still; with
#                                          REGEX that text must also have been seen.
#                                          0 = prompt, 1 = time out, 2 = the emulator is gone
#   nd-session.sh expect DIR REGEX SECONDS wait until REGEX is seen since the last send
#   nd-session.sh quiet  DIR SECONDS MAX   wait until SECONDS pass with no new console text
#   nd-session.sh show   DIR               print the console text since the last send
#   nd-session.sh pos    DIR               print the size of the console log now (a position)
#   nd-session.sh from   DIR POS [END]     print the console text since POS (up to END). "send" and "keys"
#                                          move the mark "show" reads from, so a caller that types
#                                          while a program runs keeps "pos" from before it and
#                                          reads its whole output with "from"
#   nd-session.sh all    DIR               print the whole console text
#   nd-session.sh startup DIR SECONDS      with a user logged in at @: wait until the start-up
#                                          job of the pack has ended. Types LIST-BATCH-PROCESS
#                                          every few seconds until batch processor 1 answers
#                                          "1 IDLE". While the job runs it answers "1 ACTIVE, USER
#                                          SYSTEM LOGGED IN" (measured 2026-12-11 on ND5000.IMG,
#                                          whose initial commands append (SYSTEM)LOAD-MODE:BATC to
#                                          batch 1: XMSG, the servers, then START-SWAPPER).
#                                          0 = ended; 1 = still running after SECONDS; 2 = the
#                                          emulator is gone. Prints whether "1 ACTIVE" was seen.
#   nd-session.sh alive  DIR               0 if the emulator runs
#   nd-session.sh stop   DIR               stop the emulator - only the PIDs "start" recorded
#
# Environment:
#   ND100X   the nd100x binary  (default: ~/repos/nd100x/build/bin/nd100x)
#
# Nothing is ever stopped by name: "start" writes the PID of the timeout(1) it started and of
# the nd100x under it to SESSION-DIR/pids, and "stop" stops those two and nothing else.

set -u
ND100X="${ND100X:-$HOME/repos/nd100x/build/bin/nd100x}"

die() { echo "nd-session: $*" >&2; exit 2; }
[ $# -ge 2 ] || die "usage: nd-session.sh start|send|keys|wait|expect|quiet|show|pos|from|all|alive|stop DIR ..."
CMD="$1"; DIR="$2"; shift 2
[ -d "$DIR" ] || die "no such directory: $DIR"
LOG="$DIR/session.log"; FIFO="$DIR/keys.fifo"; PIDS="$DIR/pids"; MARKF="$DIR/mark"

# The forms below work with the GNU tools (Linux) and the BSD tools (macOS CI): "\x1b" in a sed
# expression is GNU only, so the ESC byte is put in by printf; "stat -c" is GNU only, so the size
# comes from wc -c.
ESC="$(printf '\033')"
# NOTE (2026-12-22): clean() is for reading text only. It deletes every ESC [ digits ; letter sequence, every CR,
# every NUL and every BEL. So the transcripts built from it (show, from, all, and lane2-commands' transcript.txt)
# must NOT be used for claims about the bytes a program sent: a program that drew only ESC [ sequences looks as if
# it printed nothing, and one that sends ESC Q ESC [ 3 0 ; 7 looks as if it sent ESC Q alone (NOTIS-IR, measured
# 2026-12-22 against the guest MON trace). For bytes, read session.log itself or ND100X_GUEST_MON_TRACE.
clean() { tr -d '\000\007' | sed "s/${ESC}\[[0-9;]*[A-Za-z]//g" | tr -d '\r'; }
logsize() { if [ -f "$LOG" ]; then wc -c < "$LOG" | tr -d ' '; else echo 0; fi; }
mark() { cat "$MARKF" 2>/dev/null || echo 0; }
since_mark() { tail -c +$(( $(mark) + 1 )) "$LOG" | clean; }
is_alive() {
    local p
    [ -f "$PIDS" ] || return 1
    for p in $(cat "$PIDS"); do kill -0 "$p" 2>/dev/null && return 0; done
    return 1
}

case "$CMD" in
start)
    [ -x "$ND100X" ] || die "nd100x not found or not executable: $ND100X (set ND100X)"
    [ -f "$DIR/machine.ini" ] || die "no machine.ini in $DIR"
    is_alive && die "a session is already running in $DIR (PIDs: $(cat "$PIDS"))"
    LIFE="${1:-3600}"
    rm -f "$FIFO"; mkfifo "$FIFO" || die "cannot create the fifo"
    : > "$LOG"; echo 0 > "$MARKF"
    # "<>" opens the fifo for reading AND writing, so the emulator never reads end of file
    # when a writer goes away.
    # setsid (its own session, so a Ctrl-C at the caller does not reach it) and timeout (the
    # session's life) are GNU coreutils/util-linux; macOS has neither. Without setsid the session
    # runs in the caller's session. Without timeout, perl's alarm limits the life: the alarm is
    # kept across exec, so its SIGALRM ends the emulator itself (no child process then).
    SETSID=""; command -v setsid > /dev/null 2>&1 && SETSID=setsid
    if command -v timeout > /dev/null 2>&1; then
        LIMIT="timeout $LIFE"; CHILD=1
    else
        LIMIT="perl -e alarm(shift);exec(@ARGV)||die $LIFE"; CHILD=0
    fi
    # $SETSID and $LIMIT are split into words on purpose
    # shellcheck disable=SC2086
    ( cd "$DIR" && exec $SETSID nohup $LIMIT "$ND100X" --config machine.ini --pipe \
          <> keys.fifo > session.log 2> emulator.err ) &
    TPID=$!
    EMU=""; n=0
    [ "$CHILD" -eq 0 ] && n=50   # perl became the emulator: TPID is the emulator
    while [ -z "$EMU" ] && [ $n -lt 50 ]; do
        # pgrep -P: the children of TPID, on Linux (procps) and macOS ("ps --ppid" is GNU only)
        EMU="$(pgrep -P "$TPID" 2>/dev/null | head -1)"
        [ -z "$EMU" ] && sleep 0.1
        n=$((n+1))
    done
    echo "$TPID $EMU" > "$PIDS"
    echo "started: timeout PID $TPID, nd100x PID ${EMU:-unknown}"
    ;;
send)
    logsize > "$MARKF"; printf '%s\r' "${1:-}" > "$FIFO"
    ;;
keys)
    logsize > "$MARKF"; printf "${1:-}" > "$FIFO"
    ;;
wait)
    [ $# -ge 2 ] || die "usage: nd-session.sh wait DIR PROMPT SECONDS [REGEX]"
    P="$1"; NEED="${3:-}"; stable=0; pages=0
    deadline=$(( SECONDS + $2 ))
    while :; do
        txt="$(since_mark; printf x)"; txt="${txt%x}"
        case "$txt" in
            *$'\n'"$P")
                stable=$((stable+1)); want=6
                if [ -n "$NEED" ] && ! printf '%s' "$txt" | grep -a -q -E -- "$NEED"; then want=1000000; fi
                [ $stable -ge $want ] && exit 0
                ;;
            *"type any character to continue")
                # the BRF linker pages its long lists; a blank goes on
                c="$(printf '%s' "$txt" | grep -a -c "type any character to continue")"
                if [ "$c" -gt "$pages" ]; then printf ' ' > "$FIFO"; pages=$c; fi
                stable=0
                ;;
            *) stable=0 ;;
        esac
        is_alive || exit 2
        [ $SECONDS -ge $deadline ] && exit 1
        sleep 0.1
    done
    ;;
expect)
    [ $# -ge 2 ] || die "usage: nd-session.sh expect DIR REGEX SECONDS"
    deadline=$(( SECONDS + $2 ))
    while :; do
        since_mark | grep -a -q -E -- "$1" && exit 0
        is_alive || exit 2
        [ $SECONDS -ge $deadline ] && exit 1
        sleep 0.1
    done
    ;;
quiet)
    [ $# -ge 2 ] || die "usage: nd-session.sh quiet DIR SECONDS MAX"
    last=-1; stop=$(( SECONDS + $1 )); max=$(( SECONDS + $2 ))
    while :; do
        sz=$(logsize)
        if [ "$sz" != "$last" ]; then last=$sz; stop=$(( SECONDS + $1 )); fi
        [ $SECONDS -ge $stop ] && exit 0
        is_alive || exit 2
        [ $SECONDS -ge $max ] && exit 1
        sleep 0.2
    done
    ;;
startup)
    [ $# -ge 1 ] || die "usage: nd-session.sh startup DIR SECONDS"
    SELF="$0"; deadline=$(( SECONDS + $1 )); active=0
    while :; do
        bash "$SELF" send "$DIR" "LIST-BATCH-PROCESS"
        bash "$SELF" wait "$DIR" "@" 30; rc=$?
        [ $rc -eq 2 ] && exit 2
        txt="$(since_mark)"
        printf '%s' "$txt" | grep -a -q -E '^ +1 ACTIVE' && active=1
        # LANE2_STARTUP_PASSIVE_OK (off unless set): a pack whose batch process 1 is PASSIVE at the first look has
        # no start-up job, and the wait ends. PASSIVE is printed when word 0 of the batch table entry is 0, and word 0
        # is 0 when the batch process is free (ND-60.062.01D SINTRAN III System Documentation, LIST-BATCH-PROCESS and
        # BATCH command routines; NDInsight Operations/SINTRAN). Seen on cv/BD.IMG (boot 455, row MLA-AIM1C):
        # batch 1-5 PASSIVE for 300 s.
        if [ -n "${LANE2_STARTUP_PASSIVE_OK:-}" ] && [ $active -eq 0 ] && printf '%s' "$txt" | grep -a -q -E '^ +1 PASSIVE'; then
            echo "start-up job: none, batch 1 PASSIVE at the first look (LANE2_STARTUP_PASSIVE_OK)"
            exit 0
        fi
        if printf '%s' "$txt" | grep -a -q -E '^ +1 IDLE'; then
            if [ $active -eq 1 ]; then echo "start-up job: seen running, now ended"
            else echo "start-up job: batch 1 was already idle at the first look"; fi
            exit 0
        fi
        [ $SECONDS -ge $deadline ] && { echo "start-up job: still running after $1 s"; exit 1; }
        sleep 3
    done
    ;;
show)  since_mark ;;
pos)   logsize ;;
from)  [ $# -ge 1 ] || die "usage: nd-session.sh from DIR POS [END]"
       if [ -n "${2:-}" ]; then tail -c +$(( $1 + 1 )) "$LOG" | head -c $(( $2 - $1 )) | clean
       else tail -c +$(( $1 + 1 )) "$LOG" | clean; fi ;;
all)   clean < "$LOG" ;;
alive) is_alive ;;
stop)
    [ -f "$PIDS" ] || { echo "nothing to stop in $DIR"; exit 0; }
    for p in $(cat "$PIDS"); do kill "$p" 2>/dev/null; done
    n=0
    while is_alive && [ $n -lt 30 ]; do sleep 0.1; n=$((n+1)); done
    for p in $(cat "$PIDS"); do kill -0 "$p" 2>/dev/null && kill -9 "$p" 2>/dev/null; done
    sleep 0.2
    out="stopped PIDs $(cat "$PIDS"):"
    for p in $(cat "$PIDS"); do
        if kill -0 "$p" 2>/dev/null; then out="$out $p STILL RUNNING"; else out="$out $p gone"; fi
    done
    echo "$out"
    rm -f "$FIFO"
    ;;
*) die "unknown command: $CMD" ;;
esac
