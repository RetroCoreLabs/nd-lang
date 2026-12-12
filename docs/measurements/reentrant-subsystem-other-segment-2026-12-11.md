# MON 323B: a subsystem's first call with another segment, and the same segment over other areas with a written page in both (2026-12-11)

Question (ndmonlib BUGS M45 and M99, sintranx PLAN.md H7, `src/docs/not-implemented-stops.md` in the sintranx repository row 13): two cases of
MON 323B SegmentOverlay that ndmonlib still stopped by name after `reentrant-subsystem-start-2026-12-09.md`
sections 6-8:

- a program started as a reentrant subsystem whose first 323B names another segment than its own;
- the same segment again over other areas, with a page in both the old and the new areas that the program has its
  own copy of (written while the segment was over it).

Where: lane 2 (SINTRAN III VSX/500 L on nd100x, a private copy of the base pack ND5000.IMG, no telnet port), run
by Claude for the owner, as SYSTEM. No real ND hardware.

1. `tools/image/lane2-commands.sh` with `lane2-commands/SEGD.cmds`, ND_WORK_USER=SYSTEM, DS-SEG1-D04:PROG and
   NOTIS-DS-NO-D04:PROG put on (SYSTEM) from the sintranx test root: DS1D 132B (56 pages), DSD 133B (110 pages).
2. `tools/image/lane2-nd100.sh` on that pack with `nd100-probes/MONSZ.MAC` and `nd100-probes/MONSQ.MAC`: real
   FMAC-1408D, 0 diagnostics each, BRF-LINKER-C01 (`No main entry`, as for the earlier five-page probes).
3. `tools/image/lane2-commands.sh` with `lane2-commands/SSZ.cmds` on the pack step 2 left: DUMP-PROGRAM-REENTRANT
   made MONSZSUB (134B) and MONSQSUB (135B), LIST-REENTRANT `0B 0B`; each run as the subsystem and as the file.

Both probes are MONSV (section 7 of the earlier page) with other lists: code in page 0 (in no area), the words
51001B-51004B at the start of pages 1-4. Columns: case, N (P+1) of the last 323B, Q (a word of page 0, written by
the program), the words at 2000B, 4000B, 6000B, 10000B (pages 1-4), the list word A0.

## 1. MONSZ: the first call names DS1D

Before any 323B: Q := 111, page 3 := 333; 322B SZG and DS1D (` S 000134 S 000132`); then page 1 := 444.

| Case | Subsystem MONSZSUB | File PMONSZ |
|---|---|---|
| 0: before | `0- 000111 051001 051002 000333 051004 000000` | the same |
| 2: 323B (DS1D, 2, 2, 100B, 0, 0) | `2N 000111 000444 142600 124002 050055 000132` | `2N 000111 000444 142600 124002 051004 000132` |
| 3: page 2 := 222 | `3N 000111 000444 000222 124002 050055 000132` | `3N 000111 000444 000222 124002 051004 000132` |
| 4: 323B (SZG, 1, 1, 4, 1, 1) | `4N 000111 051001 000222 172761 051004 000132` | the same |
| 5: 323B (0, 1, 1, 4, 1, 1) | `5N 000111 011546 000222 172761 050055 000132` | the same |

Read:

- Case 2: the area pages 2 and 3 read DS1D's words (142600B, 124002B, as MONSX case 4 read them); the 333 written
  into page 3 is gone. Page 1, a page of the subsystem's own segment outside the areas that the program wrote (444),
  kept the copy. Page 4, a page of its own segment outside the areas not written, read 050055B, the word no one
  wrote (the same word as in MONSV, MONSW, MONSX); as a file it kept the file's 051004B (never in an area). So the
  pages outside the areas went as they go when the first call names the subsystem's own segment (MONSV case 2), and
  the area pages took the segment the call named.
- Case 4: SZG over DS1D (a segment over another one): page 1 SZG's 051001B (the 444 gone), page 4 SZG's 051004B,
  page 2 kept the 222 written under DS1D (as MONSO8 and MONSY), page 3, leaving the areas, a word no one wrote.
- Case 5: back to 0: pages 1 and 4 words no one wrote, page 2 still 222, page 3 as before.

## 2. MONSQ: the same segment over other areas, a written page in both

Before any 323B: Q := 111, page 3 := 333; 322B SQG (` S 000135`).

| Case | Subsystem MONSQSUB | File PMONSQ |
|---|---|---|
| 0: before | `0- 000111 051001 051002 000333 051004 000000` | the same |
| 2: 323B (SQG, 1, 2, 4, 1, 1) | `2N 000111 051001 051002 000333 051004 000135` | the same |
| 3: page 2 := 222 | `3N 000111 051001 000222 000333 051004 000135` | the same |
| 4: 323B (SQG, 2, 1, 4, 1, 1) | `4N 000111 011546 051002 000333 051004 000135` | the same |
| 5: 323B (SQG, 1, 2, 4, 1, 1) | `5N 000111 051001 051002 000333 051004 000135` | the same |

Read:

- Case 4: page 2, in both the first and the second areas and written under the segment (222), read the segment's
  051002B: the copy is not kept. Page 1, leaving the areas (no copy, no swap copy written), read 011546B, the word
  no one wrote. Page 3, in no area, kept 333.
- Case 5: back to the first areas: pages 1 and 2 the segment's words.
- Subsystem and file gave the same lines.

## 3. Built

ndmonlib a08a073 (BUGS M45, M99; test `test_command_line` subsystem_overlay, 2 checks failed before, 0 after):
the subsystem's first 323B with another segment takes the area pages from the call's segment and treats the pages
of its own segment outside the areas as with its own segment; the same segment over other areas gives every area
page the segment's page, a copy the program has of it too. YAML 323B in both copies (NDInsight 516c1dbf).
