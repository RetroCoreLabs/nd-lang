#!/usr/bin/env bash
# Two linked lane-2 SINTRANs (A = 100 LANEA, B = 200 LANEB), linked and made friends as
# lane2-drop.sh MSG=1 (no line cut). A types COS-FILE-TRA-E02 and APPEND-REMOTE-BATCH LANEB(SYSTEM) and both consoles are
# kept until the job has run on B. Every TCP read between them is logged with its time
# (relay.log, A>B and B>A). Two job files differ so the log shows which one ran:
# (SYSTEM)RBA:BATC on A's pack creates RBA-RAN:DATA, (SYSTEM)RBB:BATC on B's pack creates RBB-RAN:DATA.
# Usage: lane2-rbatch.sh WORKDIR [WAIT_SECONDS]
set -u
W="$1"; WAITS="${2:-240}"
HERE="$(cd "$(dirname "$0")" && pwd)"
SES="$HERE/nd-session.sh"
export ND100X="${ND100X:-$HOME/repos/nd100x/build/bin/nd100x}"
PACK="$HOME/repos/nd100x/ND5000.IMG"
FT_PROG="${FT_PROG:-$HOME/sintranx-test/root/SYSTEM/COS-FILE-TRA-E02.PROG}"
XFTRA_PROG="${XFTRA_PROG:-$HOME/sintranx-test/root/SYSTEM/COS-XFTRA-E02.PROG}"
PORT_B="${PORT_B:-20470}"; PORT_RELAY="${PORT_RELAY:-20471}"
mkdir -p "$W/A" "$W/B" || exit 2
RELAYPID=""
die() { echo "lane2-rbatch: $*" >&2; stop_all; exit 2; }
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
    python3 -c '
import sys
t=("@ENTER SYSTEM,,,\r@CREATE-FILE RB%s-RAN:DATA,0\r@LOGOUT\r\033\033" % sys.argv[2]).encode()
o=bytes(c|0x80 if bin(c).count("1")%2 else c for c in t)
open(sys.argv[1],"wb").write(o)' "$W/$m/RB$m.BATC" "$m"
    ndtool --put "$W/$m/RB$m.BATC" "SYSTEM/RB$m:BATC" "$W/$m/ND5000.IMG" < /dev/null > "$W/$m/put.log" 2>&1 \
        || die "ndtool --put on $m: $(tail -1 "$W/$m/put.log")"
    # The COSMOS file-transfer program (APPEND-REMOTE-BATCH is its command, ND-60.163.4 section H).
    ndtool --put "$FT_PROG" "SYSTEM/COS-FILE-TRA-E02:PROG" "$W/$m/ND5000.IMG" < /dev/null >> "$W/$m/put.log" 2>&1 \
        || die "ndtool --put COS-FILE-TRA-E02 on $m: $(tail -1 "$W/$m/put.log")"
    # The *XFTRA server program, loaded below.
    ndtool --put "$XFTRA_PROG" "SYSTEM/COS-XFTRA-E02:PROG" "$W/$m/ND5000.IMG" < /dev/null >> "$W/$m/put.log" 2>&1 \
        || die "ndtool --put COS-XFTRA-E02 on $m: $(tail -1 "$W/$m/put.log")"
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
on B "DEFINE-FRIEND-SYSTEM" "System" 30; on B "LANEA" "Ok|error" 30
on A "DEFINE-FRIEND-SYSTEM" "System" 30; on A "LANEB" "Ok|error" 30
for m in B A; do on $m "LIST-SYSTEMS" "XROUT system" 30; on $m "" "System" 30; on $m "" "X-C:" 60; done
for m in B A; do on $m "EXIT" "@" 30; done
for m in B A; do on $m "START-TADADM" "@" 30; done
for m in B A; do on $m "LIST-BATCH-PROCESS" "@" 30; done
# The *XFTRA server: XFTRAD is not in this image (ABORT/RT XFTRAD answer ILLEGAL PARAMETER), so it is
# loaded as COSMOS's COS-XFTRA-E02:MODE does (RT-LOADER lines copied from it; the program file is in
# SYSTEM here, not COSMOS-BASIC). The MODE file sets the remote batch device at 61465B to 1241 (batch 2),
# so B starts a second batch process.
for m in B A; do
    on $m "RT-LOADER" "\*|:" 60
    on $m "CLEAR-SEGMENT XFTRAD" "\?|\*|:" 30
    on $m "YES" "\*|:" 30
    on $m "NEW-SEGMENT XFTRAD,2,,,,,,,,,,,,,,," "\*|:" 30
    on $m "READ-PROGFILE (SYSTEM)COS-XFTRA-E02,,,,," "\*|:" 120
    on $m "END-LOAD" "\*|:" 60
    on $m "DECLARE-PROGRAM XFTRAD,," "\*|:" 30
    on $m "CHANGE-RT-DESCRIPTION XFTRAD 30 XFTRAD,,0,,,,,," "\*|:" 30
    on $m "EXIT-LOADER" "@" 30
    # COS-XFTRA-E02:MODE then sets the remote batch device (61465B: 0 no batch, 1237 batch 1,
    # 1241 batch 2) and the time-out (61641B, seconds, octal) with LOOK S XFTRAD. Without it B's
    # XFTRAD answered "No remote batch service available here" (run rb5).
    if [ "$m" = B ]; then
        on $m "LOOK S XFTRAD" "." 30
        on $m "61465/${RBDEV:-1241}" "." 30
        on $m "61641/1130" "." 30
        on $m "." "@" 30
    fi
    on $m "RT XFTRAD" "@" 30
done
on B "BATCH" "@" 30
on B "LIST-BATCH-PROCESS" "@" 30
# The output file exists before the job (xmsg-decode skill, remote batch rule 4).
on B "CREATE-FILE RBOUT:SYMB,0" "@" 30
sleep 30
date +%s.%N > "$W/t-append"
echo "APPEND $(date +%s.%N)" >> "$W/relay.log.mark"
on A "COS-FILE-TRA-E02" "F-T:" 60
on A "APPEND-REMOTE-BATCH" "name\?|:" 30
on A "LANEB(SYSTEM)" "file\?|:" 30
# The input file is read on the far side: (SYSTEM)RBA:BATC, on A only, gave
# "Sintran file system error: NO SUCH FILE NAME" from B's *XFTRA. INPUT=RBA repeats that run.
on A "(SYSTEM)${INPUT:-RBB}:BATC" "file\?|:" 30
on A "RBOUT:SYMB" "F-T:" 90
on A "EXIT" "@" 30
for s in $(seq 1 $((WAITS / 30))); do
    sleep 30
    for m in A B; do OUT="$W/$m"; T="$W/$m.txt"; ses quiet "$OUT" 1 3; note "t+$((s*30)) s after APPEND-REMOTE-BATCH"; keep; done
done
for m in B A; do on $m "LIST-BATCH-PROCESS" "@" 30; on $m "LIST-FILES RB" "@" 30; done
on B "LIST-FILES RBOUT" "@" 30
for m in A B; do OUT="$W/$m"; T="$W/$m.txt"; ses all "$OUT" >> "$W/$m.all.txt"; done
stop_all
wait 2>/dev/null
echo "done: $W"
