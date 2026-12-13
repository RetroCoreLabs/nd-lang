#!/usr/bin/env bash
# lane2-two-tadadm.sh - two linked lane-2 SINTRANs (A = system 100 LANEA, B = system 200 LANEB),
# CONNECT-TO from A into B, and on B a guest MON trace with the host time on every line.
# Made for the TADADM FD-step measurement (docs/measurements/tadadm-fd-step-lane2-2026-12-08.md);
# the set-up is that of docs/measurements/connect-to-remote-lane2-2026-12-08.md.
#
# Usage: lane2-two-tadadm.sh WORKDIR CONNTO_PROG [IDLE_SECONDS]
#   WORKDIR      an empty work folder (machines A and B, the relay log, the transcripts go here)
#   CONNTO_PROG  the host copy of (SYSTEM)COS-CONN-TO-E02:PROG
#   IDLE_SECONDS how long the CONNECT-TO session is left with no key (default 240)
# Environment:
#   ND100X       the nd100x binary (default ~/repos/nd100x/build/bin/nd100x)
#   LANE2_PACK   the pack to copy (default ~/repos/nd100x/ND5000.IMG; only read)
#   PORT_B       B's HDLC server port (default 5960); PORT_RELAY the relay's port (default 5961)
#   FROM=B       B runs CONNECT-TO into LANEA (default: A into LANEB)
#   CUT_A_AFTER_FD=1  the relay stops passing A>B from TADADM's first FD letter B>A on (B gets no
#                acknowledgement of it); every dropped read is in relay.log as A>B-CUT
#
# Output in WORKDIR: A/ and B/ session folders (B/emulator.tlog and A/emulator.tlog = the guest MON
# trace, each line "HOSTTIME line"), relay.log ("HOSTTIME A>B|B>A hex" per TCP read), A.txt, B.txt.
# Every process started is stopped by its recorded PID at the end; nothing is stopped by name.

set -u
[ $# -ge 2 ] || { echo "usage: $0 WORKDIR CONNTO_PROG [IDLE_SECONDS]" >&2; exit 2; }
W="$1"; PROG="$2"; IDLE="${3:-240}"
HERE="$(cd "$(dirname "$0")" && pwd)"
SES="$HERE/nd-session.sh"
REAL_ND100X="${ND100X:-$HOME/repos/nd100x/build/bin/nd100x}"
PACK="${LANE2_PACK:-$HOME/repos/nd100x/ND5000.IMG}"
PORT_B="${PORT_B:-5960}"; PORT_RELAY="${PORT_RELAY:-5961}"
NDTOOL="${NDTOOL:-ndtool}"
mkdir -p "$W/A" "$W/B" || exit 2
RELAYPID=""

die() { echo "lane2-two-tadadm: $*" >&2; stop_all; exit 2; }
stop_all() {
    bash "$SES" stop "$W/A" < /dev/null 2>/dev/null
    bash "$SES" stop "$W/B" < /dev/null 2>/dev/null
    [ -n "$RELAYPID" ] && kill "$RELAYPID" 2>/dev/null
}

# nd100x through a wrapper: stderr (the guest MON trace) through a line stamper into emulator.tlog.
cat > "$W/stamp.py" <<'EOF'
import sys, time
out = open(sys.argv[1], 'wb')
for line in sys.stdin.buffer:
    out.write(b'%.3f ' % time.time() + line)
    out.flush()
EOF
cat > "$W/nd100x-stamped" <<EOF
#!/usr/bin/env bash
exec 2> >(exec python3 -u "$W/stamp.py" emulator.tlog)
exec "$REAL_ND100X" "\$@"
EOF
chmod +x "$W/nd100x-stamped"
export ND100X="$W/nd100x-stamped" ND100X_GUEST_MON_TRACE=1

# The relay A -> B: one TCP connection, every read written with the host time.
cat > "$W/relay.py" <<'EOF'
import socket, sys, threading, time
lport, rport, logname = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
log = open(logname, 'w'); lock = threading.Lock()
srv = socket.socket(); srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
srv.bind(('127.0.0.1', lport)); srv.listen(1)
a, _ = srv.accept()
while True:
    try:
        b = socket.create_connection(('127.0.0.1', rport)); break
    except OSError:
        time.sleep(0.5)
# CUT_A_AFTER_FD=1: from the first B>A read holding TADADM's FD letter (00 00 00 02 FD 00) on, every A>B
# read is logged with the tag A>B-CUT and not passed on: B never hears A again (no acknowledgement).
cut_mode = len(sys.argv) > 4 and sys.argv[4] == '1'
cut = False
def pump(src, dst, tag):
    global cut
    while True:
        d = src.recv(65536)
        if not d:
            break
        with lock:
            if cut_mode and tag == 'B>A' and bytes.fromhex('00000002fd00') in d and not cut:
                cut = True
                log.write('%.3f CUT from here: A>B is no longer passed on\n' % time.time())
            drop = cut and tag == 'A>B'
            log.write('%.3f %s %s\n' % (time.time(), tag + ('-CUT' if drop else ''), d.hex(' '))); log.flush()
        if not drop:
            dst.sendall(d)
t = threading.Thread(target=pump, args=(b, a, 'B>A'), daemon=True); t.start()
pump(a, b, 'A>B')
EOF

for m in A B; do
    cp "$PACK" "$W/$m/ND5000.IMG" || die "cannot copy the pack"
    "$NDTOOL" --put "$PROG" "SYSTEM/COS-CONN-TO-E02:PROG" "$W/$m/ND5000.IMG" < /dev/null > "$W/$m/put.log" 2>&1 \
        || die "ndtool --put on $m: $(tail -1 "$W/$m/put.log")"
    "$NDTOOL" --stat "SYSTEM/COS-CONN-TO-E02:PROG" "$W/$m/ND5000.IMG" < /dev/null > "$W/$m/stat.log" 2>&1 \
        || die "COS-CONN-TO-E02:PROG is not on $m's pack: $(tail -1 "$W/$m/stat.log")"
    if [ -n "${LOOP:-}" ]; then
        # LOOP=SECONDS: TXLOOP:BPUN, a program at 1000B that writes X CR LF on its own terminal for
        # ever (SAT 1; SAA 'X'; MON 2; ... JMP back), started from the far side's TAD after WHO-IS-ON
        # and stopped with ESCAPE after SECONDS. Block form of sintranx src/tests/test_tad.c write_bpun:
        # LOAD-BINARY of it answered END OF FILE on lane 2 (run tl2), so this form is not one SINTRAN
        # loads; LOOP_CMD= types another command instead (run tl3: HELP).
        python3 - "$W/$m/TXLOOP.BPUN" <<'PYEOF'
import sys, struct
w = [0o171001, 0o170400 | ord('X'), 0o153002, 0o171001, 0o170415, 0o153002,
     0o171001, 0o170412, 0o153002, 0o124367]
b = b"\r\n001000/000000\r\n000000\r\n000001!" + struct.pack('>HH', 0o1000, len(w))
b += b''.join(struct.pack('>H', x) for x in w) + struct.pack('>HH', sum(w) & 0xFFFF, 0)
open(sys.argv[1], 'wb').write(b)
PYEOF
        "$NDTOOL" --put "$W/$m/TXLOOP.BPUN" "SYSTEM/TXLOOP:BPUN" "$W/$m/ND5000.IMG" < /dev/null >> "$W/$m/put.log" 2>&1 \
            || die "ndtool --put TXLOOP on $m: $(tail -1 "$W/$m/put.log")"
    fi
done
"$NDTOOL" -f "$W/B/ND5000.IMG" --set-cpu 200 < /dev/null > "$W/B/setcpu.log" 2>&1 || die "--set-cpu 200 failed"

. "$HERE/lane2-lib.sh"
U=SYSTEM
lane2_machine_ini "$W/A"; lane2_machine_ini "$W/B"
printf '\n[controller.hdlc.1]\nenabled = yes\nmode = server\nport = %s\n' "$PORT_B" >> "$W/B/machine.ini"
printf '\n[controller.hdlc.1]\nenabled = yes\nmode = client\nhost = 127.0.0.1\nport = %s\n' "$PORT_RELAY" >> "$W/A/machine.ini"

python3 -u "$W/relay.py" "$PORT_RELAY" "$PORT_B" "$W/relay.log" "${CUT_A_AFTER_FD:-0}" > "$W/relay.err" 2>&1 &
RELAYPID=$!
echo "relay PID $RELAYPID" > "$W/pids.txt"

# Boot both at once.
( OUT="$W/B"; T="$W/B.txt"; lane2_boot_login ) & PB=$!
( OUT="$W/A"; T="$W/A.txt"; lane2_boot_login ) & PA=$!
wait $PB || die "B did not boot"; wait $PA || die "A did not boot"
cat "$W/A/pids" "$W/B/pids" >> "$W/pids.txt"

# on M TEXT REGEX SECONDS: type TEXT on machine M, wait for REGEX, keep the text
on() {
    local OUT="$W/$1" T="$W/$1.txt" rc
    ses send "$OUT" "$2"; ses expect "$OUT" "$3" "$4"; rc=$?
    ses quiet "$OUT" 1 10; keep; [ $rc -eq 0 ] || note "no '$3' within $4 s after: $2"; return $rc
}
for m in B A; do
    on $m "SET-AVAILABLE" "@" 30
    on $m "XMSG-COMMAND" "." 30
done
on B "DEFINE-LOCAL-SYSTEM 200" "Ok" 30
on B "DEFINE-REMOTE-NAME 200,LANEB,200" "Ok" 30
on B "START-LINK,1360,,,-1,," "Ok" 30
on A "DEFINE-LOCAL-SYSTEM 100" "Ok" 30
on A "DEFINE-REMOTE-NAME 100,LANEA,100" "Ok" 30
on A "START-LINK,1360,,,-1,," "Ok" 30
OUT="$W/A" ses expect "$W/A" "Link started" 60 || true
sleep 10
on B "DEFINE-REMOTE-NAME 200,LANEA,100" "Ok|error" 30
on B "DEFINE-FRIEND-SYSTEM" "System" 30
on B "LANEA" "Ok|error" 30
on A "DEFINE-REMOTE-NAME 100,LANEB,200" "Ok|error" 30
on A "DEFINE-FRIEND-SYSTEM" "System" 30
on A "LANEB" "Ok|error" 30
for m in B A; do
    on $m "EXIT" "@" 30
    on $m "START-TADADM" "@" 30
done
date +%s.%N > "$W/t-tadadm-started"

# FROM=B: B (system 200) runs CONNECT-TO into LANEA, the side whose number is the lower one
# (sintranx BUGS S82: which name XSGNI with no parameter gives the program).
F="${FROM:-A}"; if [ "$F" = B ]; then TO=LANEA; else F=A; TO=LANEB; fi
on $F "COS-CONN-TO-E02" "C-T:" 30
date +%s.%N > "$W/t-connect"
on $F "CONNECT-TO $TO" "ESTABLISHED|ERROR|rror" 60
ses keys "$W/$F" '\033'; ses expect "$W/$F" "ENTER" 30; ses quiet "$W/$F" 2 20
OUT="$W/$F"; T="$W/$F.txt"; keep
ses keys "$W/$F" 'SYSTEM\r\r'; ses expect "$W/$F" "OK" 30; ses quiet "$W/$F" 2 20; keep
on $F "WHO-IS-ON" "SYSTEM" 30
if [ -n "${LOOP:-}" ]; then
    date +%s.%N > "$W/t-loop-start"
    # A bare TXLOOP gave "TXLOOP" NO SUCH FILE NAME on lane 2 (run tl1): the @ prompt does not take
    # a :BPUN by its name; LOAD-BINARY does (docs/measurements/bpun-start-2026-12-09.md).
    ses send "$W/$F" "${LOOP_CMD:-LOAD-BINARY TXLOOP:BPUN}"; sleep "$LOOP"
    date +%s.%N > "$W/t-loop-escape"
    ses keys "$W/$F" '\033'; ses expect "$W/$F" "@" 30; ses quiet "$W/$F" 2 20
    OUT="$W/$F"; T="$W/$F.txt"; keep
fi
date +%s.%N > "$W/t-idle-start"
sleep "$IDLE"
on $F "LOGOUT" "EXIT" 30
sleep 120
OUT="$W/$F"; T="$W/$F.txt"; ses quiet "$W/$F" 1 5; keep
date +%s.%N > "$W/t-end"
stop_all
wait 2>/dev/null
echo "done: $W"
