#!/usr/bin/env bash
# save-goldens.sh - keep what SINTRAN III printed for monitor-call probes as goldens
# (docs/plan-moncall-tests.md section 3.3). The only way a golden is made or changed; never
# edit one by hand.
#
#   save-goldens.sh nd500 LANE2-OUT-DIR NAME...   from a tools/image/lane2-probes.sh run
#   save-goldens.sh nd100 LANE2-OUT-DIR NAME...   from a tools/image/lane2-nd100.sh run
#
# Writes tests/moncall/golden/<cpu>/NAME.out and NAME.src:
#   nd500  NAME.out = LANE2-OUT-DIR/NAME/output.txt as the runner cut it out (carriage returns
#          taken out, the line end SINTRAN writes after the program at its end) - the form
#          planc500-oracle.sh writes on nd500x, so the two compare byte for byte.
#   nd100  NAME.out = LANE2-OUT-DIR/NAME/run.txt without its first line (the command that
#          started the program, echoed) and without the prompt "@" at its end.
#   NAME.src names the run: the date of the run, the MD5 of the base pack, the nd-lang commit
#   of the runner and the probe, and whether either had changes not committed.
# A probe whose run did not finish (ND-500: report.txt has no "run: ok"; ND-100: status has no
# "back at @") is refused, and nothing is written for it.
#
# Environment: ND_BASE_IMAGE as the runners (default ~/repos/nd100x/ND5000.IMG).
set -u
[ $# -ge 3 ] || { echo "usage: save-goldens.sh nd500|nd100 LANE2-OUT-DIR NAME..." >&2; exit 2; }
CPU="$1"; RUN="$2"; shift 2
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
ND_BASE_IMAGE="${ND_BASE_IMAGE:-$HOME/repos/nd100x/ND5000.IMG}"
case "$CPU" in
    nd500) RUNNER=tools/image/lane2-probes.sh; PDIR=tests/moncall/nd500; EXT=PLNC ;;
    nd100) RUNNER=tools/image/lane2-nd100.sh; PDIR=tests/moncall/nd100; EXT=MAC ;;
    *) echo "save-goldens: CPU must be nd500 or nd100" >&2; exit 2 ;;
esac
GOLD="$REPO/tests/moncall/golden/$CPU"
mkdir -p "$GOLD" || exit 2
md5="$(md5sum < "$ND_BASE_IMAGE" | cut -d' ' -f1)" || exit 2
commit="$(git -C "$REPO" rev-parse --short HEAD)"
rc=0
for name in "$@"; do
    d="$RUN/$name"
    if [ "$CPU" = nd500 ]; then
        grep -q "run: ok" "$d/status" 2>/dev/null || { echo "save-goldens: $name did not run to its end in $RUN" >&2; rc=1; continue; }
        cp "$d/output.txt" "$GOLD/$name.out.new" || { rc=1; continue; }
    else
        grep -q "back at @" "$d/status" 2>/dev/null || { echo "save-goldens: $name did not run to its end in $RUN" >&2; rc=1; continue; }
        # the last byte of run.txt is the prompt "@"; everything before it after the first line
        tail -n +2 "$d/run.txt" | head -c -1 > "$GOLD/$name.out.new" || { rc=1; continue; }
        [ "$(tail -c 1 "$d/run.txt")" = "@" ] || { echo "save-goldens: $name: run.txt does not end in @" >&2; rm -f "$GOLD/$name.out.new"; rc=1; continue; }
    fi
    mv "$GOLD/$name.out.new" "$GOLD/$name.out"
    dirty="$(git -C "$REPO" status --porcelain -- "$RUNNER" "$PDIR/$name.$EXT")"
    {
        echo "probe:    $PDIR/$name.$EXT"
        echo "lane:     2 (SINTRAN III VSX/500 L on nd100x, $([ "$CPU" = nd500 ] && echo "ND-5000, PLANC-500 G + Linker B01" || echo "ND-100, FMAC-1408D + BRF-LINKER C01"))"
        echo "runner:   $RUNNER"
        echo "run date: $(date -r "$d/status" '+%Y-%m-%d %H:%M')"
        echo "pack MD5: $md5 (base pack, only read; the run used a private copy)"
        echo "nd-lang:  $commit${dirty:+ (not committed: $(echo "$dirty" | awk '{print $2}' | tr '\n' ' '))}"
    } > "$GOLD/$name.src"
    echo "saved $CPU/$name.out"
done
exit $rc
