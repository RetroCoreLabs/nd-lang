#!/usr/bin/env bash
# planc100-oracle.sh - run PLANC sources through the REAL ND-100 tool chain under nd100x.
#
#   SINTRAN III (booted from a COPY of an SMD pack image)
#   PLANC-100 (compile; listing and BRF object)
#   BRF-LINKER (load with the real PLANC-1BANK library; lists the generated code of the BRF)
#   run the resulting :PROG and capture what it prints
#
# This is the ND-100 twin of planc500-oracle.sh: same source in, compare diagnostics, generated
# code, object and program output against what the new compiler produces for the ND-100.
#
# Usage:
#   planc100-oracle.sh <file.plnc> [out-dir]            one source, one boot
#   planc100-oracle.sh --batch <out-root> <file.plnc>...  many sources, ONE boot;
#                                                        results in <out-root>/<NAME>/
#   A program of several modules is ONE argument, its files joined with "+", the module
#   with the main program first: MAINMOD.PLNC+OTHER.PLNC (or .BRF+.BRF). Each file is
#   compiled on its own, the linker loads them in that order and then the library; the
#   program and the output directory have the name of the first, and every module's
#   NAME.LIST, NAME.BRF and NAME.CODE lie there.
#
# Environment (defaults hold no machine path beyond ~):
#   ND100X           the nd100x binary               (default: ~/repos/nd100x/build/bin/nd100x)
#   NDTOOL           the ndtool binary               (default: ndtool, found on PATH)
#   ND100_IMAGE      SMD pack image with SINTRAN, PLANC-100 and BRF-LINKER on it. It is only
#                    ever READ: every run works on a fresh copy.
#                                                    (default: ~/repos/nd100x/BIGDISK0-K-100.IMG)
#   ND100_WORK       directory for the copy, the session log and the fifo
#                                                    (default: ~/npc-nd100-oracle)
#   ND100_USER       SINTRAN user the probes are built under. Added to the COPY with
#                    ND100_QUOTA pages if it is not there.  (default: NPC, 3000 pages)
#   ND100_PASSWORD   password of that user           (default: none)
#   ND100_PLANC      compiler program name           (default: PLANC-100-F00)
#   ND100_LINKER     linker program name             (default: BRF-LINKER-C01)
#   ND100_PLANC_LIB  runtime library, BRF            (default: PLANC-1BANK-F00)
#   ND100_BOOT_TIMEOUT  seconds to wait for the login prompt   (default: 180)
#   ND100_BOOT_MARK  regular expression for the last line the pack's start-up job prints on
#                    the console; the log in waits for it. Set it empty for a pack whose boot
#                    prints nothing after "SINTRAN III RUNNING".
#                                                    (default: START COSMOS BASIC MODULE)
#   ORACLE_TIMEOUT   seconds per stage (compile, load, run)    (default: 120)
#   ORACLE_TERMTYPE  terminal type number set with SET-TERMINAL-TYPE before each run (default: none)
#   ORACLE_INPUT     text typed at the program after it starts (default: none); one
#                    program's own text is its "%in=TEXT" field (see LIBRARIES OF ONE PROGRAM)
#   ORACLE_NO_LISTS  1 = no map of defined entries and no NAME.CODE: a load is then about
#                    a third shorter. For runs that only want the program file and the output.
#   ORACLE_INCLUDE   directories, separated by ":", where the $INCLUDE files of the sources
#                    are looked for when the pack does not hold them (section 1b below; the
#                    mapping of our compiler's -I). What was done: includes.txt.
#   ORACLE_LIBS      libraries loaded in library mode in front of the runtime, separated
#                    by blanks, in the order given (they must be on the pack)
#   ORACLE_PUT       files put on the pack copy where they are named, before the $INCLUDE files
#                    are looked for: USER/NAME:TYPE=HOSTFILE, separated by blanks
#   ORACLE_NO_RUN    1 = build the program and do not start it
#   ND100_DEBUG_PORT start nd100x with its debugger on this port (--debugger-no-pause -p
#                    PORT); SINTRAN boots and the program is loaded as without it, then
#                    the script says "attach now" and waits for a debug client to finish its
#                    set-up (ND100_DEBUG_WAIT s, default 600) before it starts the program; the
#                    run stage waits ND100_DEBUG_RUN_TIMEOUT s (3600)
#   ND100_CONSOLE_LF what a LF typed on the console keyboard reaches the program as: cr (015,
#                    nd100x's default) or lf (012); written as console_lf in [runtime] of
#                    oracle.ini (nd100x --console-lf). Empty = not written.  (default: empty)
#   ND100_KEEP       1 = keep the run directory (image copy, raw session log) for reading
#   ORACLE_LIVE      a folder (planc-run --terminal): the program reads a person's typing while it runs.
#                    At the run stage the script writes there, each a file of one line: `keys` (the
#                    emulator's keyboard fifo, where the typed bytes go), `log` (the session log) and
#                    `start` (the byte of the log where the run starts, written last), then `end` (the
#                    byte where it ended) after SINTRAN's prompt came back. The text in between is the
#                    run.log of the batch run. ORACLE_INPUT is not typed then, and the run stage waits
#                    ORACLE_LIVE_TIMEOUT s (3600) for the program.
#   ND100_KEEP_MACHINE  a folder: the KEPT MACHINE (planc-run --keep-machine, docs/TODO.md B5). The
#                    first run boots SINTRAN as always, from a copy of the pack in that folder, and
#                    the emulator stays up when the script ends; the next run with the same folder
#                    uses that machine and does not boot (see "THE KEPT MACHINE" below). Only BRF
#                    objects are taken then (no PLANC-100 compile, no ORACLE_PUT, ORACLE_INCLUDE or
#                    ND100_DEBUG_PORT), and NAME.LIST/BRF/CODE/PROG are not copied out: output.txt,
#                    load.log, run.log, summary.txt and status are written as without it.
#   ND100_KEEP_LIFE  seconds a kept machine lives at most (default 3600); a run that finds less
#                    than ORACLE_TIMEOUT + 60 s of it left stops it and boots a new one
#   ORACLE_SHELL     1 (the default) = THE SHELL LANE: the batch runs in nd100x --shell, no SINTRAN boot
#                    (tools/oracle/shell100.py; a compile in about 0.5 s, docs/measurements/
#                    shell-mode-oracle-2026-12-11.md). Same result files, plus a "lane:" line in
#                    summary.txt. An item falls back to the SINTRAN lane, all of them in one boot
#                    after the shell part, when nd100x stopped on anything but MON 0B, did not come
#                    back in ORACLE_TIMEOUT, or it is on tools/oracle/shell-not-trusted.txt; each
#                    fallback is a line of shell-fallback.tsv in the out-root (the out dir in the
#                    single form). Not taken with ND100_KEEP_MACHINE, ND100_DEBUG_PORT, ORACLE_LIVE,
#                    ORACLE_PUT, ORACLE_TERMTYPE or ND100_CONSOLE_LF: then all runs on SINTRAN.
#                    0 = the SINTRAN lane only (a boot for the batch, no shell).
#                    (default: 1, the owner's decision 2026-12-11; shell-mode-oracle section 9)
#   planc100-oracle.sh --recheck-shell <out-root> [file.plnc...]   every item on both lanes,
#                    printed "equal" or "differs"; without files the arguments named in
#                    shell-not-trusted.txt. A listed item leaves the list only when it is equal.
#   MON_CATALOGUE    ndmonlib's metadata/mon_catalogue.json, for the call names of the fallback
#                    list                       (default: ~/repos/ndmonlib/metadata/mon_catalogue.json)
#   ND100_LANE_LOCK  the lock every nd100x run takes, one emulator user at a time
#                                                    (default: /tmp/nd100-lane.lock)
#   planc100-oracle.sh --stop-kept   stops the kept machine of ND100_KEEP_MACHINE (by the PIDs it
#                    recorded) and writes pack-after.txt there (ndtool's list of users and files)
#
# Each output directory receives:
#   NAME.PLNC        the source as compiled (CR LF line ends, 7-bit)
#   NAME.LIST        the compiler's listing (source lines with line numbers and diagnostics)
#   NAME.BRF         relocatable object from PLANC-100
#   NAME.CODE        the generated code: BRF-LINKER's LIST-BRF-CODE of NAME.BRF. PLANC-100 F has
#                    no code listing of its own (its OPTION knows SQUEEZE, ARRAY-INDEX-CHECK and
#                    BOOLEAN2-ENUMERATION2 only), so this is the listing to diff a back end with.
#   NAME.PROG        the program file from BRF-LINKER
#   compile.log      console text of the compile
#   load.log         console text of the load (entry maps included)
#   run.log          console text of the run
#   diagnostics.txt  the compiler's message lines and its summary line
#   output.txt       only what the program itself printed
#   summary.txt      one line per stage: ok / failed
#   status           0 or 1, the same value the single form exits with
#
# Exit status: 0 if every source had 0 diagnostics, a :PROG was produced and the program ran
# until SINTRAN gave its prompt back with no error message; 1 otherwise; 2 for a set-up fault
# (missing binary, image, boot or login failed). Partial results are kept.
#
# How the session is driven: nd100x --pipe reads the console keyboard from stdin and writes the
# console to stdout. The script holds a fifo open as the keyboard, sends one command at a time
# and waits for the prompt of whoever is listening (SINTRAN "@", PLANC "*", the linker "Brl: ")
# to be the last thing on the screen before it sends the next. The emulator is started once,
# its PID is recorded, and it is stopped by that PID when the session ends.

set -u

ND100X="${ND100X:-$HOME/repos/nd100x/build/bin/nd100x}"
NDTOOL="${NDTOOL:-ndtool}"
ND100_IMAGE="${ND100_IMAGE:-$HOME/repos/nd100x/BIGDISK0-K-100.IMG}"
ND100_WORK="${ND100_WORK:-$HOME/npc-nd100-oracle}"
ND100_USER="${ND100_USER:-NPC}"
ND100_QUOTA="${ND100_QUOTA:-3000}"
ND100_PASSWORD="${ND100_PASSWORD:-}"
ND100_PLANC="${ND100_PLANC:-PLANC-100-F00}"
ND100_LINKER="${ND100_LINKER:-BRF-LINKER-C01}"
ND100_PLANC_LIB="${ND100_PLANC_LIB:-PLANC-1BANK-F00}"
ND100_BOOT_TIMEOUT="${ND100_BOOT_TIMEOUT:-180}"
ND100_BOOT_MARK="${ND100_BOOT_MARK-START COSMOS BASIC MODULE}"
ORACLE_TIMEOUT="${ORACLE_TIMEOUT:-120}"
ORACLE_INPUT="${ORACLE_INPUT:-}"
ORACLE_TERMTYPE="${ORACLE_TERMTYPE:-}"
ND100_KEEP="${ND100_KEEP:-0}"
ORACLE_NO_LISTS="${ORACLE_NO_LISTS:-0}"
ORACLE_LIBS="${ORACLE_LIBS:-}"
ORACLE_NO_RUN="${ORACLE_NO_RUN:-0}"

die() { echo "planc100-oracle: $*" >&2; exit 2; }

KEPT="${ND100_KEEP_MACHINE:-}"
ND100_KEEP_LIFE="${ND100_KEEP_LIFE:-3600}"
# kept_stop DIR: stop the kept machine of DIR by the two PIDs written there when it was started
# (timeout(1) and the nd100x under it), and nothing else
kept_stop() {
    local d="$1" p
    [ -f "$d/pids" ] || return 0
    for p in $(cat "$d/pids"); do kill "$p" 2>/dev/null; done
    for p in $(cat "$d/pids"); do
        n=0
        while kill -0 "$p" 2>/dev/null && [ $n -lt 30 ]; do sleep 0.1; n=$((n+1)); done
        kill -0 "$p" 2>/dev/null && kill -9 "$p" 2>/dev/null
    done
    rm -f "$d/pids"
}
if [ "${1:-}" = "--stop-kept" ]; then
    [ -n "$KEPT" ] || die "--stop-kept needs ND100_KEEP_MACHINE"
    [ -d "$KEPT" ] || exit 0
    exec 8>"$KEPT/lock"; flock -w 600 8 || die "the kept machine in $KEPT is busy"
    kept_stop "$KEPT"
    if [ -f "$KEPT/pack.IMG" ]; then
        { "$NDTOOL" -u "$KEPT/pack.IMG"; "$NDTOOL" -t -u "$ND100_USER" "$KEPT/pack.IMG"; } \
            < /dev/null > "$KEPT/pack-after.txt" 2>&1
    fi
    exit 0
fi

# ---- arguments ---------------------------------------------------------------------------
HERE="$(cd "$(dirname "$0")" && pwd)"
ORACLE_SHELL="${ORACLE_SHELL:-1}"
RECHECK=0
if [ "${1:-}" = "--recheck-shell" ]; then
    # every item on BOTH lanes, printed equal or differs; no files: the entries of the
    # not-trusted list that name an argument (its fourth column, from the repository root)
    [ $# -ge 2 ] || die "usage: planc100-oracle.sh --recheck-shell <out-root> [file.plnc...]"
    RECHECK=1
    rroot="$2"; shift 2
    if [ $# -eq 0 ]; then
        while IFS=$'\t' read -r pat call date arg rest; do
            case "$pat" in ''|'#'*) continue ;; esac
            [ -n "$arg" ] && set -- "$@" "$HERE/../../$arg"
        done < "${SHELL_NOT_TRUSTED:-$HERE/shell-not-trusted.txt}"
        [ $# -gt 0 ] || { echo "planc100-oracle: the not-trusted list names no argument: nothing to recheck"; exit 0; }
    fi
    set -- --batch "$rroot" "$@"
fi
BATCH=0
if [ "${1:-}" = "--batch" ]; then
    BATCH=1
    [ $# -ge 3 ] || die "usage: planc100-oracle.sh --batch <out-root> <file.plnc>..."
    OUTROOT="$2"; shift 2
else
    [ $# -ge 1 ] && [ $# -le 2 ] || die "usage: planc100-oracle.sh <file.plnc> [out-dir]"
fi

[ -x "$ND100X" ] || die "nd100x not found or not executable: $ND100X (set ND100X)"
command -v "$NDTOOL" >/dev/null 2>&1 || die "ndtool not found: $NDTOOL (set NDTOOL)"
[ -f "$ND100_IMAGE" ] || die "no such image: $ND100_IMAGE (set ND100_IMAGE)"

SRCS=(); NAMES=(); OUTS=(); KINDS=()
if [ "$BATCH" -eq 1 ]; then
    for s in "$@"; do SRCS+=("$s"); done
else
    SRCS+=("$1")
fi
# A program of several modules is ONE argument, its files joined with "+":
#   MAINMOD.PLNC+OTHER.PLNC+THIRD.PLNC
# Every file is compiled on its own (or taken as it is, a .BRF); the linker loads them in
# the order given, then the library; the program file and the output directory have the
# name of the first. U_PATHS, U_NAMES and U_KINDS hold, per argument, every file of it (the
# first too), separated by blanks. A path may not hold a blank or a "+".
# LIBRARIES OF ONE PROGRAM. An argument may end with "%LIB1,LIB2": libraries loaded in
# library mode for THIS program, in the order written, in front of those of ORACLE_LIBS
# and of the runtime - what its build file loads (the chat client's CHATCC:MODE:
# "CHAT.BRF+CHATARR.BRF+CHATLIB.BRF%XMP-100-1-B02,INTRF1B,VTMR,VTMDATA,VTMARR,MON-CALL-1B-A00").
# A second field "%norun" builds this program and does not start it, as ORACLE_NO_RUN
# does for all: "CHATSV.BRF+CHATLIB.BRF%XMP-100-1-B02,MON-CALL-1B-A00%norun". The
# libraries must be on the pack. U_LIBS and U_NORUN hold them per argument.
# A last field "%in=TEXT" is the text typed at THIS program after it starts, as ORACLE_INPUT
# is for every program of the run (and in its place): "NIN1.PLNC%%in=21" for a program that
# reads with INPUT and loads no library of its own ("NIN1.PLNC%in=21" is read the same; so is
# "%norun" for "%%norun"). TEXT may hold no "%"; a "|" in it ends a
# line ("%in=0012.500|+1.25000E+01" types two lines). U_INPUT holds it.
ALLNAMES=(); U_PATHS=(); U_NAMES=(); U_KINDS=(); U_LIBS=(); U_NORUN=(); U_INPUT=()
for s in "${SRCS[@]}"; do
    up=""; un=""; uk=""; first=1
    plibs=""; pnorun=0; pinput="$ORACLE_INPUT"
    # The fields behind the first "%" are read one by one: "norun" and "in=TEXT" are known by
    # their own form, wherever they stand, and only the first field that is neither is the
    # library list. Before, the first field was always taken as the libraries, so
    # "NIN8.PLNC%in=000012.625" (one "%", no libraries) loaded a library named
    # "in=000012.625", BRF-LINKER said nothing about it, no text was typed and the run waited
    # out ORACLE_TIMEOUT. "in=" stays the last field: its TEXT is everything behind it.
    case "$s" in
        *%*) opt="${s#*%}"; s="${s%%%*}"
             fno=0
             while :; do
                 case "$opt" in
                     in=*) pinput="${opt#in=}"; break ;;
                 esac
                 f="${opt%%%*}"
                 case "$f" in
                     norun) pnorun=1 ;;
                     *) [ $fno -eq 0 ] && plibs="$f" ;;
                 esac
                 fno=$((fno+1))
                 case "$opt" in *%*) opt="${opt#*%}" ;; *) break ;; esac
             done ;;
    esac
    U_LIBS+=("${plibs//,/ }"); U_NORUN+=("$pnorun"); U_INPUT+=("$pinput")
    for part in ${s//+/ }; do
        [ -f "$part" ] || die "no such file: $part"
        b="$(basename "$part")"
        # SINTRAN file names: upper case, letters, digits and '-' only, at most 16 characters.
        n="$(echo "${b%.*}" | tr '[:lower:]' '[:upper:]' | tr -c 'A-Z0-9-\n' '-')"
        [ ${#n} -le 16 ] || die "name '$n' is longer than SINTRAN's 16 characters"
        for seen in "${ALLNAMES[@]:-}"; do [ "$seen" = "$n" ] && die "two sources with the name $n"; done
        ALLNAMES+=("$n")
        # A file NAME.BRF is an object that is already there (one our own tool chain made): it
        # is put on the pack as it is, PLANC-100 is not run for it, and the load and run stages
        # are the same as for a source.
        case "$b" in *.BRF|*.brf) k="brf" ;; *) k="plnc" ;; esac
        if [ $first -eq 1 ]; then
            NAMES+=("$n"); KINDS+=("$k"); first=0
            if [ "$BATCH" -eq 1 ]; then OUTS+=("$OUTROOT/$n"); else OUTS+=("${2:-./oracle-out/nd100/$n}"); fi
        fi
        up="$up $part"; un="$un $n"; uk="$uk $k"
    done
    U_PATHS+=("$up"); U_NAMES+=("$un"); U_KINDS+=("$uk")
done

# ---- THE SHELL LANE (ORACLE_SHELL=1, the default; docs/measurements/shell-mode-oracle-2026-12-11.md) --------
# The same tools run in `nd100x --shell`: no SINTRAN is booted, ndmonlib answers the monitor calls
# (tools/oracle/shell100.py does the work and writes the same result files). An item falls back to
# this script's SINTRAN lane, all of them in ONE boot after the shell has run the batch, when
# nd100x stopped on anything but MON 0B, did not come back in ORACLE_TIMEOUT, or the item is on
# tools/oracle/shell-not-trusted.txt (then both lanes run and SINTRAN's result is written). Each
# fallback is one line of shell-fallback.tsv in the out-root (single form: the out dir): probe,
# step, call, call name, nd100x's stop text, shell result against SINTRAN result.
if [ "$ORACLE_SHELL" = "1" ] || [ "$RECHECK" = "1" ]; then
    skip=""
    [ -n "$KEPT" ] && skip="ND100_KEEP_MACHINE"
    [ -n "${ND100_DEBUG_PORT:-}" ] && skip="ND100_DEBUG_PORT"
    [ -n "${ORACLE_LIVE:-}" ] && skip="ORACLE_LIVE"
    [ -n "${ORACLE_PUT:-}" ] && skip="ORACLE_PUT"
    [ -n "$ORACLE_TERMTYPE" ] && skip="ORACLE_TERMTYPE"
    [ -n "${ND100_CONSOLE_LF:-}" ] && skip="ND100_CONSOLE_LF"
    if [ -n "$skip" ]; then
        # not built for the shell lane: the whole batch runs on SINTRAN, and says so
        [ "$RECHECK" = "1" ] && die "--recheck-shell does not work with $skip set"
        echo "planc100-oracle: $skip is set; the shell lane does not take it, the SINTRAN lane runs" >&2
    else
        command -v python3 >/dev/null 2>&1 || die "python3 not found (the shell lane needs it)"
        SW="$ND100_WORK/shell.$$"
        rm -rf "$SW"; mkdir -p "$SW" || die "cannot create $SW"
        trap 'rm -rf "$SW"' EXIT
        trap 'exit 2' INT TERM
        i=0
        for s in "${SRCS[@]}"; do
            printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "${OUTS[$i]}" "${U_NAMES[$i]# }" "${U_KINDS[$i]# }" \
                "${U_PATHS[$i]# }" "${U_LIBS[$i]}" "${U_NORUN[$i]}" "${U_INPUT[$i]}" >> "$SW/manifest.tsv"
            i=$((i+1))
        done
        T0=$SECONDS
        SHELL_ROOT="$SW/root" SHELL_USERS="$HERE/../sintran-users.json" \
        SHELL_NOT_TRUSTED="${SHELL_NOT_TRUSTED:-$HERE/shell-not-trusted.txt}" SHELL_RECHECK="$RECHECK" \
        MON_CATALOGUE="${MON_CATALOGUE:-$HOME/repos/ndmonlib/metadata/mon_catalogue.json}" \
        ND100X="$ND100X" NDTOOL="$NDTOOL" ND100_IMAGE="$ND100_IMAGE" ND100_PLANC="$ND100_PLANC" \
        ND100_LINKER="$ND100_LINKER" ND100_PLANC_LIB="$ND100_PLANC_LIB" ORACLE_TIMEOUT="$ORACLE_TIMEOUT" \
        ORACLE_NO_LISTS="$ORACLE_NO_LISTS" ORACLE_LIBS="$ORACLE_LIBS" ORACLE_NO_RUN="$ORACLE_NO_RUN" \
            python3 "$HERE/shell100.py" run "$SW/manifest.tsv" "$SW/fallback.txt" || die "the shell lane failed"
        SHELL_S=$(( SECONDS - T0 ))
        FB=()
        while IFS=$'\t' read -r idx _; do FB+=("${SRCS[$idx]}"); done < "$SW/fallback.txt"
        if [ "$RECHECK" = "1" ]; then
            SROOT="$OUTROOT/sintran"
            # the SINTRAN lane into a folder of its own; the comparison reads both
            ORACLE_SHELL=0 bash "$HERE/planc100-oracle.sh" --batch "$SROOT" "${FB[@]}" > "$SW/sintran.log" 2>&1
            [ $? -eq 2 ] && { cat "$SW/sintran.log" >&2; die "the SINTRAN lane could not be run"; }
            # shell-lane/ of each item against the SINTRAN result of the same name
            while IFS=$'\t' read -r idx name out rest; do
                rm -rf "$SROOT/$name/shell-lane"; cp -r "$out/shell-lane" "$SROOT/$name/shell-lane"
                printf '%s\t%s\t%s\t%s\n' "$idx" "$name" "$SROOT/$name" "$rest"
            done < "$SW/fallback.txt" > "$SW/fallback2.txt"
            python3 "$HERE/shell100.py" recheck "$SW/fallback2.txt"
            exit $?
        fi
        if [ ${#FB[@]} -gt 0 ]; then
            if [ "$BATCH" -eq 1 ]; then
                ORACLE_SHELL=0 bash "$HERE/planc100-oracle.sh" --batch "$OUTROOT" "${FB[@]}"
            else
                ORACLE_SHELL=0 bash "$HERE/planc100-oracle.sh" "${SRCS[0]}" "${OUTS[0]}" > /dev/null
            fi
            [ $? -eq 2 ] && die "the SINTRAN lane for the ${#FB[@]} fallback items could not be run"
            # OUTROOT is set only by --batch; the single form keeps the list beside its own output
            if [ "$BATCH" -eq 1 ]; then TSV="$OUTROOT/shell-fallback.tsv"; else TSV="${OUTS[0]}/shell-fallback.tsv"; fi
            MON_CATALOGUE="${MON_CATALOGUE:-$HOME/repos/ndmonlib/metadata/mon_catalogue.json}" \
                python3 "$HERE/shell100.py" report "$SW/fallback.txt" "$TSV"
            echo "planc100-oracle: ${#FB[@]} fallback items to SINTRAN, listed in $TSV"
        fi
        overall=0
        for o in "${OUTS[@]}"; do [ "$(cat "$o/status" 2>/dev/null)" = "0" ] || overall=1; done
        if [ "$BATCH" -eq 1 ]; then
            echo "planc100-oracle: ${#NAMES[@]} sources, shell lane $SHELL_S s, ${#FB[@]} to SINTRAN"
        else
            cat "${OUTS[0]}/summary.txt"
        fi
        exit "$overall"
    fi
fi

# ---- the run directory: a fresh copy of the image, never the image itself ----------------
RUN="$ND100_WORK/run.$$"
# THE KEPT MACHINE. RUN is then the folder of ND100_KEEP_MACHINE and outlives the script: the pack
# copy, the session log, the keyboard fifo, the PIDs (pids), when the machine was started (born)
# and the files of the user after the log in (baseline.txt). One script at a time uses it (flock on
# its file lock). KEPT_UP=1: the machine of an earlier run is still there and is used.
KEPT_UP=0
KEPT_FAIL=0     # 1 = the kept machine is not in its known state at the end: it is stopped
if [ -n "$KEPT" ]; then
    RUN="$KEPT"
    [ -z "${ORACLE_PUT:-}" ] && [ -z "${ORACLE_INCLUDE:-}" ] && [ -z "${ND100_DEBUG_PORT:-}" ] \
        || die "ND100_KEEP_MACHINE takes no ORACLE_PUT, ORACLE_INCLUDE or ND100_DEBUG_PORT"
    for uk in "${U_KINDS[@]}"; do
        for k in $uk; do [ "$k" = "brf" ] || die "ND100_KEEP_MACHINE takes BRF objects only, not sources"; done
    done
fi
mkdir -p "$RUN" || die "cannot create $RUN"
IMG="$RUN/pack.IMG"
LOG="$RUN/session.log"
FIFO="$RUN/keys.fifo"
PID=""
EMU=""
if [ -n "$KEPT" ]; then
    exec 8>"$RUN/lock"
    flock -w 900 8 || die "the kept machine in $RUN is busy (another run holds it)"
    if [ -f "$RUN/pids" ] && [ -f "$RUN/born" ] && [ -f "$RUN/baseline.txt" ]; then
        read -r PID EMU < "$RUN/pids"
        left=$(( $(cat "$RUN/born") + ND100_KEEP_LIFE - $(date +%s) ))
        # the same emulator, pack image and user as the machine was booted with (made-from)
        if kill -0 "$EMU" 2>/dev/null && [ "$left" -gt $(( ORACLE_TIMEOUT + 60 )) ] &&
           [ "$(cat "$RUN/made-from" 2>/dev/null)" = "$ND100X $ND100_IMAGE $ND100_USER" ]; then
            KEPT_UP=1
        fi
    fi
    if [ $KEPT_UP -eq 0 ]; then
        kept_stop "$RUN"
        PID=""; EMU=""
        rm -f "$IMG" "$LOG" "$FIFO" "$RUN/born" "$RUN/baseline.txt" "$RUN/emulator.err" "$RUN/load.img" \
              "$RUN/pack-before.txt" "$RUN/pack-after.txt"
    fi
fi

stop_emulator() {
    # Only ever the two PIDs this script started: timeout(1) and the nd100x under it.
    local p
    for p in $EMU $PID; do
        [ -n "$p" ] && kill "$p" 2>/dev/null
    done
    [ -n "$PID" ] && wait "$PID" 2>/dev/null
    for p in $EMU $PID; do
        if [ -n "$p" ] && kill -0 "$p" 2>/dev/null; then
            sleep 1
            kill -9 "$p" 2>/dev/null
        fi
    done
    PID=""; EMU=""
}
cleanup() {
    local status=$?
    if [ -n "$KEPT" ]; then
        # the kept machine stays up unless it is not in its known state (or never got up)
        exec 3>&- 2>/dev/null
        if [ $KEPT_FAIL -eq 1 ] || [ ! -f "$RUN/baseline.txt" ]; then
            stop_emulator
            rm -f "$RUN/pids" "$RUN/baseline.txt"
        fi
        rm -rf "$RUN/out" "$RUN"/put-*.log "$RUN"/*.BRF
        return
    fi
    stop_emulator
    exec 3>&- 2>/dev/null
    # A failed run keeps what nd100x wrote to its standard error next to the session log (the
    # image copy is not kept: it is large). Without it a stall in the console input could not be
    # read afterwards (nd100x BUGS.md D5: the gate run of 2026-11-22 kept session.log only).
    if [ "$status" -ne 0 ] && [ -n "${OUTS[0]:-}" ] && [ -d "${OUTS[0]}" ] && [ -f "$RUN/emulator.err" ]; then
        cp "$RUN/emulator.err" "${OUTS[0]}/emulator.err" 2>/dev/null
        [ -f "$RUN/input-trace.txt" ] && cp "$RUN/input-trace.txt" "${OUTS[0]}/input-trace.txt" 2>/dev/null
    fi
    if [ "$ND100_KEEP" = "1" ]; then
        echo "planc100-oracle: run directory kept: $RUN" >&2
    else
        rm -rf "$RUN"
    fi
}
trap cleanup EXIT
# a kept machine stopped in the middle of a run is not kept; the line says why the exit is 2
trap 'KEPT_FAIL=1; echo "planc100-oracle: stopped by a signal (INT or TERM)" >&2; exit 2' INT TERM

if [ $KEPT_UP -eq 0 ]; then
cp "$ND100_IMAGE" "$IMG" || die "cannot copy the image to $IMG"
chmod u+w "$IMG"

if ! "$NDTOOL" -u "$IMG" < /dev/null 2>/dev/null | grep -a -q -E "^ *\[[0-9]+\] +$ND100_USER +"; then
    "$NDTOOL" --useradd "$ND100_USER" "$ND100_QUOTA" "$IMG" < /dev/null > "$RUN/useradd.log" 2>&1 \
        || die "cannot add user $ND100_USER to the image copy (see $RUN/useradd.log)"
    # A new user may have 256 files. A load leaves about six (object, program, code
    # listing, and the linker's own), so the 43rd source of one boot got "ATTEMPT TO
    # CREATE TOO MANY FILES" and every one after it "No program-file specified" (measured
    # 2026-10-12 with 174 objects in one boot). The user gets every object block SINTRAN
    # allows: 16 blocks, 4096 files. That raises the limit only; no pages are taken.
    "$NDTOOL" --giveobjblocks "$ND100_USER" 15 "$IMG" < /dev/null >> "$RUN/useradd.log" 2>&1 \
        || die "cannot raise the file limit of $ND100_USER (see $RUN/useradd.log)"
fi
if [ -n "$KEPT" ]; then
    # the users and the files of the user as the pack copy is before its first boot, to hold
    # against pack-after.txt (--stop-kept): what the runs left behind on the pack
    { "$NDTOOL" -u "$IMG"; "$NDTOOL" -t -u "$ND100_USER" "$IMG"; } < /dev/null > "$RUN/pack-before.txt" 2>&1
fi
fi
# PUTIMG: where the objects and sources are put. The pack copy, before the boot; on the kept
# machine a floppy image made new for this run (the pack is in use by SINTRAN and is not touched
# from outside), which the run stage mounts in floppy unit 0 and copies the files from.
PUTIMG="$IMG"
if [ -n "$KEPT" ]; then
    PUTIMG="$RUN/load.img"
    rm -f "$PUTIMG"
    "$NDTOOL" --create floppy12 --name NDLRUN "$PUTIMG" < /dev/null > "$RUN/put-floppy.log" 2>&1 \
        || die "cannot make the floppy image $PUTIMG (see $RUN/put-floppy.log)"
fi

# even FROM TO: the text with even parity in bit 7, as SINTRAN keeps it; plain FILE: the parity bits of FILE
# off again. ndtool's own parity option is not used.
even() { python3 -c 'import sys
d = open(sys.argv[1], "rb").read()
open(sys.argv[2], "wb").write(bytes(b & 127 | (bin(b & 127).count("1") & 1) << 7 for b in d))' "$1" "$2"; }
plain() { [ ! -f "$1" ] || { LC_ALL=C tr '\200-\377' '\000-\177' < "$1" > "$1.7" && mv "$1.7" "$1"; }; }

# 1. Sources onto the pack: CR LF line ends, 7-bit, even parity set here before the put,
#    which is how SINTRAN text files are stored. Type :PLNC.
#    AT MOST 256 FILES are put there for the user in one run: the 257th one is not found
#    by SINTRAN ("NO SUCH FILE NAME" from the linker's LOAD; measured 2026-10-13 with 428
#    objects in one boot - the first 256 loaded, none behind them). The files SINTRAN
#    itself makes later (program files, listings) are not counted. More than that is
#    refused here, by name; the caller runs several boots (src/planc/be-nd100/tests/e2e_nd100.c
#    does).
NPUT=0
for un in "${U_NAMES[@]}"; do for n in $un; do NPUT=$((NPUT+1)); done; done
[ "$NPUT" -le 256 ] || die "$NPUT files for one boot: more than the 256 that ndtool can put for one user so that SINTRAN finds them - run it in several parts"
i=0
for s in "${SRCS[@]}"; do
    o="${OUTS[$i]}"
    mkdir -p "$o" || die "cannot create $o"
    read -r -a up <<< "${U_PATHS[$i]}"; read -r -a un <<< "${U_NAMES[$i]}"; read -r -a uk <<< "${U_KINDS[$i]}"
    j=0
    for n in "${un[@]}"; do
        if [ "${uk[$j]}" = "brf" ]; then
            # taken before the old results are removed: the file may lie in the output directory
            cp "${up[$j]}" "$RUN/$n.BRF" || die "cannot copy ${up[$j]}"
        fi
        j=$((j+1))
    done
    rm -f "$o/redefined.txt"
    rm -f "$o/compile.log" "$o/load.log" \
          "$o/run.log" "$o/diagnostics.txt" "$o/output.txt" "$o/summary.txt" "$o/status"
    j=0
    for n in "${un[@]}"; do
        rm -f "$o/$n.LIST" "$o/$n.BRF" "$o/$n.CODE" "$o/$n.PROG"
        if [ "${uk[$j]}" = "brf" ]; then
            # an object file is binary: no parity bit, nothing changed
            puser="$ND100_USER"; [ -n "$KEPT" ] && puser="SYSTEM"     # the floppy's one user
            "$NDTOOL" --put "$RUN/$n.BRF" "$puser/$n:BRF" "$PUTIMG" < /dev/null > "$RUN/put-$n.log" 2>&1 \
                || die "cannot copy $n:BRF into the image copy (see $RUN/put-$n.log)"
        else
            LC_ALL=C tr '\200-\377' '\000-\177' < "${up[$j]}" | tr -d '\r' | sed 's/$/\r/' > "$o/$n.PLNC"
            even "$o/$n.PLNC" "$RUN/$n.PLNC" || die "python3 could not set the parity of $n:PLNC"
            "$NDTOOL" --put "$RUN/$n.PLNC" "$ND100_USER/$n:PLNC" "$IMG" < /dev/null > "$RUN/put-$n.log" 2>&1 \
                || die "cannot copy $n:PLNC into the image copy (see $RUN/put-$n.log)"
        fi
        j=$((j+1))
    done
    i=$((i+1))
done

# 1b. The $INCLUDE files of the sources onto the pack copy.
#
#    THE RULE: a file a source names with $INCLUDE must lie on the pack where the real
#    compiler looks for it, and the harness puts it there when it does not. Before this
#    (2026-10-13) only the source itself was copied, so a source with an include compiled
#    only when the pack happened to hold the file.
#
#    WHERE THE COMPILER LOOKS (measured: CHATKT names XMP-B02:DEFS, which lies under SYSTEM
#    of the default pack and nowhere else, and compiles as user NPC with 0 diagnostics): a
#    name without a user is found under the user who compiles or under SYSTEM. So a file
#    that is on the pack copy under one of the two (or under the user the source writes
#    in brackets) is left alone - the pack's own copy is the one the real build used.
#
#    WHERE THE HARNESS LOOKS for a file that is not on the pack: in the directories of
#    ORACLE_INCLUDE, by the mapping of our compiler's -I (planc_include_find in
#    src/planc/fe/support.c): the name in upper case, ":" written as ".", the type SYMB when
#    none is written (RM 10695); with a user written DIR/USER/NAME.TYPE and then
#    DIR/NAME.TYPE, without one DIR/NAME.TYPE and then DIR/SYSTEM/NAME.TYPE. It goes on
#    the copy with CR LF and even parity, under the user the source writes (who must be
#    on the pack) or else under the user who compiles.
#
#    An included file is read for $INCLUDE lines of its own (the pack's copy is taken off
#    the pack for that). A name found nowhere is only noted: the compiler then gives its
#    own message. What was done is written to includes.txt in the output directory.
#    LIMIT: a $INCLUDE that stands inside a $IF that is not taken is copied too.
IFS=':' read -r -a INC_DIRS <<< "${ORACLE_INCLUDE:-}"
PACK_LIST="$RUN/pack-files.txt"
PUT_USERS=""
[ -z "$KEPT" ] && "$NDTOOL" -t "$IMG" < /dev/null 2>/dev/null > "$PACK_LIST"
# ORACLE_PUT: files put on the pack copy exactly where they are named, before any $INCLUDE is
# looked for - to measure where the compiler looks (docs/measurements/include-lookup-2026-10-20.md).
# Entries are separated by blanks: USER/NAME:TYPE=HOSTFILE (the user must be on the pack).
# SYSTEM holds 253 files of the 256 one object block allows: every user named gets one more
# block first (ndtool --giveobjblocks, the @GIVE-OBJECT-BLOCKS equivalent)
for pe in ${ORACLE_PUT:-}; do
    pdest="${pe%%=*}"
    case " $PUT_USERS " in *" ${pdest%%/*} "*) ;; *) PUT_USERS="$PUT_USERS ${pdest%%/*}"
        "$NDTOOL" --giveobjblocks "${pdest%%/*}" 1 "$IMG" < /dev/null > /dev/null 2>&1
        # a file of another user can be read only by a friend of that user
        case "${pdest%%/*}" in SYSTEM|"$ND100_USER") ;; *)
            "$NDTOOL" --friendadd "${pdest%%/*}:$ND100_USER:RWACD" "$IMG" < /dev/null > /dev/null 2>&1 ;; esac ;; esac
done
for pe in ${ORACLE_PUT:-}; do
    pdest="${pe%%=*}"; phost="${pe#*=}"; puser="${pdest%%/*}"; pname="${pdest#*/}"
    [ -f "$phost" ] || die "ORACLE_PUT: no such file: $phost"
    mkdir -p "$RUN/putx"
    LC_ALL=C tr '\200-\377' '\000-\177' < "$phost" | tr -d '\r' | sed 's/$/\r/' > "$RUN/putx/f.plain"
    even "$RUN/putx/f.plain" "$RUN/putx/f" || die "python3 could not set the parity of $pdest"
    "$NDTOOL" --put "$RUN/putx/f" "$puser/$pname" "$IMG" < /dev/null > "$RUN/put-x.log" 2>&1 \
        || die "ORACLE_PUT: cannot put $pdest (see $RUN/put-x.log)"
    echo "($puser)$pname;" >> "$PACK_LIST"
done
on_pack() { grep -a -q -F "($1)$2;" "$PACK_LIST"; }          # on_pack USER NAME:TYPE
INC_SEEN=" "
# put_includes HOSTFILE NOTES - every $INCLUDE of HOSTFILE, and of the files those name
put_includes() {
    local f="$1" notes="$2" w user name type sname hfile d found dest
    while IFS= read -r w; do
        user=""
        case "$w" in "("*")"*) user="${w#(}"; user="${user%%)*}"; w="${w#*)}" ;; esac
        name="${w%%:*}"; type="SYMB"
        case "$w" in *:*) type="${w#*:}" ;; esac
        sname="$name:$type"; hfile="$name.$type"
        case "$INC_SEEN" in *" ($user)$sname "*) continue ;; esac
        INC_SEEN="$INC_SEEN($user)$sname "
        found=""
        if [ -n "$user" ]; then
            on_pack "$user" "$sname" && found="$user"
        else
            for d in "$ND100_USER" SYSTEM; do
                [ -z "$found" ] && on_pack "$d" "$sname" && found="$d"
            done
        fi
        if [ -n "$found" ]; then
            echo "$sname: on the pack under $found, left as it is" >> "$notes"
            mkdir -p "$RUN/inc"
            "$NDTOOL" -x -o "$RUN/inc" -F "$found/$sname" "$IMG" < /dev/null > /dev/null 2>&1
            plain "$RUN/inc/$hfile"
            [ -f "$RUN/inc/$hfile" ] && put_includes "$RUN/inc/$hfile" "$notes"
            continue
        fi
        found=""
        for d in "${INC_DIRS[@]:-}"; do
            [ -n "$d" ] || continue
            if [ -n "$user" ]; then
                [ -z "$found" ] && [ -f "$d/$user/$hfile" ] && found="$d/$user/$hfile"
                [ -z "$found" ] && [ -f "$d/$hfile" ] && found="$d/$hfile"
            fi
        done
        if [ -z "$user" ]; then
            for d in "${INC_DIRS[@]:-}"; do
                [ -n "$d" ] && [ -z "$found" ] && [ -f "$d/$hfile" ] && found="$d/$hfile"
            done
            for d in "${INC_DIRS[@]:-}"; do
                [ -n "$d" ] && [ -z "$found" ] && [ -f "$d/SYSTEM/$hfile" ] && found="$d/SYSTEM/$hfile"
            done
        fi
        if [ -z "$found" ]; then
            echo "$sname: not on the pack and in no directory of ORACLE_INCLUDE" >> "$notes"
            continue
        fi
        dest="$ND100_USER"
        if [ -n "$user" ]; then
            "$NDTOOL" -u "$IMG" < /dev/null 2>/dev/null | grep -a -q -E "^ *\[[0-9]+\] +$user +" \
                || die "the include ($user)$sname names a user the pack does not have"
            dest="$user"
        fi
        mkdir -p "$RUN/incput"
        LC_ALL=C tr '\200-\377' '\000-\177' < "$found" | tr -d '\r' | sed 's/$/\r/' > "$RUN/incput/$hfile.plain"
        even "$RUN/incput/$hfile.plain" "$RUN/incput/$hfile" || die "python3 could not set the parity of $sname"
        "$NDTOOL" --put "$RUN/incput/$hfile" "$dest/$sname" "$IMG" < /dev/null > "$RUN/put-inc.log" 2>&1 \
            || die "cannot copy the include $sname into the image copy (see $RUN/put-inc.log)"
        echo "($dest)$sname;" >> "$PACK_LIST"
        echo "$sname: copied to user $dest from $(basename "$(dirname "$found")")/$hfile" >> "$notes"
        put_includes "$found" "$notes"
    done < <(tr -d '\r' < "$f" | tr '[:lower:]' '[:upper:]' \
             | sed -n 's/^[ \t]*\$INCLUDE[ \t][ \t]*\([^ \t%]*\).*$/\1/p')
}
i=0
for s in "${SRCS[@]}"; do
    o="${OUTS[$i]}"
    read -r -a up <<< "${U_PATHS[$i]}"; read -r -a uk <<< "${U_KINDS[$i]}"
    rm -f "$o/includes.txt"
    INC_SEEN=" "
    j=0
    for part in "${up[@]}"; do
        [ "${uk[$j]}" = "plnc" ] && put_includes "$part" "$o/includes.txt"
        j=$((j+1))
    done
    i=$((i+1))
done

# ---- the machine -------------------------------------------------------------------------
# rtc = ticks: the clock follows the number of instructions run, not the host's clock. The
# start-up job's waits then pass at the emulator's speed (measured: ready for log in after
# 7 s, against 20 s with the wall clock) and every run sees the same date and time.
# The kept machine has a floppy drive as well: each run brings its objects on a floppy image of
# its own (PUTIMG). The floppy is in no other way seen by SINTRAN or by the program.
FLOPPY_INI=""
[ -n "$KEPT" ] && FLOPPY_INI=$'\n[controller.floppy.0]\nenabled = yes\n'
if [ $KEPT_UP -eq 0 ]; then
cat > "$RUN/oracle.ini" <<EOF
# Written by planc100-oracle.sh: an ND-100/CX with one SMD pack and nothing else.
[machine]
cpu = ND100CX
mms = 2
fpp = 48
rtc = ticks

[controller.smd.0]
enabled = yes
disk0 = pack.IMG

[terminals]
enabled = 5, 6, 7, 8

[boot]
device = smd.0.0

[runtime]
memory = 4
${ND100_CONSOLE_LF:+console_lf = $ND100_CONSOLE_LF}
$FLOPPY_INI
EOF

mkfifo "$FIFO" || die "cannot create the fifo"
: > "$LOG"
fi
exec 3<>"$FIFO"         # held open so the emulator never reads end of file on its keyboard

NPROBE=${#NAMES[@]}
TOTAL=$(( ND100_BOOT_TIMEOUT + NPROBE * 3 * ORACLE_TIMEOUT + 120 ))
# ND100_DEBUG_PORT: nd100x is started with its debugger on that port and the CPU running
# (--debugger-no-pause -p PORT). The client attaches AFTER the boot and the load, when the
# script says so, and the program is started only when nd100x says the client is set up
# ("nd100x: debug client configured" in emulator.err, after configurationDone). Why: nd100x
# ties the breakpoints to the program of the first stop (programFromFirstStop), and during the
# boot SINTRAN runs code at the program's addresses (BUGS.md P4). The run stage then waits
# ND100_DEBUG_RUN_TIMEOUT seconds for the program, which stops at breakpoints for as long as
# the person at the debugger likes.
DBG=()
RUN_TIMEOUT="$ORACLE_TIMEOUT"
if [ -n "${ND100_DEBUG_PORT:-}" ]; then
    DBG=(--debugger-no-pause -p "$ND100_DEBUG_PORT")
    RUN_TIMEOUT="${ND100_DEBUG_RUN_TIMEOUT:-3600}"
    TOTAL=$(( TOTAL + ${ND100_DEBUG_WAIT:-600} + RUN_TIMEOUT ))
fi
if [ -n "${ORACLE_LIVE:-}" ]; then
    RUN_TIMEOUT="${ORACLE_LIVE_TIMEOUT:-3600}"
    TOTAL=$(( TOTAL + RUN_TIMEOUT ))
fi
# ND100X_INPUT_TRACE: nd100x writes each console byte at each step it passes (read, queued, taken
# by the CPU, or dropped and why; nd100x src/devices/terminal/device_terminal.h). Kept on a
# failure with emulator.err (cleanup), for nd100x BUGS.md D5. An nd100x without the trace ignores it.
# One ND-100 emulator user at a time on this machine: the session waits for the lane lock
# (/tmp/nd100-lane.lock, the lock the shell lane and the hand-run measurements take) and holds it
# until the script ends; the emulator inherits it. The kept machine does not take it: it lives
# for an hour.
if [ -z "$KEPT" ]; then
    # Said on standard error when the lock is held: sessions started side by side run one after
    # the other, and one stopped while it waits ends with exit 2 and no other text (measured
    # 2026-12-11: five sessions side by side, the three still waiting were stopped together).
    # The lock gets a descriptor bash picks (10 or above, a free one), never a fixed number: a
    # fixed 9 was the copy of planc-run's standard error it hands over for the "attach now" notice
    # (ND100_DEBUG_NOTICE_FD, planc_run.c: 9 or above), so the notice was written into the lock
    # file and no debug client ever attached (measured 2026-12-12: the lines in /tmp/nd100-lane.lock).
    exec {LANE_FD}>>"${ND100_LANE_LOCK:-/tmp/nd100-lane.lock}" || die "cannot open the lane lock"
    if ! flock -n "$LANE_FD"; then
        echo "planc100-oracle: waiting for the ND-100 lane lock ${ND100_LANE_LOCK:-/tmp/nd100-lane.lock} (another emulator run holds it)" >&2
        flock "$LANE_FD"
    fi
fi
T0=$SECONDS
if [ -z "$KEPT" ]; then
( cd "$RUN" && ND100X_INPUT_TRACE="$RUN/input-trace.txt" exec timeout "$TOTAL" "$ND100X" --config oracle.ini --pipe "${DBG[@]}" < keys.fifo > session.log 2> emulator.err ) &
PID=$!
elif [ $KEPT_UP -eq 0 ]; then
    # the kept machine: a session of its own (setsid), its keyboard fifo opened for reading AND
    # writing by itself, so it never reads end of file once the script that started it has
    # ended, and no descriptor of this script (the lock 8, the fifo 3) handed down to it; it
    # lives at most ND100_KEEP_LIFE s
    ( exec 3>&- 8>&-; cd "$RUN" && exec setsid timeout "$ND100_KEEP_LIFE" "$ND100X" --config oracle.ini --pipe <> keys.fifo >> session.log 2>> emulator.err ) &
    PID=$!
    date +%s > "$RUN/born"
    echo "$ND100X $ND100_IMAGE $ND100_USER" > "$RUN/made-from"
fi
# defined before its first use, the wait for a debugger client below: used before, it was
# "command not found" there, that wait ended at once and the boot time ran while the client
# had the machine stopped
alive() { [ -n "$PID" ] && kill -0 "$PID" 2>/dev/null; }
# the nd100x process itself is the one child of that timeout(1)
n=0
while [ -z "$EMU" ] && [ $n -lt 50 ]; do
    EMU="$(ps -o pid= --ppid "$PID" 2>/dev/null | tr -d ' ' | head -1)"
    [ -z "$EMU" ] && sleep 0.1
    n=$((n+1))
done
[ -n "$KEPT" ] && [ $KEPT_UP -eq 0 ] && echo "$PID $EMU" > "$RUN/pids"

MARK=0
clean_keepcr() { tr -d '\000\007' | sed 's/\x1b\[[0-9;]*[A-Za-z]//g'; }
clean() { clean_keepcr | tr -d '\r'; }
logsize() { stat -c %s "$LOG"; }
since_mark() { tail -c +$((MARK+1)) "$LOG" | clean; }
slice() { tail -c +$(( $1 + 1 )) "$LOG" | head -c $(( $2 - $1 )) | clean; }
# The compiler prints a progress count every 100 lines as "LINE:    100" followed by a bare
# carriage return, so the next text overwrites it on a screen. slice_over does what the screen
# does: text in front of a carriage return that is not the end of the line is dropped.
slice_over() { tail -c +$(( $1 + 1 )) "$LOG" | head -c $(( $2 - $1 )) | clean_keepcr | sed -e 's/\r*$//' -e 's/^.*\r//'; }
send() { MARK=$(logsize); printf '%s\r' "$1" >&3; }

# wait_prompt PROMPT SECONDS [REGEX]
# Returns 0 when the screen text since the last send ENDS with a new line and PROMPT, and has
# stayed like that over three looks. If REGEX is given, it must have been seen first; without
# it the prompt has to stand still for two seconds (a diagnostic line that starts with the
# prompt character must not be taken for the prompt). The linker pages long lists with
# "type any character to continue"; that is answered with a blank.
# 1 = timeout, 2 = the emulator is gone, 3 = SINTRAN's "@" prompt came when another prompt was
# waited for (the program that was running has left on its own).
wait_prompt() {
    local p="$1" need="${3:-}" txt stable=0 left=0 pages=0 want deadline
    deadline=$(( SECONDS + $2 ))
    while :; do
        txt="$(since_mark; printf x)"; txt="${txt%x}"
        case "$txt" in
            *$'\n'"$p")
                stable=$((stable+1)); left=0
                want=3
                if [ -n "$need" ] && ! printf '%s' "$txt" | grep -a -q -E -- "$need"; then want=40; fi
                [ $stable -ge $want ] && return 0
                ;;
            *$'\n'"@")
                # two seconds of standing still at SINTRAN's prompt, then say so
                left=$((left+1)); stable=0
                [ $left -ge 40 ] && return 3
                ;;
            *"type any character to continue")
                want="$(printf '%s' "$txt" | grep -a -c "type any character to continue")"
                if [ "$want" -gt "$pages" ]; then printf ' ' >&3; pages=$want; fi
                stable=0; left=0
                ;;
            *) stable=0; left=0 ;;
        esac
        alive || return 2
        [ $SECONDS -ge $deadline ] && return 1
        sleep 0.05
    done
}

# back_to_sintran: after a stage that did not come back, press ESCAPE (the SINTRAN break key)
# and see whether the "@" prompt returns. 0 = it did.
back_to_sintran() {
    MARK=$(logsize); printf '\033' >&3
    wait_prompt "@" 15 && return 0
    MARK=$(logsize); printf '\033' >&3
    wait_prompt "@" 15
}

# 2. Boot. The pack's own start-up job (LOAD-MODE) owns the console for a while and goes silent
#    for seconds in the middle, so "no new text" alone does not say the boot is over (measured:
#    a log in during that gap lost the first command). Wait for the last line the start-up job
#    prints (ND100_BOOT_MARK), then for two seconds without a new character, then press ESCAPE
#    until SINTRAN asks ENTER.
boot_ok=0
if [ $KEPT_UP -eq 0 ]; then
if [ -n "$ND100_BOOT_MARK" ]; then
    while [ $(( SECONDS - T0 )) -lt "$ND100_BOOT_TIMEOUT" ] && alive; do
        clean < "$LOG" | grep -a -q -E -- "$ND100_BOOT_MARK" && break
        sleep 0.1
    done
fi
last=-1; same=0
while [ $(( SECONDS - T0 )) -lt "$ND100_BOOT_TIMEOUT" ] && alive; do
    sz=$(logsize)
    if [ "$sz" -gt 0 ] && [ "$sz" = "$last" ]; then same=$((same+1)); else same=0; last=$sz; fi
    [ $same -ge 10 ] && break                      # two seconds without a new character
    sleep 0.2
done
while [ $(( SECONDS - T0 )) -lt "$ND100_BOOT_TIMEOUT" ] && alive; do
    MARK=$(logsize); printf '\033' >&3
    n=0
    while [ $n -lt 60 ]; do
        if since_mark | grep -a -q "ENTER"; then boot_ok=1; break; fi
        sleep 0.05; n=$((n+1))
    done
    [ $boot_ok -eq 1 ] && break
done
[ $boot_ok -eq 1 ] || { cp "$LOG" "${OUTS[0]}/session.log" 2>/dev/null; die "SINTRAN gave no ENTER prompt in $ND100_BOOT_TIMEOUT s (session.log kept in ${OUTS[0]})"; }
printf '%s\r%s\r' "$ND100_USER" "$ND100_PASSWORD" >&3
wait_prompt "@" 30 "OK" || { cp "$LOG" "${OUTS[0]}/session.log" 2>/dev/null; die "log in as $ND100_USER failed (session.log kept in ${OUTS[0]})"; }
fi
BOOT_S=$(( SECONDS - T0 ))

# ---- the kept machine: the files of the user, and the objects in from the floppy ----------
# kept_files: the files of the logged-in user as SINTRAN lists them, one "(DIR:USER)NAME:TYPE"
# a line, sorted (LIST-FILES prints "FILE n : (PACK-ONE:NPC)BE01:BRF;1", measured 2026-11-23)
kept_files() {
    send "LIST-FILES ,TERMINAL"; wait_prompt "@" 60 || return 1
    since_mark | sed -n 's/^FILE *[0-9]* *: *\([^;]*\);.*$/\1/p' | sort
}
if [ -n "$KEPT" ]; then
    if [ $KEPT_UP -eq 0 ]; then
        # what the user holds right after the first log in: every run must leave the pack so
        kept_files > "$RUN/baseline.txt.tmp" || die "LIST-FILES did not come back on the kept machine"
        mv -f "$RUN/baseline.txt.tmp" "$RUN/baseline.txt"
    else
        # an earlier run left SINTRAN at its prompt with the user's files as in baseline.txt:
        # an empty line must give the "@" back, and the list must be that list
        send ""; wait_prompt "@" 15 || { KEPT_FAIL=1; die "the kept machine does not answer; it is stopped, the next run boots a new one"; }
        [ "$(kept_files)" = "$(cat "$RUN/baseline.txt")" ] ||
            { KEPT_FAIL=1; die "the files of $ND100_USER on the kept machine are not those after its log in; it is stopped, the next run boots a new one"; }
    fi
    # the floppy of this run in unit 0: a control line on the emulator's keyboard (0xFF, the
    # command, line feed; nd100x tools/nd100x_expect.py control_frame); nd100x answers on its
    # standard error "[pipe-control] mount 0 'PATH' -> ok"
    send "RELEASE-DIRECTORY NDLRUN"; wait_prompt "@" 30
    nack=$(grep -a -c "pipe-control\] mount.*-> ok" "$RUN/emulator.err" 2>/dev/null)
    printf '\377mount 0 %s\n' "$PUTIMG" >&3
    n=0
    while [ "$(grep -a -c "pipe-control\] mount.*-> ok" "$RUN/emulator.err" 2>/dev/null)" -le "$nack" ] && [ $n -lt 100 ]; do
        sleep 0.05; n=$((n+1))
    done
    [ $n -lt 100 ] || { KEPT_FAIL=1; die "nd100x did not mount $PUTIMG in floppy unit 0 (see $RUN/emulator.err)"; }
    send "ENTER-DIRECTORY ,FLOPPY-DISC-1,0"; wait_prompt "@" 30 || { KEPT_FAIL=1; die "ENTER-DIRECTORY of the floppy did not come back"; }
    for un in "${U_NAMES[@]}"; do
        for cn in $un; do
            send "COPY-FILE \"$cn:BRF\",(NDLRUN:SYSTEM)$cn:BRF"; wait_prompt "@" 60 \
                || { KEPT_FAIL=1; die "COPY-FILE of $cn:BRF from the floppy did not come back"; }
        done
    done
    send "RELEASE-DIRECTORY NDLRUN"; wait_prompt "@" 30
fi

# ---- 3. the probes, one after the other in the same session ------------------------------
LOST=0          # 1 = the session could not be brought back to the SINTRAN prompt
declare -a S_COMPILE S_LOAD S_RUN S_TIME
i=0
for n in "${NAMES[@]}"; do
    o="${OUTS[$i]}"
    S_COMPILE[$i]=""; S_LOAD[$i]=""; S_RUN[$i]=""
    tp=$SECONDS
    if [ $LOST -eq 1 ] || ! alive; then
        S_COMPILE[$i]="compile: not run (the session was lost in an earlier probe)"
        i=$((i+1)); continue
    fi

    # -- compile. The file types are written out: source :PLNC, listing :LIST, object :BRF by
    #    default. Names in double quotes are created if they do not exist.
    #    Every file of a program of several modules is compiled in a start of the compiler
    #    of its own, as the build files of real programs do.
    c0=$(logsize); ok=2; wrc=0                        # 2: every object was given, nothing to compile
    read -r -a un <<< "${U_NAMES[$i]}"; read -r -a uk <<< "${U_KINDS[$i]}"
    j=0
    for cn in "${un[@]}"; do
        if [ "${uk[$j]}" = "plnc" ] && [ $ok -ne 0 ]; then
            ok=1
            send "$ND100_PLANC";                      wait_prompt "*" 60 "PLANC" || ok=0
            if [ $ok -eq 1 ]; then
                send "COMPILE $cn:PLNC,\"$cn:LIST\",\"$cn\""; wait_prompt "*" "$ORACLE_TIMEOUT" "LINES COMPILED"; wrc=$?
                [ $wrc -eq 0 ] || ok=0
            fi
            if [ $ok -eq 1 ]; then
                send "EXIT";                          wait_prompt "@" 60 || ok=0
            fi
        fi
        j=$((j+1))
    done
    c1=$(logsize)
    slice_over "$c0" "$c1" > "$o/compile.log"
    # Which compiler answered? There is one PLANC for the ND-100 and another for the ND-500,
    # and a pack may hold either, both or another version (ND100_PLANC names the program to
    # start; the default is version F). The compiler names itself when it starts
    # ("- ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F"). That line is kept in
    # compiler.txt, and a compiler that is not the ND-100 one fails this source: its answers
    # are not an oracle for the ND-100.
    banner="$(tr -d '\r' < "$o/compile.log" | grep -a -m1 'PLANC COMPILER' | sed 's/^[- ]*//')"
    echo "${banner:-no compiler banner seen}" > "$o/compiler.txt"
    [ $ok -eq 2 ] && banner="ND-100 PLANC COMPILER (not run: the object was given as a BRF file)"
    case "$banner" in
        *"ND-100 PLANC COMPILER"*) ;;
        *)  S_COMPILE[$i]="compile: failed (the compiler that answered is not PLANC for the ND-100: ${banner:-no banner seen} - see compiler.txt)"
            back_to_sintran || LOST=1
            S_TIME[$i]=$(( SECONDS - tp )); i=$((i+1)); continue ;;
    esac
    # The messages are kept whatever happened next: everything the compiler printed after the
    # COMPILE command up to its summary line. The summary line is printed twice (after COMPILE
    # and again at EXIT); the first one ends the list. With several files the lists of all
    # stand one after the other, each ended by its summary line.
    awk '/^\*COMPILE /{on=1;next} /^\*EXIT/{on=0} on && NF && $0 != "@" {print} on && /LINES COMPILED/{on=0}' \
        "$o/compile.log" > "$o/diagnostics.txt"
    if [ $ok -eq 0 ] && [ $wrc -eq 3 ]; then
        # the compiler left for SINTRAN on its own, without a summary line
        why="$(awk 'NF && $0 != "@" {l=$0} END{print l}' "$o/compile.log" | sed 's/^ *//')"
        S_COMPILE[$i]="compile: failed (PLANC-100 stopped without a summary line; its last line: $why)"
        S_TIME[$i]=$(( SECONDS - tp )); i=$((i+1)); continue
    fi
    if [ $ok -eq 0 ]; then
        S_COMPILE[$i]="compile: failed (the compiler did not come back in $ORACLE_TIMEOUT s, see compile.log)"
        back_to_sintran || LOST=1
        S_TIME[$i]=$(( SECONDS - tp )); i=$((i+1)); continue
    fi
    # the diagnostics of all the files of the program, added up; empty when a summary line
    # is missing
    DIAG="$(grep -a -oE '[0-9]+ DIAGNOSTICS' "$o/diagnostics.txt" | grep -oE '^[0-9]+' | awk '{s+=$1; c++} END{if (c) print s}')"
    NSUM="$(grep -a -c 'LINES COMPILED' "$o/diagnostics.txt")"
    NPLNC="$(echo "${U_KINDS[$i]}" | tr ' ' '\n' | grep -c plnc)"
    [ "$NSUM" = "$NPLNC" ] || DIAG=""
    if [ $ok -eq 2 ]; then
        rm -f "$o/compile.log" "$o/diagnostics.txt"
        S_COMPILE[$i]="compile: ok"                   # so that the load stage runs
    elif [ -z "$DIAG" ]; then
        S_COMPILE[$i]="compile: failed (no summary line from PLANC-100)"
    elif [ "$DIAG" != "0" ] && { [ -z "${ORACLE_LINK_WARNINGS:-}" ] || grep -aq '[*][*][*] ERROR' "$o/diagnostics.txt"; }; then
        # ORACLE_LINK_WARNINGS=1: a source with only WARNINGS is loaded and run too (the
        # twin of the variable of planc500-oracle.sh); the diagnostics stay in diagnostics.txt
        S_COMPILE[$i]="compile: $DIAG diagnostics"
    else
        S_COMPILE[$i]="compile: ok"
    fi

    # -- load. The program first, then the library in library mode (only the units that are
    #    referred to are taken). LIST-ENTRIES-UNDEFINED must print nothing. LIST-BRF-CODE writes
    #    the generated code of the object to NAME:CODE.
    if [ "${S_COMPILE[$i]}" = "compile: ok" ]; then
        l0=$(logsize); ok=1
        send "$ND100_LINKER";                         wait_prompt "Brl: " 60 || ok=0
        cmds=("PROGRAM-FILE \"$n\"")
        for cn in "${un[@]}"; do cmds+=("LOAD $cn"); done       # the modules, in the order given
        cmds+=("LIBRARY-MODE ON")
        # ORACLE_LIBS: the libraries a program needs beside the runtime, in the order its
        # build file loads them, in front of the runtime (the chat system's CHATSV:MODE:
        # XMP-100-1-B02, MON-CALL-1B-A00, then PLANC-1BANK-F00). They must be on the pack.
        for lib in ${U_LIBS[$i]} $ORACLE_LIBS; do cmds+=("LOAD $lib"); done
        cmds+=("LOAD $ND100_PLANC_LIB" "LIST-ENTRIES-UNDEFINED")
        # ORACLE_NO_LISTS=1 leaves out the two listings that only a reader wants: the map
        # of defined entries (it goes to the console, at the speed of a terminal) and the
        # code listing NAME:CODE. What is loaded and what the program file holds is the
        # same without them; the undefined entries are always listed, the load is judged
        # by them.
        if [ "$ORACLE_NO_LISTS" != "1" ]; then
            cmds+=("LIST-ENTRIES-DEFINED")
            for cn in "${un[@]}"; do cmds+=("LIST-BRF-CODE $cn,,,\"$cn:CODE\""); done
        fi
        for cmd in "${cmds[@]}"; do
            [ $ok -eq 1 ] || break
            send "$cmd";                              wait_prompt "Brl: " "$ORACLE_TIMEOUT" || ok=0
        done
        if [ $ok -eq 1 ]; then
            send "EXIT";                              wait_prompt "@" 60 || ok=0
        fi
        l1=$(logsize)
        slice "$l0" "$l1" > "$o/load.log"
        UNDEF="$(awk '/^Brl: LIST-ENTRIES-UNDEFINED/{on=1;next} /^Brl: /{on=0} on && NF' "$o/load.log")"
        if [ $ok -eq 0 ]; then
            S_LOAD[$i]="load: failed (the linker did not come back in time, see load.log)"
            back_to_sintran || LOST=1
        elif [ -n "$UNDEF" ]; then
            S_LOAD[$i]="load: failed (undefined entries: $(echo $UNDEF))"
        elif grep -a "Brl message" "$o/load.log" | grep -a -q -v "Redefinition. First applies"; then
            S_LOAD[$i]="load: failed (the linker reported an error, see load.log)"
        else
            # "Brl message: Redefinition. First applies NAME" is no failure: a library
            # unit defines a name an earlier unit has, and the linker keeps the first
            # (measured: the chat client's own build loads VTMARR behind VTMR, which gives
            # it for VTI4DDB, and the program file is written). The names go into
            # redefined.txt for the reader.
            grep -a "Redefinition. First applies" "$o/load.log" > "$o/redefined.txt" || rm -f "$o/redefined.txt"
            S_LOAD[$i]="load: ok"
        fi
    fi

    # -- run. Everything between the echo of the command and the next "@" prompt is the
    #    program's own output.
    if [ "${S_LOAD[$i]}" = "load: ok" ] && [ $LOST -eq 0 ] &&
       { [ "$ORACLE_NO_RUN" = "1" ] || [ "${U_NORUN[$i]}" = "1" ]; }; then
        # a program that waits for a terminal or for another program (the chat client and
        # server) is built and not started
        S_RUN[$i]="run: not started (ORACLE_NO_RUN or %norun)"
    elif [ "${S_LOAD[$i]}" = "load: ok" ] && [ $LOST -eq 0 ]; then
        if [ -n "${ND100_DEBUG_PORT:-}" ]; then
            # the client attaches now, after the boot and the load (BUGS.md P4); the program
            # starts when nd100x has the client's breakpoints
            # also to planc-run's standard error, a descriptor it hands down by number
            # (ND100_DEBUG_NOTICE_FD): this script's own output goes to planc-run's log, which
            # the client does not read
            echo "planc100-oracle: attach now: the debugger of nd100x listens on port $ND100_DEBUG_PORT" >&2
            case "${ND100_DEBUG_NOTICE_FD:-}" in
            [0-9]*) echo "planc100-oracle: attach now: the debugger of nd100x listens on port $ND100_DEBUG_PORT" >&"$ND100_DEBUG_NOTICE_FD" ;;
            esac
            w=0
            while ! grep -q "^nd100x: debug client configured" "$RUN/emulator.err" 2>/dev/null &&
                  alive && [ $w -lt $(( ${ND100_DEBUG_WAIT:-600} * 10 )) ]; do
                sleep 0.1; w=$((w+1))
            done
            grep -q "^nd100x: debug client configured" "$RUN/emulator.err" 2>/dev/null ||
                echo "planc100-oracle: no debug client set up in ${ND100_DEBUG_WAIT:-600} s; the program runs without one" >&2
        fi
        if [ -n "$ORACLE_TERMTYPE" ]; then
            # the terminal type the program's screen library reads its table record for
            send "SET-TERMINAL-TYPE,,$ORACLE_TERMTYPE"
            wait_prompt "@" "$ORACLE_TIMEOUT" || echo "planc100-oracle: no prompt after SET-TERMINAL-TYPE" >&2
        fi
        r0=$(logsize)
        if [ -n "${ORACLE_LIVE:-}" ]; then
            # planc-run --terminal: where the keys go and where the program's text starts
            printf '%s\n' "$FIFO" > "$ORACLE_LIVE/keys"
            printf '%s\n' "$LOG" > "$ORACLE_LIVE/log"
            printf '%s\n' "$r0" > "$ORACLE_LIVE/start.tmp" && mv -f "$ORACLE_LIVE/start.tmp" "$ORACLE_LIVE/start"
        fi
        send "$n"
        # the text typed at this program: its "%in=TEXT" field, else ORACLE_INPUT
        # each "|" ends a line: "0012.500|+1.25000E+01" is two lines, each typed after half a
        # second (an INPUT of a REAL leaves nothing of its line for the next INPUT: NINB)
        if [ -n "${U_INPUT[$i]}" ]; then
            IFS='|' read -r -a in_lines <<< "${U_INPUT[$i]}"
            for in_line in "${in_lines[@]}"; do sleep 0.5; printf '%s\r' "$in_line" >&3; done
        fi
        if wait_prompt "@" "$RUN_TIMEOUT"; then
            S_RUN[$i]="run: ok"
        else
            S_RUN[$i]="run: failed (no SINTRAN prompt after $ORACLE_TIMEOUT s, see run.log)"
            back_to_sintran || LOST=1
        fi
        r1=$(logsize)
        slice "$r0" "$r1" > "$o/run.log"
        if [ -n "${ORACLE_LIVE:-}" ]; then
            printf '%s\n' "$r1" > "$ORACLE_LIVE/end.tmp" && mv -f "$ORACLE_LIVE/end.tmp" "$ORACLE_LIVE/end"
        fi
    fi
    S_TIME[$i]=$(( SECONDS - tp ))
    i=$((i+1))
done

# ---- 4k. the kept machine: back to the known state, and it stays up ------------------------
# What a run leaves on the pack (measured 2026-11-23 with LIST-FILES before and after, in
# left-behind.txt): the objects copied in (NAME:BRF) and the program file the linker writes
# (NAME:PROG), nothing else for a program that makes no files of its own. Every file of the user
# that is not in baseline.txt is deleted, the list is taken again and must be baseline.txt;
# if it is not, the machine is stopped and the next run boots a new one.
KEPT_AFTER=""
if [ -n "$KEPT" ]; then
    if [ $LOST -eq 1 ] || ! alive; then
        KEPT_FAIL=1
    else
        KEPT_AFTER="$(kept_files)" || KEPT_FAIL=1
        extra="$(printf '%s\n' "$KEPT_AFTER" | grep -v '^$' | grep -v -x -F -f "$RUN/baseline.txt")"
        echo "run $(date +%s): ${extra:-nothing}" | tr '\n' ' ' >> "$RUN/left-behind.txt"; echo >> "$RUN/left-behind.txt"
        for f in $extra; do
            send "DELETE-FILE $f"; wait_prompt "@" 60 || KEPT_FAIL=1
        done
        now="$(kept_files)" || KEPT_FAIL=1
        [ "$now" = "$(cat "$RUN/baseline.txt")" ] || KEPT_FAIL=1
    fi
    PIDS_USED="$PID $EMU"
    SESSION_S=$(( SECONDS - T0 ))
fi

# ---- 4. leave SINTRAN, stop the emulator (by PID), take the files off the pack copy -------
if [ -z "$KEPT" ]; then
if alive && [ $LOST -eq 0 ]; then
    MARK=$(logsize); printf 'LOGOUT\r' >&3
    n=0
    while [ $n -lt 100 ]; do
        since_mark | grep -a -q -- "--EXIT--" && break
        sleep 0.1; n=$((n+1))
    done
fi
PIDS_USED="$PID $EMU"
stop_emulator
SESSION_S=$(( SECONDS - T0 ))

mkdir -p "$RUN/out"
"$NDTOOL" -x -o "$RUN/out" -F "$ND100_USER/*" "$IMG" < /dev/null > "$RUN/extract.log" 2>&1
fi

# on_machine OUT NAME TYPE: the file NAME:TYPE was made. Taken off the pack into OUT, or, on the
# kept machine, seen in the user's list after the run (its files are not taken off the pack)
on_machine() {
    if [ -n "$KEPT" ]; then
        printf '%s\n' "$KEPT_AFTER" | grep -q -E "^\([^:]*:$ND100_USER\)$2:$3\$"
    else
        [ -s "$1/$2.$3" ]
    fi
}
overall=0
i=0
for n in "${NAMES[@]}"; do
    o="${OUTS[$i]}"
    read -r -a un <<< "${U_NAMES[$i]}"
    for cn in "${un[@]}"; do            # every module of the program; only the first has a PROG
        for t in LIST BRF CODE PROG; do
            [ -f "$RUN/out/$cn.$t" ] && cp -f "$RUN/out/$cn.$t" "$o/$cn.$t"
        done
        # text files off the pack: drop CR and NUL padding
        for t in LIST CODE; do
            if [ -f "$o/$cn.$t" ]; then tr -d '\000\r' < "$o/$cn.$t" > "$o/$cn.$t.tmp" && mv "$o/$cn.$t.tmp" "$o/$cn.$t"; fi
        done
    done
    st=0
    {
        if [ "${KINDS[$i]}" = "brf" ]; then
            echo "object: given as a BRF file, PLANC-100 was not run"
        else
            echo "${S_COMPILE[$i]}"
        fi
        if [ "${S_COMPILE[$i]}" = "compile: ok" ] && ! on_machine "$o" "$n" BRF; then
            echo "compile: failed (no BRF on the pack)"; st=1
        fi
        [ "${S_COMPILE[$i]}" = "compile: ok" ] || st=1
        if [ -n "${S_LOAD[$i]}" ]; then
            if [ "${S_LOAD[$i]}" = "load: ok" ] && ! on_machine "$o" "$n" PROG; then
                echo "load: failed (no PROG on the pack)"; st=1
            else
                echo "${S_LOAD[$i]}"
                [ "${S_LOAD[$i]}" = "load: ok" ] || st=1
            fi
        fi
        if [ -n "${S_RUN[$i]}" ]; then
            # What the program printed: the run log without the echoed command line (first
            # line) and without the "@" prompt that ends it.
            if [ -f "$o/run.log" ]; then
                awk 'NR>1 { if (have) print prev; prev=$0; have=1 }
                     END  { if (have && prev != "@") print prev }' "$o/run.log" > "$o/output.txt"
            fi
            echo "${S_RUN[$i]}"
            case "${S_RUN[$i]}" in "run: ok"|"run: not started"*) ;; *) st=1 ;; esac
        elif [ $st -eq 0 ]; then
            st=1
        fi
        echo "time: ${S_TIME[$i]:-0} s for this source; boot and log in $BOOT_S s; whole session $SESSION_S s"
    } > "$o/summary.txt"
    echo "$st" > "$o/status"
    [ $st -eq 0 ] || overall=1
    i=$((i+1))
done

# the PIDs this run started, and proof that they are gone
gone="gone"
for p in $PIDS_USED; do kill -0 "$p" 2>/dev/null && gone="STILL RUNNING: $p"; done
if [ -n "$KEPT" ]; then
    # the kept machine stays up on purpose; stopped only when it is not in its known state
    if [ $KEPT_FAIL -eq 1 ]; then gone="stopped (not in its known state; the next run boots a new one)"
    else gone="kept running in $RUN (machine booted $([ $KEPT_UP -eq 1 ] && echo "by an earlier run" || echo "by this run"))"; fi
fi

if [ "$BATCH" -eq 1 ]; then
    echo "planc100-oracle: $NPROBE sources, boot and log in $BOOT_S s, whole session $SESSION_S s, emulator PIDs $PIDS_USED: $gone"
else
    cat "${OUTS[0]}/summary.txt"
    echo "emulator PIDs $PIDS_USED: $gone"
fi
exit "$overall"
