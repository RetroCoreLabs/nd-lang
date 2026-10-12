#!/bin/bash
# sweep.sh - every real object of tests/nd100-golden compiled with ours and compared as a loaded
# image (cmp.sh). Prints DIFF NAME for an object that differs, REFUSED NAME and why for a source
# plancc does not take, and the totals. About four seconds for a sweep of 300 objects in the
# round-ten build: run it after EVERY change of the ND-100 back end, the gate (e2e_nd100) once at
# the end. The environment is the one of cmp.sh (ND100_BUILD, ND100_WORK).
here="$(cd "$(dirname "$0")" && pwd)"
R="$(cd "$here/../../.." && pwd)"
same=0; diff=0; refused=0
for f in "$R"/tests/nd100-golden/*.BRF; do
  n=$(basename "$f" .BRF)
  out=$("$here/cmp.sh" "$n" < /dev/null 2>&1 | tail -1)
  case "$out" in
    SAME*) same=$((same+1));;
    DIFFERENT*) diff=$((diff+1)); echo "DIFF $n";;
    *) refused=$((refused+1)); echo "REFUSED $n: $("$here/cmp.sh" "$n" < /dev/null 2>&1 | head -1 | cut -c1-150)";;
  esac
done
echo "same=$same different=$diff refused=$refused"
