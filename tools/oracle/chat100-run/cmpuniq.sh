#!/bin/bash
# cmpuniq.sh RUNDIR TAG1 TAG2 : after cmpdec.sh, the two normalised texts compared as SETS of
# lines (a redraw that came once more or once less is no difference); prints the lines that
# only one side has
cd $1
sort -u $2.norm > $2.uniq
sort -u $3.norm > $3.uniq
wc -l $2.uniq $3.uniq
comm -3 $2.uniq $3.uniq | cat -v
echo "[comm done]"
