# 50B OpenFile creating a file when the user's object block is full (2026-12-19)

Why: in the nd-lang oracle under sintranx, BRF-LINKER-C01's `PROGRAM-FILE "NAME"` stopped at 50B (P=076117B, T 2,
a quoted :PROG name) with "every entry of the 1 object block(s) of SYSTEM is used: 077B ... measured for the
CREATE-FILE command only". ndmonlib had the 077B answer for CREATE-FILE only
(`user-file-limit-2026-12-18.md`); 50B stopped by name.

Lane 2: SINTRAN III VSX/500 L on nd100x, as SYSTEM, run `tools/image/lane2-commands/MFUL1.cmds` with the probe
`tools/image/nd100-probes/MFULL.MAC` (MAC: 0 diagnostics). The run builds PMFULL while the block has room, then fills
SYSTEM's one object block with CREATE-FILE (the last eight answered ATTEMPT TO CREATE TOO MANY FILES, so the block
was full), runs PMFULL, then BRF-LINKER-C01 itself.

| Row | 50B of | T | Answer |
|---|---|---|---|
| a-f | `"NQA"`..`"NQF"` DATA, new | 0, 1, 2, 3, 4, 5 | P+1, A 077B |
| g | `"NQG"` DATA, new | 11B | P+1, 077B |
| h | `"PNQH"` PROG, new (the linker's form) | 2 | P+1, 077B |
| i | `NOSUCHQ` DATA, not there, no quotes | 2 | P+1, 056B |
| j | `SINTRAN` DATA, there | 1 | skip, file 101B |
| k | `"SINTRAN"` DATA, there | 2 | P+1, 076B |

The same probe on the base pack with room in the block (`lane2-nd100.sh`): a-h skip (file 101B, made), i 056B,
j skip, k 076B.

Then `BRF-LINKER-C01`, `PROGRAM-FILE "PXFULL"`: `Brl message: ATTEMPT TO CREATE TOO MANY FILES`, and the linker
went on to its `Brl:` prompt.

So: with every object entry used, a new name in quotes gives 077B ATTEMPT TO CREATE TOO MANY FILES at P+1 and
makes nothing, whatever the access code. A name that is there still gives 076B (the existing-file check comes
first or the result is the same), and a missing name without quotes still 056B.

Built: ndmonlib e51c428 (test `test_nd100_50B_block_full` failed first; ctest 55 of 55), with f867a8f. From an ND-500
program the answer was not measured; that still stops by name.

Not measured: the other creating paths from an ND-500 program; 345B ("no more versions in this object block").
