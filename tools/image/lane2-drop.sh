#!/usr/bin/env bash
# Two linked lane-2 SINTRANs (A = 100 LANEA client, B = 200 LANEB server), set up as
# nd-lang tools/image/lane2-two-tadadm.sh; then the TCP line between them is cut for CUT seconds
# (both sockets closed, A's reconnects refused) and given back. Every TCP read is logged with its time.
# Usage: lane2-drop.sh WORKDIR [CUT_SECONDS] [AFTER_SECONDS]
# MSG=1: a message during the cut (A types CONNECT-TO LANEB 60 s into it) and one after the line
# came back (B types CONNECT-TO LANEA 60 s after); both consoles are kept for the whole run.
set -u
W="$1"; CUT="${2:-180}"; AFTER="${3:-180}"
HERE="$(cd "$(dirname "$0")" && pwd)"
SES="$HERE/nd-session.sh"
export ND100X="${ND100X:-$HOME/repos/nd100x/build/bin/nd100x}"
PACK="$HOME/repos/nd100x/ND5000.IMG"
PORT_B="${PORT_B:-20460}"; PORT_RELAY="${PORT_RELAY:-20461}"
mkdir -p "$W/A" "$W/B" || exit 2
RELAYPID=""
die() { echo "lane2-drop: $*" >&2; stop_all; exit 2; }
stop_all() {
    bash "$SES" stop "$W/A" < /dev/null 2>/dev/null
    bash "$SES" stop "$W/B" < /dev/null 2>/dev/null
    [ -n "$RELAYPID" ] && kill "$RELAYPID" 2>/dev/null
}

cat > "$W/relay.py" <<'EOF'
import os, socket, sys, threading, time
lport, rport, logname, flag = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], sys.argv[4]
log = open(logname, 'w'); lock = threading.Lock()
def L(s):
    with lock:
        log.write('%.3f %s\n' % (time.time(), s)); log.flush()
srv = socket.socket(); srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
srv.bind(('127.0.0.1', lport)); srv.listen(1)
def pump(src, dst, tag):
    while True:
        try:
            d = src.recv(65536)
        except OSError:
            break
        if not d:
            break
        L('%s %s' % (tag, d.hex(' ')))
        try:
            dst.sendall(d)
        except OSError:
            break
while True:
    a, _ = srv.accept()
    if os.path.exists(flag):
        L('REFUSED a connection from A (cut)')
        a.close(); continue
    while True:
        try:
            b = socket.create_connection(('127.0.0.1', rport)); break
        except OSError:
            time.sleep(0.5)
    L('CONNECTED A-B')
    t = threading.Thread(target=pump, args=(b, a, 'B>A'), daemon=True); t.start()
    def watch():
        while not os.path.exists(flag):
            time.sleep(0.2)
        L('CUT: both sockets closed')
        for s in (a, b):
            try: s.shutdown(socket.SHUT_RDWR)
            except OSError: pass
            s.close()
    threading.Thread(target=watch, daemon=True).start()
    pump(a, b, 'A>B')
    L('A-B connection ended')
EOF

for m in A B; do cp "$PACK" "$W/$m/ND5000.IMG" || die "cannot copy the pack"; done
ndtool -f "$W/B/ND5000.IMG" --set-cpu 200 < /dev/null > "$W/B/setcpu.log" 2>&1 || die "--set-cpu 200 failed"

. "$HERE/lane2-lib.sh"
U=SYSTEM
lane2_machine_ini "$W/A"; lane2_machine_ini "$W/B"
printf '\n[controller.hdlc.1]\nenabled = yes\nmode = server\nport = %s\n' "$PORT_B" >> "$W/B/machine.ini"
printf '\n[controller.hdlc.1]\nenabled = yes\nmode = client\nhost = 127.0.0.1\nport = %s\n' "$PORT_RELAY" >> "$W/A/machine.ini"

python3 -u "$W/relay.py" "$PORT_RELAY" "$PORT_B" "$W/relay.log" "$W/cut.flag" > "$W/relay.err" 2>&1 &
RELAYPID=$!
echo "relay PID $RELAYPID" > "$W/pids.txt"

( OUT="$W/B"; T="$W/B.txt"; lane2_boot_login ) & PB=$!
( OUT="$W/A"; T="$W/A.txt"; lane2_boot_login ) & PA=$!
wait $PB || die "B did not boot"; wait $PA || die "A did not boot"
cat "$W/A/pids" "$W/B/pids" >> "$W/pids.txt" 2>/dev/null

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
ses expect "$W/A" "Link started" 60 || true
sleep 10
on B "DEFINE-REMOTE-NAME 200,LANEA,100" "Ok|error" 30
on A "DEFINE-REMOTE-NAME 100,LANEB,200" "Ok|error" 30
for m in B A; do on $m "LIST-SYSTEMS" "XROUT system" 30; on $m "" "System" 30; on $m "" "X-C:" 60; done
for m in B A; do on $m "EXIT" "@" 30; done
sleep 60
date +%s.%N > "$W/t-cut"
touch "$W/cut.flag"
for s in $(seq 1 $((CUT / 30))); do
    sleep 30
    for m in A B; do OUT="$W/$m"; T="$W/$m.txt"; ses quiet "$OUT" 1 3; note "t+$((s*30)) s of the cut"; keep; done
    if [ "${MSG:-0}" = 1 ] && [ $s -eq 2 ]; then
        date +%s.%N > "$W/t-msg-cut"
        OUT="$W/A"; T="$W/A.txt"; ses send "$OUT" "CONNECT-TO LANEB"; ses quiet "$OUT" 5 60; note "A: CONNECT-TO LANEB during the cut"; keep
    fi
done
for m in B A; do on $m "XMSG-COMMAND" "." 30; on $m "LIST-SYSTEMS" "XROUT system" 30; on $m "" "System" 30; on $m "" "X-C:" 60; on $m "EXIT" "@" 30; done
date +%s.%N > "$W/t-back"
rm -f "$W/cut.flag"
for s in $(seq 1 $((AFTER / 30))); do
    sleep 30
    for m in A B; do OUT="$W/$m"; T="$W/$m.txt"; ses quiet "$OUT" 1 3; note "t+$((s*30)) s after the line came back"; keep; done
    if [ "${MSG:-0}" = 1 ] && [ $s -eq 2 ]; then
        date +%s.%N > "$W/t-msg-back"
        OUT="$W/B"; T="$W/B.txt"; ses send "$OUT" "CONNECT-TO LANEA"; ses quiet "$OUT" 5 60; note "B: CONNECT-TO LANEA after the line came back"; keep
    fi
done
for m in B A; do on $m "XMSG-COMMAND" "." 30; on $m "LIST-SYSTEMS" "XROUT system" 30; on $m "" "System" 30; on $m "" "X-C:" 60; on $m "EXIT" "@" 30; done
for m in A B; do OUT="$W/$m"; T="$W/$m.txt"; ses all "$OUT" >> "$W/$m.all.txt"; done
stop_all
wait 2>/dev/null
echo "done: $W"
