# Quiet programs that loop in their own code (2026-12-25)

Four programs from the documentation lane's quiet-program list make no MON call for a long time,
or repeat the same few calls. This page says what each one runs and why it goes round.

Marks on every line:

- **[measured]**: seen in a run.
- **[read]**: read in a file, a carve or the source.
- **[NOT VALIDATED]**: not checked.

All numbers are octal.

How the runs were made. nd100x's own shell (nd100x 0c2b5b5, ndmonlib 0464313), with the CPU trace
(`-t`) and `--mon-log`, on a private copy of the sintranx test root. sintranx has no CPU trace
switch yet (Q110), so the shell stands in for it. The shell shows the same MON calls as the
documentation lane's sintranx runs [measured].

## 1. TF-UTIL-N09, WP-RES-N09, WP-SPOL-N09 (user NOTIS)

The three files have the same first 120 words of code. Only the header words 0-10 differ [read].

The loop, in the order the trace shows it [measured]:

| Address | What happens |
|---|---|
| 000012 | MON 34B, then MON 33B at 000014 |
| 000045 | MON 27B GetRTDescr, buffer at 000026. sintranx writes U18 = 100016B, U20 = 0, U21 = 0 |
| 000050-000053 | `SAX 26; LDA 20,X` reads U20 (RSEGM, the program's reentrant segment) = 0, and stores it as SegmentNo in the 323B list at 000020 |
| 000056 | JPL I to 000266, which fills the list: (0, page 0, 26 pages, page 100, 0 pages) |
| 000303 | MON 323B SegmentOverlay, P+1. With SegmentNo 0 and RSEGM 0 it writes the swap copy and leaves memory as it was |
| 000304-000312 | the code ends in EXIT, back to L = 000057 |
| 000057 | `JMP I *-45` jumps through word 000002. That word is 0 in the file, so the program goes to 000000, then JMP 12, and starts again |

- The rate is 128 rounds in 30 s in the shell [measured]. The documentation lane gives about 600 a second on sintranx [NOT VALIDATED by me].
- What the code means [read]: the program puts its own reentrant segment over pages 0-25 (its own start-up code) and enters through word 2 of that segment. With no segment, word 2 is still its own 0, so it starts again.
- Owner [read]: the RSEGM that 27B gives back (0). It is not the CPU.
- Whether real SINTRAN gives these programs an RSEGM that is not 0 [NOT VALIDATED]. Boot 130 reads it.

## 2. WERRA-TEXT-PROC (user OTS-CRS-SOURC-1)

Header [read]: start 026242, restart 026242, bank 1 from 026231 to 120676.

The trace, in order [measured]:

| Address | What happens |
|---|---|
| 026243 | JPL I to 120141 |
| 120141 | JXZ, X = 0, goes to 120145 |
| 120145 | `ORA *0`, A = 074000 |
| 120146 | MON 34B |
| 120147 | `RADD CM1 CLD DX`, X = 177777 |
| 120150 | `LDA 3,X` reads word 000002, which is 0 |
| 120151 | `BSKP ONE 2 DA` does not skip, because bit 2 is 0 |
| 120152 | `JMP *0` jumps to itself, for ever. This is the ESCAPE address 120152 |

- In a 4 s trace, 929992 of 930000 instructions were this jump [measured].
- Word 000002 is in page 0, below the first word the program loads (026231), so the file puts nothing there [read].
- Owner [read]: the program, which decides on that word. It is not the CPU.
- What real SINTRAN gives at word 000002 of a page the program never loads [NOT VALIDATED].
  - The only lane-2 measurements of never-written pages cover pages 1-4: 011546B, 044602B, 172761B and 050055B. See `reentrant-subsystem-start-2026-12-09.md` section 7 [read]. Page 0 was not measured.
  - Boot 130 reads it.

## 3. How @ starts a name: RECOVER first looks in the reentrant table

From the L07 carve, S3CP segment `003-S3CP.asm`, and the note `ITEM6-PROGRAM-START-RECOVER.md` in
NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/`:

- A word at @ that is not a command runs RECOVER (070134) [read].
- RECOVER looks the name up in the reentrant-subsystem table (044002) FIRST. Only when it is not found does it go to the program-file path at 070374 [read].
- So a name NOTIS has set up as a reentrant subsystem starts that subsystem, and the `:PROG` file is not opened [read].
- Whether lane 2's base8 has these names in the table [NOT VALIDATED]. Boot 130 starts with LIST-REENTRANT.

## 4. The program-file path calls MON 167B

The program-file path at 070374, read in order [read]:

| Address | What happens |
|---|---|
| 070377 | MON 50, open the file |
| 070407-070413 | a test on the file's status word |
| 070414 | LDT, the file number |
| 070415 | `LDA 75`, A = the pool word at 070512 = 145702 |
| 070416 | MON 167B AttachSegment (REENT) |
| 070417 | JPL I to 021140 (LAMDI) |
| 070421 | MON 117, read from the file |

- 145702 is the label PAREE in SYMBOL-1-LIST, inside S3CP [read]. In the carved image (`003-S3CP.bin`, load base 30000) PAREE and the next word (PWSBC) are 000000 [read].
- S3CP has three MON 167B calls, at 046621, 067255 and 070416. All three take A from a pool word that holds 145702 [read].
- A scan of S3CP for instructions that reach PAREE by an address in the instruction (direct or indirect) found only these loads and one pool word at 070520. No such instruction stores into PAREE [read].
  - A store through X or B, or from another segment [NOT VALIDATED].
- 167B reads one parameter (GET1). Segment number 0 sets RSEGM to 0 and nothing else [read, from the ndmonlib 167B handler header, carved from REENT 067623]. I did not read GET1 myself.
- If PAREE is 0 when the program starts, GET1 reads the parameter at address 0 of S3CP's space. That word is not in the carved image, so the segment number the `:PROG` start gives 167B [NOT VALIDATED].
- Indirect evidence for RSEGM 0 on a `:PROG` start [read, other lanes' measurement]: the 27B handler header says PLANC-100-A-I01 and -B-I01 on lane 2 read U20 and gave 323B a SegmentNo of 0.

## 5. Not read

- **LAMDI (021140)** [NOT VALIDATED]. No carve gives its code. In the S3RTFIL carve that address is all zeros, and ten other segments have different code there. Which segment is mapped at 021140 while S3CP runs is not known, so whether LAMDI writes RSEGM is not known.
- **After MON 117** (070423-070465) [read / NOT VALIDATED]. No instruction stores into the RT description directly [read]. The routines it calls through pool words at 070515, 070520 and others are not read [NOT VALIDATED].

## 6. What boot 130 reads

Row `MLB130`, queued by MON lane low [read, its queue note]:

1. LIST-REENTRANT.
2. WERRA-TEXT-PROC. Stop at 120151: A, and word 000002 of the program's own space.
3. TF-UTIL-N09 by its bare name, then `(SYSTEM)TF-UTIL-N09:PROG`.
   - Stop at 000046 (after MON 27B): the 27B buffer at 000026, word 20 (RSEGM).
   - Stop at 070416 (the MON 167B on the `:PROG` path): A, T, the words A points at, and the page table (PCR).

Results go to `~/mlow-keep/b130-dbg.txt`. Not run yet [NOT VALIDATED].
