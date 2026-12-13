#!/usr/bin/env bash
# screen100-compare.sh - runs a screen-library probe of tests/screen on the ND-100 three ways and
# compares what each sends to the console and which MON calls each makes:
#
#   O<NAME>  the probe and src/planc/runtime/screen-planc/VTLIB.PLNC compiled by OUR compiler
#            (planc --target 100, nd100-as, aout2brf), loaded by the real BRF-LINKER
#   R<NAME>  the probe compiled by the real PLANC-100 F, linked with the real VTM library
#            (VTMR, VTMDATA, VTMARR, VTMR again - once leaves VTPCUR undefined - as docs/BUGS.md P38)
#   F<NAME>  the probe and VTLIB.PLNC both compiled by the real PLANC-100 F
#
# All three are loaded with MON-CALL-1B-A00 and the real PLANC-1BANK runtime, and run one after the
# other in ONE boot of SINTRAN K in nd100x (tools/oracle/planc100-oracle.sh), terminal type 103 unless
# SCR100_TERMTYPE says another, with ND100X_GUEST_MON_TRACE set.
#
# Usage, on the WSL side from the repository root:
#   tools/oracle/screen100-compare.sh OUTDIR NAME[%in=TEXT] ...
#   e.g. tools/oracle/screen100-compare.sh /tmp/scr100 SCROUT 'SCRKEY%in=abcdefg'
# TEXT is typed at all three programs (planc100-oracle.sh's "%in=" field; "|" ends a line).
#
# Each probe gets OUTDIR/NAME/ with:
#   O.con R.con F.con   the console text of each run, its first line (the program's name) cut off
#   O.mon R.mon F.mon   the MON calls of each run, one per line: call A= T= D= X=
#   O.calls ...         the same with only the call and T (the registers SINTRAN reads for every call
#                       taken here; A, D and X are often left-over values, see P38)
#   O.after ...         the calls from VTINIT's CloseFile (43B) on
#   result.txt          EQUAL or DIFFERENT for the console text, all calls and the calls from
#                       CloseFile on, O against R and F. The exit status counts the console text
#                       and the calls from CloseFile on: the table read before it differs (P38).
#
# How a run is cut out of the trace. The trace (nd100x stderr, run.N/emulator.err) holds the calls of
# EVERY program on level 1, the pack's own background programs too, with no program name. A run starts
# at VTINIT's CheckMonCall (MON 312B with A=162B, P38) and ends at the PLANC runtime's MON 0 (measured
# on this pack 2026-12-09, all three runs of SCROUT and SCRCHR: A=0 and B=000200, X=002242 in SCROUT, 002106 in SCRCHR;
# a MON 0 of another program in the window has another B). Inside that
# window only the calls the library and the probes give are kept: those with a device in T only on
# the console (T=1) or the table file (T=101B), and 312B, 143B, 50B, 113B, 144B, 262B, 263B. Everything
# else seen there (131B, 200B, 267B, 11B, 55B, 104B, 122B, 123B, 134B) came from other programs: it
# does not repeat run to run (134B T=1 once showed in only one of three runs of SCROUT).
#
# Needs: the build folder of our compiler (SCR100_BUILD, default /tmp/cmk2: planc and
# src/ndtools/brf/aout2brf), nd100-as on the PATH, and what planc100-oracle.sh needs (nd100x, the pack image).
# Work files go into OUTDIR only; ND100_WORK is passed on (default ~/npc-nd100-oracle).
# Exit: 0 every probe equal against R (console text, calls from CloseFile on), 1 a difference, 2 a
# set-up fault.

set -u
[ $# -ge 2 ] || { echo "usage: $0 OUTDIR NAME[%in=TEXT] ..." >&2; exit 2; }
OUT="$1"; shift
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
B="${SCR100_BUILD:-/tmp/cmk2}"
TT="${SCR100_TERMTYPE:-103}"
PLANC="$B/planc"; A2B="$B/src/ndtools/brf/aout2brf"
[ -x "$PLANC" ] && [ -x "$A2B" ] || { echo "no planc or aout2brf in $B (SCR100_BUILD)" >&2; exit 2; }
command -v nd100-as >/dev/null || { echo "nd100-as not on the PATH" >&2; exit 2; }
mkdir -p "$OUT" || exit 2
INC100="$REPO/src/planc/runtime/screen-planc/100"
# the MON-CALL-NAMES file our compiler reads for MONITOR_CALL (the real one is on the pack)
INCMON="$REPO/tests/corpus/include"

ours() { # ours SOURCE NAME DIR: our object DIR/O<NAME>.BRF
    "$PLANC" --target 100 -I "$INC100" -I "$INCMON" "$1" -o "$3/$2.s" > "$3/$2.planc.log" 2>&1 &&
    nd100-as -u -o "$3/$2.o" "$3/$2.s" > "$3/$2.as.log" 2>&1 &&
    "$A2B" "$3/$2.o" -o "$3/O$2.BRF" > "$3/$2.brf.log" 2>&1
}

# cut ONE run out of the trace: the N-th window (1-based) from 312B A=162B to the runtime's MON 0
cut_run() { # cut_run TRACE N
    awk -v want="$2" '
        /\[GMON 312B\] .*A=000162 / { n++; on = (n == want) }
        on && /\[GMON / {
            match($0, /GMON [0-7]+B/); c = substr($0, RSTART + 5, RLENGTH - 5)
            a = $0; sub(/.* A=/, "", a); a = substr(a, 1, 6)
            d = $0; sub(/.* D=/, "", d); d = substr(d, 1, 6)
            t = $0; sub(/.* T=/, "", t); t = substr(t, 1, 6)
            x = $0; sub(/.* X=/, "", x); x = substr(x, 1, 6)
            # calls with a device in T: only on the console or the table file
            dev = (c == "1B" || c == "2B" || c == "3B" || c == "4B" || c == "13B" || c == "16B" ||
                   c == "17B" || c == "22B" || c == "43B" || c == "71B" || c == "74B" ||
                   c == "162B" || c == "310B")
            # 312B: only the one of VTINIT (A=162B); 312B with A=321B or 322B came from other programs
            keep = (dev && (t == "000001" || t == "000101")) || (c == "312B" && a == "000162") || c == "143B" ||
                   c == "50B" || c == "113B" || c == "144B" || c == "262B" || c == "263B"
            if (c == "0B") { if (a == "000000" && $0 ~ / B=000200 /) { print c " A=" a " T=" t " D=" d " X=" x; on = 0 } ; next }
            if (keep) print c " A=" a " T=" t " D=" d " X=" x
        }' "$1"
}

rc=0
for arg in "$@"; do
    name="${arg%%%*}"; opt=""; case "$arg" in *%*) opt="%${arg#*%}" ;; esac
    src="$REPO/tests/screen/$name.PLNC"
    [ -f "$src" ] || { echo "no such probe: $src" >&2; rc=2; continue; }
    d="$OUT/$name"; rm -rf "$d"; mkdir -p "$d/w"
    ours "$src" "$name" "$d/w" && ours "$REPO/src/planc/runtime/screen-planc/VTLIB.PLNC" VTLIB "$d/w" ||
        { echo "$name: our compiler or the assembler failed (see $d/w/*.log)" >&2; rc=1; continue; }
    cp "$src" "$d/w/R$name.PLNC"; cp "$src" "$d/w/F$name.PLNC"
    cp "$REPO/src/planc/runtime/screen-planc/VTLIB.PLNC" "$d/w/FVTLIB.PLNC"
    # libraries after "%": planc100-oracle.sh's per-program field; the "%in=" field is passed on
    lib_o="MON-CALL-1B-A00"; lib_r="VTMR,VTMDATA,VTMARR,VTMR,MON-CALL-1B-A00"
    in=""; case "$opt" in *%in=*) in="%in=${opt##*%in=}" ;; esac
    # a work folder of this probe's own, so the kept run folder (with the trace) is the only one in it
    wk="${ND100_WORK:-$HOME/npc-nd100-oracle}/scr100.$$.$name"
    ND100_WORK="$wk" ND100_KEEP=1 ND100X_GUEST_MON_TRACE=1 ORACLE_TERMTYPE="$TT" ORACLE_INCLUDE="$INC100" \
        "$REPO/tools/oracle/planc100-oracle.sh" --batch "$d/oracle" \
        "$d/w/O$name.BRF+$d/w/OVTLIB.BRF%$lib_o$in" \
        "$d/w/R$name.PLNC%$lib_r$in" \
        "$d/w/F$name.PLNC+$d/w/FVTLIB.PLNC%$lib_o$in" > "$d/oracle.log" 2>&1
    run="$(ls -d "$wk"/run.* 2>/dev/null | head -1)"
    tr="$run/emulator.err"
    [ -f "$tr" ] || { echo "$name: no trace in $wk" >&2; rm -rf "$wk"; rc=2; continue; }
    i=0
    for k in O R F; do
        i=$((i + 1))
        tail -n +2 "$d/oracle/$k$name/run.log" > "$d/$k.con" 2>/dev/null
        cut_run "$tr" "$i" > "$d/$k.mon"
        cut -d' ' -f1,3 "$d/$k.mon" > "$d/$k.calls"
        # from VTINIT's CloseFile (43B) on: the part after the table read, which differs on purpose
        # today (ours reads the table with InByte, the real VTMR with DeviceFunction 144B, P38)
        sed -n '/^43B/,$p' "$d/$k.calls" > "$d/$k.after"
    done
    # SCR100_KEEP_TRACE=1 keeps the whole trace as OUTDIR/NAME/trace.txt (tens of MB)
    [ "${SCR100_KEEP_TRACE:-0}" = 1 ] && cp "$tr" "$d/trace.txt"
    # and nd100x's console input trace (ND100X_INPUT_TRACE, every typed byte and what became of it)
    [ "${SCR100_KEEP_TRACE:-0}" = 1 ] && [ -f "$run/input-trace.txt" ] && cp "$run/input-trace.txt" "$d/input-trace.txt"
    rm -rf "$wk"
    {
        for k in R F; do
            cmp -s "$d/O.con" "$d/$k.con" && echo "console O-$k: EQUAL" || echo "console O-$k: DIFFERENT"
            cmp -s "$d/O.calls" "$d/$k.calls" && echo "calls O-$k: EQUAL" || echo "calls O-$k: DIFFERENT"
            cmp -s "$d/O.after" "$d/$k.after" && echo "calls from CloseFile on O-$k: EQUAL" ||
                echo "calls from CloseFile on O-$k: DIFFERENT"
        done
    } > "$d/result.txt"
    echo "== $name"; cat "$d/result.txt"
    grep -q "^console O-R: DIFFERENT\|^calls from CloseFile on O-R: DIFFERENT" "$d/result.txt" && rc=1
done
exit $rc
