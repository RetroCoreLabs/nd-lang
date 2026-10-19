#!/usr/bin/env bash
# pack-order-case.sh - make DOMAIN.packed of tests/ndlink/order with the REAL ND Linker B01.
#
#   tools/oracle/pack-order-case.sh DOMAIN [DOMAIN...]      (WSL side, stdin from /dev/null)
#
# For each DOMAIN the line "DOMAIN LIBRARY OBJECT..." of tests/ndlink/order/LIST is read and
# the same link is typed to the real linker under nd500x, the way docs/ndlink/measurements.md
# section 1 says:  LINKER-B01, OPEN-DOMAIN, LOAD OBJECT for every object in the order
# written, then, if LIBRARY is a word of its own (not none, planc, mon+planc), SPECIAL-LOAD
# LIBRARY LIBRARY, then CLOSE YES,NO and EXIT. The objects and the library are the files
# OBJECT.NRF and LIBRARY.NRF of the order folder; they are copied into a private user
# directory. The domain file the linker wrote is packed by pack-domain.py into
# tests/ndlink/order/DOMAIN.packed.
#
# A line whose LIBRARY is planc or mon+planc is not made here (it needs the real
# PLANC-LIB; use the oracle). Environment: ND500X (default ~/repos/nd500x/build/bin/nd500x),
# VENDOR_ROOT (default ~/ND500USERS, only its SYSTEM folder is read), WORK (default
# ~/npc-order-work). The emulator runs under timeout(1) and ends by itself; the private
# folders are removed at the end.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
ORDER="$REPO/tests/ndlink/order"
ND500X="${ND500X:-$HOME/repos/nd500x/build/bin/nd500x}"
VENDOR_ROOT="${VENDOR_ROOT:-$HOME/ND500USERS}"
WORK="${WORK:-$HOME/npc-order-work}"
[ $# -ge 1 ] || { echo "usage: pack-order-case.sh DOMAIN [DOMAIN...]" >&2; exit 2; }
[ -x "$ND500X" ] || { echo "no $ND500X (set ND500X)" >&2; exit 2; }
mkdir -p "$WORK"
status=0
DOMAINS=("$@")
for D in "${DOMAINS[@]}"; do
  line="$(grep -v '^#' "$ORDER/LIST" | awk -v d="$D" '$1 == d { print; exit }')"
  [ -n "$line" ] || { echo "$D: no line in LIST" >&2; status=1; continue; }
  set -- $line
  shift                      # DOMAIN
  LIB="$1"; shift            # LIBRARY
  case "$LIB" in none|planc|mon+planc) LIBFILE="" ;; *) LIBFILE="$LIB" ;; esac
  R="$WORK/root-$D"
  rm -rf "$R"; mkdir -p "$R/GUEST"
  ln -s "$VENDOR_ROOT/SYSTEM" "$R/SYSTEM"
  {
    printf 'LINKER-B01\nOPEN-DOMAIN "%s"\n' "$D"
    for o in "$@"; do
      cp "$ORDER/$o.NRF" "$R/GUEST/$o.NRF" || exit 2
      printf 'LOAD %s\n' "$o"
    done
    if [ -n "$LIBFILE" ]; then
      cp "$ORDER/$LIBFILE.NRF" "$R/GUEST/$LIBFILE.NRF" || exit 2
      printf 'SPECIAL-LOAD %s LIBRARY\n' "$LIBFILE"
    fi
    printf 'CLOSE YES,NO\nEXIT\n'
  } > "$WORK/in.$D"
  timeout 180 "$ND500X" --monitor --user GUEST --sintran-root "$R" < "$WORK/in.$D" > "$WORK/out.$D" 2>&1
  if [ -s "$R/GUEST/$D.DOM" ]; then
    python3 "$HERE/pack-domain.py" "$R/GUEST/$D.DOM" "$ORDER/$D.packed" && echo "$D: packed"
  else
    echo "$D: the real linker wrote no domain (see $WORK/out.$D)" >&2; status=1
  fi
  rm -rf "$R" "$WORK/in.$D"
done
exit $status
