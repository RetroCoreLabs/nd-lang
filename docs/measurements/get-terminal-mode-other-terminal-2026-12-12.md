# 306B GetTerminalMode on a terminal other than 1 (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack, user SYSTEM.
Terminal 1 is the console; terminal 39 (logical device 47B) is the telnet terminal of `lane2-commands.sh`
(`LANE2_TELNET_PORT=auto`).

Why: COS-CONN-TO-E02 stopped in sintranx at 306B with T 1 on a terminal other than 1 (sintranx BUGS S80), and
ndmonlib had measured 306B only on terminal 1 (`get-terminal-mode-2026-12-07.md`, probe GTMOA).

## The probe

`tools/image/nd100-probes/GTMOB.MAC`: the code of GTMOA with T = 1, 47B, 50B and 0. Each line is T, N (back at
P+1) or S (back at P+2), A after the call and T after the call, in octal. Built and first run on terminal 1 with
`lane2-nd100.sh`; then run on both terminals with `tools/image/lane2-commands/GTM2.cmds`
(`ND_WORK_USER=SYSTEM`, `LANE2_FILES=<PGTMOB.PROG>=SYSTEM/PGTMOB:PROG`, the pack of the first run).

## Results

Run 1, `lane2-nd100.sh`, on terminal 1, nobody logged in on terminal 39:

```
000001 S 000010 000001
000047 S 000010 000047
000050 N 000033 000050
000000 N 000033 000000
```

Run 2, GTM2: terminal 1 types `TERMINAL-MODE,Y,Y,Y,Y`, then runs PGTMOB; then SYSTEM logs in on terminal 39 and
runs PGTMOB there.

Terminal 1:

```
000001 S 000017 000001
000047 S 000010 000047
000050 N 000033 000050
000000 N 000033 000000
```

Terminal 39:

```
000001 S 000010 000001
000047 S 000010 000047
000050 N 000033 000050
000000 N 000033 000000
```

- T 1 is the caller's OWN terminal: 10B on terminal 39 while terminal 1 was at 17B.
- T 47B (terminal 39) gives terminal 39's mode from terminal 1 too, and from terminal 39 itself.
- T 47B gave 10B in run 1 while nobody was logged in on terminal 39.
- Right after log-in both terminals were at 10B (run 1 terminal 1, run 2 terminal 39).
- T 50B: back at P+1 with 33B, as T 0. T is left as it was.

## Not measured

An RT program, the ND-500 form, a TAD, other modes on terminal 39.
