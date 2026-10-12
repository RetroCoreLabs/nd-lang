#!/bin/bash
# cmpdec.sh RUNDIR TAG1 TAG2 - the decoded console text of two runs of pair100.sh (RUNDIR/TAG.con,
# decode.py) compared line by line, with the clock times and the date made equal first and the
# terminal type question (asked once per terminal) left out. cmpuniq.sh compares the same texts
# as SETS of lines: a redraw that came once more is no difference there.
S=$(cd "$(dirname "$0")" && pwd)
cd "$1"
norm() {
  python3 "$S/decode.py" $1.con | sed -E 's/[0-9]{2}:[0-9]{2}/HH:MM/g; s/[0-9]{2} [0-9]{2} HH:MM/DD MM HH:MM/g' |
    awk '/Available terminal types/{skip=1} skip&&/What is your terminal type/{skip=0; next} !skip' |
    sed -E 's/^(RCHAT|OCHAT)$/PROG/'
}
norm $2 > $2.norm
norm $3 > $3.norm
wc -l $2.norm $3.norm
diff $2.norm $3.norm && echo "SAME TEXT: $2 and $3"
