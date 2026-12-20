#!/usr/bin/env bash
# realnrf-check.sh - does the REAL ND Linker make the real domain from the NRF module WE write?
#
#   tools/oracle/realnrf-check.sh PLANC NDLINK [GROUP/NAME ...]        (WSL side)
#
# For each probe (a path under tests/oracle without the type, as in tests/bytes/MATCH):
#
#   planc NAME.PLNC -> one assembly text per module -> nd500-as -L -> NAME.o, NAME.2.o ...
#   ndlink --emit-nrf NAME.o NAME.2.o ... -> NAME.NRF (one file, the modules in order)
#   the real ND Linker B01 under nd500x LOADs NAME.NRF and CLOSEs   (tools/oracle/link-nrf.sh)
#   pack-domain.py packs that domain file, and the result is compared byte for byte with
#   tests/ndlink/whole/NAME.packed, the domain the real linker made from the real compiler's
#   own NRF.
#
# Only probes whose line in tests/ndlink/whole/LIST says "planc" are done here (the library
# is then the auto job's PLANC-LIB). Without probe names, the names in tests/ndlink/REALNRF
# are done. Output: one line per probe, "PASS" or "FAIL" with the reason, and at the end the
# count. Exit status: 0 all passed, 1 a probe failed, 77 something needed is missing.
# Environment: ND500X, VENDOR_ROOT and WORK as link-nrf.sh; ND500_AS (default nd500-as);
# KEEP=1 keeps the work folder.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
PLANC="${1:-}"; NDLINK="${2:-}"
[ -x "$PLANC" ] && [ -x "$NDLINK" ] || { echo "usage: realnrf-check.sh PLANC NDLINK [GROUP/NAME ...]" >&2; exit 2; }
shift 2
ND500X="${ND500X:-$HOME/repos/nd500x/build/bin/nd500x}"
VENDOR_ROOT="${VENDOR_ROOT:-${SINTRAN_ROOT:-$HOME/ND500USERS}}"
AS="${ND500_AS:-nd500-as}"
CR="$(printf '\r')"
if [ ! -x "$ND500X" ] || [ ! -f "$VENDOR_ROOT/SYSTEM/LINKER-B01.DOM" ] || ! command -v "$AS" > /dev/null \
   || ! command -v python3 > /dev/null; then
  echo "NOT RUN: needs nd500x (ND500X), the vendor SYSTEM folder (VENDOR_ROOT), nd500-as and python3"
  exit 77
fi
if [ $# -eq 0 ]; then
  set -- $(grep -v '^#' "$REPO/tests/ndlink/REALNRF" | tr -d "$CR" | awk 'NF { print $1 }')
fi
W="$(mktemp -d "${TMPDIR:-/tmp}/realnrf.XXXXXX")"
pass=0; fail=0
for P in "$@"; do
  N="$(basename "$P")"
  line="$(grep -v '^#' "$REPO/tests/ndlink/whole/LIST" | tr -d "$CR" | awk -v n="$N" '$1 == n { print $2 }')"
  if [ "$line" != planc ]; then
    echo "FAIL $P: not a 'planc' line of tests/ndlink/whole/LIST (got '$line')"; fail=$((fail + 1)); continue
  fi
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
  # The clock is pinned (ND500X_PIN_CLOCK=1): 11B GetBasicTime then gives 0, and the linker
  # writes the LINKLOCK (bytes 0 to 3) as 0, the value in the packed domains. With the clock
  # running, nd500x gives the time since the emulator started and the lock is another number
  # for every link, as under SINTRAN III (docs/measurements/realnrf-segments-2026-12-01.md).
  if ! ND500X_PIN_CLOCK=1 ND500X="$ND500X" VENDOR_ROOT="$VENDOR_ROOT" WORK="$W/work" \
       bash "$HERE/link-nrf.sh" "$D/$N.DOM" "$D/$N.NRF" < /dev/null > "$D/link.log" 2>&1; then
    echo "FAIL $P: the real linker made no domain ($D/$N.DOM.log)"; fail=$((fail + 1)); continue
  fi
  python3 "$HERE/pack-domain.py" "$D/$N.DOM" "$D/$N.packed"
  if cmp -s "$D/$N.packed" "$REPO/tests/ndlink/whole/$N.packed"; then
    echo "PASS $P"; pass=$((pass + 1)); rm -f "$D/$N.DOM"
  else
    echo "FAIL $P: the domain differs from tests/ndlink/whole/$N.packed ($D)"; fail=$((fail + 1))
  fi
done
echo "$pass probes: the real linker made the real domain from our NRF; $fail failed"
[ "${KEEP:-0}" = 1 ] || { [ "$fail" -eq 0 ] && rm -rf "$W"; }
[ "$fail" -eq 0 ]
