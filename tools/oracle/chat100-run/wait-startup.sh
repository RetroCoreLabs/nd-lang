#!/usr/bin/env bash
# wait-startup.sh RUNDIR [SECONDS] : with a user logged in at @ on the console of RUNDIR (made by
# start100.sh / start-mixed.sh), wait until the pack's start-up job has ended. ND-PLANC.IMG runs
# (SYSTEM)LOAD-MODE:BATC on batch 1 at every boot: START-XMSG, START-SERVERS, then
# LOAD-CONTROL-STORE and START-SWAPPER in the ND-500 monitor (tools/image/README.md). Types
# LIST-BATCH-PROCESS every few seconds until batch processor 1 answers "1 IDLE", as
# nd-session.sh startup does. 0 = ended, 1 = still running after SECONDS (default 300).
RUN=$1; T=${2:-300}
S=$(cd "$(dirname "$0")" && pwd)
end=$((SECONDS+T)); active=0
while :; do
  txt=$("$S/say.sh" "$RUN" "LIST-BATCH-PROCESS" "^@" 30)
  printf '%s\n' "$txt" | grep -a -q -E '^ +1 ACTIVE' && active=1
  if printf '%s\n' "$txt" | grep -a -q -E '^ +1 IDLE'; then
    if [ $active -eq 1 ]; then echo "start-up job: seen running, now ended"
    else echo "start-up job: batch 1 was already idle at the first look"; fi
    exit 0
  fi
  [ $SECONDS -ge $end ] && { echo "start-up job: still running after $T s"; exit 1; }
  sleep 3
done
