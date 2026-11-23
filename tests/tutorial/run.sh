#!/usr/bin/env bash
# run.sh - run tutorial programs through the real PLANC-500 G tool chain.
#
#   tests/tutorial/run.sh                 every program in MANIFEST
#   tests/tutorial/run.sh ch05/T0501 ...  the programs named
#
# Run on the side where nd500x and the SINTRAN root are. For each program
# tools/oracle/run-probes.sh writes NAME.diag (the real compiler's messages) and, when the
# program compiled without any message, linked and ran, NAME.out (what it printed) beside
# the source. Then run fill-chapters.py to put the files into the chapters.
#
# A MANIFEST line is the program and, after it, any of:
#   input=TEXT       TEXT is fed to the program as one line from the terminal
#   needs=moncalls   the program uses MONITOR_CALL. It is run with the SINTRAN root named by
#                    the environment variable TUTORIAL_MON_ROOT: a copy of the root that has
#                    the two files of the Monitor Call Package and a linker job that loads
#                    them (docs/measurements/backend-2026-10-11.md 1.19). Without the
#                    variable the program is not run, and this script says so.
#
# A program that compiled without a message and still has no .out did not link. For such a
# program the linker's lines about undefined names are kept as NAME.link.
#
# Include files: every *.SYMB beside the tutorial programs is copied to the user directory
# of the SINTRAN root first, with CR LF line ends, because $INCLUDE reads them from there.
#
# A program whose only messages are WARNINGs is linked and run too (ORACLE_LINK_WARNINGS=1,
# tools/oracle/planc500-oracle.sh): PLANC-500 G still writes the object, so the program has a
# real NAME.out beside its NAME.diag.
set -u
export ORACLE_LINK_WARNINGS=1
cd "$(dirname "$0")/../.."
root="${SINTRAN_ROOT:-$HOME/ND500USERS}"
user="${SINTRAN_USER:-GUEST}"
if [ $# -eq 0 ]; then
    set -- $(awk '!/^#/ && NF {print $1}' tests/tutorial/MANIFEST)
fi
field() {   # field PROGRAM KEY -> the text after KEY= on the program's MANIFEST line
    awk -v p="$1" -v k="$2=" '$1 == p { for (i = 2; i <= NF; i++)
        if (index($i, k) == 1) print substr($i, length(k) + 1) }' tests/tutorial/MANIFEST
}
put_includes() {    # put_includes ROOT
    for inc in tests/tutorial/ch*/*.SYMB; do
        [ -f "$inc" ] || continue
        tr -d '\015' < "$inc" | sed 's/$/\r/' > "$1/$user/$(basename "$inc")"
    done
}
keep_link_message() {   # keep_link_message PROGRAM
    local name link
    name="$(basename "$1")"
    link="oracle-out/$name/link.log"
    rm -f "tests/tutorial/$1.link"
    [ -f "tests/tutorial/$1.out" ] && return
    grep -q ' 0 DIAGNOSTICS' "tests/tutorial/$1.diag" 2>/dev/null || return
    grep -a -q 'Undefined entries' "$link" 2>/dev/null || return
    tr -d '\015' < "$link" |
        grep -a -E 'undefined entries on current domain|^Undefined entries:|/pppp[.]' |
        sed 's/ *$//' > "tests/tutorial/$1.link"
    echo "== $name did not link:"
    cat "tests/tutorial/$1.link"
}
put_includes "$root"
notrun=0
for p in "$@"; do
    input="$(field "$p" input)"
    needs="$(field "$p" needs)"
    if [ "$needs" = moncalls ]; then
        if [ -z "${TUTORIAL_MON_ROOT:-}" ]; then
            echo "== $(basename "$p") NOT RUN: needs the Monitor Call Package (set TUTORIAL_MON_ROOT)"
            notrun=$((notrun + 1))
            continue
        fi
        put_includes "$TUTORIAL_MON_ROOT"
        SINTRAN_ROOT="$TUTORIAL_MON_ROOT" ORACLE_INPUT="$input" \
            ORACLE_TIMEOUT="${ORACLE_TIMEOUT:-60}" \
            tools/oracle/run-probes.sh "tests/tutorial/$p.PLNC" < /dev/null
    else
        ORACLE_INPUT="$input" ORACLE_TIMEOUT="${ORACLE_TIMEOUT:-60}" \
            tools/oracle/run-probes.sh "tests/tutorial/$p.PLNC" < /dev/null
    fi
    keep_link_message "$p"
done
[ "$notrun" -eq 0 ] || echo "$notrun program(s) not run"
