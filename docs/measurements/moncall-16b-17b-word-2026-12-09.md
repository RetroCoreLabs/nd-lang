# MON 17B SetTerminalType and MON 16B GetTerminalType: a type word with high bits set (2026-12-09)

Question: the nd-lang session reported (not measured) that ndmonlib's 16B gives back the whole word 17B stored
(for example 166006B) while the real VTM keeps only the low byte. Does SINTRAN III keep the whole word?

Run by an AI session on lane 2 (SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private copy of the
base pack ND5000.IMG, no telnet port; no real ND hardware), logged in as SYSTEM.

## 1. ND-100 program (rerun 2026-12-09)

Probe `tools/image/nd100-probes/MONPZ.MAC` (first run 2026-12-01, `nd100-compilers-shell-2026-11-30.md` section 9),
built and run again with `tools/image/lane2-nd100.sh` (FMAC-1408D, BRF-LINKER-C01). Each line: case, S (the skip),
then A, A again, T and X after the call, octal.

| case | call | printed |
|---|---|---|
| 01 | 16B T 1 | `S 000000 000000 000001 027514` |
| 02 | 17B T 1 A 166006B | `S 166006 166006 000001 027514` |
| 03 | 16B T 1 | `S 166006 166006 000001 027514` |
| 04 | 17B T 1 A 6 | `S 000006 000006 000001 027514` |
| 05 | 16B T 1 | `S 000006 000006 000001 027514` |

The same as the first run: 17B keeps all 16 bits of the type and 16B gives them back.

## 2. ND-500 program (already measured)

`terminal-numbers-2026-12-02.md` section 7 (probes `nd500-probes/GTNS.PLNC`, `GTNX.PLNC`): 17B with type 177777B is
kept and 16B gives 177777B; a type of more than 16 bits (200000B, -1) is refused with 174B.

## 3. Result

SINTRAN III's 16B gives back the whole 16-bit word 17B stored, from ND-100 and from ND-500. ndmonlib already does
this (`mon_17B_SetTerminalType.c`, `mon_16B_GetTerminalType.c`); nothing changed there. Whatever keeps only the low
byte is not 16B: if the real VTM library does so, it does it itself, and that was not measured here.
