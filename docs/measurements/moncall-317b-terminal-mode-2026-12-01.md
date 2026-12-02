# 317B TERMINAL-MODE from an ND-500 program, and TERMINAL-MODE at the prompt (2026-12-01)

Who and where: the nd-lang session. Lane 2 = SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private
copy of ND5000.IMG, user LANE2 (`tools/image/lane2-commands.sh`). Lane 1 = nd500x `--monitor`. No real
ND hardware.

## Why

LED-FORTRAN-A01 in nd500x stopped at 317B with the line `TERMINAL-MODE,,N,N,,`: ndmonlib carried out
no SINTRAN III command through 317B.

## Probe G31T (`tools/image/nd500-probes/G31T.PLNC`)

Prints the seven words of 113B, `BEFORE`, calls 317B with `TERMINAL-MODE,,N,N,,'`, prints `AFTER`,
the return (N normal, R error) and the error number, then 113B again.

| | lane 2 | lane 1 before (nd500x 04084cd) | lane 1 now (ndmonlib 45144ef) |
|---|---|---|---|
| 317B | nothing printed, `AFTER N 0`, the program went on | stopped by name | nothing printed, `AFTER N 0` |

## At the @ prompt (lane 2)

```
@TERMINAL-MODE,,N,N,,          (nothing printed)
@TERMINAL-MODE,,,,,,,          (nothing printed)
@HELP TERMINAL-MODE,,,         TERMINAL-MODE   (no parameters listed)
@TERMINAL-MODE
CAPITAL LETTERS? N
DELAY AFTER CR? N
STOP ON FULL PAGE? N
@
```

The three questions are the ones of ND-60.050.06 section 3.3.12, in that order. So in
`TERMINAL-MODE,,N,N,,` the comma after the name separates it from the answers: capital letters
empty (no change, as the manual says for other answers), delay after CR N, stop on full page N; the
fields after the third are empty. That reading is inference from the question order: nothing on the
screen shows which answer went where.

## What changed

ndmonlib 45144ef: `mon_command_terminal_mode` (command layer, `src/support/mon_command.c`) carries out
empty, N and NO answers. ndmonlib's terminal converts nothing, adds no delay and never stops on a full
page, so those answers ask for what it already does. YES, any other text, text after the third answer,
and the line with no answers (SINTRAN III then asks on the terminal) stop by name. Only 317B calls it;
TERMINAL-MODE through 70B was not measured and still stops by name. YAML: 317B_ExecuteCommand.yaml
(ndmonlib and NDInsight).

With it LED-FORTRAN-A01 in nd500x gets past 317B, draws its screen and waits for keys at 503B. On the
way it calls 263B (see `moncall-263b-2026-12-01.md`).
