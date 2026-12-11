# 70B command lookup from an ND-100 program, lane 2 (2026-12-11)

Why: ndmonlib's 70B for ND-100 programs (`mon_command_line_nd100`) still reads the command name with its
own two-pass lookup, while the @ prompt uses SINTRAN's own word reader and table walk (SINCO 051611B and
COMAB 035344B, from the L07 carve). Before moving 70B onto them, three things were measured: a leading
space, doubled or shortened name parts, and `CC(X)`.

How: ND-100 MAC probes `tools/image/nd100-probes/MONNC.MAC` and `MONND.MAC` (the MONQJ call form: A the
address of the text ending with an apostrophe, D T X loaded 1 2 3), run with `tools/image/lane2-nd100.sh`
(SINTRAN III VSX/500 L on nd100x, the base pack ND5000.IMG, the real FMAC-1408D and BRF-LINKER-C01),
logged in as SYSTEM. The PMONND:PROG made there was then run in nd100x --shell (ndmonlib 86bec90) on a
copy of the sintranx test root. Run by Claude for the owner. No real ND hardware was used.

Each line: the case (octal), what SINTRAN printed, N (P+1), then A D T X after the call.

## MONNC

```
01 ' WHO-IS-ON'      (nothing)                          N 000056 000001 000002 000003
02 '  WHO-IS-ON'     (nothing)                          N 000065 000001 000002 000003
03 'W-I-O'           the WHO-IS-ON list                 N 000074 000001 000002 000003
04 'WHO-IS'          the WHO-IS-ON list                 N 000100 000001 000002 000003
05 'WHO-IS-ON-ON'    "WHO-IS-ON-ON" NO SUCH FILE NAME    N 000105 000001 000002 000003
06 'WHO-WHO-IS-ON'   "WHO-WHO-IS-ON" NO SUCH FILE NAME   N 000115 000001 000002 000003
07 'CC(X)'           (nothing)                          N 000125 000001 000002 000003
10 'CC(X) HELLO'     (nothing)                          N 000131 000001 000002 000003
11 ' CC X'           (nothing)                          N 000140 000001 000002 000003
12 'TERM-MO,,N,N,,'  (nothing)                          N 000144 000001 000002 000003
13 'W-IS-ON'         the WHO-IS-ON list                 N 000155 000001 000002 000003
```

## MONND, lane 2 and ndmonlib

| Case | Text | SINTRAN III | ndmonlib (nd100x --shell) |
|---|---|---|---|
| 01 | `WHO-IS-ON-ON` | "WHO-IS-ON-ON" NO SUCH FILE NAME | equal |
| 02 | `WHO-WHO-IS-ON` | "WHO-WHO-IS-ON" NO SUCH FILE NAME | equal |
| 03 | `CC(X)` | nothing | "CC(X)" NO SUCH FILE NAME |
| 04 | `CC(X) HELLO` | nothing | "CC(X)" NO SUCH FILE NAME |
| 05 | ` CC X` | nothing | equal |
| 06 | `TERM-MO,,N,N,,` | nothing | equal |
| 07 | `T-M,,N,N,,` | nothing | equal |
| 10 | ` TERMINAL-MODE,,N,N,,` | nothing | equal |
| 11 | `TERMINAL-MODE-MODE,,N,N,,` | "TERMINAL-MODE-MODE" TOO LONG PARAMETER | stopped by name |
| 12 | `CC(X)WHO-IS-ON` | nothing | not reached |

A D T X were equal on both for every case that ran (A the address of the text).

Read:

- A leading space: SINTRAN printed nothing and did not run WHO-IS-ON. This fits SINCO comparing the word
  from the line's first character, so the word is empty.
- `(` ends the command name: `CC(X)` is CC. ndmonlib cuts the name only at a space or comma, so it took
  `CC(X)` as a program name.
- More name parts than the command has: no command, taken as a program name. Fewer: a shortening.
- Twelve texts overflow FMAC-1408D's literal list (24 diagnostics at the literals); MONND has ten.

Written into ndmonlib `docs/BUGS.md` M120; 70B not changed yet.