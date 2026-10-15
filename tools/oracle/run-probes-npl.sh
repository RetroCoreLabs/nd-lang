#!/usr/bin/env bash
# run-probes-npl.sh - run NPL probe sources through the real NPL compiler and keep what it
# said next to each probe (the NPL twin of run-probes100.sh).
#
#   tools/oracle/run-probes-npl.sh tests/npl/probes/*.npl
#
# All probes share ONE boot (npl-oracle.sh --batch). For every NAME.npl three files are written
# beside it:
#   NAME.mac   the MAC text the real compiler wrote (the golden file our compiler must equal)
#   NAME.diag  the compiler's console messages after the @DEV line, up to and including the
#              line "n ERRORS DETECTED" (empty when the compile did not finish)
#   NAME.list  the listing file the real compiler wrote (the second file of @DEV), CR taken out
# The full result of each probe stays under oracle-out/npl/NAME/ (ORACLE_NPL_OUT to change).
#
# Exit status: 0 when the session worked (whatever the probes said), 2 when it did not.
set -u
here="$(cd "$(dirname "$0")" && pwd)"
out="${ORACLE_NPL_OUT:-oracle-out/npl}"
[ $# -ge 1 ] || { echo "usage: run-probes-npl.sh FILE.npl..." >&2; exit 2; }
mkdir -p "$out" || exit 2
"$here/npl-oracle.sh" --batch "$out" "$@" > "$out.batch.log" 2>&1
rc=$?
if [ $rc -eq 2 ]; then cat "$out.batch.log" >&2; rm -f "$out.batch.log"; exit 2; fi
for src in "$@"; do
    base="$(basename "$src")"; name="${base%.*}"; dir="$(dirname "$src")"
    sname="$(echo "$name" | tr '[:lower:]' '[:upper:]' | tr -c 'A-Z0-9-\n' '-')"
    o="$out/$sname"
    prc="$(cat "$o/status" 2>/dev/null || echo 1)"
    if [ "${ORACLE_MAC:-0}" = "2" ]; then
        # the object check (tools/npl/object-check.sh): the source was a MAC text, the result is its BRF; the
        # golden .mac and .diag next to the source are not touched
        echo "== $name rc=$prc"
        continue
    fi
    if [ -f "$o/$sname.MAC" ]; then cp "$o/$sname.MAC" "$dir/$name.mac"; else : > "$dir/$name.mac"; fi
    if [ -f "$o/$sname.LIST" ]; then tr -d '\r' < "$o/$sname.LIST" > "$dir/$name.list"; fi
    # console text: drop the echoed @DEV line (first line), keep to the ERRORS DETECTED line
    sed -n '2,$p' "$o/compile.log" 2>/dev/null | sed '/ERRORS DETECTED/q' > "$dir/$name.diag"
    echo "== $name rc=$prc"
done
cat "$out.batch.log"; rm -f "$out.batch.log"
exit 0
