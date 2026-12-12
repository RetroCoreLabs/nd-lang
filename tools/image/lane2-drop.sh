#!/usr/bin/env bash
# Two linked lane-2 SINTRANs (A = 100 LANEA client, B = 200 LANEB server), set up as
# nd-lang tools/image/lane2-two-tadadm.sh; then the TCP line between them is cut for CUT seconds
# (both sockets closed, A's reconnects refused) and given back. Every TCP read is logged with its time.
# Usage: lane2-drop.sh WORKDIR [CUT_SECONDS] [AFTER_SECONDS]
# MSG=1: a message during the cut and one after the line came back. (SYSTEM)COS-CONN-TO-E02:PROG
# (CONNTO_PROG, the host copy) is put on both packs, both sides make the other a friend system and
# start TADADM, as nd-lang tools/image/lane2-two-tadadm.sh. 60 s into the cut A runs COS-CONN-TO-E02
# and types CONNECT-TO LANEB at its C-T: prompt; 60 s after the line came back B does the same with
# CONNECT-TO LANEA. Both consoles are kept for the whole run.
set -u
W="$1"; CUT="${2:-180}"; AFTER="${3:-180}"
CONNTO_PROG="${CONNTO_PROG:-$HOME/sintranx-test/root/SYSTEM/COS-CONN-TO-E02.PROG}"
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

for m in A B; do
    cp "$PACK" "$W/$m/ND5000.IMG" || die "cannot copy the pack"
    if [ "${MSG:-0}" = 1 ]; then
        ndtool --put "$CONNTO_PROG" "SYSTEM/COS-CONN-TO-E02:PROG" "$W/$m/ND5000.IMG" < /dev/null > "$W/$m/put.log" 2>&1             || die "ndtool --put on $m: $(tail -1 "$W/$m/put.log")"
        ndtool --stat "SYSTEM/COS-CONN-TO-E02:PROG" "$W/$m/ND5000.IMG" < /dev/null > "$W/$m/stat.log" 2>&1             || die "COS-CONN-TO-E02:PROG is not on $m's pack: $(tail -1 "$W/$m/stat.log")"
    fi
done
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
if [ "${MSG:-0}" = 1 ]; then
    on B "DEFINE-FRIEND-SYSTEM" "System" 30; on B "LANEA" "Ok|error" 30
    on A "DEFINE-FRIEND-SYSTEM" "System" 30; on A "LANEB" "Ok|error" 30
fi
for m in B A; do on $m "LIST-SYSTEMS" "XROUT system" 30; on $m "" "System" 30; on $m "" "X-C:" 60; done
for m in B A; do on $m "EXIT" "@" 30; done
if [ "${MSG:-0}" = 1 ]; then for m in B A; do on $m "START-TADADM" "@" 30; done; fi
# connto M NAME: on machine M run COS-CONN-TO-E02 and type CONNECT-TO NAME at its prompt; the
# console is kept for 90 s whatever it prints.
connto() {
    local OUT="$W/$1" T="$W/$1.txt"
    ses send "$OUT" "COS-CONN-TO-E02"; ses expect "$OUT" "C-T:" 30 || note "$1: no C-T: prompt"
    ses quiet "$OUT" 1 5; keep
    date +%s.%N > "$W/t-msg-$1"
    ses send "$OUT" "CONNECT-TO $2"; ses quiet "$OUT" 10 90; note "$1: CONNECT-TO $2"; keep
    # Leave the program before the next XMSG-COMMAND: EXIT at C-T: gives CR LF and @
    # (moned-keys-lane2-2026-12-09.md). Without it the XMSG-COMMAND lines went to C-T:.
    ses send "$OUT" "EXIT"; ses expect "$OUT" "@" 30 || note "$1: no @ after EXIT at C-T:"
    ses quiet "$OUT" 1 5; keep
}
sleep 60
date +%s.%N > "$W/t-cut"
touch "$W/cut.flag"
for s in $(seq 1 $((CUT / 30))); do
    sleep 30
    for m in A B; do OUT="$W/$m"; T="$W/$m.txt"; ses quiet "$OUT" 1 3; note "t+$((s*30)) s of the cut"; keep; done
    if [ "${MSG:-0}" = 1 ] && [ $s -eq 2 ]; then
        date +%s.%N > "$W/t-msg-cut"; note "A: CONNECT-TO LANEB during the cut"; connto A LANEB
    fi
done
for m in B A; do on $m "XMSG-COMMAND" "." 30; on $m "LIST-SYSTEMS" "XROUT system" 30; on $m "" "System" 30; on $m "" "X-C:" 60; on $m "EXIT" "@" 30; done
date +%s.%N > "$W/t-back"
rm -f "$W/cut.flag"
for s in $(seq 1 $((AFTER / 30))); do
    sleep 30
    for m in A B; do OUT="$W/$m"; T="$W/$m.txt"; ses quiet "$OUT" 1 3; note "t+$((s*30)) s after the line came back"; keep; done
    if [ "${MSG:-0}" = 1 ] && [ $s -eq 2 ]; then
        date +%s.%N > "$W/t-msg-back"; note "B: CONNECT-TO LANEA after the line came back"; connto B LANEA
    fi
done
for m in B A; do on $m "XMSG-COMMAND" "." 30; on $m "LIST-SYSTEMS" "XROUT system" 30; on $m "" "System" 30; on $m "" "X-C:" 60; on $m "EXIT" "@" 30; done
for m in A B; do OUT="$W/$m"; T="$W/$m.txt"; ses all "$OUT" >> "$W/$m.all.txt"; done
stop_all
wait 2>/dev/null
echo "done: $W"
