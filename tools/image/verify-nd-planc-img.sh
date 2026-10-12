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
#   1  boot SINTRAN III, log in as the work user
#   2  ND-100: start PLANC-100 F (banner), compile HELLO100
#   3  ND-100: load it with BRF-LINKER and PLANC-1BANK-F00, run it
#   4  ND-100: PLANC-100 I01, program A (banner), compile, load with PLANC-1BANK-I01, run
#      (only if the image holds the I01 files)
#   5  ND-500: user SYSTEM starts the swapper in the ND-500 monitor (once after every boot)
#   6  ND-500: the work user starts PLANC-500 G (banner), compiles HELLO500
#   7  ND-500: link it with the ND Linker
#   8  ND-500: place and run it
#   9  ND-100: PLANC-100 I01, program B (last, because it may not come back)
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
logout() {
    ses send "$V" "LOGOUT"; ses expect "$V" "--EXIT--" 30; keep; sleep 1
}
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

HAVE_I01=0
has_file SYSTEM PLANC-100-A-I01:PROG && HAVE_I01=1

# ---- 1. boot and log in --------------------------------------------------------------------
head1 "1. boot SINTRAN III, log in as $U"
ses start "$V" 1800 >> "$T" || die "the emulator did not start"
if ! ses expect "$V" "SINTRAN III RUNNING" 120; then
    ses all "$V" >> "$T"; result "1 boot: FAILED (no SINTRAN III RUNNING in 120 s)"; finish; exit 2
fi
ses quiet "$V" 3 60
ses all "$V" >> "$T"
if ! login "$U"; then result "1 boot and log in: FAILED (no log in as $U)"; finish; exit 2; fi
result "1 boot and log in as $U: ok"

# ---- 2. PLANC-100 F ------------------------------------------------------------------------
head1 "2. ND-100: PLANC-100 F - banner and compile"
ok=1
say "*" 60 "PLANC-100-F00" || ok=0
seen "ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F" || ok=0
[ $ok -eq 1 ] && { say "*" 120 'COMPILE HELLO100:PLNC,"HELLO100:LIST","HELLO100"' "LINES COMPILED" || ok=0; }
[ $ok -eq 1 ] && { seen " 0 DIAGNOSTICS" || ok=0; }
say "@" 60 "EXIT" || ok=0
if [ $ok -eq 1 ]; then result "2 ND-100 PLANC-100 F banner and compile: ok"
else result "2 ND-100 PLANC-100 F banner and compile: FAILED (see the transcript)"; fi

# ---- 3. BRF-LINKER and run -----------------------------------------------------------------
head1 "3. ND-100: load with BRF-LINKER and PLANC-1BANK-F00, run"
ok=1
say "Brl: " 60 "BRF-LINKER-C01" || ok=0
seen "BRF Linker" || ok=0
for c in 'PROGRAM-FILE "HELLO100"' 'LOAD HELLO100' 'LIBRARY-MODE ON' 'LOAD PLANC-1BANK-F00' 'LIST-ENTRIES-UNDEFINED'; do
    [ $ok -eq 1 ] && { say "Brl: " 120 "$c" || ok=0; }
done
# LIST-ENTRIES-UNDEFINED prints nothing but its own echo when every entry is defined
[ $ok -eq 1 ] && [ "$(ses show "$V" | grep -a -c '[A-Za-z0-9]')" -gt 2 ] && { note "undefined entries listed"; ok=0; }
say "@" 60 "EXIT" || ok=0
seen "Brl message" && ok=0
if [ $ok -eq 1 ]; then
    say "@" 60 "HELLO100" || ok=0
    seen "HELLO FROM PLANC-100" || ok=0
fi
if [ $ok -eq 1 ]; then result "3 ND-100 load and run (HELLO FROM PLANC-100 ...): ok"
else result "3 ND-100 load and run: FAILED (see the transcript)"; fi

# ---- 4. PLANC-100 I01, program A -----------------------------------------------------------
if [ $HAVE_I01 -eq 1 ]; then
    head1 "4. ND-100: PLANC-100 I01 (PLANC-100-A-I01) - banner, compile, load with PLANC-1BANK-I01, run"
    ok=1
    say "*" 60 "PLANC-100-A-I01" || ok=0
    seen "ND-100 Planc Compiler - July 22, 1988   Version I" || ok=0
    [ $ok -eq 1 ] && { say "*" 120 'COMPILE HELLO100:PLNC,"HELLOI:LIST","HELLOI"' "Lines compiled" || ok=0; }
    [ $ok -eq 1 ] && { seen "No diagnostics" || ok=0; }
    say "@" 60 "EXIT" || ok=0
    [ $ok -eq 1 ] && { say "Brl: " 60 "BRF-LINKER-C01" || ok=0; }
    for c in 'PROGRAM-FILE "HELLOI"' 'LOAD HELLOI' 'LIBRARY-MODE ON' 'LOAD PLANC-1BANK-I01' 'LIST-ENTRIES-UNDEFINED'; do
        [ $ok -eq 1 ] && { say "Brl: " 120 "$c" || ok=0; }
    done
    [ $ok -eq 1 ] && [ "$(ses show "$V" | grep -a -c '[A-Za-z0-9]')" -gt 2 ] && { note "undefined entries listed"; ok=0; }
    [ $ok -eq 1 ] && { say "@" 60 "EXIT" || ok=0; }
    seen "Brl message" && ok=0
    if [ $ok -eq 1 ]; then
        say "@" 60 "HELLOI" || ok=0
        seen "HELLO FROM PLANC-100" || ok=0
    fi
    if [ $ok -eq 1 ]; then result "4 ND-100 PLANC-100 I01 program A banner, compile, load, run: ok"
    else result "4 ND-100 PLANC-100 I01 program A: FAILED (see the transcript)"; fi
else
    result "4 ND-100 PLANC-100 I01: not run (the I01 files are not on this image)"
fi

# ---- 5. bring the ND-500 side up, as SYSTEM -------------------------------------------------
head1 "5. ND-500: user SYSTEM starts the swapper (START-SWAPPER in the ND-500 monitor)"
ok=1
logout
login SYSTEM || ok=0
[ $ok -eq 1 ] && { say "ND-5000: " 60 "ND" || ok=0; }
[ $ok -eq 1 ] && { say "ND-5000: " 120 "START-SWAPPER" || ok=0; }
[ $ok -eq 1 ] && { say "ND-5000: " 60 "LIST-SWAP-FILE-INFO 0" || ok=0; }
[ $ok -eq 1 ] && { seen "Swap file not ok" && ok=0; }
[ $ok -eq 1 ] && { say "ND-5000: " 60 "LIST-STANDARD-DOMAINS" || ok=0; }
[ $ok -eq 1 ] && { say "@" 60 "EXIT" || ok=0; }
logout
login "$U" || ok=0
if [ $ok -eq 1 ]; then result "5 ND-500 swapper started by SYSTEM, swap file listed: ok"
else result "5 ND-500 bring-up by SYSTEM: FAILED (see the transcript)"; fi

# ---- 6. PLANC-500 G ------------------------------------------------------------------------
head1 "6. ND-500: PLANC-500 G - banner and compile (as $U)"
ok=1
say "*" 120 "ND PLANC-500" || ok=0
seen "ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G" || ok=0
if [ $ok -eq 1 ]; then
    say "*" 60 "LIST ON" || ok=0
    say "*" 60 "OPTION OBLIST ON" || ok=0
    say "*" 120 'COMPILE HELLO500:PLNC,"HELLO500:LIST","HELLO500:NRF"' "LINES COMPILED" || ok=0
    seen " 0 DIAGNOSTICS" || ok=0
    say "@" 60 "EXIT" || ok=0
fi
if [ $ok -eq 1 ]; then result "6 ND-500 PLANC-500 G banner and compile: ok"
else result "6 ND-500 PLANC-500 G banner and compile: FAILED (see the transcript)"; fi

# ---- 7. ND Linker --------------------------------------------------------------------------
head1 "7. ND-500: link with the ND Linker (as $U)"
LNK=0
if [ $ok -eq 1 ]; then
    LNK=1
    ses send "$V" "ND LINKER"
    # With no terminal type set the linker lists the types it knows and asks. 2 is the
    # Teletype: plain lines, no screen control.
    if ses expect "$V" "What is your terminal type|NDL" 60; then
        if seen "What is your terminal type"; then keep; ses send "$V" "2"; fi
        ses wait "$V" "NDL(ADV): " 60 || LNK=0
    else
        LNK=0
    fi
    keep
    seen "ND LINKER, Version B01" || LNK=0
    for c in 'OPEN-DOMAIN "HELLO500"' 'LOAD HELLO500' 'CLOSE'; do
        [ $LNK -eq 1 ] && { note "typed: $c"; say "NDL(ADV): " 120 "$c" || LNK=0; }
    done
    [ $LNK -eq 1 ] && { note "typed: EXIT"; say "@" 60 "EXIT" || LNK=0; }
fi
if [ $LNK -eq 1 ]; then result "7 ND-500 ND Linker B01 banner and link: ok"
elif [ $ok -eq 1 ]; then result "7 ND-500 ND Linker: FAILED (see the transcript)"
else result "7 ND-500 ND Linker: not run (step 6 failed)"; fi

# ---- 8. place and run ----------------------------------------------------------------------
head1 "8. ND-500: place and run HELLO500 (as $U)"
if [ $LNK -eq 1 ]; then
    ok=1
    say "@" 120 "ND HELLO500" || ok=0
    seen "HELLO FROM PLANC-500" || ok=0
    say "@" 60 "LIST-FILES HELLO,," || true
    if [ $ok -eq 1 ]; then result "8 ND-500 place and run (HELLO FROM PLANC-500 ...): ok"
    else result "8 ND-500 place and run: FAILED (see the transcript)"; fi
else
    result "8 ND-500 place and run: not run (no linked domain)"
fi

# ---- 9. PLANC-100 I01, program B -----------------------------------------------------------
if [ $HAVE_I01 -eq 1 ]; then
    head1 "9. ND-100: PLANC-100 I01, program B (PLANC-100-B-I01)"
    ses send "$V" "PLANC-100-B-I01"
    if ses wait "$V" "*" 45; then
        keep
        say "@" 60 "EXIT"
        result "9 ND-100 PLANC-100-B-I01 starts: ok"
    else
        keep
        note "no prompt within 45 s; pressing ESCAPE"
        ses keys "$V" '\033'; sleep 5; keep
        note "typing RETURN"
        ses send "$V" ""; sleep 3; keep
        result "9 ND-100 PLANC-100-B-I01: DOES NOT START (prints nothing in 45 s; see the transcript)"
    fi
fi

finish
exit $BAD
