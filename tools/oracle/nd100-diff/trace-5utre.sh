#!/bin/bash
# trace-5utre.sh - nd100x with the CPU trace on, keeping only the rows after each call of the
# library routine 5UTRE (the formatter behind OUTPUT of a REAL). Use it as the emulator of the
# ND-100 oracle:
#
#   ND100X=tools/oracle/nd100-diff/trace-5utre.sh ND100_BOOT_TIMEOUT=1800 ORACLE_TIMEOUT=1800 \
#     tools/oracle/run-probes100.sh tests/oracle100/RM06.PLNC
#
# The trace slows the machine about 15 times, so the time-outs are raised. The rows go to
# $D45_TRACE (default ./5utre-trace.txt); read them with trace-model-check.py.
#   D45_NLINES   rows kept after each call (default 30000)
#   D45_NCALLS   stop after this many calls have started (default 4)
#   ND100X_REAL  the real nd100x binary (default ~/repos/nd100x/build/bin/nd100x)
#
# 5UTRE is found by the instruction words behind its prologue (read from the linked library):
#   LDA ,B -172; LDX ,B -176; STA ,X 6; LDF ,B -171; STF ,X 7; LDA ,B -166; STA ,X 12
# A call that starts while rows are being kept is inside the kept rows already.
trap '' PIPE
NLINES=${D45_NLINES:-30000}
NCALLS=${D45_NCALLS:-4}
OUT=${D45_TRACE:-$PWD/5utre-trace.txt}
REAL=${ND100X_REAL:-$HOME/repos/nd100x/build/bin/nd100x}
exec "$REAL" "$@" -t 2> >(awk -v n="$NLINES" -v out="$OUT" -v maxcalls="$NCALLS" '
  BEGIN { left = 0; calls = 0; split("044606 054602 006006 034607 032007 044612 006012", pat, " "); head = 0 }
  left > 0 { print > out; left--; if (left == 0) fflush(out); next }
  {
    w[head % 8] = $2; ln[head % 8] = $0; head++
    if ($2 == "006012" && head >= 7) {
      ok = 1
      for (k = 0; k < 7; k++) { if (w[(head - 7 + k) % 8] != pat[k + 1]) { ok = 0; break } }
      if (ok) {
        calls++; left = n; print "#CALL " calls > out
        for (k = 0; k < 7; k++) print ln[(head - 7 + k) % 8] > out
      }
    }
  }
  calls >= maxcalls && left == 0 { exit }
')
