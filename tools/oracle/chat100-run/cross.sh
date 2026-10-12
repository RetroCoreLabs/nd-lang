#!/bin/bash
# cross.sh RUNDIR PORT - the two mixed pairs (real server with our client RO, our server with the
# real client OR) after the pairs RR and OO of pair100.sh, then the text of each compared with RR
# (cmpdec.sh, cmpuniq.sh). docs/chat/status.md 11c has what it printed in round eleven.
S=$(cd "$(dirname "$0")" && pwd)
R=$1; P=$2
$S/pair100.sh $R $P RCHATSV OCHAT RO 2>&1 | tail -3
$S/pair100.sh $R $P OCHATSV RCHAT OR 2>&1 | tail -3
for t in OO RO OR; do
  echo "=== RR against $t"
  $S/cmpdec.sh $R RR $t | tail -3
  $S/cmpuniq.sh $R RR $t
done
