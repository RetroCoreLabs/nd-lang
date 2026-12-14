#!/usr/bin/env bash
# test.sh - checks tools/xmsg-peer/xmsg_peer itself: two copies on one TCP line (one listens as
# system 901, the other dials it as system 100). The listener answers 19h with 13h (auto13 1).
#   1. autoack 0 (ACKs held back): the dialler's letter gets NO 03h within 3 s;
#   2. autoack 1: the same letter gets its 03h ACK.
# Needs gcc and the libxmsg sources under external/ndmonlib. Exit 0 pass, 1 fail, 2 set-up error.
# Usage: tools/xmsg-peer/test.sh WORKDIR     (WORKDIR is made, and only files in it are written)
set -u
[ $# -eq 1 ] || { echo "usage: $0 WORKDIR" >&2; exit 2; }
W="$1"
HERE="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$W" || exit 2
bash "$HERE/build.sh" "$W/xmsg_peer" || { echo "test.sh: build failed" >&2; exit 2; }
fail=0
run_case() { # NAME AUTOACK WANT(OK|TIMEOUT)
    local name="$1" ack="$2" want="$3" port pid rc
    port=$(( 30000 + ($$ + RANDOM) % 20000 ))
    # auto13 and autoack before wait_up: the listener reads its next command only after its own
    # wait_up returns, and the dialler can send its 19h as soon as LAPB is up on its side, so with
    # the settings after wait_up a 19h could arrive while auto13 was still 0 and get no 13h
    # (docs/BUGS.md B29, nd-lang CI run 49196877618 on macOS)
    printf 'auto13 1\nautoack %s\nwait_up 10\nsleep 8\nquit\n' "$ack" > "$W/$name.listen.txt"
    printf 'wait_up 10\nhdr 19 FFFF 0001\nexpect 13 3\nhdr 0E 0000 000A 01 02 03 04\nexpect 03 3\nquit\n' \
        > "$W/$name.dial.txt"
    "$W/xmsg_peer" "$port" 901 100 < "$W/$name.listen.txt" > "$W/$name.listen.log" 2>&1 &
    pid=$!
    # dial only once the listener says it listens (up to 10 s), not after a fixed sleep
    local i=0
    while ! grep -q "TCP listening" "$W/$name.listen.log" 2>/dev/null && [ $i -lt 100 ]; do
        sleep 0.1; i=$((i + 1))
    done
    "$W/xmsg_peer" "c:$port" 100 901 < "$W/$name.dial.txt" > "$W/$name.dial.log" 2>&1
    rc=$?
    wait "$pid"
    if [ $rc -ne 0 ]; then echo "FAIL $name: the dialling peer ended with $rc"; show "$name"; fail=1; return; fi
    if ! grep -q "EXPECT-OK 13h" "$W/$name.dial.log"; then echo "FAIL $name: no 13h for the 19h"; show "$name"; fail=1; return; fi
    if grep -q "EXPECT-$want 03h" "$W/$name.dial.log"; then echo "ok   $name: 03h $want"
    else echo "FAIL $name: wanted EXPECT-$want 03h"; show "$name"; fail=1; fi
}
show() { echo "--- $1 listener"; cat "$W/$1.listen.log"; echo "--- $1 dialler"; cat "$W/$1.dial.log"; }
run_case held 0 TIMEOUT
run_case acked 1 OK
exit $fail
