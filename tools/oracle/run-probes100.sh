#!/usr/bin/env bash
# run-probes100.sh - run a set of probe programs through the real PLANC-100 tool chain and
# keep what it said next to each probe. The ND-100 twin of run-probes.sh.
#
#   tools/oracle/run-probes100.sh tests/oracle100/*.PLNC
#
# All the probes given share ONE boot of SINTRAN (planc100-oracle.sh --batch): a boot costs
# about ten seconds, a probe two to six. For every NAME.PLNC two files are written beside it:
#   NAME.diag   the compiler's messages, up to and including the summary line (no summary
#               line means the compiler never finished)
#   NAME.out    what the program printed, only when it compiled, loaded and ran
# and a short report is printed. The full results of each probe (listing, BRF, generated code,
# PROG, logs) stay under oracle-out/nd100/NAME/ (set ORACLE100_OUT for another place).
#
# THE SHELL LANE (the default; ORACLE_SHELL=0 for SINTRAN only): the probes run in nd100x shell mode, no SINTRAN boot
# (planc100-oracle.sh, docs/measurements/shell-mode-oracle-2026-12-11.md); a probe that stops on
# anything but MON 0B, does not come back or is on shell-not-trusted.txt falls back to ONE SINTRAN
# boot at the end, and is listed in oracle-out/nd100/shell-fallback.tsv. The .diag and .out files
# are written the same way from either lane; for an item on shell-not-trusted.txt they are
# SINTRAN's result (planc100-oracle.sh writes the SINTRAN lane's files over the shell's).
#
# Exit status: 0 when the session itself worked (whatever the probes said), 2 when it did not
# (no boot, no log in) - then no golden file is touched.
set -u
here="$(cd "$(dirname "$0")" && pwd)"
out="${ORACLE100_OUT:-oracle-out/nd100}"
[ $# -ge 1 ] || { echo "usage: run-probes100.sh FILE.PLNC..." >&2; exit 2; }
mkdir -p "$out" || exit 2
rm -f "$out/shell-fallback.tsv"     # the list of this run only

"$here/planc100-oracle.sh" --batch "$out" "$@" > "$out.batch.log" 2>&1
rc=$?
if [ $rc -eq 2 ]; then
    cat "$out.batch.log" >&2
    rm -f "$out.batch.log"
    exit 2
fi

for src in "$@"; do
    src="${src%%%*}"            # "%LIB1,LIB2": the libraries of this program, no part of the name
    src="${src%%+*}"            # a program of several modules: named by its first file
    base="$(basename "$src")"
    name="${base%.*}"
    dir="$(dirname "$src")"
    sname="$(echo "$name" | tr '[:lower:]' '[:upper:]' | tr -c 'A-Z0-9-\n' '-')"
    o="$out/$sname"
    prc="$(cat "$o/status" 2>/dev/null || echo 1)"
    if [ -f "$o/diagnostics.txt" ]; then
        grep -a -E "^ +[0-9]+( +[(][0-9]+[)])?(/[^ ]+)? +[*][*][*] |LINES COMPILED" "$o/diagnostics.txt" > "$dir/$name.diag"
    else
        : > "$dir/$name.diag"
    fi
    rm -f "$dir/$name.out"
    if [ "$prc" = "0" ] && [ -f "$o/output.txt" ]; then
        cp "$o/output.txt" "$dir/$name.out"
    fi
    echo "== $name rc=$prc"
    grep -v '^time:' "$o/summary.txt" 2>/dev/null | grep -v '^compile: ok$' | grep -v '^load: ok$' | grep -v '^run: ok$' | grep -v '^lane: shell$' | sed 's/^/   /'
    cat "$dir/$name.diag"
    if [ -f "$dir/$name.out" ]; then echo "-- out:"; cat "$dir/$name.out"; echo; fi
done
cat "$out.batch.log"
rm -f "$out.batch.log"
[ -s "$out/shell-fallback.tsv" ] && echo "shell lane: the fallbacks to SINTRAN are listed in $out/shell-fallback.tsv"
exit 0
