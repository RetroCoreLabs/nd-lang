#!/usr/bin/env bash
# link-nrf.sh - link NRF files with the REAL ND Linker B01 under nd500x and keep the domain.
#
#   tools/oracle/link-nrf.sh OUT.DOM FILE.NRF [FILE.NRF ...]      (WSL side, stdin from /dev/null)
#   LINK_LIBS=mon+planc tools/oracle/link-nrf.sh OUT.DOM FILE.NRF ...
#
# The files are LOADed in the order written, then the domain is CLOSEd; CLOSE runs the
# language job LINKER-AUTO-PLNC:JOB, which SPECIAL-LOADs the real PLANC-LIB (the same three
# steps as planc500-oracle.sh stage 3). Use it for the NRF files that `ndlink --emit-nrf`
# wrote from OUR objects, to see the domain the real linker makes of them
# (docs/measurements/emit-nrf-2026-10-20.md).
#
# LINK_LIBS names the libraries as tests/ndlink/whole/LIST does: "planc" (the default) is the
# job of SYSTEM, PLANC-LIB alone; "mon+planc" puts the job of the oracle's user folder into the
# user folder (tools/image/files/LINKER-AUTO-PLNC.JOB), which the linker reads before the one in
# SYSTEM: SPECIAL-LOAD (SYSTEM)MON-CALL-LIB-A00, then PLANC-LIB - the link planc500-oracle.sh
# makes, needed by every object that calls MONITOR_CALL (#MON_P).
#
# Environment: ND500X (default ~/repos/nd500x/build/bin/nd500x), VENDOR_ROOT (default
# ~/ND500USERS; only its SYSTEM folder is read), WORK (default ~/npc-linknrf-work),
# ORACLE_TIMEOUT (seconds, default 120). A private user folder is made under WORK and removed
# at the end, so nothing is left in the vendor root. The linker's console text is kept next to
# the domain as OUT.DOM.log.
set -u
ND500X="${ND500X:-$HOME/repos/nd500x/build/bin/nd500x}"
VENDOR_ROOT="${VENDOR_ROOT:-${SINTRAN_ROOT:-$HOME/ND500USERS}}"
WORK="${WORK:-$HOME/npc-linknrf-work}"
ORACLE_TIMEOUT="${ORACLE_TIMEOUT:-120}"
LINK_LIBS="${LINK_LIBS:-planc}"
case "$LINK_LIBS" in planc|mon+planc) ;; *) echo "LINK_LIBS is planc or mon+planc, not $LINK_LIBS" >&2; exit 2 ;; esac
[ $# -ge 2 ] || { echo "usage: link-nrf.sh OUT.DOM FILE.NRF [FILE.NRF ...]" >&2; exit 2; }
[ -x "$ND500X" ] || { echo "no $ND500X (set ND500X)" >&2; exit 2; }
[ -f "$VENDOR_ROOT/SYSTEM/LINKER-B01.DOM" ] || { echo "no LINKER-B01.DOM under $VENDOR_ROOT/SYSTEM" >&2; exit 2; }
OUT="$1"; shift
OUTABS="$(cd "$(dirname "$OUT")" && pwd)/$(basename "$OUT")"
# the domain name inside the linker: the file name without type, upper case, at most 16
NAME="$(basename "$OUT")"; NAME="${NAME%.*}"; NAME="$(echo "$NAME" | tr '[:lower:]' '[:upper:]')"
R="$WORK/root-$NAME-$$"
rm -rf "$R"; mkdir -p "$R/GUEST"
ln -s "$VENDOR_ROOT/SYSTEM" "$R/SYSTEM"
# The user file of the root: the linker calls 143B ExecutionInfo, and ndmonlib takes the
# directory and user index from USERS.JSON and stops the call for a user the file does
# not name (ndmonlib include/ndmon/mon_config.h, docs/users-json.md); 221B and CREATE-FILE with a
# page count charge the user's quota and stop by name without one (ndmonlib BUGS.md M23).
# tools/sintran-users.json holds the indexes and pages of every user, GUEST included.
cp "$(dirname "$0")/../sintran-users.json" "$R/USERS.JSON" || exit 2
# The logical-device start values (terminal type 93, owner decision 2026-12-12): with no
# DEVICES.JSON MON 16B answers 0 and LINKER-B01 reads LINKER:INIT again and again at its end.
cp "$(dirname "$0")/../sintran-devices.json" "$R/DEVICES.JSON" || exit 2
if [ "$LINK_LIBS" = mon+planc ]; then
  # SINTRAN text has CR LF line ends (planc500-oracle.sh: with LF alone the linker loads nothing)
  tr -d "\r" < "$(dirname "$0")/../image/files/LINKER-AUTO-PLNC.JOB" | sed "s/$/\r/" \
    > "$R/GUEST/LINKER-AUTO-PLNC.JOB" || exit 2
fi
cmds="$(printf 'LINKER-B01\nOPEN-DOMAIN "%s"\n' "$NAME")"
for f in "$@"; do
  b="$(basename "$f")"; b="${b%.*}"; b="$(echo "$b" | tr '[:lower:]' '[:upper:]')"
  cp "$f" "$R/GUEST/$b.NRF" || exit 2
  cmds="$cmds
LOAD $b"
done
cmds="$cmds
CLOSE
EXIT
EXIT"
printf '%s\n' "$cmds" | timeout "$ORACLE_TIMEOUT" "$ND500X" --monitor --user GUEST --sintran-root "$R" 2> "$OUTABS.log.err" \
  | sed -e 's/\x1b\[[0-9;]*[A-Za-z]//g' -e 's/\r//g' > "$OUTABS.log"
status=1
if [ -s "$R/GUEST/$NAME.DOM" ]; then
  cp "$R/GUEST/$NAME.DOM" "$OUTABS"; status=0
else
  echo "link-nrf: the real linker made no $NAME.DOM (see $OUTABS.log)" >&2
fi
rm -rf "$R"
exit $status
