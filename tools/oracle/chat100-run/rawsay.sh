#!/usr/bin/env bash
# rawsay.sh RUNDIR TEXT SECONDS : type TEXT (CR added unless ESC, NONE, or RAW:<printf text>),
# wait SECONDS or until the screen has stood still for 3 s, print the new bytes with cat -v.
RUN=$1; TXT=$2; T=${3:-20}
cd "$RUN"
M=$(stat -c %s session.log)
case "$TXT" in
  ESC) printf "\033" > keys.fifo ;;
  NONE) ;;
  RAW:*) printf "${TXT#RAW:}" > keys.fifo ;;
  *) printf "%s\r" "$TXT" > keys.fifo ;;
esac
end=$((SECONDS+T)); last=-1; same=0
while [ $SECONDS -lt $end ]; do
  kill -0 $(cat emu.pid) 2>/dev/null || { echo "[emulator gone]"; break; }
  sz=$(stat -c %s session.log)
  if [ "$sz" = "$last" ]; then same=$((same+1)); else same=0; last=$sz; fi
  if [ $same -ge 15 ] && [ "$sz" != "$M" ]; then break; fi
  sleep 0.2
done
N=$(stat -c %s session.log)
echo "[new bytes: $((N-M))]"
tail -c +$((M+1)) session.log | tr -d "\000" | cat -v | fold -w 200
echo
