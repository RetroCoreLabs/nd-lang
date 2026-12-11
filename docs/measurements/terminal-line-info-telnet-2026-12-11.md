# 332B TerminalLineInfo on a telnet terminal (2026-12-11)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack. Done by an
AI session in WSL.

Why (sintranx PLAN C7): ndmonlib answered 332B only on terminal 1 and stopped on every other terminal, so
UTBILDNING, ERFAR-S and STOP-OSEBERG stopped there in sintranx. The terminal-1 run is in
`terminal-line-info-2026-12-07.md`.

## How it was run

1. `tools/image/lane2-nd100.sh` with `tools/image/nd100-probes/TLINA.MAC`: the real FMAC-1408D and
   BRF-LINKER-C01 made `(SYSTEM)PTLINA:PROG` on the private pack; its run on terminal 1 gave the same lines
   as on 2026-12-07.
2. User LANE2 added to that pack (`ndtool --useradd LANE2 6000`).
3. `tools/image/lane2-commands.sh` on a copy of that pack, `ND_WORK_USER=SYSTEM`, a private telnet port.
   On the console: `SET-AVAILABLE` (as LANE2 it answers `PROTECTED COMMAND`; without it the telnet
   terminal prints `SYSTEM UNAVAILABLE`). On the telnet terminal: RETURN at the nd100x terminal server's
   menu (it connected "Terminal 39"), ESCAPE, `LANE2` with an empty password, `(SYSTEM)PTLINA`, `LOGOUT`.

TLINA calls 332B with T 1 and A 1, 2, 0, 2, 3; each line is the function, N (back at P+1) or S (P+2), A and
T after the call, in octal.

## Result (the telnet terminal's own output)

```
@(SYSTEM)PTLINA

000001 S 000000 000001
000002 S 000000 000001
000000 S 000000 000001
000002 S 000000 000001
000003 N 000201 000001

@LOGOUT
```

The same as on terminal 1: functions 0, 1 and 2 the skip return with A 0, function 3 back at P+1 with A
201B, T unchanged.

## Not measured

A device number other than 1 in T (for example the terminal's own logical device number), function codes
above 3 or negative, an RT program, the ND-500 form, what continue after errors changes.
