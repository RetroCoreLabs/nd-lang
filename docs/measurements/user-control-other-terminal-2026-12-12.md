# 260B UserControl and 313B InBufferState on a terminal other than 1 (2026-12-12)

Lane 2: SINTRAN III VSX/500 L on nd100x (no real ND hardware), a private copy of the lane-2 pack, user SYSTEM.
The probes USCNA (`user-control-2026-12-07.md`) and IBSTA (`in-buffer-state-nd100-2026-12-07.md`) were built and
run on terminal 1 with `lane2-nd100.sh`, then run on the telnet terminal 39 (47B) with
`tools/image/lane2-commands/USC2.cmds` (`LANE2_TELNET_PORT=auto`).

Why: in sintranx every terminal window is a terminal other than 1, and COS-CONN-TO-E02 stopped at 260B there
(after the 306B fix, `get-terminal-mode-other-terminal-2026-12-12.md`); ndmonlib also stopped 313B on such a
terminal.

## Results

Terminal 1 and terminal 39 printed the same lines:

```
@PUSCNA
000156 N 000240 000001
000000 N 000240 000001
000156 N 000240 000001
@PIBSTA
000001 S 000000 000000
000000 N 000240 000000
```

- 260B, T 1, A 156B and A 0: back at P+1 with 240B, T kept, on both terminals.
- 313B, T 1, nothing typed: the skip return with A 0 and X 0; T 0: P+1 with 240B, on both terminals.

## Not measured

An RT program; 313B with bytes typed ahead on terminal 39.
