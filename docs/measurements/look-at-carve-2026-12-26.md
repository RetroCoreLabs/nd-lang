# LOOK-AT in SINTRAN III L07: carve and lane-2 record (2026-12-26)

For ndmonlib: what a LOOK-AT command needs so that BACKUP-SYSTEM I05's load mode file runs. On sintranx m22 the
mode job stops at `@LOOK-AT SEGMENT DMASEG` with "LOOK-AT: not in sintranx yet". The build waits on Q125, a new
result kind between ndmonlib and sintranx for a LOOK-AT dialogue, which is Ronny's decision.

## Sources

- The carve: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/segments-ref/003-S3CP/003-S3CP.asm`
  (segment 003-S3CP, the command processor, with SYMBOL-1-LIST symbols). The command table row is in
  `.../L-VSX-500/re/command-processor/cmdtable-L07.generated.md`, line 10. GET1L and PUT1L live in common code:
  `.../L-VSX-500/resident/SINTRAN-DATA_commoncode.dis`, around line 6673.
- The manual: ND-60.062.01 (SINTRAN III System Documentation), page 247. Its flow chart is from an older version
  (it lists forms L07 does not have).
- Lane 2: MON lane low's boot 244 (BACKUP-SYSTEM I05 on real SINTRAN III VSX/500 L). The mode job's output file
  (SYSTEM)BACKUP-LOAD-I:OUT was taken off the kept pack.

## What lane 2 printed (boot 244)

The mode file line is `@LOOK-AT SEGMENT DMASEG`, then `132337/0`, then `.`. The output file shows:

```
@LOOK-AT SEGMENT DMASEG
READY:
10/ 000000 1
 000503 .
-END
```

(The `10/` and `1` lines here are as the output file has them. They differ from the mode file's comment line
`132337/0`. Which lines the job really fed is in the output file, not the comment.)

## The code (L07, segment 003-S3CP)

**Entry.** `LOOKA = 112134B`, running to `113045B`. It reads the first parameter with `GPAR` (035720) and looks it
up with `ABLOO` (035351) in the name table at `111522B`. Each entry is 4 words (name, 0, routine, access level),
and the table ends with 177777.

| First parameter | Routine | Access level | Area it sets (word at B-122) |
|---|---|---|---|
| CORE, MEMORY, or none | 112223 | 0 | the user's own segment (from B-117) |
| ALT-MEMORY | 112226 | 0 | the user's segment with bit 15 set |
| SEGMENT | 112263 | 1 | the segment number GPAR read |
| ALT-SEGMENT | 112250 | 1 | that number with bit 15 set |
| COMMON-CODE | 112232 | 2 | 0 |
| PHYSICAL-MEMORY | 112245 | 2 | -2 |
| REGISTERS | 112206 | 1 | -1 (its own loop at 112677, with IRR/IRW) |
| RTCOMMON | 112242 | 1 | 1 |

**SEGMENT checks.**
- A number that is negative, 0, or SGMAX (004015) and up gives "ILLEGAL SEGMENT NUMBER" (text at 112036).
- The number in RTREF+21 gives "ILLEGAL TO LOOK AT CURRENT SEGMENT" (112006).
- 112272-112305 can raise the access level needed. That part is not traced.
- At 112345 the needed level (B-200) is compared with the user's (B-141). Too low gives "PROTECTED" (111772) and
  the command ends. Otherwise it prints "READY:" (111777).
- If the word at B-103 is not 0, it calls MON 3 and MON 4 with A=2.
- The address is then set to 0.

**After READY:** a loop reads one character at a time (112406):
- Spaces are skipped.
- `.` (56B) or `@` (100B) ends the command at once, in any state (112412 to 112600). A number typed just
  before `.` is not stored, because `.` is tested before the state table.
- `*` or `:` prints a new line and the current address (112426).
- Any other character is sorted by `SRCHI` against the list at 111730 into digit, letter, `/` or RETURN (the kinds
  table is at 111745). The register letters at 111762 are P=2 X=7 T=6 A=5 D=1 L=4 S=0 B=3.

The state table is at `113072B`. Each entry is at 4 x state + kind; the top 4 bits are the next state, and the
low 12 bits plus 112503 give the routine.

| State, input | Routine | What it does |
|---|---|---|
| 0, digit | 112503 | reads an octal number (a `-` is allowed, 112067), gives back the stop character, goes to state 1 |
| 1, `/` | 112517 | the number becomes the address; 112544 reads the word with GET1L (X = address, T = area), prints it with ADRZO (040277), prints one space, waits |
| 1, RETURN | 112522 | stores the number: STATX for physical memory, else PUT1L (A = value, X = address, T = area); adds 1 to the address and prints the next word |
| 0, RETURN | 112540 | adds 1 to the address and prints the next word; stores nothing |
| letter, then `/`, number, RETURN | | reads or writes a saved register at 144330 + register number |
| any other | 112631 | prints `?` and a new line, back to state 0 |

**The end (112600).** The area number, with bit 15 cleared, must be below SGMAX and must not be 1, 23B, 47B or
35B. If so, MON 164 (WSEG, save segment) runs with the parameter word at 144057 (GPSEG is at 144056). Then it
prints "-END" (112003) and calls `LAMEN`.

**Reading and writing words.** GET1L (015013) and PUT1L (015016) are in common code. Both end in LDATX/STATX, so
they read and write memory after a page look-up (015067-015144). The segment file is written only by MON 164 at
the `.`; each RETURN changes memory only.

## Boot 244, step by step

1. `10/`: the address becomes 10; the word there, 000000, is printed with one space after it.
2. `1` and RETURN: 1 is stored at 10 by PUT1L. The address becomes 11, and its word, 000503, is printed.
3. `.`: MON 164 saves the segment; "-END" is printed.

Step 2 assumes a RETURN after the `1`; the screen alone does not show it, but the new line before " 000503" fits.

## What a build needs in ndmonlib (waits on Q125)

- DMASEG is an RT-loader segment (made by NEW-SEGMENT in the same mode job), so its words are in
  `MonRtSegment.image` (`include/ndmon/mon_rt.h`). No new storage is needed.
- After READY: the lines must come to LOOK-AT, from the terminal and from a MODE job. ndmonlib has such a route only
  for the RT-LOADER (`MON_COMMAND_RT_LOADER`). A second dialogue needs a new result kind and sintranx code to route
  the lines (Q125).
- To build, test-first: SEGMENT <name or number>, `<octal>/`, a number then RETURN, RETURN alone, and `.`. Every
  other form stops by name.

## NOT VALIDATED

- The space before " 000000": the code prints the octal and then one space. Where the space before it comes from
  (ADRZO or the echo) was not read.
- How SEGMENT takes a name such as DMASEG: GPAR is called with the parameter description X132G (033363), not read.
- The page look-up inside GET1L/PUT1L, and what happens when the segment is not in memory (015162 / 015374).
- Whether GET1L and PUT1L return on error and skip on success; this was read from the layout only.
- The access check at 112272-112305, and what B-117, B-141 and B-103 hold.
- The purpose of the access-level column, read from the compare at 112345, not from a document.
