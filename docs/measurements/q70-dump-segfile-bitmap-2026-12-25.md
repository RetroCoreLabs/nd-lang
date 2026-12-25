# Question 70: RT-LOADER DUMP-SEGFILE-BITMAP, what is known for the build (2026-12-25)

This page collects what a build of DUMP-SEGFILE-BITMAP in sintranx's RT-LOADER needs: what real
SINTRAN prints, where it goes in the NOTIS installs, and what the installers read back. Each point
is marked **READ** (seen in a manual, a lane-2 run or a log) or **NOT READ** (not seen yet).

The question itself, and its options, are on the plan page
(`docs/measurements/test-system-layout-2026-12-13.md`, Question 70). This page does not answer it.

## 1. Where the command is used

- **READ:** the NOTIS DS installer (INSTALL-DS-C, version C02) writes the mode file
  `(SYSTEM)X-COM-001:MODE` and runs it with `(SYSTEM)TEMP-FILE-1D:TEMP` as the output file. The
  mode file is:
  ```
  @SCHEDULE 503
  @RT-LOADER
  DUMP-SEGFILE-BITMAP,,,,
  EXIT
  ```
  Source: the sintranx MON log of run `sx/sds4`, quoted in `notis-lane-2026-12-23.md`, section
  "sintranx DS rerun on ~/m5-sxpin". The installer writes the mode file, so it is the same on lane 2.
- **READ:** the NOTIS ID and RG installs also run `RT-LOADER DUMP-SEG...` with three or four
  commas (`notis-lane-2026-12-23.md`, the ID job list and the RG section).
- **READ:** so the command's printout reaches the installer through the MODE output file
  TEMP-FILE-1D, not through the terminal. The command itself is given with no output file, so it
  prints to its own output, which in a MODE job is that file.
- **NOT READ:** lane 2's TEMP-FILE-1D from the DS step itself. The DS installer writes over the file
  in later steps, so the bitmap text from that step was not kept.

## 2. What real SINTRAN prints

### The manual

- **READ:** ND-60.051.8 *SINTRAN III Real Time Loader*, page 32, in NDInsight
  `Reference-Manuals/ND-60.051.8 EN SINTRAN III - Real Time Loader.md`:
  - The form is `DUMP-SEGFILE-BITMAP <segment file no.> (<output file>)`.
  - There is one bit for each page of the segment file. Each 16-bit word is printed in octal.
    A 1 bit is a used page and a 0 bit is a free page.
  - If no segment file number is given, all four segment files are printed. If no output file is
    given, the output goes to the terminal.
  - The manual's example ends with three totals and `SEGMENT FILE NO.  n NOT DEFINED` for files
    that are not there.
- **READ:** the same manual's REORGANIZE-SEGMENT-FILE example shows the form
  `DUMP-SEGFILE-BITMAP 0.`, and the note that the last word is not 0 unless the segment file size
  is a multiple of 16.
- **READ:** ND-896058-2-EN, report 172 A: "If number of continuous free pages on segment file is
  > 1000000, number of continuous free pages listed is 0." (a known fault of the real command).

### Measured on lane 2 (run `l2/nrg3`, the RG install's pack `wp1w-dsid.img`)

- **READ:** the whole console from `@RT-LOADER` through `EXIT`, byte for byte, is
  `notis-lane-calls-2026-12-24/rtl-dump-segfile-bitmap-screen.txt` (313 lines, md5
  ac4ff00933ef8707a5780ad87c814d77). The output written to a file is in
  `rtl-bitmap-file-0.SYMB` and `rtl-bitmap-file-all.SYMB` in the same folder.
- **READ:** the layout lane 2 prints for `DUMP-SEGFILE-BITMAP,,,,`, the DS form:
  - `SEGMENT FILE NO:  n` heads each segment file. The measured header has `NO:` with a colon,
    which differs from the manual's `NO.:`.
  - Each row is an octal page offset, right-aligned in 6 places, then up to 8 six-digit octal
    words, each with one space before it. The offset steps by 200 (octal), which is 8 words of 16 pages each.
  - Then three totals, octal, right-aligned:
    `NUMBER OF PAGES IN SEGMENT FILE:`, `FREE PAGES ON SEGMENT FILE:`,
    `NUMBER OF CONTINUOUS FREE PAGES:`.
  - The segment file that is not defined: a blank line, `SEGMENT FILE NO.   3 NOT DEFINED`
    (with `NO.`), and a blank line.
- **READ:** the totals on that pack, all octal:

  | Segment file | Pages | Free | Longest free run |
  |---|---|---|---|
  | 0 | 23420 | 74 | 35 |
  | 1 | 764 | 177 | 177 |
  | 2 | 1750 | 1750 | 1750 |
  | 3 | not defined | | |

- **READ:** `0,TERMINAL` prints only segment file 0, after two blank lines and with no header line.
  A file as output prints nothing on the screen.
- **NOT READ:** that the free counts agree with the zero bits in the map.
- **NOT READ:** the bitmap of the DS install's own pack (`wp1w.img`). nrg3 ran on `wp1w-dsid.img`,
  which is a later state of the same pack line.

## 3. What the DS installer reads back before "Segment files OK!"

- **READ:** in lane 2's run `l2/ndsv9` (`emulator.err`, lines 90500-92200), after the bitmap job
  the installer's program (DS-XCOM) makes these calls, all from the same places:
  - a 50B open at P=103325;
  - two 117B at P=103567 with D=177777;
  - a 43B;
  - two more 50B opens;
  - ten 117B at P=103567 with A=000414 D=000377 T=020267;
  - a 50B, then one more 117B with the same registers;
  - a 43B.

  Then it prints `Segment files OK!`.
- **NOT READ:** which file each 50B opens. The trace has no file names.
- **NOT READ:** what the 117B reads return, and which line or number of the printout the installer
  tests. The trace has no buffer contents.
- **Planned:** boot 6, run A (MON lane low, the DS watch with the debugger) breaks at 103324B (50B,
  to read the name) and 103566B (117B, to dump the buffer). That settles both.
- **NOT READ:** what the installer prints when the space is too small. No run has had too little
  space.

## 4. What sintranx does today

- **READ:** sintranx m11 (md5 35ba84c43e40a94a8641eeecee9251b0), run `sx/sds11`, writes this to
  TEMP-FILE-1D (kept in WSL `~/notis-lane/sx/sds11/TEMP-FILE-1D.TEMP`):
  ```
  *DUMP-SEGFILE-BITMAP,,,,
  RT-LOADER: the command DUMP-SEGFILE-BITMAP is not built
  EXIT
  ILLEGAL COMMAND
   *** BATCH JOB ABORTED ***
  ```
  The installer then returns to `@` with no message. The same stop was seen on m5 and m7.
- **READ:** the stop is in ndmonlib `src/support/mon_rt_loader.c`, lines 1371-1390 of the copy in
  `~/m7-sxpin`. It writes the bitmap only for segment files 3 and 4 to TERMINAL.
- **NOT READ:** where sintranx would take the bitmap from. Its segment table is the test root's
  `SEGMENTS.JSON`, and that is Question 75's subject (a full table read from a real pack, or not).

## 5. What a build needs, in order

1. The answer to Question 70.
2. Run A of boot 6, to learn what the installer reads and tests (section 3).
3. The layout above (section 2), with a test that compares against
   `rtl-dump-segfile-bitmap-screen.txt` byte for byte.
4. A source for the bit map and the totals that is not made up (Question 75).
