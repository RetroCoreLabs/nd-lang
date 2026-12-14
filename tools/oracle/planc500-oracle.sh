#!/usr/bin/env bash
# planc500-oracle.sh - run one PLANC source through the REAL ND-500 tool chain under nd500x.
#
#   PLANC-500 G (compile, with the code listing switched on)
#   ND Linker B01 (link, pulls in the real PLANC-LIB through LINKER-AUTO-PLNC:JOB)
#   run the resulting :DOM and capture what it prints
#
# This is the differential oracle for the new compiler: same source in, compare diagnostics,
# generated code ($OBLIST listing), the NRF and the program output against what we produce.
#
# Usage:
#   planc500-oracle.sh <file.plnc> [out-dir]
#
# Environment (defaults fit the usual nd500x install; override as needed):
#   ND500X          path to the nd500x binary        (default: ~/repos/nd500x/build/bin/nd500x)
#   NDPARITY        ndmonlib's ndparity program: FLAGs the plain source (SINTRAN keeps it with
#                   even parity, ndmonlib adds it on every read) and UNFLAGs a flagged result
#                   before it is copied out (default: ~/repos/ndmonlib/build/bin/ndparity)
#   SINTRAN_ROOT    the emulator's SINTRAN root dir   (default: ~/ND500USERS)
#   SINTRAN_USER    user directory to work in         (default: GUEST)
#   ORACLE_TIMEOUT  seconds per emulator run          (default: 300)
#   TRACEF          path stem: every emulator run writes an instruction trace to <stem>.<log name>
#                   (compile, link, run). Large (100 MB and more per run). Default: no trace.
#   ORACLE_INPUT    text fed to the program on stdin after it starts (default: none)
#   ORACLE_PERSISTENT_ROOT  1: compile, link and run in SINTRAN_ROOT itself, in its one user
#                   folder (the old way: files a probe writes stay for the next probe and the
#                   next run, BUGS.md H22). Default 0: every run gets a private root made fresh
#                   (see below) and removed at the end. No existing probe needs files from the
#                   persistent GUEST (the stored results of tests/oracle/file and
#                   tests/oracle/filelib are reproduced in a private root, 2026-10-21).
#   ORACLE_WORK     directory that holds the private root (default: $HOME)
#   ORACLE_LINK_WARNINGS  1: a compile with warnings and no error is linked and run too (a
#                   probe that is kept for its listing, as be/SC03; default: 0)
#   ORACLE_FIRST    another .PLNC file, compiled FIRST in the same start of PLANC-500 (two
#                   COMPILE commands, one after the other); then the probe is compiled, linked
#                   and run as usual. For what lives on from one COMPILE to the next ($CONSTANT,
#                   $MACRO). The first file's messages go to first-diagnostics.txt; its listing
#                   and object are not kept. Default: none (one COMPILE).
#   ORACLE_PUT      files (blank between) put into the user folder before the compile, under
#                   their own names in upper case, CR LF and flagged as the source is (an
#                   include file the probe names, as pre/QP08I.SYMB). Default: none.
#
# Private root: <ORACLE_WORK>/npc-oracle-run.XXXXXX with SYSTEM a link to the real SYSTEM
# (vendor programs and libraries, only read; LINKER-AUTO-PLNC.JOB is read from there) and
# new empty folders for the user and the other users. Removed when the script ends, by code
# that checks the path begins with the prefix it made it under and has no "..".
#
# Output directory (default: ./oracle-out/<NAME>) receives:
#   NAME.PLNC        the source as compiled (CR LF line ends, 7-bit)
#   NAME.LIST        compiler listing incl. the generated code (LIST ON + OPTION OBLIST ON)
#   NAME.NRF         relocatable object from PLANC-500
#   NAME.DOM         linked domain from LINKER-B01
#   compile.log      full console text of the compile run
#   link.log         full console text of the link run (ANSI escapes stripped)
#   run.log          full console text of the program run
#   diagnostics.txt  the compiler's error/warning lines and its summary line
#   output.txt       only what the program itself printed
#   summary.txt      one line per stage: ok / failed
#
# Exit status: 0 if compile had 0 diagnostics, link produced a DOM and the program exited through
# MON 0B; 1 otherwise. Partial results are still written so a failure can be read.
#
# Why it is a shell script and not a MODE file: the nd500x --monitor shell takes commands on stdin,
# one per line, exactly as a user would type them, and prints "-- program exited" when a domain
# ends. That is enough to sequence the three stages and to know where each stage's text begins.

set -u

ND500X="${ND500X:-$HOME/repos/nd500x/build/bin/nd500x}"
NDPARITY="${NDPARITY:-$HOME/repos/ndmonlib/build/bin/ndparity}"
SINTRAN_ROOT="${SINTRAN_ROOT:-$HOME/ND500USERS}"
SINTRAN_USER="${SINTRAN_USER:-GUEST}"
ORACLE_TIMEOUT="${ORACLE_TIMEOUT:-300}"
ORACLE_INPUT="${ORACLE_INPUT:-}"
ORACLE_PERSISTENT_ROOT="${ORACLE_PERSISTENT_ROOT:-0}"
ORACLE_WORK="${ORACLE_WORK:-$HOME}"
ORACLE_FIRST="${ORACLE_FIRST:-}"
ORACLE_PUT="${ORACLE_PUT:-}"
RUN_PREFIX="npc-oracle-run."
PRIVATE_ROOT=""

die() { echo "planc500-oracle: $*" >&2; exit 2; }

# Removes the private root and nothing else: only a path directly under ORACLE_WORK whose name
# starts with RUN_PREFIX, has no "..", and is a real directory (not a link).
cleanup_private_root() {
    [ -n "$PRIVATE_ROOT" ] || return 0
    case "$PRIVATE_ROOT" in
        *..*) echo "planc500-oracle: not removing '$PRIVATE_ROOT' (has ..)" >&2; return 1 ;;
        "$ORACLE_WORK/$RUN_PREFIX"?*) ;;
        *) echo "planc500-oracle: not removing '$PRIVATE_ROOT' (not made by this script)" >&2; return 1 ;;
    esac
    { [ -d "$PRIVATE_ROOT" ] && [ ! -L "$PRIVATE_ROOT" ]; } || return 0
    # unlink the SYSTEM link first so nothing can be removed through it
    [ -L "$PRIVATE_ROOT/SYSTEM" ] && rm -f "$PRIVATE_ROOT/SYSTEM"
    rm -rf "$PRIVATE_ROOT"
}

[ $# -ge 1 ] || die "usage: planc500-oracle.sh <file.plnc> [out-dir]"
SRC="$1"
[ -f "$SRC" ] || die "no such file: $SRC"
[ -x "$ND500X" ] || die "nd500x not found or not executable: $ND500X (set ND500X)"
[ -x "$NDPARITY" ] || die "ndparity not found or not executable: $NDPARITY (set NDPARITY; build it in ndmonlib: cmake --build <build> --target ndparity)"
[ -d "$SINTRAN_ROOT/$SINTRAN_USER" ] || die "no user dir: $SINTRAN_ROOT/$SINTRAN_USER"
[ -f "$SINTRAN_ROOT/SYSTEM/PLANC-500-G00.DOM" ] || die "PLANC-500-G00.DOM not under $SINTRAN_ROOT/SYSTEM"
[ -f "$SINTRAN_ROOT/SYSTEM/LINKER-B01.DOM" ] || die "LINKER-B01.DOM not under $SINTRAN_ROOT/SYSTEM"

# SINTRAN file names: upper case, letters, digits and '-' only, at most 16 characters.
BASE="$(basename "$SRC")"
NAME="$(echo "${BASE%.*}" | tr '[:lower:]' '[:upper:]' | tr -c 'A-Z0-9-\n' '-')"
[ ${#NAME} -le 16 ] || die "name '$NAME' is longer than SINTRAN's 16 characters"

OUT="${2:-./oracle-out/$NAME}"
mkdir -p "$OUT"
if [ "$ORACLE_PERSISTENT_ROOT" != 1 ]; then
    PRIVATE_ROOT="$(mktemp -d "$ORACLE_WORK/${RUN_PREFIX}XXXXXX")" || die "cannot make a private root under $ORACLE_WORK"
    trap cleanup_private_root EXIT
    ln -s "$SINTRAN_ROOT/SYSTEM" "$PRIVATE_ROOT/SYSTEM" || die "cannot link SYSTEM"
    for d in SCRATCH UTILITY DOMAIN-USER FLOPPY-USER "$SINTRAN_USER"; do
        mkdir -p "$PRIVATE_ROOT/$d" || die "cannot make $PRIVATE_ROOT/$d"
    done
    # The one file the run needs from the user folder: the user's own LINKER-AUTO-PLNC.JOB, which
    # the linker reads before the one in SYSTEM. The oracle's user folder holds one that also
    # loads (SYSTEM)MON-CALL-LIB-A00 (needed by every probe that calls MONITOR_CALL); without it
    # #MON_P stays undefined. Taken from the real user folder; else the copy kept in this repo.
    JOB_SRC="$SINTRAN_ROOT/$SINTRAN_USER/LINKER-AUTO-PLNC.JOB"
    [ -f "$JOB_SRC" ] || JOB_SRC="$(dirname "$0")/../image/files/LINKER-AUTO-PLNC.JOB"
    [ -f "$JOB_SRC" ] || die "no LINKER-AUTO-PLNC.JOB to put in the private root"
    # SINTRAN text has CR LF line ends; with LF alone the ND Linker reads the job as one run-on
    # line and loads nothing (measured 2026-11-30: link ok, the run of BE29 stopped at PC 0).
    tr -d "\r" < "$JOB_SRC" | sed "s/\$/\r/" > "$PRIVATE_ROOT/$SINTRAN_USER/LINKER-AUTO-PLNC.JOB" \
        || die "cannot copy the job file"
    # The users' directory and user indexes (MON 143B, which PLANC-500 and the linker call):
    # ndmonlib reads them from USERS.JSON in the root and stops the call without it.
    if [ -f "$SINTRAN_ROOT/USERS.JSON" ]; then
        cp "$SINTRAN_ROOT/USERS.JSON" "$PRIVATE_ROOT/" || die "cannot copy USERS.JSON"
    else
        # no user file in the root: the repository's (indexes and page quotas, ndmonlib BUGS.md M23)
        cp "$(dirname "$0")/../sintran-users.json" "$PRIVATE_ROOT/USERS.JSON" || die "cannot copy USERS.JSON"
    fi
    # The logical-device start values (terminal type 93 for every terminal, owner decision
    # 2026-12-12): ndmonlib reads DEVICES.JSON in the root. Without it MON 16B answers 0 and the
    # real LINKER-B01 reads LINKER:INIT again and again at its end (tools/sintran-devices.json).
    if [ -f "$SINTRAN_ROOT/DEVICES.JSON" ]; then
        cp "$SINTRAN_ROOT/DEVICES.JSON" "$PRIVATE_ROOT/" || die "cannot copy DEVICES.JSON"
    else
        cp "$(dirname "$0")/../sintran-devices.json" "$PRIVATE_ROOT/DEVICES.JSON" || die "cannot copy DEVICES.JSON"
    fi
    SINTRAN_ROOT="$PRIVATE_ROOT"
fi
USERDIR="$SINTRAN_ROOT/$SINTRAN_USER"

# 1. Put the source where the emulator's SINTRAN sees it: CR LF line ends, 7-bit, type :SYMB
#    (PLANC-500 looks for :SYMB first, then :PLNC). Old outputs are removed so a stale file can
#    never be mistaken for a fresh result. SINTRAN stores text with even parity in bit 7: the
#    file goes in plain and is flagged with ndmonlib's ndparity FLAG ("ndfs.parity": true in
#    NAME.SYMB.xat), so the monitor calls add the parity when PLANC-500 reads it;
#    $OUT/NAME.PLNC keeps the plain 7-bit text.
LC_ALL=C tr '\200-\377' '\000-\177' < "$SRC" | tr -d '\r' | sed 's/$/\r/' > "$OUT/$NAME.PLNC"
rm -f "$USERDIR/$NAME.LIST" "$USERDIR/$NAME.NRF" "$USERDIR/$NAME.DOM" \
      "$USERDIR/$NAME.LIST.xat" "$USERDIR/$NAME.NRF.xat" "$USERDIR/$NAME.DOM.xat" "$USERDIR/$NAME.SYMB.xat"
[ -d "$USERDIR" ] || die "no user folder $USERDIR"
cp -f "$OUT/$NAME.PLNC" "$USERDIR/$NAME.SYMB" || die "cannot put the source into $USERDIR"
"$NDPARITY" FLAG "$USERDIR/$NAME.SYMB" >/dev/null || die "ndparity FLAG of the source failed"

# ORACLE_PUT: the other files the compile reads (include files), put in the same way.
# Bit 7 (the parity bit SINTRAN text may carry) is CLEARED, never the byte deleted: a file such
# as XMP-B02:DEFS has the bit on most of its characters, and deleting those bytes left only
# the few characters with even parity and bit 7 clear, so the real compiler saw a gutted
# include and gave hundreds of messages (measured 2026-12-14 on ndchat's CHAT).
for pf in $ORACLE_PUT; do
    [ -f "$pf" ] || die "no such file (ORACLE_PUT): $pf"
    PN="$(basename "$pf" | tr '[:lower:]' '[:upper:]')"
    LC_ALL=C tr '\200-\377' '\000-\177' < "$pf" | tr -d '\r' | sed 's/$/\r/' > "$USERDIR/$PN" || die "cannot put $pf"
    "$NDPARITY" FLAG "$USERDIR/$PN" >/dev/null || die "ndparity FLAG of $PN failed"
done

# ORACLE_FIRST: the file compiled before the probe, put in the same way. FIRST_PRE and
# FIRST_CMDS hold the lines typed for it; SKIPC is the number of summary lines that are its.
FIRST_PRE=""; FIRST_CMDS=""; SKIPC=0
if [ -n "$ORACLE_FIRST" ]; then
    [ -f "$ORACLE_FIRST" ] || die "no such file (ORACLE_FIRST): $ORACLE_FIRST"
    FB="$(basename "$ORACLE_FIRST")"
    FNAME="$(echo "${FB%.*}" | tr '[:lower:]' '[:upper:]' | tr -c 'A-Z0-9-\n' '-')"
    [ ${#FNAME} -le 16 ] || die "name '$FNAME' is longer than SINTRAN's 16 characters"
    [ "$FNAME" != "$NAME" ] || die "ORACLE_FIRST has the same name as the probe"
    LC_ALL=C tr '\200-\377' '\000-\177' < "$ORACLE_FIRST" | tr -d '\r' | sed 's/$/\r/' > "$OUT/$FNAME.PLNC"
    cp -f "$OUT/$FNAME.PLNC" "$USERDIR/$FNAME.SYMB" || die "cannot put the first source into $USERDIR"
    "$NDPARITY" FLAG "$USERDIR/$FNAME.SYMB" >/dev/null || die "ndparity FLAG of the first source failed"
    FIRST_PRE="$(printf 'CREATE-FILE %s:LIST,0\nCREATE-FILE %s:NRF,0' "$FNAME" "$FNAME")"
    FIRST_CMDS="$(printf 'COMPILE %s,%s:LIST,%s:NRF' "$FNAME" "$FNAME" "$FNAME")"
    SKIPC=1
fi

# A file a program writes is flagged at its close when every byte has even parity: kept plain
# on the host, "ndfs.parity": true in NAME.TYPE.xat (ndmonlib docs/parity.md). The results are
# kept in $OUT as SINTRAN has them, with the parity in the bytes, so such a file is unflagged
# (parity put back) before it is copied out. A file that is not flagged is left as it is.
sintran_bytes() {
    [ -f "$1.xat" ] || return 0
    "$NDPARITY" UNFLAG "$1" >/dev/null || die "ndparity UNFLAG of $1 failed"
}

run_shell() {
    # $1 = log file; stdin = the lines to type at the SINTRAN shell.
    # ANSI escapes are stripped (the linker paints a screen), CRs dropped.
    # The emulator's own messages (standard error: "[MMU] TRAP: ...") go to $1.err, not
    # into the log: they are not what the program printed, and they used to land inside a
    # line of its output when it trapped (BE41, 2026-10-15).
    timeout "$ORACLE_TIMEOUT" "$ND500X" --monitor --user "$SINTRAN_USER" --sintran-root "$SINTRAN_ROOT" ${TRACEF:+--trace-file "$TRACEF.$(basename $1 .log)"} 2> "$1.err" \
        | sed -u -e 's/\x1b\[[0-9;]*[A-Za-z]//g' -e 's/\r//g' > "$1"
}

: > "$OUT/summary.txt"
status=0

# 2. Compile. LIST ON writes the source listing; OPTION OBLIST ON adds the generated code under
#    every source line (NRF groups and disassembled instructions) - that is what we diff against
#    our own back end. In PLANC-500 version G the interactive form is OPTION OBLIST ON; a bare
#    "OBLIST ON" answers INVALID COMMAND, and "$OBLIST ON" in the source leaves a stray "ON" error.
#
#    THE FILE TYPES MUST BE WRITTEN OUT. A listing parameter given as a bare name defaults to
#    type :SYMB - the SAME FILE as the source - and the compiler then overwrites its own input with
#    the listing (measured 2026-10-11: the next compile of that file reported 60 errors against
#    listing text). Hence NAME:LIST and NAME:NRF, never NAME.
{ [ -z "$FIRST_PRE" ] || echo "$FIRST_PRE"
  printf 'CREATE-FILE %s:LIST,0\nCREATE-FILE %s:NRF,0\nPLANC-500\nLIST ON\nOPTION OBLIST ON\n' "$NAME" "$NAME"
  [ -z "$FIRST_CMDS" ] || echo "$FIRST_CMDS"
  printf 'COMPILE %s,%s:LIST,%s:NRF\nEXIT\nEXIT\n' "$NAME" "$NAME" "$NAME"
} | run_shell "$OUT/compile.log"

# Which compiler answered? There is one PLANC for the ND-100 and another for the ND-500, and
# a SINTRAN root or a pack may hold either, both or another version. The compiler names itself
# when it starts ("- ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G"). That line is written
# to compiler.txt and to the summary, and a compiler that is not the ND-500 one fails the run:
# its answers are not an oracle for the ND-500.
BANNER="$(tr -d '\r' < "$OUT/compile.log" | grep -a -m1 'PLANC COMPILER' | sed 's/^[- ]*//')"
echo "${BANNER:-no compiler banner seen}" > "$OUT/compiler.txt"
echo "compiler: ${BANNER:-none seen}" >> "$OUT/summary.txt"
case "$BANNER" in
    *"ND-500 PLANC COMPILER"*) ;;
    *) echo "compile: failed (the compiler that answered is not PLANC for the ND-500 - see compiler.txt)" >> "$OUT/summary.txt"
       cat "$OUT/summary.txt"; exit 1 ;;
esac

# The compiler prints its "N LINES COMPILED. D DIAGNOSTICS." summary twice (after COMPILE and
# again at EXIT); keep the diagnostics up to and including the first one. With ORACLE_FIRST the
# first SKIPC summaries (and the messages before them) are the first file's.
awk -v skip="$SKIPC" -v first="$OUT/first-diagnostics.txt" '
    /\*\*\* (ERROR|WARNING)/ { buf = buf $0 "\n" }
    /LINES COMPILED/ { if (skip > 0) { skip--; printf "%s%s\n", buf, $0 > first; buf = ""; next }
                       printf "%s", buf; print; exit }' "$OUT/compile.log" > "$OUT/diagnostics.txt"
DIAG="$(grep -oE '[0-9]+ DIAGNOSTICS' "$OUT/compile.log" | sed -n "$((SKIPC+1))p" | grep -oE '^[0-9]+')"
sintran_bytes "$USERDIR/$NAME.LIST"
sintran_bytes "$USERDIR/$NAME.NRF"
cp -f "$USERDIR/$NAME.LIST" "$OUT/" 2>/dev/null || true
cp -f "$USERDIR/$NAME.NRF"  "$OUT/" 2>/dev/null || true
if [ -z "$DIAG" ]; then
    echo "compile: failed (no summary line from PLANC-500)" >> "$OUT/summary.txt"; status=1
elif [ "$DIAG" != "0" ] && ! { [ "${ORACLE_LINK_WARNINGS:-0}" = 1 ] && ! grep -q -F '*** ERROR' "$OUT/diagnostics.txt"; }; then
    echo "compile: $DIAG diagnostics" >> "$OUT/summary.txt"; status=1
elif [ ! -s "$USERDIR/$NAME.NRF" ]; then
    echo "compile: failed (empty NRF)" >> "$OUT/summary.txt"; status=1
else
    echo "compile: ok" >> "$OUT/summary.txt"
fi

# 3. Link. OPEN-DOMAIN "X" creates the domain; CLOSE runs LINKER-AUTO-PLNC:JOB, which
#    SPECIAL-LOADs (SYSTEM)PLANC-LIB and so resolves #UTBY and friends.
if [ "$status" -eq 0 ]; then
    printf 'LINKER-B01\nOPEN-DOMAIN "%s"\nLOAD %s\nCLOSE\nEXIT\nEXIT\n' "$NAME" "$NAME" | run_shell "$OUT/link.log"
    sintran_bytes "$USERDIR/$NAME.DOM"
    cp -f "$USERDIR/$NAME.DOM" "$OUT/" 2>/dev/null || true
    if [ -s "$USERDIR/$NAME.DOM" ] && ! grep -qiE 'undefined|error' "$OUT/link.log"; then
        echo "link: ok" >> "$OUT/summary.txt"
    else
        echo "link: failed (see link.log)" >> "$OUT/summary.txt"; status=1
    fi
fi

# 4. Run. Everything between "-- NAME placed" and "-- program exited" is the program's own output.
#    Typed: the program name and ORACLE_INPUT, nothing more; then the input is closed. No EXIT is
#    typed at all: typed ahead, its bytes waited on the console while the program ran and 66B
#    counted them (BUGS.md P9), and a program that reads past its input read them (P12). SINTRAN III
#    has no end-of-file character on a terminal: a read of an empty input buffer waits (TTGET and
#    BIOTR/WWT), and only a line that is gone (FLAGB bit 5LSTA, a hang-up) ends it, with error 316B
#    TERMINAL LINE IS NOT CONNECTED (CHERR in RP-P2-MONCALLS; docs/BUGS.md P12). Closing the input
#    is that hang-up. nd500x ends its shell when its input has ended, after the program.
if [ "$status" -eq 0 ]; then
    : > "$OUT/run.log"
    { printf '%s\n' "$NAME"; [ -n "$ORACLE_INPUT" ] && printf '%s\n' "$ORACLE_INPUT"; } \
        | run_shell "$OUT/run.log"
    awk -v name="$NAME" '
        $0 ~ "^-- " name " placed" { on=1; next }
        $0 ~ "^-- program exited"  { on=0 }
        on && /\[STOP\] / {
            # the emulator says why it stopped, at the start of a line or behind the
            # last bytes the program printed (CS09): not program output
            if ($0 ~ /^\[STOP\] /) next
            sub(/\[STOP\] .*$/, "")
        }
        on { print }' "$OUT/run.log" > "$OUT/output.txt"
    # The files the program made, named NAME-<something> (the rule of the monitor-call probes,
    # docs/plan-moncall-tests.md 3.3), kept in OUT/files before the private root is removed,
    # so tools/moncall/run-nd500.sh can compare them with the golden's NAME.files.
    rm -rf "$OUT/files"
    for f in "$USERDIR/$NAME"-*; do
        [ -f "$f" ] || continue
        mkdir -p "$OUT/files" && cp -p "$f" "$OUT/files/"
    done
    if grep -q -E 'TRAP|protection violation' "$OUT/run.log.err" "$OUT/run.log" 2>/dev/null; then
        # The program stopped on a trap (a protect violation: a read outside its domain,
        # as SINTRAN III stops it; BUGS.md H18). What it printed up to there is its output.
        echo "run: trapped ($(grep -h -m1 -E 'TRAP|protection violation' "$OUT/run.log.err" "$OUT/run.log" 2>/dev/null | head -1))" >> "$OUT/summary.txt"
    elif grep -q '\[STOP\] Invalid instruction' "$OUT/run.log"; then
        # The emulator stopped on a word that is no instruction (at PC 0 when the domain was
        # linked without the PLANC library, as with a SINTRAN_ROOT whose LINKER-AUTO-PLNC job
        # does not load it). "-- program exited" follows that stop too, so it is no clean exit.
        echo "run: failed ($(grep -o -m1 '\[STOP\] Invalid instruction[^(]*' "$OUT/run.log"))" >> "$OUT/summary.txt"; status=1
    elif grep -q '\[STOP\] MON halt: ' "$OUT/run.log"; then
        # A monitor call stopped the program by name: ndmonlib does not carry out that form,
        # because what SINTRAN III does with it was never measured. nd500x prints the reason
        # for every halt but the program's own end (MON 0B); "-- program exited" follows it,
        # so it is no clean exit either.
        echo "run: stopped ($(grep -o -m1 '\[STOP\] MON halt: .*' "$OUT/run.log" | cut -c1-200))" >> "$OUT/summary.txt"; status=1
    elif grep -q '^-- program exited' "$OUT/run.log"; then
        echo "run: ok ($(grep -oE '[0-9]+ instructions' "$OUT/run.log" | head -1))" >> "$OUT/summary.txt"
    else
        echo "run: failed (no clean exit, see run.log)" >> "$OUT/summary.txt"; status=1
    fi
fi

cat "$OUT/summary.txt"
exit "$status"
