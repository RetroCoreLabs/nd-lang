#!/usr/bin/env bash
# stop.sh RUNDIR : stop the two PIDs recorded by start100.sh, by PID only
cd "$1"
for p in $(cat emu.pid) $(cat timeout.pid); do kill $p 2>/dev/null; done
sleep 1
for p in $(cat emu.pid) $(cat timeout.pid); do kill -0 $p 2>/dev/null && kill -9 $p 2>/dev/null; done
sleep 0.5
for p in $(cat emu.pid) $(cat timeout.pid); do if kill -0 $p 2>/dev/null; then echo "$p STILL RUNNING"; else echo "$p gone"; fi; done
