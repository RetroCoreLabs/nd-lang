#!/bin/bash
# start-mixed.sh RUNDIR PORT [SECONDS] - start your own nd100x (with the emulated ND-5000) in
# RUNDIR (made by prep-mixed.sh) with a telnet port of your own, record its PIDs (emu.pid,
# timeout.pid), then bring SINTRAN up for a MIXED run: log in as SYSTEM on the console,
# START-SWAPPER in the ND-500 monitor (it must be the first user of the ND-500 after the boot,
# docs/image/contents.md section 6), START-XMSG, SET-AVAILABLE. Differs from start100.sh only by
# the swapper step. Stop with stop.sh RUNDIR. Environment: ND100X (default ~/repos/nd100x/build/bin/nd100x).
set -eu
RUN=$1; PORT=$2; T=${3:-2400}
S=$(cd "$(dirname "$0")" && pwd)
EMU=${ND100X:-$HOME/repos/nd100x/build/bin/nd100x}
cd "$RUN"
if ss -ltn | grep -q ":$PORT "; then echo "port $PORT is taken"; exit 1; fi
rm -f keys.fifo; mkfifo keys.fifo; : > session.log
setsid nohup timeout "$T" "$EMU" --pipe --boot=smd --config mine.ini --telnet=$PORT 0<>keys.fifo > session.log 2> emulator.err &
P=$!
echo $P > timeout.pid
E=""; n=0
while [ -z "$E" ] && [ $n -lt 50 ]; do E=$(ps -o pid= --ppid $P | tr -d " " | head -1); [ -z "$E" ] && sleep 0.1; n=$((n+1)); done
echo $E > emu.pid
echo "timeout pid $P, nd100x pid $E"
ps -o pid,ppid,args -p $P,$E
$S/say.sh "$RUN" NONE "ERS3WD version" 90 | tail -3
$S/say.sh "$RUN" ESC "ENTER" 20 | tail -2
$S/say.sh "$RUN" SYSTEM "PASSWORD" 20 | tail -2
$S/say.sh "$RUN" "" "@" 20 | tail -2
$S/say.sh "$RUN" "ND" "ND-5000:" 30 | tail -3
$S/say.sh "$RUN" "START-SWAPPER" "ND-5000:" 90 | tail -5
$S/say.sh "$RUN" "EXIT" "@" 20 | tail -2
$S/say.sh "$RUN" "SINTRAN-SERVICE-PROGRAM" "\*" 20 | tail -2
$S/say.sh "$RUN" "START-XMSG" "XROUT" 30 | tail -4
$S/say.sh "$RUN" "EXIT" "@" 20 | tail -2
$S/say.sh "$RUN" "SET-AVAILABLE" "@" 20 | tail -2
ss -ltn | grep ":$PORT "
