#!/bin/bash
# mixed-run.sh RUNDIR PORT - the MIXED chat run, start to end, on real SINTRAN under nd100x with
# the emulated ND-5000: the chat CLIENT is an ND-500 domain (:DOM, run by the ND-5000 through
# "ND name"), the chat SERVER is an ND-100 program (:PROG, run on the ND-100 by its name), and
# the two meet through XMSG inside ONE machine. Four pairs in one boot, named server then client:
#   RR  real server, real client      (the control)
#   RO  real server, our client
#   OR  our server, real client
#   OO  our server, our client
# Steps: prep-mixed.sh (a COPY of ND-PLANC.IMG with the four files), start-mixed.sh (boot, swapper,
# XMSG, SET-AVAILABLE), pair100.sh four times (the script of lines of status.md 5.5: hello world,
# /who, a key, /list, a key, /nick ANNA, second line, /topic the topic, /exit), stop.sh by the
# recorded PIDs, the decoded console text of RR compared with the other three as SETS of lines
# (cmpdec.sh, cmpuniq.sh), and the pack copy deleted. The two lines that may differ are the name
# typed after ND (RCHAT, OCHAT) and the terminal start-up sequence, printed on the first run
# only; any other line that one side has and the other has not FAILS the gate (exit 1), and so
# does a run in which the text of the control lacks one of the words of the session.
# Needs the variables of prep-mixed.sh (R500DOM, O500DOM, OSVPROG; RSVPROG has a default).
# O500DOM is made by build-ours500.sh. Takes about 14 minutes (one boot, four runs of 3.5 minutes). docs/chat/status.md section 12.
set -u
RUN=$1; PORT=$2
S=$(cd "$(dirname "$0")" && pwd)
bash $S/prep-mixed.sh "$RUN" || exit 1
bash $S/start-mixed.sh "$RUN" "$PORT" 3000 || { bash $S/stop.sh "$RUN"; exit 1; }
for p in "RCHATSV|ND RCHAT|RR" "RCHATSV|ND OCHAT|RO" "OCHATSV|ND RCHAT|OR" "OCHATSV|ND OCHAT|OO"; do
  IFS='|' read sv cl tag <<< "$p"
  echo "=== $tag server $sv client $cl"
  bash $S/pair100.sh "$RUN" "$PORT" "$sv" "$cl" $tag < /dev/null 2>&1 | tail -4
done
bash $S/stop.sh "$RUN"
rm -f "$RUN/pack.IMG"
cd "$RUN"
rc=0
# the control must show the whole session, else nothing below means anything
for w in "SYSTEM@D100" "hello world" "who is here" "rooms" "SYSTEM is now ANNA" "second line" "topic: the topic" "bye"; do
  python3 $S/decode.py RR.con | grep -a -q -- "$w" || { echo "FAIL: the control (RR) has no \"$w\""; rc=1; }
done
norm() {
  python3 $S/decode.py $1.con | sed -E 's/[0-9]{2}:[0-9]{2}/HH:MM/g; s/[0-9]{2} [0-9]{2} HH:MM/DD MM HH:MM/g' |
    awk '/Available terminal types/{skip=1} skip&&/What is your terminal type/{skip=0; next} !skip' |
    sed -E 's/\x1b//g; s/<\[\?3l=\(B\)0//; s/^ND [RO]CHAT$//' | grep -a -v '^$' | sort -u
}
norm RR > RR.set
for t in RO OR OO; do
  norm $t > $t.set
  if comm -3 RR.set $t.set | grep -a -q .; then
    echo "FAIL: RR against $t differ:"; comm -3 RR.set $t.set | cat -v; rc=1
  else
    echo "SAME TEXT: RR and $t ($(wc -l < $t.set) lines as a set)"
  fi
done
exit $rc
