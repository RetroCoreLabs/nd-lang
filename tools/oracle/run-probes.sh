#!/usr/bin/env bash
# run-probes.sh - run a set of probe programs through the real PLANC-500 G tool chain and
# keep what it said next to each probe.
#
#   tools/oracle/run-probes.sh tests/oracle/lex/LEX4*.PLNC
#
# For every NAME.PLNC given, planc500-oracle.sh is run and two files are written beside it:
#   NAME.diag   the compiler's messages, up to and including the summary line (no summary
#               line means the compiler never finished - see docs/measurements/). Lines the
#               emulator prints into the same log (MMU traps and the like) are left out.
#   NAME.out    what the program printed, only when it compiled, linked and ran
# and a short report is printed. These two files are the golden files the unit tests read.
# With ORACLE_FIRST set (planc500-oracle.sh: a file compiled first, in the same start of the
# compiler) the messages are those of the second COMPILE, the probe's.
set -u
here="$(cd "$(dirname "$0")" && pwd)"
for src in "$@"; do
    name="$(basename "$src" .PLNC)"
    dir="$(dirname "$src")"
    out="oracle-out/$name"
    "$here/planc500-oracle.sh" "$src" "$out" >/dev/null 2>&1
    rc=$?
    # A source of 100 lines or more: the compiler prints "LINE:    100" (and on) with no line
    # end, so a message that follows stands on the same line behind it (pre/QP14). The counts
    # are taken off a message line (a summary line keeps them, as the stored goldens have it).
    tr -d '\r' < "$out/compile.log" \
        | sed -E 's/^(LINE: +[0-9]+)+( +[0-9]+( +[(][0-9]+[)])?(\/[^ ]+)? +[*][*][*] )/\2/' \
        | awk -v skip="$([ -n "${ORACLE_FIRST:-}" ] && echo 1 || echo 0)" \
              '/^\*COMPILE /{n++; on=(n>skip); next} /^\*EXIT/{on=0} on && NF' \
        | grep -a -E '^ +[0-9]+( +[(][0-9]+[)])?(/[^ ]+)? +[*][*][*] |LINES COMPILED' \
        | awk '{print} /LINES COMPILED/{exit}' > "$dir/$name.diag"
    rm -f "$dir/$name.out"
    if [ $rc -eq 0 ] && [ -f "$out/output.txt" ]; then
        tr -d '\r' < "$out/output.txt" > "$dir/$name.out"
    fi
    echo "== $name rc=$rc"
    cat "$dir/$name.diag"
    if [ -f "$dir/$name.out" ]; then echo "-- out:"; cat "$dir/$name.out"; echo; fi
done
