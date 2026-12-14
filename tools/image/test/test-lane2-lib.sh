#!/usr/bin/env bash
# test-lane2-lib.sh WORK-DIR - the transcript of a lane-2 run (lane2-lib.sh "ses", "keep") holds the
# text a machine printed AFTER a keep and before the next typing. The case is the lane C run N6b of
# 2026-12-14 (lane2-commands.sh): "ND NC-A06" was typed, keep came after 2 quiet seconds, the
# banner "Norsk Data C - Version: A06" and the prompt "NC: " came during the SLEEP that followed,
# and the next KEYS moved the mark past them: they were in session.log only.
# The machine is fake-sintran.sh (a fixed console dialogue, no emulator). Exit 0 passed, 1 failed.
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
W="${1:?usage: test-lane2-lib.sh WORK-DIR}"
mkdir -p "$W" || exit 1
W="$(cd "$W" && pwd)"
case "$W" in */lane2_lib_test*|*/lane2-lib-test*) ;; *) echo "refusing work dir $W" >&2; exit 1 ;; esac
rm -rf -- "$W/run" "$W/stub"
mkdir -p "$W/run" "$W/stub"
cp "$HERE/fake-sintran.sh" "$W/stub/fake-sintran"; chmod +x "$W/stub/fake-sintran"
: > "$W/run/machine.ini"
export ND100X="$W/stub/fake-sintran"
OUT="$W/run"; T="$OUT/transcript.txt"; SES="$HERE/../nd-session.sh"; U=SYSTEM
die() { echo "test-lane2-lib: $*" >&2; ses stop "$OUT" > /dev/null; exit 1; }
# shellcheck source=../lane2-lib.sh
. "$HERE/../lane2-lib.sh"
: > "$T"
ses start "$OUT" 120 >> "$T" || die "the fake machine did not start"
ses expect "$OUT" "RUNNING" 10 || die "no RUNNING"
ses keys "$OUT" '\033'; ses expect "$OUT" "ENTER" 10 || die "no ENTER"
ses keys "$OUT" 'SYSTEM\r\r'; ses wait "$OUT" "@" 10 "OK" || die "no log in"
keep
# the steps lane2-commands.sh takes for "KEYS 2 SLOW\r", "SLEEP 6", "KEYS 2 HELP\r"
note "typed keys: SLOW"; ses keys "$OUT" 'SLOW\r'; ses quiet "$OUT" 2 2; keep
sleep 6
note "typed keys: HELP"; ses keys "$OUT" 'HELP\r'; ses wait "$OUT" "@" 10; keep
ses stop "$OUT" >> "$T"
fail=0
for want in "SLOW BANNER" "NC: " "command:"; do
    if grep -a -q -- "$want" "$T"; then echo "ok:   transcript has '$want'"
    else echo "FAIL: transcript has no '$want'"; fail=1; fi
done
# nothing twice: the banner once
n="$(grep -a -c -- "SLOW BANNER" "$T")"
[ "$n" -le 1 ] || { echo "FAIL: 'SLOW BANNER' $n times"; fail=1; }
[ $fail -eq 0 ] || { echo "--- transcript"; cat "$T"; }
exit $fail
