#!/bin/bash
# cmp.sh NAME [SRC [N]] - compile NAME with ours for the ND-100, assemble it, make the BRF and
# compare it with the real object: tests/nd100-golden/NAME.BRF, or else the one a probe run left
# in $ND100_WORK/orc/NAME/. Prints SAME or DIFFERENT and the first N (default 6) words that differ
# (imgcmp.py); lst.py then shows the blocks.
#
# Written in the ND-100 rounds nine to eleven. Environment:
#   ND100_BUILD  the build folder (plancc, src/brf/aout2brf, src/brf/brfdump); default: build
#   ND100_WORK   a work folder of your own (it gets o/ with the files made); default: nd100-work
# The source is looked for in tests/oracle100, tests/corpus/ndinsight and $ND100_WORK/p. Needs
# nd100-as on the PATH. A folder in the home directory is shared by all workers of a session:
# name the work folder after your own area.
here="$(cd "$(dirname "$0")" && pwd)"
R="$(cd "$here/../../.." && pwd)"
B="${ND100_BUILD:-$R/build}"
WORK="${ND100_WORK:-nd100-work}"
W="$WORK/o"
export BRFDUMP="${BRFDUMP:-$B/src/brf/brfdump}"
mkdir -p "$W"
n=$1
src=$2
if [ -z "$src" ]; then
  src=$R/tests/oracle100/$n.PLNC
  [ -f "$src" ] || src=$R/tests/corpus/ndinsight/$n.PLNC
  [ -f "$src" ] || src=$WORK/p/$n.PLNC
fi
"$B/plancc" --target 100 -I "$R/tests/corpus/include" "$src" -o "$W/$n.s" 2> "$W/$n.plancc.log" || { echo "$n: plancc refused: $(head -c 400 "$W/$n.plancc.log")"; exit 2; }
nd100-as -u -o "$W/$n.o" "$W/$n.s" > "$W/$n.as.log" 2>&1 || { echo "$n: as failed: $(head -c 300 "$W/$n.as.log")"; exit 3; }
"$B/src/brf/aout2brf" "$W/$n.o" -o "$W/O$n.BRF" 2> "$W/$n.brf.log" || { echo "$n: aout2brf failed"; exit 4; }
real=$R/tests/nd100-golden/$n.BRF
[ -f "$real" ] || real=$WORK/orc/$n/$n.BRF
if [ -f "$real" ]; then
  python3 "$here/imgcmp.py" "$W/O$n.BRF" "$real" "${3:-6}" < /dev/null
else
  echo "$n: no real object"
fi
