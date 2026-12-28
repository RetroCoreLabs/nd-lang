#!/usr/bin/env bash
# lane2-lib.sh - the parts of a lane-2 run that every lane-2 script shares: the machine
# (SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, SMD pack only), the session
# helpers and the boot (the work user logs in and waits for the pack's start-up job).
# Sourced by lane2-probes.sh and lane2-commands.sh. The caller sets OUT (the session
# directory), T (the transcript), SES (nd-session.sh), U (the work user) and die().

# lane2_machine_ini DIR: the ND5000.ini machine with the SMD pack only (no floppy, no SCSI,
# no telnet); the pack is DIR/ND5000.IMG.
lane2_machine_ini() {
    local OUT="$1"
    cat > "$OUT/machine.ini" <<'EOF'
# The machine of ND5000.ini (nd100x repository) with the SMD pack only.
[machine]
# ND-120/CX: the NUCLEUS server NKSERV gives up unless GetSystemInfo (MON 262B) gives an ND-110/120
# CPU type; PROMAN then prints "Nucleus not started" (1010B:25B) and "Error in Nucleus initialisation"
# (1050B:16B) about 90 s after boot. NDInsight SINTRAN/ND5000/DOMINO-NUCLEUS-PROMAN-2026-11-04.md
# section 6.
# 48-bit floating point (the owner's decision 2026-12-21). It was 32 from 2026-12-01, copied from
# ND5000.ini for the CPU type without the float size being checked. SINTRAN finds the size itself at
# start-up (SYSEVAL: NLZ, then T tested; NPL PH-P2-OPPSTART), and ND-120/CX boards were made with either
# (nd-lang docs/measurements/test-system-layout-2026-12-13.md round 37).
cpu = ND120CX
fpp = 48

[controller.smd.0]
enabled = yes
disk0 = ND5000.IMG

[boot]
device = smd.0.0

[mfbus]
size      = 8
base_page = 04100B

[mfbus.part.0]
pages   = 4096
nd100   = yes
nd500_p = yes
nd500_d = yes

[controller.octobus.0]
enabled = yes

[nd5000.1]
enabled = yes
station = 070B
EOF
    # LANE2_CPU=MODEL (opt-in; unset leaves the machine above as it is): the [machine] cpu line for one run,
    # a model name nd100x takes (ND100, ND110CX, ND120CX, ...; nd100x src/machine/machine_config.c). For a
    # program that checks the CPU type itself (210733C00-IN said "Wrong CPU-Type. Must be 48-bits CPU" on
    # ND120CX, lane 2 boot 33). The NUCLEUS note above says what ND120CX is there for.
    if [ -n "${LANE2_CPU:-}" ]; then
        sed -i "s/^cpu = ND120CX\$/cpu = ${LANE2_CPU}/" "$OUT/machine.ini" || return 1
        grep -qx "cpu = ${LANE2_CPU}" "$OUT/machine.ini" || return 1
    fi
    # LANE2_FLOPPY=IMAGE: a floppy controller too (IOX 1560-1567, as nd100x.ini), with a copy of
    # IMAGE (raw, or .gz) in unit 0 as DIR/FLOPPY.IMG; the image itself is only read.
    if [ -n "${LANE2_FLOPPY:-}" ]; then
        case "$LANE2_FLOPPY" in
            *.gz) gzip -dc -- "$LANE2_FLOPPY" > "$OUT/FLOPPY.IMG" ;;
            *) cp -- "$LANE2_FLOPPY" "$OUT/FLOPPY.IMG" ;;
        esac || return 1
        printf '\n[controller.floppy.0]\nenabled = yes\ndisk0 = FLOPPY.IMG\n' >> "$OUT/machine.ini"
        # LANE2_FLOPPY1=IMAGE (only with LANE2_FLOPPY): a copy of IMAGE (raw, or .gz) in unit 1 of
        # the same controller as DIR/FLOPPY1.IMG. Unset: unit 1 stays empty, as before.
        if [ -n "${LANE2_FLOPPY1:-}" ]; then
            case "$LANE2_FLOPPY1" in
                *.gz) gzip -dc -- "$LANE2_FLOPPY1" > "$OUT/FLOPPY1.IMG" ;;
                *) cp -- "$LANE2_FLOPPY1" "$OUT/FLOPPY1.IMG" ;;
            esac || return 1
            printf 'disk1 = FLOPPY1.IMG\n' >> "$OUT/machine.ini"
        fi
    fi
    # LANE2_SCSI0=IMAGE and LANE2_SCSI1=IMAGE: nd100x's SCSI controller (controller.scsi.0, as
    # nd100x.ini) with a copy of IMAGE as SCSI ID 0 (DIR/SCSI0.IMG) and ID 1 (DIR/SCSI1.IMG). The
    # images are only read; a disc that SINTRAN must enter has to be released first (ndtool
    # --release on the source image). Neither set: no SCSI controller, as before.
    if [ -n "${LANE2_SCSI0:-}" ] || [ -n "${LANE2_SCSI1:-}" ]; then
        printf '\n[controller.scsi.0]\nenabled = yes\n' >> "$OUT/machine.ini"
        if [ -n "${LANE2_SCSI0:-}" ]; then
            cp -- "$LANE2_SCSI0" "$OUT/SCSI0.IMG" || return 1
            printf 'disk0 = hdd:SCSI0.IMG\n' >> "$OUT/machine.ini"
        fi
        if [ -n "${LANE2_SCSI1:-}" ]; then
            cp -- "$LANE2_SCSI1" "$OUT/SCSI1.IMG" || return 1
            printf 'disk1 = hdd:SCSI1.IMG\n' >> "$OUT/machine.ini"
        fi
    fi
}

# ses: nd-session.sh, plus what a transcript needs. "show" prints the text since the last typing;
# text the machine printed after a "show" and before the next typing was in session.log only:
# the next send/keys moved the mark past it (lane C run N6b of 2026-12-14: the NC-A06 banner and
# its "NC: " prompt came during a SLEEP after the keep). So "show" and "all" keep the log position
# they read up to in DIR/kept, and send/keys first write any text after it to the transcript,
# headed "[printed after the last look]" (tools/image/test/test-lane2-lib.sh).
ses() {
    local p
    case "${1:-}" in
        send|keys) lane2_flush_gap "$2" ;;
        start) rm -f "$2/kept" ;;
        show)
            p="$(bash "$SES" pos "$2" < /dev/null)"
            bash "$SES" from "$2" "$(cat "$2/mark" 2>/dev/null || echo 0)" "$p" < /dev/null
            echo "$p" > "$2/kept"; return 0 ;;
        all)
            p="$(bash "$SES" pos "$2" < /dev/null)"
            bash "$SES" from "$2" 0 "$p" < /dev/null
            echo "$p" > "$2/kept"; return 0 ;;
    esac
    bash "$SES" "$@" < /dev/null
}
# lane2_flush_gap DIR: the text since DIR/kept to the transcript, when it is more than blanks
lane2_flush_gap() {
    local k p gap
    [ -f "$1/kept" ] || return 0
    k="$(cat "$1/kept")"; p="$(bash "$SES" pos "$1" < /dev/null)"
    [ "$p" -gt "$k" ] || return 0
    gap="$(bash "$SES" from "$1" "$k" "$p" < /dev/null)"
    echo "$p" > "$1/kept"
    case "$gap" in *[![:space:]]*) printf '[printed after the last look]\n%s\n' "$gap" >> "$T" ;; esac
    return 0
}
keep() { ses show "$OUT" >> "$T"; printf '\n' >> "$T"; }
note() { printf '[%s]\n' "$*" >> "$T"; }
# say PROMPT SECONDS LINE: type LINE, wait for PROMPT; the console text goes to the transcript
say() { local rc; ses send "$OUT" "$3"; ses wait "$OUT" "$1" "$2"; rc=$?; keep; [ $rc -eq 0 ] || note "no prompt '$1' within $2 s after: $3"; return $rc; }
# seen reads past the wrapper: a look that goes to no transcript does not count as kept
seen() { bash "$SES" show "$OUT" < /dev/null | grep -a -q -E -- "$1"; }

# lane2_boot_login: boot, log in as the work user $U and wait until the pack's start-up job
# has ended. The base pack (ND5000.IMG of the nd100x repository) runs (SYSTEM)LOAD-MODE:BATC
# from its initial commands at every boot, and that job gives START-SWAPPER; no SYSTEM step.
lane2_boot_login() {
    printf '\n==== boot ====\n' >> "$T"
    ses start "$OUT" 14400 >> "$T" || die "the emulator did not start"
    ses expect "$OUT" "SINTRAN III RUNNING" 180 || { ses all "$OUT" >> "$T"; ses stop "$OUT" >> "$T"; die "no SINTRAN III RUNNING in 180 s (see $T)"; }
    # The MTAD server prints the last boot message of this pack some seconds after SINTRAN III
    # RUNNING. On a busy host it came after the log in's @, so the wait for a screen ending in @
    # failed (no log in as SYSTEM, 2026-12-01). Wait for it; a pack without it goes on after 60 s.
    ses expect "$OUT" "MTAD server initiated" 60 || note "no MTAD server message within 60 s"
    ses quiet "$OUT" 3 60
    ses all "$OUT" >> "$T"
    n=0; ok=0
    while [ $n -lt 10 ]; do ses keys "$OUT" '\033'; if ses expect "$OUT" "ENTER" 3; then ok=1; break; fi; n=$((n+1)); done
    [ $ok -eq 1 ] || { ses stop "$OUT" >> "$T"; die "no ENTER prompt after ESCAPE"; }
    ses keys "$OUT" "$U"'\r\r'
    ses wait "$OUT" "@" 30 "OK" || { keep; ses stop "$OUT" >> "$T"; die "no log in as $U"; }
    keep
    # The pack's start-up job starts XMSG, the servers and the ND-500 swapper; nothing may use
    # the ND-500 before it has ended (nd-session.sh startup).
    local su
    # LANE2_STARTUP_WAIT: seconds to wait for it (default 300, the wait every row had before it was a setting).
    su="$(ses startup "$OUT" "${LANE2_STARTUP_WAIT:-300}")" || { keep; note "$su"; ses stop "$OUT" >> "$T"; die "the start-up job did not end (see $T)"; }
    keep; note "$su"
}

# ---- a second terminal (lane2-term2.py) --------------------------------------------------------
# Several lane-2 runs may run at the same time, each in its own OUT-DIR (pack copy, machine.ini,
# fifo, logs and PIDs are all inside it). The one thing they can share is a telnet port. Measured
# 2026-12-11 with three lane2-commands.sh runs at once, two of them given the same port: the second
# nd100x printed "telnet: bind() failed on port N (err 98)" in emulator.err and went on running, and
# its lane2-term2.py connected to the OTHER run's machine, with no error anywhere. So:
#  - LANE2_TELNET_PORT=auto picks a free port (lane2_pick_port) and keeps it in DIR/telnet.port;
#  - before terminal 2 connects, the port must be listened on by this run's own nd100x PID
#    (lane2_port_owned), or the run stops.
# Ports are picked from LANE2_PORT_RANGE (default 21000-21999). A picked port is held for the run
# in /tmp/lane2-ports/PORT (the PID of the run's shell); a port whose holder is alive, or that any
# program listens on, is skipped. Ports 5190, 5800, 5811, 5850 and 9000 are never picked.
LANE2_PORT_DIR="${LANE2_PORT_DIR:-/tmp/lane2-ports}"

# lane2_pick_port: print a free port and hold it for this shell ($$).
lane2_pick_port() {
    local range="${LANE2_PORT_RANGE:-21000-21999}" lo hi p holder
    lo="${range%-*}"; hi="${range#*-}"
    mkdir -p "$LANE2_PORT_DIR" || return 1
    (
        flock 9
        p=$lo
        while [ "$p" -le "$hi" ]; do
            case "$p" in 5190|5800|5811|5850|9000) p=$((p+1)); continue ;; esac
            holder="$(cat "$LANE2_PORT_DIR/$p" 2>/dev/null)"
            if { [ -z "$holder" ] || ! kill -0 "$holder" 2>/dev/null; } \
                && [ -z "$(ss -Htln "sport = :$p" 2>/dev/null)" ]; then
                echo "$$" > "$LANE2_PORT_DIR/$p"; echo "$p"; exit 0
            fi
            p=$((p+1))
        done
        exit 1
    ) 9> "$LANE2_PORT_DIR/.lock"
}

# lane2_port_owned DIR PORT SECONDS: 0 when PORT is listened on by the nd100x PID of DIR/pids
# (the second PID nd-session.sh start recorded) within SECONDS.
lane2_port_owned() {
    local emu deadline=$(( SECONDS + $3 ))
    emu="$(awk '{print $2}' "$1/pids" 2>/dev/null)"
    [ -n "$emu" ] || return 1
    while :; do
        ss -Htlnp "sport = :$2" 2>/dev/null | grep -q "pid=$emu," && return 0
        [ $SECONDS -ge $deadline ] && return 1
        sleep 0.2
    done
}

# lane2_term2_port DIR PORT: the port to use; "auto" is the one lane2_term2_ini picked.
lane2_term2_port() {
    if [ "$2" = "auto" ]; then cat "$1/telnet.port"; else echo "$2"; fi
}

# lane2_term2_ini DIR PORT: let the machine in DIR offer terminals to telnet clients on 127.0.0.1:PORT,
# as ND5000.ini does (terminals 5-11 present, 8-11 offered to telnet). PORT "auto" picks a free one
# (lane2_pick_port); a given PORT must be private to this run.
lane2_term2_ini() {
    local port="$2"
    if [ "$port" = "auto" ]; then
        port="$(lane2_pick_port)" || { echo "lane2: no free port in ${LANE2_PORT_RANGE:-21000-21999}" >&2; return 1; }
    fi
    echo "$port" > "$1/telnet.port"
    printf '\n[terminals]\nenabled = 5, 6, 7, 8, 9, 10, 11\n\n[runtime]\ntelnet = %s\n' "$port" >> "$1/machine.ini"
}
# lane2_term2_start DIR PORT: connect the second terminal; its PID goes to DIR/term2.pid. Refuses
# (1) when PORT is not listened on by this run's own nd100x: then it is another program's.
lane2_term2_start() {
    local port
    port="$(lane2_term2_port "$1" "$2")"
    if ! lane2_port_owned "$1" "$port" 10; then
        echo "lane2: port $port is not this run's nd100x (another program has it; see $1/emulator.err)" >&2
        grep -a "bind() failed" "$1/emulator.err" >&2
        return 1
    fi
    set -- "$1" "$port"
    rm -f "$1/term2.fifo"; mkfifo "$1/term2.fifo" || return 1
    : > "$1/term2.log"; echo 0 > "$1/term2.mark"
    # setsid is not on macOS: without it the client runs in the caller's session
    $(command -v setsid || true) nohup python3 "$HERE/lane2-term2.py" "$2" "$1" < /dev/null > "$1/term2.err" 2>&1 &
    echo $! > "$1/term2.pid"
}
# lane2_term2_stop DIR: stop the PID lane2_term2_start recorded, nothing else.
lane2_term2_stop() {
    [ -f "$1/term2.pid" ] || return 0
    kill "$(cat "$1/term2.pid")" 2>/dev/null
    rm -f "$1/term2.pid" "$1/term2.fifo"
    lane2_port_release "$1"
}
# lane2_port_release DIR: give back the port lane2_pick_port held for this shell, if any.
lane2_port_release() {
    local p
    p="$(cat "$1/telnet.port" 2>/dev/null)"
    [ -n "$p" ] && [ "$(cat "$LANE2_PORT_DIR/$p" 2>/dev/null)" = "$$" ] && rm -f "$LANE2_PORT_DIR/$p"
    return 0
}
# GNU and BSD (macOS) tools alike: the ESC byte from printf ("\x1b" in sed is GNU only), the size
# from wc -c ("stat -c" is GNU only)
t2clean() { tr -d '\000\007' | sed "s/$(printf '\033')\[[0-9;]*[A-Za-z]//g" | tr -d '\r'; }
t2size() { wc -c < "$OUT/term2.log" | tr -d ' '; }
t2mark() { t2size > "$OUT/term2.mark"; }
t2show() { tail -c +$(( $(cat "$OUT/term2.mark") + 1 )) "$OUT/term2.log" | t2clean; }
# t2keys FORMAT: type on terminal 2 what printf makes of FORMAT; t2send TEXT: TEXT and RETURN
t2keys() { t2mark; t2write "$1"; }
t2send() { t2mark; t2write '%s\r' "$1"; }
# t2write FORMAT [ARG]: printf into term2.fifo; 1 with the reason in T2WHY when nobody reads it.
# Opening a fifo with no reader waits for ever, so: the client lane2_term2_start recorded must be
# alive (it ends when nd100x closes the line, e.g. its 60 s menu time-out), and the write itself is
# given 10 s. Boot 662 hung 20 min on such a write.
t2write() {
    T2WHY=""
    if ! kill -0 "$(cat "$OUT/term2.pid" 2>/dev/null)" 2>/dev/null; then
        T2WHY="the telnet client has ended (nd100x closed the line: $(tail -c 200 "$OUT/term2.log" | t2clean | tail -1))"
        return 1
    fi
    if ! timeout 10 bash -c 'printf "$1" "${3-}" > "$2"' _ "$1" "$OUT/term2.fifo" "${2-}"; then
        T2WHY="nobody read term2.fifo within 10 s"
        return 1
    fi
}
# t2expect REGEX SECONDS: 0 when REGEX is seen on terminal 2 since the last typing
t2expect() {
    local deadline=$(( SECONDS + $2 ))
    while :; do
        t2show | grep -a -q -E -- "$1" && return 0
        [ $SECONDS -ge $deadline ] && return 1
        sleep 0.1
    done
}
# t2quiet SECONDS MAX: wait until terminal 2 prints nothing for SECONDS (at most MAX)
t2quiet() {
    local last=-1 sz stop=$(( SECONDS + $1 )) max=$(( SECONDS + $2 ))
    while :; do
        sz=$(t2size)
        if [ "$sz" != "$last" ]; then last=$sz; stop=$(( SECONDS + $1 )); fi
        [ $SECONDS -ge $stop ] && return 0
        [ $SECONDS -ge $max ] && return 1
        sleep 0.2
    done
}
t2keep() { { printf '[terminal 2]\n'; t2show; printf '\n'; } >> "$T"; }
