#!/usr/bin/env bash
# run500.sh - run one domain under nd500x --monitor with ndmonlib's monitor-call log on
# (ND500X_MONLOG=1), so every monitor call the program makes is written to stderr.
#
#   tools/chat/run500.sh SINTRAN-ROOT USER DOMAIN OUTDIR [SECONDS] [none|keys]   (WSL side)
#
# The domain DOMAIN.DOM must be in SINTRAN-ROOT/USER. "none" types only the domain name and
# waits; "keys" also types HELLO, ESC and EXIT a few seconds apart (a first look at the chat
# client). Writes OUTDIR/DOMAIN.MODE.out (console) and OUTDIR/DOMAIN.MODE.err (the call log).
# Stopped after SECONDS (default 30) by timeout. ND500X: the emulator (default
# ~/repos/nd500x/build/bin/nd500x).
set -u
ND500X="${ND500X:-$HOME/repos/nd500x/build/bin/nd500x}"
[ $# -ge 4 ] || { echo "usage: run500.sh SINTRAN-ROOT USER DOMAIN OUTDIR [SECONDS] [none|keys]" >&2; exit 2; }
ROOT=$1; USR=$2; DOM=$3; OUT=$4; SECS=${5:-30}; MODE=${6:-none}
[ -x "$ND500X" ] || { echo "no $ND500X (set ND500X)" >&2; exit 2; }
mkdir -p "$OUT"
feed() {
  printf '%s\n' "$DOM"
  case "$MODE" in
  keys)
    sleep 6; printf 'HELLO\r'
    sleep 3; printf '\033'
    sleep 3; printf 'EXIT\n' ;;
  *)
    sleep $((SECS - 3)) ;;
  esac
}
feed | ND500X_MONLOG=1 timeout "$SECS" "$ND500X" --monitor --user "$USR" --sintran-root "$ROOT" \
   > "$OUT/$DOM.$MODE.out" 2> "$OUT/$DOM.$MODE.err"
echo "exit ${PIPESTATUS[1]}"
wc -c "$OUT/$DOM.$MODE.out" "$OUT/$DOM.$MODE.err"
