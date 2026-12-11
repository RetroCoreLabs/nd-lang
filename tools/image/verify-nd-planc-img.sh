#!/usr/bin/env bash
# verify-nd-planc-img.sh - boot a COPY of ND-PLANC.IMG and run both real PLANC tool chains.
#
#   verify-nd-planc-img.sh [IMAGE-DIR]        IMAGE-DIR defaults to ~/nd-planc-image
#
# The image itself is not booted: it is copied to IMAGE-DIR/verify/ND-PLANC.IMG and the copy
# is used. Everything typed and everything the machine answered is written, step by step, to
# IMAGE-DIR/verify/transcript.txt; the last lines are one result line per step.
#
# Steps:
#    1  boot SINTRAN III, log in as the work user, wait until the start-up job has ended
#    2  ND-100: PLANC-100 F (banner), compile HELLO100, load with BRF-LINKER and
#       PLANC-1BANK-F00, run
#    3  ND-100: the same with a MONITOR_CALL program (MCALL100) and MON-CALL-1B-A00
#    4  ND-100: PLANC-100-I01, the reentrant program on two segments (banner), compile, load with
#       PLANC-1BANK-I01, run (only if the image holds the I01 files)
#    5  ND-500: wait until the pack's start-up job has ended (it starts the swapper at every
#       boot; nobody logs in as SYSTEM), list the standard domains (they point at DOMAIN-USER)
#    6  ND-500: the work user starts PLANC-500 G (banner), compiles HELLO500, links it with
#       the ND Linker, runs it with "ND HELLO500"
#    7  ND-500: PLACE-DOMAIN and RUN of the same domain in the ND-500 monitor
#    8  ND-500: the same chain with the MONITOR_CALL program (MCALL500); the linker job of
#       the work user loads MON-CALL-LIB-A00
#
# Environment:
#   ND_WORK_USER  the work user on the image          (default: PLANC)
#   ND100X        the nd100x binary                   (default: ~/repos/nd100x/build/bin/nd100x)
#   NDTOOL        the ndtool binary                   (default: ndtool)
#
# The emulator is started once and stopped by the PIDs nd-session.sh recorded.
# Exit status: 0 = every step that was run worked; 1 = at least one step did not;
# 2 = set-up fault (no image, no boot, no log in).

set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="${1:-${ND_IMAGE_DIR:-$HOME/nd-planc-image}}"
U="${ND_WORK_USER:-PLANC}"
NDTOOL="${NDTOOL:-ndtool}"
SES="$HERE/nd-session.sh"
V="$OUT/verify"
T="$V/transcript.txt"

die() { echo "verify-nd-planc-img: $*" >&2; exit 2; }
[ -f "$OUT/ND-PLANC.IMG" ] || die "no image: $OUT/ND-PLANC.IMG (run make-nd-planc-img.sh first)"
[ -f "$OUT/machine.ini" ] || die "no machine.ini in $OUT"
if [ -f "$V/pids" ]; then
    for p in $(cat "$V/pids"); do kill -0 "$p" 2>/dev/null && die "a session is running in $V (PID $p)"; done
fi
rm -rf "$V"; mkdir -p "$V"
cp "$OUT/ND-PLANC.IMG" "$V/ND-PLANC.IMG" || die "cannot copy the image"
cp "$OUT/machine.ini" "$V/machine.ini"
: > "$T"
RESULTS=()
BAD=0

ses() { bash "$SES" "$@" < /dev/null; }
head1() { printf '\n==== %s ====\n' "$*" >> "$T"; echo "---- $*"; }
note() { printf '[%s]\n' "$*" >> "$T"; }
keep() { ses show "$V" >> "$T"; printf '\n' >> "$T"; }
result() { RESULTS+=("$1"); case "$1" in *": ok"*) ;; *"not run"*) ;; *) BAD=1 ;; esac; echo "     $1"; }

# say PROMPT SECONDS LINE [REGEX]: type LINE, wait for PROMPT, keep the text. 0 = prompt came.
say() {
    local rc
    ses send "$V" "$3"
    ses wait "$V" "$1" "$2" "${4:-}"; rc=$?
    keep
    [ $rc -eq 0 ] || note "no prompt '$1' within $2 s after: $3"
    return $rc
}
# seen REGEX: was it in the console text since the last line typed?
seen() { ses show "$V" | grep -a -q -E -- "$1"; }
login() {
    local n=0 ok=0
    while [ $n -lt 10 ]; do
        ses keys "$V" '\033'
        if ses expect "$V" "ENTER" 3; then ok=1; break; fi
        n=$((n+1))
    done
    [ $ok -eq 1 ] || return 1
    ses keys "$V" "$1"'\r\r'
    ses wait "$V" "@" 30 "OK"; n=$?
    keep
    return $n
}
logout() { ses send "$V" "LOGOUT"; ses expect "$V" "--EXIT--" 30; keep; sleep 1; }
finish() {
    {
        printf '\n==== results ====\n'
        for r in "${RESULTS[@]}"; do echo "$r"; done
        ses stop "$V"
    } >> "$T"
    tail -1 "$T"
    echo "transcript: $T"
}
has_file() { "$NDTOOL" -t "$V/ND-PLANC.IMG" < /dev/null 2>/dev/null | grep -a -q -F "($1)$2;"; }

# nd100_chain COMPILER BANNER-REGEX SUMMARY-REGEX CLEAN-REGEX SOURCE OBJECT EXPECT LIB...
# Compile SOURCE:PLNC to OBJECT:BRF, load OBJECT and the libraries into OBJECT:PROG, run it.
# 0 = every part answered as expected and the program printed EXPECT.
nd100_chain() {
    local comp="$1" banner="$2" summary="$3" clean="$4" src="$5" obj="$6" expect="$7" c
    shift 7
    say "*" 60 "$comp" || return 1
    seen "$banner" || { note "the banner was not seen"; return 1; }
    say "*" 120 "COMPILE $src:PLNC,\"$obj:LIST\",\"$obj\"" "$summary" || return 1
    seen "$clean" || { note "the compiler reported diagnostics"; say "@" 60 "EXIT"; return 1; }
    say "@" 60 "EXIT" || return 1
    say "Brl: " 60 "BRF-LINKER-C01" || return 1
    seen "BRF Linker" || { note "the linker banner was not seen"; return 1; }
    say "Brl: " 120 "PROGRAM-FILE \"$obj\"" || return 1
    say "Brl: " 120 "LOAD $obj" || return 1
    say "Brl: " 120 "LIBRARY-MODE ON" || return 1
    for c in "$@"; do say "Brl: " 120 "LOAD $c" || return 1; done
    say "Brl: " 120 "LIST-ENTRIES-UNDEFINED" || return 1
    # with every entry defined the linker prints nothing: only the typed line and the prompt
    if [ "$(ses show "$V" | grep -a -c '[A-Za-z0-9]')" -gt 2 ]; then
        note "undefined entries were listed"; say "@" 60 "EXIT"; return 1
    fi
    say "@" 60 "EXIT" || return 1
    seen "Brl message" && { note "the linker gave a message at EXIT"; return 1; }
    say "@" 60 "$obj" || return 1
    seen "$expect" || { note "the program did not print: $expect"; return 1; }
    return 0
}

# nd500_chain SOURCE EXPECT: compile SOURCE:PLNC with PLANC-500, link with the ND Linker
# (CLOSE runs the PLANC auto job), run with "ND SOURCE". 0 = all of it worked.
nd500_chain() {
    local src="$1" expect="$2" c
    say "*" 120 "ND PLANC-500" || return 1
    seen "ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G" || { note "the banner was not seen"; return 1; }
    say "*" 60 "LIST ON" || return 1
    say "*" 60 "OPTION OBLIST ON" || return 1
    say "*" 120 "COMPILE $src:PLNC,\"$src:LIST\",\"$src:NRF\"" "LINES COMPILED" || return 1
    seen " 0 DIAGNOSTICS" || { note "the compiler reported diagnostics"; say "@" 60 "EXIT"; return 1; }
    say "@" 60 "EXIT" || return 1
    ses send "$V" "ND LINKER"
    # With no terminal type set the linker lists the types it knows and asks. 2 is the
    # Teletype: plain lines, no screen control. It does not show what is typed, so each
    # typed line is noted in the transcript.
    ses expect "$V" "What is your terminal type|NDL" 60 || { keep; note "the linker did not start"; return 1; }
    if seen "What is your terminal type"; then keep; note "typed: 2"; ses send "$V" "2"; fi
    ses wait "$V" "NDL(ADV): " 60 || { keep; note "no NDL(ADV): prompt"; return 1; }
    keep
    seen "ND LINKER, Version B01" || { note "the linker banner was not seen"; return 1; }
    for c in "OPEN-DOMAIN \"$src\"" "LOAD $src" "CLOSE"; do
        note "typed: $c"; say "NDL(ADV): " 120 "$c" || return 1
        seen "ndefined|rror" && { note "the linker reported a fault"; say "@" 60 "EXIT"; return 1; }
    done
    note "typed: EXIT"; say "@" 60 "EXIT" || return 1
    say "@" 120 "ND $src" || return 1
    seen "$expect" || { note "the program did not print: $expect"; return 1; }
    return 0
}

HAVE_I01=0
has_file SYSTEM PLANC-100-A-I01:PROG && HAVE_I01=1

# ---- 1. boot and log in --------------------------------------------------------------------
head1 "1. boot SINTRAN III, log in as $U"
ses start "$V" 1800 >> "$T" || die "the emulator did not start"
if ! ses expect "$V" "SINTRAN III RUNNING" 120; then
    ses all "$V" >> "$T"; result "1 boot: FAILED (no SINTRAN III RUNNING in 120 s)"; finish; exit 2
fi
# The start-up job starts the servers; the MTAD server prints its message some seconds after
# SINTRAN III RUNNING. Typed into, it splits and its tail lands after the next prompt
# ("*tarted", measured 2026-12-11). Wait for it, as lane2-lib.sh does.
ses expect "$V" "MTAD server initiated" 60 || note "no MTAD server message within 60 s"
ses quiet "$V" 3 60
ses all "$V" >> "$T"
if ! login "$U"; then result "1 boot and log in: FAILED (no log in as $U)"; finish; exit 2; fi
# Wait for the start-up job here, before any program: it starts the ND-500 swapper.
SU="$(ses startup "$V" 300)"; SURC=$?
note "$SU"; keep
result "1 boot and log in as $U: ok"

# ---- 2. PLANC-100 F ------------------------------------------------------------------------
head1 "2. ND-100: PLANC-100 F - banner, compile, load with PLANC-1BANK-F00, run"
if nd100_chain PLANC-100-F00 "ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F" "LINES COMPILED" " 0 DIAGNOSTICS" \
        HELLO100 HELLO100 "HELLO FROM PLANC-100" PLANC-1BANK-F00; then
    result "2 ND-100 PLANC-100 F: banner, compile, load, run (HELLO FROM PLANC-100 ...): ok"
else
    result "2 ND-100 PLANC-100 F compile, load, run: FAILED (see the transcript)"
fi

# ---- 3. MONITOR_CALL on the ND-100 ---------------------------------------------------------
head1 "3. ND-100: a MONITOR_CALL program - MON-CALL-NAMES-A, MON-CALL-1B-A00"
if nd100_chain PLANC-100-F00 "ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F" "LINES COMPILED" " 0 DIAGNOSTICS" \
        MCALL100 MCALL100 "^MC" MON-CALL-1B-A00 PLANC-1BANK-F00; then
    result "3 ND-100 Monitor Call Package: compile by name, load, run (MC): ok"
else
    result "3 ND-100 Monitor Call Package: FAILED (see the transcript)"
fi

# ---- 4. PLANC-100-I01 (files A and B as one program) ----------------------------------------
if [ $HAVE_I01 -eq 1 ]; then
    head1 "4. ND-100: PLANC-100-I01 - LIST-REENTRANT, banner, compile, load with PLANC-1BANK-I01, run"
    say "@" 30 "LIST-REENTRANT"
    if seen "PLANC-100-I01" && nd100_chain PLANC-100-I01 "ND-100 Planc Compiler - July 22, 1988   Version I" "Lines compiled" "No diagnostics" \
            HELLO100 HELLOI "HELLO FROM PLANC-100" PLANC-1BANK-I01; then
        result "4 ND-100 PLANC-100-I01: banner, compile, load, run: ok"
    else
        result "4 ND-100 PLANC-100-I01: FAILED (see the transcript)"
    fi
else
    result "4 ND-100 PLANC-100 I01: not run (the I01 files are not on this image)"
fi

# ---- 5. bring the ND-500 side up, as SYSTEM -------------------------------------------------
head1 "5. ND-500: the start-up job has started the swapper; the work user lists the standard domains"
# No SYSTEM step: the pack's start-up job (initial commands -> (SYSTEM)LOAD-MODE:BATC) starts
# the swapper at every boot. The work user waits until batch processor 1 is idle.
ok=1
[ $SURC -eq 0 ] || { note "the start-up job had not ended (step 1): $SU"; ok=0; }
[ $ok -eq 1 ] && { say "ND-5000: " 60 "ND" || ok=0; }
[ $ok -eq 1 ] && { say "ND-5000: " 60 "LIST-STANDARD-DOMAINS" || ok=0; }
[ $ok -eq 1 ] && { seen ":DOMAIN-USER\)PLANC-500-G00:DOM" || { note "PLANC-500 does not point at DOMAIN-USER"; ok=0; }; }
[ $ok -eq 1 ] && { say "@" 60 "EXIT" || ok=0; }
UP=$ok
if [ $ok -eq 1 ]; then result "5 ND-500 start-up job ended, standard domains on DOMAIN-USER: ok"
else result "5 ND-500 start-up job / standard domains: FAILED (see the transcript)"; fi

# ---- 6. PLANC-500 G, ND Linker, run --------------------------------------------------------
head1 "6. ND-500: PLANC-500 G - banner, compile, link with the ND Linker, run (as $U)"
RAN=0
if [ $UP -eq 1 ] && nd500_chain HELLO500 "HELLO FROM PLANC-500"; then
    RAN=1
    result "6 ND-500 PLANC-500 G: banner, compile, link (ND Linker B01), run (HELLO FROM PLANC-500 ...): ok"
elif [ $UP -eq 1 ]; then
    result "6 ND-500 compile, link, run: FAILED (see the transcript)"
else
    result "6 ND-500 compile, link, run: not run (step 5 failed)"
fi

# ---- 7. place and run in the monitor -------------------------------------------------------
head1 "7. ND-500: PLACE-DOMAIN and RUN in the ND-500 monitor (as $U)"
if [ $RAN -eq 1 ]; then
    ok=1
    say "ND-5000: " 60 "ND" || ok=0
    [ $ok -eq 1 ] && { say "ND-5000: " 120 "PLACE-DOMAIN HELLO500" || ok=0; }
    [ $ok -eq 1 ] && { say "ND-5000: " 120 "RUN" || ok=0; }
    [ $ok -eq 1 ] && { seen "HELLO FROM PLANC-500" || ok=0; }
    [ $ok -eq 1 ] && { say "@" 60 "EXIT" || ok=0; }
    if [ $ok -eq 1 ]; then result "7 ND-500 PLACE-DOMAIN and RUN: ok"
    else result "7 ND-500 PLACE-DOMAIN and RUN: FAILED (see the transcript)"; fi
else
    result "7 ND-500 PLACE-DOMAIN and RUN: not run (no linked domain)"
fi

# ---- 8. MONITOR_CALL on the ND-500 ---------------------------------------------------------
head1 "8. ND-500: a MONITOR_CALL program - MON-CALL-NAMES-A, MON-CALL-LIB-A00 through the user's linker job"
if [ $UP -eq 1 ] && nd500_chain MCALL500 "^MC"; then
    result "8 ND-500 Monitor Call Package: compile by name, link, run (MC): ok"
elif [ $UP -eq 1 ]; then
    result "8 ND-500 Monitor Call Package: FAILED (see the transcript)"
else
    result "8 ND-500 Monitor Call Package: not run (step 5 failed)"
fi
say "@" 60 "LIST-FILES ($U),," || true

finish
exit $BAD
