#!/usr/bin/env bash
# say.sh RUNDIR TEXT WAITREGEX [SECONDS] : type TEXT (CR added unless TEXT is ESC or NONE),
# wait until the new screen text matches WAITREGEX and has stood still for 2 s; print the new text.
RUN=$1; TXT=$2; RE=$3; T=${4:-60}
cd "$RUN"
M=$(stat -c %s session.log)
case "$TXT" in ESC) printf "\033" > keys.fifo ;; NONE) ;; *) printf "%s\r" "$TXT" > keys.fifo ;; esac
end=$((SECONDS+T)); last=-1; same=0; rc=1
while [ $SECONDS -lt $end ]; do
  kill -0 $(cat emu.pid) 2>/dev/null || { rc=2; break; }
  sz=$(stat -c %s session.log)
  if [ "$sz" = "$last" ]; then same=$((same+1)); else same=0; last=$sz; fi
  if [ $same -ge 10 ] && tail -c +$((M+1)) session.log | tr -d "\000\007\r" | grep -a -q -E -- "$RE"; then rc=0; break; fi
  sleep 0.2
done
tail -c +$((M+1)) session.log | tr -d "\000\007" | sed "s/\x1b\[[0-9;]*[A-Za-z]//g" | tr -d "\r"
echo; echo "[say rc=$rc]"
