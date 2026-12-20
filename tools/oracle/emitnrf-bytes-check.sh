#!/usr/bin/env bash
# emitnrf-bytes-check.sh - is the NRF that `ndlink --emit-nrf` writes the real compiler's NRF?
#
#   tools/oracle/emitnrf-bytes-check.sh PLANC NDLINK [GROUP/NAME ...]        (WSL side)
#
# For each probe (a path under tests/oracle without the type, as in tests/bytes/MATCH):
#
#   planc NAME.PLNC -> one assembly text per module -> nd500-as -L -> NAME.o, NAME.2.o ...
#   ndlink --emit-nrf NAME.o NAME.2.o ... -> NAME.NRF (one file, the modules in order)
#
# and NAME.NRF is compared byte for byte with tests/bytes/golden/NAME.NRF, the very file
# PLANC-500 G wrote. No emulator is needed. Only probes whose line in tests/ndlink/whole/LIST
# says "planc" are done. Without probe names, the names in tests/ndlink/REALNRF are done.
# Output: one line per probe that differs, and at the end the count. A probe that differs
# stays in the output; there is no list of tolerated probes (docs/measurements/emit-nrf-2026-10-20.md).
# Exit status: 0 all equal, 1 a probe differs, 77 something needed is missing.
# Environment: ND500_AS (default nd500-as); KEEP=1 keeps the work folder.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
PLANC="${1:-}"; NDLINK="${2:-}"
[ -x "$PLANC" ] && [ -x "$NDLINK" ] || { echo "usage: emitnrf-bytes-check.sh PLANC NDLINK [GROUP/NAME ...]" >&2; exit 2; }
shift 2
AS="${ND500_AS:-nd500-as}"
CR="$(printf '\r')"
if ! command -v "$AS" > /dev/null; then
  echo "NOT RUN: needs nd500-as (ND500_AS)"
  exit 77
fi
if [ $# -eq 0 ]; then
  set -- $(grep -v '^#' "$REPO/tests/ndlink/REALNRF" | tr -d "$CR" | awk 'NF { print $1 }')
fi
W="$(mktemp -d "${TMPDIR:-/tmp}/emitnrf.XXXXXX")"
same=0; fail=0
for P in "$@"; do
  N="$(basename "$P")"
  D="$W/$N"; mkdir -p "$D"
  if ! "$PLANC" -I "$REPO/tests/oracle/$(dirname "$P")" -I "$REPO/tests/corpus/include" \
         "$REPO/tests/oracle/$P.PLNC" -o "$D/$N.s" > "$D/planc.log" 2>&1; then
    echo "FAIL $P: planc failed ($D)"; fail=$((fail + 1)); continue
  fi
  # One text per module (src/planc/be-nd500/objpath.h: N.s, N.2.s, N.3.s ...), one object
  # each; ndlink --emit-nrf writes the modules of all of them, in that order, into ONE NRF
  # file, as PLANC-500 G writes one file with its modules one after the other.
  objs=(); k=1; bad=""
  while :; do
    if [ "$k" -eq 1 ]; then t="$D/$N"; else t="$D/$N.$k"; fi
    [ -f "$t.s" ] || break
    if ! "$AS" -L -o "$t.o" "$t.s" > "$D/as.log" 2>&1; then bad="nd500-as failed on $t.s"; break; fi
    objs+=("$t.o"); k=$((k + 1))
  done
  if [ -n "$bad" ] || [ "${#objs[@]}" -eq 0 ]; then
    echo "FAIL $P: ${bad:-planc wrote no text} ($D)"; fail=$((fail + 1)); continue
  fi
  if ! "$NDLINK" --emit-nrf -o "$D/$N.NRF" "${objs[@]}" > "$D/emit.log" 2>&1; then
    echo "FAIL $P: --emit-nrf: $(cat "$D/emit.log")"; fail=$((fail + 1)); continue
  fi
  if cmp -s "$D/$N.NRF" "$REPO/tests/bytes/golden/$N.NRF"; then
    same=$((same + 1))
  else
    echo "FAIL $P: differs from tests/bytes/golden/$N.NRF ($D)"; fail=$((fail + 1))
  fi
done
echo "$same probes: our NRF is the real compiler's NRF, byte for byte; $fail differ"
[ "${KEEP:-0}" = 1 ] || { [ "$fail" -eq 0 ] && rm -rf "$W"; }
[ "$fail" -eq 0 ]
