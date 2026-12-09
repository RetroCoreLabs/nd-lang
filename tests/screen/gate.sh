#!/usr/bin/env bash
# gate.sh PLANC CC RUNTIME_INCLUDE LIBPLANC NAMES_DIR WORK - the screen library's gate.
#
# runtime/screen-planc/VTLIB.PLNC, built for the PC (planc --emit c, the C compiler, libplanc)
# with the ND-500's key form (runtime/screen-planc/500/VTKEY.DEFS), as the golden files are the ND-500's,
# runs the probes SCROUT (every output routine), SCRKEY (eight keys read with VTINBT) and SCRCHR
# (every byte 0-377B written with VTWRIT) on
# terminal types 103 (TDV 2200) and 6 (VT100). Everything the program itself sends to the
# terminal (the echo of typed keys goes to a file of its own, PLANC_ECHO_FILE) must
# equal, byte for byte, golden/PROBE.TYPE.out: what the same probe sent when it was built with the
# REAL VTM (COBOL-85-LIB:NRF) and ran on the ND-500 in sintranx, cut out of the monitor-call log
# by golden-from-log.py. SCRKEY reads golden/SCRKEY.TYPE.in, the bytes the terminal delivered to
# the real VTM in that run (parity bits included).
#
# How the golden files were made (2026-12-08): each probe built with planc --target 500, nd500-as
# and ndlink against COBOL-85-LIB:NRF (the real VTM), MON-CALL-LIB-A00:NRF and PLANC-LIB:NRF; run in
# sintranx with --mon-log after @SET-TERMINAL-TYPE ,103 and ,6; for SCRKEY the keys were typed while
# it ran (type 6: ESC [A, Control-_, a, ESC O Q, ESC O R, ESC [17~, Control-H, CR, ESC [6~, ESC O y;
# type 103: ESC [00_, ESC [68_, ESC [42_, a, Control-A, ESC [13U, z, CR); then
# golden-from-log.py LOG golden/PROBE.TYPE.out [golden/PROBE.TYPE.in]. Never edited by hand.
# SCRCHR's goldens were made the same way on 2026-12-09 (no keys typed).
#
# Needs the terminal table DDBTABLES-E:VTM, a Norsk Data file that is not in this repository:
# the variable VTM_TABLE names it. Without it the gate is NOT RUN (exit 77), never passed.
# Carriage returns are taken out of both sides before the comparison, as in tests/host/e2e_host.c:
# the PC runtime ends an OUTPUT line with a line feed only (runtime/planc_io.c), the ND-500 with
# carriage return and line feed. WHAT THIS HIDES: a carriage return the library itself sends too
# many or too few. None of the routines measured sends one.
# The golden file holds the bytes the program PASSED to the monitor calls (golden-from-log.py); the PC
# program's terminal stream is what ndmonlib's host terminal makes of them: bit 7 off (the parity bit,
# mon_terminal_put_byte, as SINTRAN III sends to a terminal not in 8-bit mode) and a 0 byte dropped
# (stdio_write_char). So the golden goes through the same two steps before the comparison. WHAT THIS
# HIDES: bit 7 of a byte and a 0 byte the library sends (SCRCHR type 103, byte 235B: FF FF 80 is
# compared as 7F 7F).
# Exit 0 all equal, 1 a difference or a build failure (named), 77 NOT RUN.
set -u
planc=$1 cc=$2 rtinc=$3 lib=$4 names=$5 work=$6
here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "$here/../.." && pwd)
if [ -z "${VTM_TABLE:-}" ] || [ ! -f "$VTM_TABLE" ]; then
    echo "screen gate NOT RUN: VTM_TABLE does not name the file DDBTABLES-E:VTM"
    exit 77
fi
mkdir -p "$work/root/SYSTEM"
cp "$VTM_TABLE" "$work/root/SYSTEM/DDBTABLES-E.VTM"
syslibs="-lm"
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) syslibs="-lws2_32 -lbcrypt" ;; # bcrypt: ndmonlib's mon_password.c in libplanc
    *) syslibs="-lm -lpthread" ;;
esac
if ! "$planc" --emit c -I "$names" -I "$src/runtime/screen-planc/500" "$src/runtime/screen-planc/VTLIB.PLNC" -o "$work/vtlib.c" \
        > "$work/vtlib.log" 2>&1; then
    echo "FAIL VTLIB: planc refused it"; cat "$work/vtlib.log"; exit 1
fi
fail=0
for p in SCROUT SCRKEY SCRCHR; do
    if ! "$planc" --emit c "$here/$p.PLNC" -o "$work/$p.c" > "$work/$p.log" 2>&1 ||
       ! "$cc" -std=c99 -I"$rtinc" "$work/$p.c" "$work/vtlib.c" "$lib" $syslibs -o "$work/$p" \
            >> "$work/$p.log" 2>&1; then
        echo "FAIL $p: did not build"; cat "$work/$p.log"; fail=1; continue
    fi
    for t in 103 6; do
        in=/dev/null
        [ -f "$here/golden/$p.$t.in" ] && in="$here/golden/$p.$t.in"
        # The echo of the typed keys goes to its own file (PLANC_ECHO_FILE): golden/PROBE.TYPE.out
        # is the program's own output only, as golden-from-log.py cuts it from the log. The echo is
        # held to golden/PROBE.TYPE.echo where there is one: what the REAL VTM's run in sintranx showed
        # as echo on the screen (2026-12-09, the same keys typed 0.7 s apart and all at once, the same
        # echo both times: `z` on type 103, nothing on type 6). The MON log holds no echo, so this file
        # was written from the screen, not cut by a script. Not measurable there: whether a control
        # byte (ESC, CR, Control-A) is echoed; ECH5, the echo table in force for a key's first byte,
        # echoes printable characters only (BUGS.md P35).
        PLANC_SINTRAN_ROOT="$work/root" PLANC_SINTRAN_USER=SYSTEM NDMON_TERMINAL_TYPE=$t \
            PLANC_ECHO_FILE="$work/$p.$t.echo" \
            "$work/$p" < "$in" > "$work/$p.$t.got" 2> "$work/$p.$t.err"
        tr -d '' < "$work/$p.$t.got" > "$work/$p.$t.got.nocr"
        tr '\200-\377' '\000-\177' < "$here/golden/$p.$t.out" | tr -d '\r\000' > "$work/$p.$t.want.nocr"
        if cmp -s "$work/$p.$t.got.nocr" "$work/$p.$t.want.nocr"; then
            echo "ok   $p type $t"
        else
            echo "FAIL $p type $t: the bytes differ from golden/$p.$t.out"
            cmp "$work/$p.$t.got.nocr" "$work/$p.$t.want.nocr" | head -1
            fail=1
        fi
        if [ -f "$here/golden/$p.$t.echo" ]; then
            if cmp -s "$work/$p.$t.echo" "$here/golden/$p.$t.echo"; then
                echo "ok   $p type $t echo"
            else
                echo "FAIL $p type $t echo: differs from golden/$p.$t.echo"
                od -c "$work/$p.$t.echo" | head -2
                fail=1
            fi
        fi
    done
done
# BUGS P39: a key word 00 b hands back value b of record part 2 (a count, then that many codes). SCRKEY
# again on type 103 with a copy of the table in which part 2's value 1 (the value of the key ESC [68_,
# record bytes 152h-155h of type 103 = file bytes 3816h-3819h of DDBTABLES-E:VTM, the record starts at
# file byte 36C4h) is changed from `02 9f 01 00`:
#   p2  `03 9f 33 00`: ESC [68_ gave 237B, 63B, 0, and the VTM itself sent '3' (the echo of 63B);
#   p2z `00 9f 01 00`: ESC [68_ gave nothing, the call returned the next key.
# golden/SCRKEY.103p2*.out and .in were cut by golden-from-log.py from runs of the REAL VTM on the
# ND-500 in sintranx with those edited tables (2026-12-09; in the p2z run the first key typed,
# ESC [00_, did not reach the program, so its .in starts at ESC [68_).
was=$(od -An -tx1 -j $((0x3816)) -N 4 "$VTM_TABLE" | tr -d ' \n')
for c in p2:003:063 p2z:000:001; do
    n=${c%%:*} cnt=${c#*:} cnt=${cnt%%:*} sec=${c##*:}
    if [ "$was" != "029f0100" ]; then
        echo "FAIL SCRKEY type 103 $n: the table has '$was' at file byte 3816h, not 029f0100 (another DDBTABLES-E?)"
        fail=1
        continue
    fi
    [ -x "$work/SCRKEY" ] || continue
    mkdir -p "$work/root$n/SYSTEM"
    cp "$VTM_TABLE" "$work/root$n/SYSTEM/DDBTABLES-E.VTM"
    printf "\\$cnt" | dd of="$work/root$n/SYSTEM/DDBTABLES-E.VTM" bs=1 seek=$((0x3816)) conv=notrunc 2>/dev/null
    printf "\\$sec" | dd of="$work/root$n/SYSTEM/DDBTABLES-E.VTM" bs=1 seek=$((0x3818)) conv=notrunc 2>/dev/null
    PLANC_SINTRAN_ROOT="$work/root$n" PLANC_SINTRAN_USER=SYSTEM NDMON_TERMINAL_TYPE=103 \
        PLANC_ECHO_FILE="$work/SCRKEY.103$n.echo" \
        "$work/SCRKEY" < "$here/golden/SCRKEY.103$n.in" > "$work/SCRKEY.103$n.got" 2> "$work/SCRKEY.103$n.err"
    tr -d '\r' < "$work/SCRKEY.103$n.got" > "$work/SCRKEY.103$n.got.nocr"
    tr '\200-\377' '\000-\177' < "$here/golden/SCRKEY.103$n.out" | tr -d '\r\000' > "$work/SCRKEY.103$n.want.nocr"
    if cmp -s "$work/SCRKEY.103$n.got.nocr" "$work/SCRKEY.103$n.want.nocr"; then
        echo "ok   SCRKEY type 103 $n (part 2 edited)"
    else
        echo "FAIL SCRKEY type 103 $n (part 2 edited): the bytes differ from golden/SCRKEY.103$n.out"
        cmp "$work/SCRKEY.103$n.got.nocr" "$work/SCRKEY.103$n.want.nocr" | head -1
        fail=1
    fi
done
exit $fail
