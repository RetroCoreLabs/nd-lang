#!/usr/bin/env bash
# gate.sh PLANC CC RUNTIME_INCLUDE LIBPLANC NAMES_DIR WORK - the screen library's gate.
#
# src/planc/runtime/screen-planc/VTLIB.PLNC, built for the PC (planc --emit c, the C compiler, libplanc)
# with the ND-500's key form (src/planc/runtime/screen-planc/500/VTKEY.DEFS), as the golden files are the ND-500's,
# runs the probes SCROUT (every output routine), SCRKEY (eight keys read with VTINBT) and SCRCHR
# (every byte 0-377B written with VTWRIT), SCRMUL (several bytes in one VTWRIT call), SCRGRP (the
# output character group chosen with 221B), SCRLGO (the legal output range, status printed) and
# SCRMOD (VTWRIT's mode argument and the byte 36B of modes 3 and 5, cursor and status printed) and
# SCRATR (the byte after 220B: an attribute sequence, sent again by the next VTPCUR) and SCREDG (the
# status VTWRIT returns at the right edge and on the last line, VTWRIT mode 1 and what VTCEOL and
# VTWRIT do after it, VTCEOL at column 1 and VTCREC after a 220B sequence; goldens 2026-12-09) and
# SCRFLG (VTWRIT's fifth argument, the flag, at the right edge and on the last line) and SCRVPT
# (VTWRIT on the last line of a viewport set by VTDSCR; VTDSCR and VTPCUR past the last line) and
# SCRREC (VTCREC's area rule: -1 and 0 arguments, the statuses, the whole-screen, end and start of
# screen clears, and per row the line, end and start of line clears or spaces) on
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
# The golden file holds the bytes the program PASSED to the output monitor calls (golden-from-log.py).
# Every probe is compared like with like (BUGS.md P40): the PC run writes the bytes it passes to monitor
# calls 2B and 504B, and the bytes its OUTPUT routines send to device 1 (the real library sends those
# with monitor call 2B), to a file (PLANC_MON_OUT_FILE, src/planc/runtime/planc_mon_ndmon.c), and that file must
# equal the golden as it is - bit 7, 0 bytes and carriage returns included, nothing changed on either
# side. The terminal stream is not compared: ndmonlib's host terminal takes bit 7 off and drops a 0
# byte, so it cannot show what the library sent.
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
# The user file every SINTRAN root of nd-lang gets (tools/sintran-users.json): VTINIT asks
# ExecutionInfo (MON 143B) for the execution mode, which needs the user's entry.
cp "$src/tools/sintran-users.json" "$work/root/USERS.JSON"
cp "$VTM_TABLE" "$work/root/SYSTEM/DDBTABLES-E.VTM"
syslibs="-lm"
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) syslibs="-lws2_32 -lbcrypt" ;; # bcrypt: ndmonlib's mon_password.c in libplanc
    *) syslibs="-lm -lpthread" ;;
esac
if ! "$planc" --emit c -I "$names" -I "$src/src/planc/runtime/screen-planc/500" "$src/src/planc/runtime/screen-planc/VTLIB.PLNC" -o "$work/vtlib.c" \
        > "$work/vtlib.log" 2>&1; then
    echo "FAIL VTLIB: planc refused it"; cat "$work/vtlib.log"; exit 1
fi
# src/planc/runtime/screen-planc/SCREEN.PLNC, the PLANC-SCREEN-H routines (BUGS.md P41), linked with every probe.
# SCRRS1 (RESETSCREEN once; goldens cut on 2026-12-09 the same way, from SCRRS1 linked with the real
# INTERF:NRF and COBOL-85-LIB:NRF). SCRRST (RESETSCREEN twice; goldens cut the same way; VTINIT
# called a second time, BUGS.md P37 eleventh round) and SCRBY0 (BYTDIS at column 1: VTPCUR with
# column 0) are in the loop. Not in the loop yet: SCRBLK (BLANKSCREEN and RESETSCREEN twice)
# waits for the same (BUGS.md P41). SCRBL1 (BLANKSCREEN once), SCRFUL (FULLBAR) and SCRFRM (FRAME):
# goldens cut on 2026-12-09 the same way, from each probe linked with the real INTERF:NRF and
# COBOL-85-LIB:NRF. SCRINT (INTDIS): goldens cut the same way on 2026-12-09.
if ! "$planc" --emit c -I "$names" -I "$src/src/planc/runtime/screen-planc/500" "$src/src/planc/runtime/screen-planc/SCREEN.PLNC" -o "$work/screen.c"         > "$work/screen.log" 2>&1; then
    echo "FAIL SCREEN: planc refused it"; cat "$work/screen.log"; exit 1
fi
fail=0
# SCRBYT (BYTDIS: lengths, blank texts, attributes, out-of-range places; goldens cut on 2026-12-09
# from SCRBYT linked with the real INTERF:NRF and COBOL-85-LIB:NRF, run in sintranx).
# SCRESC (BUGS.md P42: bytes that start no key, or start one and then differ; twelve keys read).
# Goldens cut on 2026-12-09 from SCRESC linked with the real COBOL-85-LIB:NRF, run in sintranx with
# the keys typed (type 6: ESC /, ESC [ Z, ESC ESC c, ESC [ 2 / ~, a, zzzz; type 103: ESC [ A,
# ESC /, ESC ESC c, ESC [ 1 Z _, a, zzzz), each group sent at once, 0.7 s apart.
# SCRESB (BUGS.md P42: keys read while a VTDBUF buffer is on; the buffered bytes, the VTM's echo of
# a / included, go out with the next read, MON 511B's output part on the real VTM). Goldens cut on
# 2026-12-10 from SCRESB linked with the real COBOL-85-LIB:NRF, run in sintranx through
# tools/snx/chat-typing.py (keys ESC, /, a, ESC /, b, one group per key, types 6 and 103).
for p in SCROUT SCRKEY SCRESC SCRESB SCRCHR SCRMUL SCRGRP SCRLGO SCRMOD SCRATR SCREDG SCRFLG SCRVPT SCRDBF SCRINF SCRREC SCRRS1 SCRBYT SCRBY0 SCRRST SCRBL1 SCRFUL SCRFRM SCRINT SCRCOR SCRSYM SCRMOV SCRIDS; do
    if ! "$planc" --emit c "$here/$p.PLNC" -o "$work/$p.c" > "$work/$p.log" 2>&1 ||
       ! "$cc" -std=c99 -I"$rtinc" "$work/$p.c" "$work/vtlib.c" "$work/screen.c" "$lib" $syslibs -o "$work/$p" \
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
            PLANC_ECHO_FILE="$work/$p.$t.echo" PLANC_MON_OUT_FILE="$work/$p.$t.mon" \
            "$work/$p" < "$in" > "$work/$p.$t.got" 2> "$work/$p.$t.err"
        # BUGS P40: like with like. $p.$t.mon holds the bytes the program PASSED to monitor calls
        # 2B and 504B and its OUTPUT bytes to device 1, the golden the bytes the real VTM's program
        # passed to the same calls: compared as they are.
        if cmp -s "$work/$p.$t.mon" "$here/golden/$p.$t.out"; then
            echo "ok   $p type $t"
        else
            echo "FAIL $p type $t: the bytes passed to the output monitor calls differ from golden/$p.$t.out"
            cmp "$work/$p.$t.mon" "$here/golden/$p.$t.out" | head -1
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
    cp "$src/tools/sintran-users.json" "$work/root$n/USERS.JSON"
    cp "$VTM_TABLE" "$work/root$n/SYSTEM/DDBTABLES-E.VTM"
    printf "\\$cnt" | dd of="$work/root$n/SYSTEM/DDBTABLES-E.VTM" bs=1 seek=$((0x3816)) conv=notrunc 2>/dev/null
    printf "\\$sec" | dd of="$work/root$n/SYSTEM/DDBTABLES-E.VTM" bs=1 seek=$((0x3818)) conv=notrunc 2>/dev/null
    PLANC_SINTRAN_ROOT="$work/root$n" PLANC_SINTRAN_USER=SYSTEM NDMON_TERMINAL_TYPE=103 \
        PLANC_ECHO_FILE="$work/SCRKEY.103$n.echo" PLANC_MON_OUT_FILE="$work/SCRKEY.103$n.mon" \
        "$work/SCRKEY" < "$here/golden/SCRKEY.103$n.in" > "$work/SCRKEY.103$n.got" 2> "$work/SCRKEY.103$n.err"
    if cmp -s "$work/SCRKEY.103$n.mon" "$here/golden/SCRKEY.103$n.out"; then
        echo "ok   SCRKEY type 103 $n (part 2 edited)"
    else
        echo "FAIL SCRKEY type 103 $n (part 2 edited): the bytes differ from golden/SCRKEY.103$n.out"
        cmp "$work/SCRKEY.103$n.mon" "$here/golden/SCRKEY.103$n.out" | head -1
        fail=1
    fi
done
# BUGS P37: SCRCHR again on type 103 with copies of the table edited (file bytes of DDBTABLES-E:VTM;
# the type 103 record starts at file byte 36C4h):
#   t02  template 3 (file bytes 3BBAh-3BBFh, `c6 00 1b 00 4e 03`, ESC N ch) gets element 02 for its
#        00 4e: byte 3BBDh 00 -> 02, so the template is ESC, then two digits of ch;
#   t02c the same, and output entry 1Ah (`83 38`, template 3 with ch 38h, file bytes 3C6Eh-3C6Fh) gets
#        ch C8h: byte 3C6Fh 38 -> C8 (a ch of 100 or more);
#   e07  the function word of byte 235B (part 3 word 32, file bytes 38D6h-38D7h, `05 5c`) becomes
#        `07 00`: entry 0 with first byte 7 on the 10-bit path.
#   lgA  the legal output range (record bytes 16h-17h, file bytes 36DAh-36DBh, `00 ff`) becomes
#        `00 7e`: bytes are taken AND 177B, 177B is past the range;
#   lgB  the same bytes become `20 ff`: the control codes are below the range;
#   cor  the screen's corner, record bytes 0Eh/0Fh (file bytes 36D2h-36D3h, `00 00`), becomes `01 02`
#        (probe SCRCOR: VTINIT puts them into the viewport's corner, VTDSCR(1, 1, -1, -1) sets 0).
#   mov  the first bytes of part 3 words 32, 33, 34 (bytes 235B, 236B, 237B; file bytes 38D6h, 38D8h,
#        38DAh, `05`, `00`, `00`) become 15h, 0Ch, 48h: answers 9, 5, 42h (probe SCRMOV);
#   mv2  the same bytes become 69h, 10h, 30h: answers 52h, 8, 28h.
# golden/SCRMOV.103.out, .6.out, .103mov.out and .103mv2.out: cut the same way on 2026-12-09.
# golden/SCRCHR.103t02.out, .103t02c.out and .103e07.out were cut by golden-from-log.py from runs of the
# REAL VTM on the ND-500 in sintranx with those edited tables (2026-12-09); golden/SCRMUL.103.out,
# .6.out and .103e07.out the same way, on the same day; golden/SCRLGO.103lgA.out and .103lgB.out too
# (probe SCRLGO, 2026-12-09); golden/SCRATR.103.out and .6.out, and SCRMOD.103lgA.out (lgA: bytes
# flushed when the answer changes, then an illegal byte), the same way on 2026-12-09; golden/SCRCOR.103cor.out
# too (probe SCRCOR, 2026-12-09; SCRCOR.103.out and .6.out from the unedited table, same day).
for c in t02:3BBD:00:02 t02c:3BBD:00:02:3C6F:38:C8 e07:38D6:05:07:38D7:5C:00 lgA:36DB:FF:7E lgB:36DA:00:20 cor:36D2:00:01:36D3:00:02 mov:38D6:05:15:38D8:00:0C:38DA:00:48 mv2:38D6:05:69:38D8:00:10:38DA:00:30; do
    n=${c%%:*} edits=${c#*:}
    [ -x "$work/SCRCHR" ] || continue
    mkdir -p "$work/root$n/SYSTEM"
    cp "$src/tools/sintran-users.json" "$work/root$n/USERS.JSON"
    cp "$VTM_TABLE" "$work/root$n/SYSTEM/DDBTABLES-E.VTM"
    ok=1
    while [ -n "$edits" ]; do
        off=${edits%%:*} edits=${edits#*:}
        old=${edits%%:*} edits=${edits#*:}
        new=${edits%%:*}
        case "$edits" in *:*) edits=${edits#*:} ;; *) edits= ;; esac
        was=$(od -An -tx1 -j $((0x$off)) -N 1 "$VTM_TABLE" | tr -d ' \n')
        if [ "$was" != "$(echo "$old" | tr 'A-F' 'a-f')" ]; then
            echo "FAIL SCRCHR type 103 $n: the table has '$was' at file byte ${off}h, not $old (another DDBTABLES-E?)"
            ok=0
            break
        fi
        printf "\\$(printf '%03o' $((0x$new)))" |
            dd of="$work/root$n/SYSTEM/DDBTABLES-E.VTM" bs=1 seek=$((0x$off)) conv=notrunc 2>/dev/null
    done
    if [ $ok = 0 ]; then
        fail=1
        continue
    fi
    # Every probe with a golden for this edit runs on it. SCRMUL (several bytes in one VTWRIT call)
    # has e07 only: with one byte per call (SCRCHR) e07 cannot tell a refusal from "nothing sent".
    # SCRLGO (the legal output range, status printed) has lgA and lgB. SCRMOD has lgA.
    for p in SCRCHR SCRMUL SCRLGO SCRMOD SCRCOR SCRMOV; do
        [ -f "$here/golden/$p.103$n.out" ] || continue
        [ -x "$work/$p" ] || continue
        PLANC_SINTRAN_ROOT="$work/root$n" PLANC_SINTRAN_USER=SYSTEM NDMON_TERMINAL_TYPE=103 \
            PLANC_ECHO_FILE="$work/$p.103$n.echo" PLANC_MON_OUT_FILE="$work/$p.103$n.mon" \
            "$work/$p" < /dev/null > "$work/$p.103$n.got" 2> "$work/$p.103$n.err"
        if cmp -s "$work/$p.103$n.mon" "$here/golden/$p.103$n.out"; then
            echo "ok   $p type 103 $n (table edited)"
        else
            echo "FAIL $p type 103 $n (table edited): the bytes differ from golden/$p.103$n.out"
            cmp "$work/$p.103$n.mon" "$here/golden/$p.103$n.out" | head -1
            fail=1
        fi
    done
done
# SCRFUN: VTFUNC(n, k, f) on types 80, 103 and 6. No golden file was cut from a run of the real VTM
# for this probe; what is compared is what the real VTMR (with VTMDATA, VTMARR, INTRF1B, BRF linker,
# SINTRAN K) sent and answered for the same calls, read in a RetroTerm session log (ndchat
# SOURCE-FAULTS.md SF14, 2026-12-11). Between the two #!# marks: the bytes VTFUNC sent; after the
# second: "n f k st " and ; per call. A field marked ? was not measured for that type: not compared.
#   80, 103: n 10-13 with f 1 send ESC [L, ESC [M, ESC [@, ESC [P, status 0;
#   6:       n 10-13 with f 1 send nothing, status 0;
#   all:     n 0 and 21 answer 10052B (4138), f 0 sends nothing, status 0;
#   k:       type 80 n 10, 11 give 3 (f 1 and f 0), n 3: 21, n 14: 2, n 1: 1, n 19: 0;
#            type 103 n 10, 11 with f 1 give 3; type 6 n 10, 11 give 0 (f 1 and f 0), n 3: 15.
if "$planc" --emit c -I "$names" "$here/SCRFUN.PLNC" -o "$work/SCRFUN.c" > "$work/SCRFUN.log" 2>&1 &&
   "$cc" -std=c99 -I"$rtinc" "$work/SCRFUN.c" "$work/vtlib.c" "$work/screen.c" "$lib" $syslibs -o "$work/SCRFUN" \
        >> "$work/SCRFUN.log" 2>&1; then
    for t in 80 103 6; do
        case $t in
            80|103) sent='\033[L\033[M\033[@\033[P' ;;
            6) sent='' ;;
        esac
        case $t in
            80) want='10 1 3 0 ;11 1 3 0 ;12 1 ? 0 ;13 1 ? 0 ;0 1 ? 4138 ;21 1 ? 4138 ;10 0 3 0 ;11 0 3 0 ;3 0 21 0 ;14 0 2 0 ;1 0 1 0 ;19 0 0 0 ;' ;;
            103) want='10 1 3 0 ;11 1 3 0 ;12 1 ? 0 ;13 1 ? 0 ;0 1 ? 4138 ;21 1 ? 4138 ;10 0 ? 0 ;11 0 ? 0 ;3 0 ? 0 ;14 0 ? 0 ;1 0 ? 0 ;19 0 ? 0 ;' ;;
            6) want='10 1 0 0 ;11 1 0 0 ;12 1 ? 0 ;13 1 ? 0 ;0 1 ? 4138 ;21 1 ? 4138 ;10 0 0 0 ;11 0 0 0 ;3 0 15 0 ;14 0 ? 0 ;1 0 ? 0 ;19 0 ? 0 ;' ;;
        esac
        PLANC_SINTRAN_ROOT="$work/root" PLANC_SINTRAN_USER=SYSTEM NDMON_TERMINAL_TYPE=$t \
            PLANC_ECHO_FILE="$work/SCRFUN.$t.echo" PLANC_MON_OUT_FILE="$work/SCRFUN.$t.mon" \
            "$work/SCRFUN" < /dev/null > "$work/SCRFUN.$t.got" 2> "$work/SCRFUN.$t.err"
        # The part between the marks against the bytes, then each field of the text after them.
        ok=1
        printf "$sent" > "$work/SCRFUN.$t.want"
        mon=$(od -An -c -v "$work/SCRFUN.$t.mon" | tr -d ' \n')
        mid=${mon#*\#!\#} tail=${mid#*\#!\#} mid=${mid%%\#!\#*}
        if [ "$mid" != "$(od -An -c -v "$work/SCRFUN.$t.want" | tr -d ' \n')" ] || [ "$mid" = "$mon" ]; then
            echo "  sent: $mid"; ok=0
        fi
        got=$(sed 's/.*#!#//' "$work/SCRFUN.$t.mon")
        i=1
        while [ $i -le 12 ]; do
            g=$(echo "$got" | cut -d';' -f$i) w=$(echo "$want" | cut -d';' -f$i)
            set -- $w
            for gv in $g; do
                [ "$1" = "?" ] || [ "$1" = "$gv" ] || { echo "  call ($w): got ($g)"; ok=0; break; }
                shift
            done
            i=$((i + 1))
        done
        if [ $ok = 1 ]; then
            echo "ok   SCRFUN type $t"
        else
            echo "FAIL SCRFUN type $t: differs from the real VTMR's VTFUNC (ndchat SF14)"
            fail=1
        fi
    done
else
    echo "FAIL SCRFUN: did not build"; cat "$work/SCRFUN.log"; fail=1
fi
exit $fail
