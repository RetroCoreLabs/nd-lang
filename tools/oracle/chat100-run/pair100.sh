#!/bin/bash
# pair100.sh RUNDIR PORT SERVERPROG CLIENTPROG TAG : the chat SERVER (an ND-100 program, for
# example RCHATSV or OCHATSV) on the telnet terminal, kept for 150 s and then ESC; the CLIENT on
# the console, driven by a script of lines. The console bytes go to RUNDIR/TAG.con, the server's
# telnet bytes to RUNDIR/TAG.srv.log. Copy of the ND-500 pair script of round ten for programs
# that are started by their name (round eleven, docs/chat/status.md 11c). The script of lines
# is the one of the ND-500 runs: hello world, /who, a key, /list, a key, /nick ANNA, second
# line, /topic the topic, /exit. cmpdec.sh and cmpuniq.sh compare two runs.
set -u
RUN=$1; PORT=$2; SV=$3; CL=$4; TAG=$5
S=$(cd "$(dirname "$0")" && pwd)
cd $RUN
rm -f $TAG.srv.log
python3 $S/tn.py $PORT $RUN/$TAG.srv.log W:2 "S:\\r" "U:10:Connected" W:1 "S:\\e" "U:15:ENTER" "S:SYSTEM\\r" "U:10:PASSWORD" "S:\\r" "U:10:@" \
   "S:$SV\\r" "U:40:room open" W:150 "S:\\e" W:5 "S:LOGOUT\\r" W:4 < /dev/null &
TNPID=$!
echo "telnet driver pid $TNPID"
n=0; while [ $n -lt 60 ] && ! grep -a -q "room open" $TAG.srv.log 2>/dev/null; do sleep 1; n=$((n+1)); done
grep -a "room open" $TAG.srv.log | cat -v
M=$(stat -c %s session.log)
$S/rawsay.sh $RUN "$CL" 45 > /dev/null
if tail -c +$((M+1)) session.log | grep -a -q "terminal type?"; then $S/rawsay.sh $RUN "6" 45 > /dev/null; fi
sleep 6
$S/rawsay.sh $RUN "RAW:hello world\r" 10 > /dev/null
$S/rawsay.sh $RUN "RAW:/who\r" 10 > /dev/null
$S/rawsay.sh $RUN "RAW:x" 6 > /dev/null
$S/rawsay.sh $RUN "RAW:/list\r" 10 > /dev/null
$S/rawsay.sh $RUN "RAW:x" 6 > /dev/null
$S/rawsay.sh $RUN "RAW:/nick ANNA\r" 10 > /dev/null
$S/rawsay.sh $RUN "RAW:second line\r" 10 > /dev/null
$S/rawsay.sh $RUN "RAW:/topic the topic\r" 10 > /dev/null
$S/rawsay.sh $RUN "RAW:/exit\r" 15 > /dev/null
$S/say.sh $RUN "" "@" 10 > /dev/null
tail -c +$((M+1)) session.log > $TAG.con
wc -c $TAG.con
wait $TNPID
tail -c 400 $TAG.srv.log | cat -v
