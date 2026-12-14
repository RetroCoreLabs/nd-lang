#!/usr/bin/env bash
# fake-sintran.sh - a stand-in for nd100x in the tests of the lane-2 scripts (test-lane2-nd100.sh).
# It is NOT an emulator: it answers the fixed console dialogue lane2-nd100.sh drives (boot, log in,
# FMAC-1408D, BRF-LINKER-C01, the program, LOGOUT) with the prompts the real SINTRAN III printed in
# the MPAY run of 2026-12-14 (docs/measurements/mon33-lane2-2026-12-14.md), so the script's own
# capture of the console text can be tested without a machine. Arguments (--config ... --pipe) are
# ignored. Keys come on stdin, the console text goes to stdout.
#
# The program (any line starting with P after the linker) prints "000001:TIME UNIT: " and waits;
# ESCAPE then ends it with "USER BREAK AT    2176B" and "@", as the real MON 70B probe did.
set -u
out() { printf '%s' "$1"; }
out $'\r\nSINTRAN III RUNNING -\r\n'
line=""; state=boot
while IFS= read -r -s -n1 -d '' c; do
    if [ "$c" = $'\033' ]; then
        case "$state" in
            boot) out $'\r\nENTER '; state=user ;;
            run) out $'\r\nUSER BREAK AT    2176B\r\n@'; state=cmd ;;
            *) out $'\r\n@' ;;
        esac
        line=""; continue
    fi
    if [ "$c" != $'\r' ]; then line+="$c"; out "$c"; continue; fi
    out $'\r\n'
    case "$state:$line" in
        user:*) out 'PASSWORD: '; state=pass ;;
        pass:*) out $'\r\nOK\r\n@'; state=cmd ;;
        cmd:FMAC-1408D) out $'- MACF -\r\nIMAGE-FILE : ' ;;
        cmd:*M5MACIMG:DATA*) out '' ;;
        cmd:\)9ASSM*) out $' **** 000000 DIAGNOSTICS **** \r\n' ;;
        cmd:\)9TSS) out '@' ;;
        cmd:BRF-LINKER-C01|cmd:PROGRAM-FILE*|cmd:LOAD*) out 'Brl: ' ;;
        cmd:EXIT) out '@' ;;
        cmd:LOGOUT) out $'--EXIT--\r\n' ;;
        # a program that starts slowly: its banner comes 4 s after the command (as NC-A06 on the
        # ND-500 in the lane C run N6b of 2026-12-14), then its prompt
        cmd:SLOW) out 'SLOW'; sleep 4; out $'\r\nSLOW BANNER\r\nNC: '; state=nc ;;
        nc:*) out $'command: \r\n@'; state=cmd ;;
        cmd:P*)out $'\r\n000001:TIME UNIT: '; state=run ;;
        *) out '@' ;;
    esac
    line=""
done
