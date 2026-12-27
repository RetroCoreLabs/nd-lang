# MON 406B AccessRTCommon (RWRTC): the L07 carve, and the probe that measures it (MON lane high, 2026-12-27)

Why: question 64 asks whether ndmonlib should keep an RT common area. If the answer is yes, 406B is the call that
reads and writes that area, so this page has what the carve shows and the probe that measures it. ndmonlib BUGS M255
holds the RT LOADER side.

## What is measured

The RT LOADER's `WRITE-SEGMENT 0,,` on base8 (nd-lang command file MWS0 2026-12-23, boot 627 2026-12-27, the same
bytes):

    RTCOMMON LOGICAL ADDRESS AREA ON PIT.1:  164000 177777
    FIRST PHYSICAL PAGE IN RTCOMMON:          14072
    NUMBER OF PAGES IN RTCOMMON:                  6

Nothing about 406B itself has been measured.

## The manual (406B_AccessRTCommon.yaml, ND-860228.2)

Parameters: Func (0 read, 1 write), RTCommon (an ND-100 16-bit word address), NoOfBytes, Buffer. It is a call for ND-500
programs. RT common is the part of physical memory where RT programs exchange data.

## The carve (L07 VSX-500, NDInsight tools/sintran-segment-carver/versions/L-VSX-500/re)

- `MON-CALL-INDEX.md` has no row for 406B; it lists only the ND-100 calls.
- `030-S3SM5-routine-map.md` gives the ND-500 monitor's entry table: `406=0xBA6C`, which is 135154B in 030-S3SM5. The
  map's own note says "Slot present; body not decoded (INFERRED)".
- The body is 135154B-135222B in `030-S3SM5.dis`. It is followed by ten address words at 135223B-135234B, and 407B starts
  at 135235B (`407=0xBA9D`). The names below come from `030-S3SM5.ghidra-symbols.txt` (hex addresses):

| Word | Address | Name |
|---|---|---|
| 135223B | 063746B | GETDW |
| 135224B | 065736B | EINMC |
| 135225B | 053667B | RCHDM |
| 135226B | 066061B | MILME |
| 135227B | 063647B | GETBY |
| 135230B | 036003B | (no name in the list) |
| 135231B | 004414B | (no name in the list) |
| 135232B | 166654B | (no name in the list) |
| 135233B | 036545B | (no name in the list) |
| 135234B | 065331B | MONZR |

The instructions, in order (read from the disassembly; what each named routine does has NOT been read):

1. 135154B-135164B: `LDD ,X 100`, then a test. If the high word is not 0, or (by my reading of `SKP IF DT MLST SD`)
   the low word is above 43B, the word stored in B-200 is 43B; otherwise it is the low word. So B-200 seems to be a
   count capped at 43B. Which parameter X+100 holds, and the skip direction, are NOT VALIDATED.
2. 135165B-135172B: A:D := the double word at X+40, plus 4; `JPL I` GETDW. Its normal return goes to EINMC; its skip
   return goes on.
3. 135173B-135177B: T := B-200; `JPL I` RCHDM, whose normal return goes to MILME. On a skip, `JPL I` GETBY, whose
   normal return goes to EINMC.
4. 135200B-135211B: A:D := B-65; `JPL I` 036003B; A is stored in B-66; T := A; X := B-200; `SAA 47`; `SBYT`;
   `JPL I` 004414B; T := B-66; `JPL I` 166654B.
5. Ends: the normal return of 166654B goes to 135213B (T := 0, `JPL I` 036545B, A := 0, `JMP I` MONZR); its skip
   return goes to 135217B (the same, but `JMP I` EINMC).

Not found in this body: the 164000B-177777B range, a Func 0/1 test, or any physical page. They must be in the
unnamed routines at 036003B, 004414B, 166654B and 036545B, or on the ND-100 side. Three of the four (036003B, 004414B, 036545B) are below
the segment's own code (next section).

## Where the four unnamed routines are (looked for, not found)

- 030-S3SM5's disassembly covers 040000B-177777B. 036003B, 004414B and 036545B are below it, so they are code that
  another segment puts on the same page table.
- In `resident/SINTRAN-DATA_commoncode.dis`, the only other carve that has those addresses, the words there are 000000B,
  150401B (IOF) and 177777B. Those are not the starts of routines, so that file is not what runs there.
- Which segment fills 000000B-037777B under 030-S3SM5 was not found in the carve's notes.
- 166654B is inside 030-S3SM5 (166654B-166717B, with its own address words at 166720B-166732B). Other code calls it
  too: 166646B is `JPL I` to it. Read 2026-12-27:
  - The address words, named from the symbol list: 8RENT (044030B), 036450B (no name), 165531B (no name), 002102B,
    001060B, GETNA (064234B), NAMPR (070023B), GETDS (064265B), N5FAT (043660B), 036545B (the same unnamed routine
    406B ends with), 8RLEA (044054B).
  - The start: `STF ,B -54` (T, A and D kept at B-54), A := L, `JPL I` 8RENT; T := 0, `JPL I` 036450B; A := 0; A :=
    B-100, `JPL I` 165531B. Normal return: X := T, compare A with word 31B, and on equal `JPL I` GETNA. Skip return:
    compare A with B-60; equal goes to 166705B (`MIN ,B -74`), not equal loads word 33B into A.
  - Both ends store A in B-77 (the ND-500 caller's A, as EINMC's "A := B-77" suggests), then T := 0, `JPL I` 036545B,
    A := 0, `JMP I` 8RLEA.
  - The names (GETNA, GETDS, NAMPR: name and descriptor routines) do not look like RT common work. So 166654B is
    probably a shared routine and not the 406B copy itself (GUESS, NOT VALIDATED). The pairs 8RENT/8RLEA and
    036450B/036545B look like an enter and leave around it, also NOT VALIDATED.
- The way to settle it is a measurement: a debugger stop at 135154B (the 406B entry; the 413B entry stop at 133020B
  worked in boot 649), then the page-table register at the stop and the code at 036003B, 004414B and 036545B read
  through that page table.

## The probe

- `tools/image/nd500-probes/M406R.PLNC`: a direct monitor call (`DEFINE-ENTRY RW 37000000406B P`, as G206A), so the
  Monitor Call Package cannot refuse it with -2 as it does 321B and 432B. Six calls, each printing R or N, ERRCODE,
  the routine value and the two buffer words (8 bytes) in octal:
  read at 164000B, write the words 10111213B and 14151617B there, read it back, read at 177776B (running past the end), read at 100B
  (outside RT common), and function 2.
- `tools/image/lane2-commands/MHR-406R.cmds`: the RT LOADER's `WRITE-SEGMENT 0,,` before and after `ND M406R`, on a
  fresh base8 as SYSTEM with the MON trace on.

The answers decide what ndmonlib builds, if Ronny chooses option (a) in question 64: the error codes, whether the
count is in bytes, what a write leaves for the next read, and what happens at the edge.
