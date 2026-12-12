#!/usr/bin/env bash
# compare-files.sh - the files a monitor-call probe made, against the ones it made under
# SINTRAN III (sintranx src/docs/plan-moncall-tests.md section 4.2: every file the probe made, byte for byte).
#
#   compare-files.sh GOLD_FILES_DIR MADE_DIR NAME
#
# GOLD_FILES_DIR is tests/moncall/golden/<cpu>/NAME.files (made by save-goldens.sh with ndtool;
# no such folder: the probe made no file on SINTRAN III). MADE_DIR holds the files the probe made
# on the lane checked (NAME-<something>, copied there by the runner; may be missing or empty).
# The same names, and each file equal byte for byte. Prints what differs; exit 0 equal, 1 not.
set -u
[ $# -eq 3 ] || { echo "usage: compare-files.sh GOLD_FILES_DIR MADE_DIR NAME" >&2; exit 2; }
GOLDF="$1"; MADE="$2"; NAME="$3"
# A side file NAME.TYPE.xat (.xat.bad, .xat.tmp) is not a SINTRAN file: ndmonlib keeps the access
# word and the parity flag of a file there (ndmonlib mon_xat.h), so it is not in the list.
list() { [ -d "$1" ] && (cd "$1" && ls -1A | grep -v -i -E '\.xat(\.bad|\.tmp)?$') || true; }
want="$(list "$GOLDF")"
got="$(list "$MADE")"
if [ "$want" != "$got" ]; then
    echo "FAIL $NAME: the files made differ from SINTRAN III's"
    echo "  SINTRAN III: ${want:-(none)}" | tr '\n' ' '; echo
    echo "  this lane:   ${got:-(none)}" | tr '\n' ' '; echo
    exit 1
fi
rc=0
for f in $want; do
    if ! cmp -s "$GOLDF/$f" "$MADE/$f"; then
        echo "FAIL $NAME: file $f differs from SINTRAN III's ($(wc -c < "$GOLDF/$f") and $(wc -c < "$MADE/$f") bytes)"
        rc=1
    fi
done
exit $rc
