# 323B: what a page a reentrant subsystem never wrote holds, 2026-12-22

Run by the MON lane, for ndmonlib BUGS M45 and M139. Lane 2 only: SINTRAN III VSX/500 L on nd100x, a private copy
of ND5000.IMG. No real ND machine was used.

How: `tools/image/lane2-nd100.sh` built `nd100-probes/MONSW.MAC` and `nd100-probes/MONFW.MAC` (real MAC and
BRF-LINKER) as SYSTEM and ran both as files. Then `lane2-commands.sh` with `lane2-commands/SSW.cmds`
(ND_WORK_USER=SYSTEM, ND_BASE_IMAGE the pack the first run left) made MONSWSUB with DUMP-PROGRAM-REENTRANT and ran,
in order: MONSWSUB, PMONFW, MONSWSUB, PMONSW, all on terminal 1.

MONFW writes 62001B-62004B at the start of pages 1-4, then calls 323B (0, 1, 1, 4, 1, 1) with no reentrant
segment set. SPLRE then writes the program's swap copy back to the background segment on the disc (NDInsight
`SINTRAN/NPL-SOURCE/NPL/RP-P2-SEGADM.NPL`, 071130B-071134B, `CALL WSEGX`). It printed `WN 062001 062002 062003 062004`.

MONSW: the columns of `reentrant-subsystem-start-2026-12-09.md` section 7 (case, N/S, Q, the first word of
pages 1-4, the segment number).

| Case | MONSWSUB, before PMONFW | MONSWSUB, after PMONFW | PMONSW (file), after both |
|---|---|---|---|
| 0 | `0- 000111 051001 051002 000333 051004 000000` | the same | the same |
| 2: 323B (SWG, 1, 1, 4, 1, 1) | `2N 000111 051001 000000 000333 051004 000132` | `2N 000111 051001 062002 000333 051004 000132` | `2N 000111 051001 051002 000333 051004 000132` |
| 3: page 1 := 111 | `3N 000111 000111 000000 000333 051004 000132` | `3N 000111 000111 062002 000333 051004 000132` | `3N 000111 000111 051002 000333 051004 000132` |
| 4: 323B (0, 1, 1, 4, 1, 1) | `4N 000111 000111 000000 000333 000000 000132` | `4N 000111 000111 062002 000333 062004 000132` | `4N 000111 000111 051002 000333 062004 000132` |
| 5: page 4 := 555 | `5N 000111 000111 000000 000333 000555 000132` | `5N 000111 000111 062002 000333 000555 000132` | `5N 000111 000111 051002 000333 000555 000132` |
| 6: 323B (SWG, 1, 1, 4, 1, 1) | `6N 000111 051001 000000 000333 051004 000132` | `6N 000111 051001 062002 000333 051004 000132` | `6N 000111 051001 051002 000333 051004 000132` |

Read:

- A page the program never wrote and has no swap copy of reads the terminal's background segment on the disc. That
  is the swap copy the last program wrote there, whichever program it was: 000000B on this fresh pack copy, and
  PMONFW's 062002B (page 2) and 062004B (page 4) after PMONFW. The 044602B, 011546B, 172761B and 050055B of the
  2026-12-09 runs fit this. Those runs had run other programs on that pack first. Which program wrote those words
  there is not measured.
- The same holds for a file program going back to 0 with no swap copy of its own (PMONSW case 4, page 4: 062004B,
  not the file's 051004B).
- The swap copy stays on the disc after the program that wrote it ends. Memory does not matter here: BUGS M139's
  run with Bank 1 filled by FL1 still read 0.
- Only the first word of each page was read. How else SINTRAN III writes the background segment (a swap-out when
  memory is short, a program's end) is not measured.
