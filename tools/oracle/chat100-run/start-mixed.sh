#!/bin/bash
# start-mixed.sh RUNDIR PORT [SECONDS] - start your own nd100x (with the emulated ND-5000) in
# RUNDIR (made by prep-mixed.sh) with a telnet port of your own, record its PIDs (emu.pid,
# timeout.pid), then bring SINTRAN up for a MIXED run: wait for the MTAD server message (the last
# boot message), log in as SYSTEM on the console, wait until the pack's start-up job has ended
# (wait-startup.sh: the job starts XMSG, the servers and the ND-500 swapper at every boot, so
# nobody types START-XMSG or START-SWAPPER), SET-AVAILABLE. Since the image starts the swapper
# itself these are the same steps as start100.sh. Stop with stop.sh RUNDIR. Environment: ND100X (default ~/repos/nd100x/build/bin/nd100x).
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
$S/say.sh "$RUN" NONE "MTAD server initiated" 180 | tail -3
$S/say.sh "$RUN" ESC "ENTER" 20 | tail -2
$S/say.sh "$RUN" SYSTEM "PASSWORD" 20 | tail -2
$S/say.sh "$RUN" "" "@" 20 | tail -2
$S/wait-startup.sh "$RUN" 300
$S/say.sh "$RUN" "SET-AVAILABLE" "@" 20 | tail -2
ss -ltn | grep ":$PORT "
