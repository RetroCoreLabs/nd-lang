# Name lengths and directory names in the L07 command processor and file system: the carve (2026-12-25)

MON lane high. Static carve of SINTRAN III VSX/500 L07, written up before three lane-2 boots report: boot 119
(a 17-character reentrant name), boot 103 (DIRECTORY-STATISTICS with a short name) and boot 117 (ENTER-DIRECTORY
with a short name). Nothing is built from this page until those boots report. All numbers are octal.

Marks: **[V]** read in the bytes or the carved listing; **[I]** inferred from the code, not run; **[OPEN]** not read.
Sources (NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/`): `re/003-S3CP.dis` and `segments/003-S3CP.bin`
(S3CP, load address 030000); `re/command-processor/S3CP-PARSER/CLPAR.md`, `GPAR.md`, `LOOKUP.md`;
`re/command-processor/REENTRANT-TABLE.md`; `re/file-system-s3fs/routines/141531-DIRST/DIRST.ASM`;
`re/kernel-carving/ENDIR-COMPLETE/ENDIR-COMPLETE.ASM`.

## 1. TOO LONG PARAMETER (error 44)

- [V] It is raised in one place: CLPAR, the parameter reader of the file-system commands (S3FS), for string
  parameters (SA, SU, SF, SS). The caller gives the buffer size in characters in T. A parameter that ends at its
  `'` inside T characters, or that is exactly T characters long, is taken; one more character gives error 44
  (CLPAR.md section 5, 045220-045347).
- [V] GPAR, the reader the S3CP commands use (RECOVER, DUMP-PROGRAM-REENTRANT and others), has no length test of its
  own for a string: it copies up to space, comma or CR into the buffer at 145116. Only the line buffer's limit of
  104 characters applies (GPAR.md section 5).
- [V] The command line itself: CREAD stops at index 150 of the line buffer, 104 characters
  (ITEM1-MAIN-COMMAND-LOOP.md).
- A command or program name typed at @: the lookup (COMAB/ABLOO 035344/035351, compare ABL1 035457) is not read in
  full, and no length test was found in what is read [OPEN in the carve]. **Already measured on lane 2** (found
  after this page was first written, in the comment of ndmonlib src/support/mon_command.c above the program-name
  check): 17, 21 and 25 characters at @ gave "NAME", CR LF, TOO LONG PARAMETER (MON lane low, ~/laneB-keep/qlen,
  2026-12-23), and NOTIS-CALC-SW-D03, a subsystem LIST-REENTRANT listed, gave TOO LONG PARAMETER too (application
  lane, 2026-12-23, as that comment says; the folder it names, ~/app-l2/nclseg, is no longer on disk). The
  application lane checked ~/laneB-keep/qlen itself: ABCDEFGHIJKLMNOPQ, 17 characters, gives TOO LONG PARAMETER at
  @. A lane-2 run of the name itself is on disk in WSL ~/silent-lane/nc/out/transcript.txt (SINTRAN III VSX/500 L on
  nd100x, user LANE2, 2026-12-25 03:27; row ~/silent-lane/nc/nc.cmds), lines 54-59: NOTIS-CALC-SW-D03 typed at @
  printed "NOTIS-CALC-SW-D03" in quotes, TOO LONG PARAMETER, an empty line, @. Whether that pack's reentrant table
  held the name is not in that transcript. So at @ the limit is 16 and comes before the reentrant table; which code gives
  it is not read. ndmonlib already answers so. Boot 119 measures the same case again.

## 2. DUMP-REENTRANT, DUMP-PROGRAM-REENTRANT, DEFINE-REENTRANT-PROGRAM: the stored name (S3CP 046104-046175)

- [V] The three commands share one body (046117), with a kind word in B-173 (2, 1, 0). Kinds 0-2 call GPAR
  (046125-046126, the pointer at 046177 = 035720). Which descriptor its prompt text gives (S or another) [OPEN].
- [V] 046127-046133: the table is full when M[044000] equals 044456; that goes to 046535.
- [V] 046135-046175: the name is copied two characters to a word through the reader 027227. A counter B-175 starts
  at -23 (that is -19 decimal) and is raised by one for every character read, the closing `'` included. When it
  reaches 0 (MIN skips) the code jumps through 046205 to 046535. The loop ends when either character of a pair is
  `'`, so for an even-length name the character after the `'` is read too.
- [V] 046535: `LDA 25` loads the word at 046562 = 033040, the text `$TOO LONG SUBSYSTEM NAME$` (read from
  003-S3CP.bin), and it goes to the message call (046540-046543, MON 64).
- So [I, from the count, not run]: a name of up to **17 characters** is stored. 18 characters or more gives
  **TOO LONG SUBSYSTEM NAME**, and nothing is stored.
  - For 17 characters the `'` is the 18th read.
  - For 16 characters the `'` is the 17th read and one more character is read after it: 18 reads.
  - For 18 characters the 19th read takes the counter to 0.
- [V] After the loop, 046172-046174 add 23 back, so B-175 holds the number of characters read.
- [V] The other texts at 046535-046537 (from the same pool): 046563 = 033013 `NAME ALREADY USED ON REENTRANT
  SUBSYSTEM` (the duplicate check, ABLOO at 046306); 046560 = 032754 `NO SUCH REENTRANT SEGMENT`; 046561 = 032663
  `$ERROR DETECTED BY RT-LOADER IN BUILDING SEGMENT`.
- LIST-REENTRANT prints the stored name from word 0 of the record up to its `'` (REENTRANT-TABLE.md), so a
  17-character name is printed whole [I].

What this means for ndmonlib [I]: the table may hold a 17-character name (DUMP-PROGRAM-REENTRANT takes it), but @ refuses
it with TOO LONG PARAMETER, as lane 2 did (section 1). So NOTIS-CALC-SW-D03 cannot be started at @ on real SINTRAN
either; ndmonlib's 16-character refusal at @ is right.

## 3. DIRECTORY-STATISTICS (DIRST, S3FS 141531)

- [V] 141550-141555: the directory name is read with CLPAR, T = 20 (16 characters). So 17 or more characters give
  TOO LONG PARAMETER.
- [V] 141556-141563: then the output file (COLFI) and OUTRC.
- [V] 141566-141575: a loop over the directory indexes. B-61 is the index and B-63 the place in the table. Each
  entry is fetched with GDIRT (050124). At the end of the table it goes to 142541: MIN B4 (the skip return), CLOUT.
- [V] 141576-141605: bit tests on the entry (170, 130, and B-60) before the compare. What the bits are [OPEN].
- [V] 141610-141620: COMPS (041552) compares the typed name with the entry's name, T = 20.
  - Return +0 goes to 142527: the next index.
  - Returns +1 and +2 both go to 141642: the statistics of that directory are printed.
- [V] 142523 -> 142534-142540: after a directory is printed the loop goes on with the next index.
- So [I, not run]:
  - A short name prints the statistics of **every** entered directory it shortens, one after another. There is no
    AMBIGUOUS DIRECTORY NAME here, unlike GDIRI (047402, which mon_directory_find follows).
  - A name that matches nothing prints no statistics and still takes the skip return, with no error.
  - An empty name matches every directory, if COMPS treats an empty name as matching any name, as ndmonlib's
    mon_sintran_comps does.
- Which COMPS return means a whole match and which a short one does not matter here: both print. That ndmonlib's
  return order 0/1/2 is COMPS's is [I].

For the build [I]: DIRECTORY-STATISTICS must not take mon_directory_find's answer (one directory, or 027 for more
than one). It needs its own walk over the entered directories with the same COMPS compare (mon_sintran_comps),
printing each match. The one shared compare stays; only the walk differs.

## 4. ENTER-DIRECTORY (ENDIR, S3FS 140176)

- [V] 140210-140212: the directory name is read with CLPAR, T = 20 (16 characters); 17 or more give TOO LONG
  PARAMETER. Then the device name (132072) and the unit.
- [V] 140222: GDIRE (131732) reads the directory record from the unit.
- [V] 140326-140353: the first byte of the label on the unit is tested:
  - a letter A-Z or a digit 0-9 goes on to 140354;
  - else it must be `-` (055), or the code goes to 140773 and error **40B**.
- [V] 140354-140361: COMPS compares the typed name with the label on the unit, T = 20. Return +0 goes to 140773:
  error 40B. The other returns go on.
- [V, per ENDIR-COMPLETE.ASM] 140363-140371: GDIRI (047402) with the name. A directory of that name already
  entered gives error **32B**, else the mount (CHDSI 037763) follows.
- So [I, not run]:
  - A short name of the label on the unit (any name COMPS takes, as for DIRECTORY-STATISTICS) enters the directory.
  - A name that is not a start of the label gives 40B.
- [OPEN] Whether an empty typed name is taken (COMPS with an empty name) and which name the entered directory gets:
  the label, or the name as typed. The copy at 140372-140376 (20 words from the record + 40) suggests the label
  [I].

## 5. What the boots decide

| Boot | Question | Carve's answer |
|---|---|---|
| 119 | a 17-character reentrant name: stored? started at @? | stored [I]; @ gives TOO LONG PARAMETER (already measured 2026-12-23) |
| 103 | DIRECTORY-STATISTICS with a short name, with two names that shorten, with no match | every match printed; nothing printed and no error for no match [I] |
| 117 | ENTER-DIRECTORY with a short name of the label | taken; not a start gives 40B [I] |

## 6. The program start at @: the order, MON 167, and the ND-500 standard domains

Asked by the coordinator from the instruction lane's carve (NDInsight .../re/command-processor/ITEM6-PROGRAM-START-RECOVER.md).

SINTRAN III L07 (S3CP), read again here:
- [V] RECOVER 070134B: a word that is no command goes to the reentrant-subsystem table (044002B, ABLOO) first, and only
  when it is not there to 070374B (ITEM6 lines 20-38).
- [V] 070374B-070400B: MON 50 OPEN with X = the name (B-143) and T = 3.
- [V] 070401B-070413B: two checks on the open file (the routine at 070510B, then word 3 AND the literal at 070511B);
  either one failing goes to 070350B with A = 133B.
- [V] 070414B-070416B: T = the file number (B-100), A = the word at 070512B = 145702B, MON 167 (AttachSegment).
  - What the parameter at 145702B holds, so which segment 167 is given, is [OPEN]: it is S3CP's runtime data, not in
    the carved image.
  - Boot 130 (row MLB130) reads A and the words at A at a debugger stop on 070416B.
- [V] 070417B-070421B: then the routine at 070513B (resident 021140B, LAMDI), and MON 117 (read from the file) with A =
  145774B.
- [V] The reentrant table holds the ND-500 standard domains too: records with word 1 = 177777B, which LIST-REENTRANT
  prints as "ND-500 STANDARD DOMAIN: name" (REENTRANT-TABLE.md). Lane 2 boot 17 printed that line for
  LINKAGE-LOADER on the FORTRAN500 pack (WSL ~/mlow-keep/b17-transcript.txt line 57).
- [OPEN] What RECOVER does when ABLOO finds such a record: the path for a record with word 1 = 177777B (070002B per
  the ndmonlib comment below) is not read. So whether LINKAGE-LOADER typed at the ND-100 @ starts the ND-500 domain is
  not measured.

ndmonlib (WSL ~/repos/ndmonlib, src/support/mon_command.c, around lines 1840-1960, read 2026-12-25):
- [V] The order is the same as SINTRAN's: the 16-character check, then reentrant_lookup (the table, as COMAB/ABLOO),
  and only when it is not found, mon_file_find_program.
- [V] reentrant_lookup walks only MonSegmentTable.reentrant, the subsystems DUMP-PROGRAM-REENTRANT made. Its comment
  says "070002B (record word 1 177777B, the ND-500 standard domains) has no record here". So the ND-500 standard
  domains (ndmonlib keeps them apart, in SINTRANX/STANDARD-DOMAINS.json, mon_standard_domains.c) are not looked up at
  @. A name that is only a standard domain goes on to the file look-up, and gives NO SUCH FILE NAME.
  - This is what sintranx m17 printed for LINKAGE-LOADER at @.
  - Two gaps, both [V]: the look-up at @ never asks the standard-domain table, and the test root
    (~/sintranx-test/root) holds no SINTRANX/STANDARD-DOMAINS.json at all (find, depth 4).
  - So it is a build question as well as a root one. And it is not buildable yet: what real SINTRAN does at @ with a
    standard-domain name is the OPEN line above.
- [V] No MON 167 step in the file path: mon_command.c's program start does no AttachSegment (or the equivalent RSEGM
  change) before the program is read. Whether that matters depends on what 145702B holds (boot 130). If it holds 0,
  167 detaches any segment (M151: 0 clears the bitmap and sets RSEGM 0), and a program start in ndmonlib begins with
  RSEGM 0 already (BUGS M224).
  - Not checked: that every caller of the program start in ndmonlib, nd100x and sintranx begins with RSEGM 0.

## 7. Measured on lane 2: boots 125, 128 and 129 (MON lane low, 2026-12-25, as SYSTEM on base8 copies)

The screen records are in WSL `~/mlow-keep/b125-transcript.txt`, `b128-transcript.txt` and `b129-transcript.txt`.

Boot 129 (row MHR4):
- ENTER-DIRECTORY QQWRONG,FLOPPY-DISC-1,0 printed DIRECTORY NOT ON SPECIFIED UNIT.
- ENTER-DIRECTORY 210691,FLOPPY-DISC-1,0 was taken: the floppy was entered with a short name. LIST-DIRECTORIES-ENTERED
  then showed "DIR INDEX 40 : FLOPPY-DISC-1 UNIT 0 : 210691D04-XX-01D".
  - In ndmonlib this is the host's enter_dir (sintranx), not ndmonlib code.
- DIRECTORY-STATISTICS ,TERMINAL printed both directories' blocks, PACK-ONE first.
- DIRECTORY-STATISTICS 210691D04-XX-01DX (17 characters) printed TOO LONG PARAMETER. Without the X it printed the
  floppy's block alone. This was at @. From a program, ndmonlib still stops by name on a name that is not an entered
  one in full.
- DUMP-PROGRAM-REENTRANT with a 17-character name was taken silently. LIST-REENTRANT showed it on segment 132B. An
  18-character name printed TOO LONG SUBSYSTEM NAME. ndmonlib already does both (MON_REENTRANT_NAME_MAX).

Boot 125 (row MHR1, probe LF317, an ND-100 program):
- 317B "LIST-FILES LF317,," printed the two FILE lines, as at @. It came back at P+1 with A D T X as loaded (A 23B,
  the text's address; D 1, T 2, X 3).
- 317B "LIST-FILES ZQNONE,," printed nothing. It came back at P+1 the same way.
- ndmonlib already does both from an ND-100 program: 317B goes through 70B's path (list_files_from_program).
- The ND-500 form, which is ndmonlib BUGS M221, was not measured here. Row MHR8 (probe nd500-probes/M317L.PLNC,
  boot 143) measures it.

Boot 128 (row MHR3, probes M252E and M2SOF):
- 252B with T 377B, T -2 and T -1 (A 0) each took the skip, with A and T as loaded.
  - What they closed is not shown: the 43B after them skips for a number that is not open too.
  - One clue: ZQBEA got file number 101B first, so 100B (the terminal's scratch file) was in use. After 252B T -2, the
    next 50B gave ZQBEB 100B. So T -2 freed at least 100B.
  - Row MHR7 (probe M252F, boot 139) asks with 62B after each.
- 216B on a file open for read came back at P+1 with A 105B. That was carved (DWOBJ 104632B) and is now measured.
- 216B with word 17B plus one, on the closed file, took the skip; 215B then read word 17B as 1.
  - ndmonlib does not keep word 17B and stops by name on a change to it; that was already known from boot 41.
