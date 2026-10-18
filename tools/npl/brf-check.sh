#!/usr/bin/env bash
# brf-check.sh - the BRF output of mac (-B) against the BRF the real MAC made (phase 7 of docs/plan-npl-mac-editor.md).
#
#   tools/npl/brf-check.sh MAC [PROBE-DIR] [name-filter]
#
# For every NAME.brf in PROBE-DIR (default tests/npl/probes; the object the real MAC wrote for NAME.mac on the oracle lane,
# tools/npl/object-check.sh) the program MAC assembles NAME.mac with -B and the two files must be equal byte for byte.
# Prints one line for each name that differs and the count. Needs no oracle: the real objects are the golden files.
mac="$1"
dir="${2:-$(cd "$(dirname "$0")/../.." && pwd)/tests/npl/probes}"
filt="${3:-}"
[ -n "$mac" ] || { echo "usage: brf-check.sh MAC [PROBE-DIR] [name-filter]" >&2; exit 2; }
tmp="${TMPDIR:-/tmp}/brf-check.$$.brf"
pass=0; fail=0; failed=""
for f in "$dir"/*${filt}*.brf; do
    n="$(basename "$f" .brf)"
    [ -f "$dir/$n.mac" ] || continue
    rm -f "$tmp"
    "$mac" -B "$tmp" "$dir/$n.mac" > /dev/null 2>&1 < /dev/null
    if cmp -s "$tmp" "$f"; then pass=$((pass+1)); else fail=$((fail+1)); failed="$failed $n"; fi
done
rm -f "$tmp"
echo "BRF equal $pass, different $fail"
for n in $failed; do echo "  $n"; done
[ "$fail" -eq 0 ]
