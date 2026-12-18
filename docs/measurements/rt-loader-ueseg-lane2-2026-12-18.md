# RT LOADER for User Environment's UEXPS on lane 2 (2026-12-18)

Two runs on lane 2 (`tools/image/lane2-commands.sh`):
- the base pack is `~/core36-work/wp2/ND5000.IMG`;
- the work user is SYSTEM;
- `UE-PSERVER-C03:PROG` was put on SYSTEM. It is a two-bank :PROG: Bank 1 is 0 to 76762B, Bank 2 is
  0 to 153430B.

The lines are those of `xmsg-200b-plan-2026-12-18.md` section 9, step 2.

## Run UE1 (capitals)

| Typed | Lane 2 |
|---|---|
| `NEW-SEGMENT UESEG,,DM,,,` | `NEW SEGMENT NO:   143` |
| `READ-PROGFILE (SYSTEM)UE-PSERVER-C03,UESEG,,` | the prompt |
| `DECLARE-PROGRAM UEXPS,,` | the prompt |
| `END-LOAD` | the prompt |
| `CHANGE-RT-DESCR UEXPS 101 UESEG,,0,,2,,,` | the prompt |
| `WRITE-SEGMENT UESEG,,,` | the table, line `   143 UESEG        0 277777 21214    0    0   1  RFW   DEMAND` |
| `LIST-SEGMENT UESEG` | `NO SUCH FILE NAME` / `PARAMETER NO.  1 IS ILLEGAL` (LIST-SEGMENT is not an RT LOADER command here) |
| `NEW-SEGMENT UESEG2,,DM,,,` then `WRITE-SEGMENT UESEG2,,,` | `NEW SEGMENT NO:   144`, then `SEGMENT NOT USED` |
| `CLEAR-SEGMENT UESEG2` | `SEGMENT NOT USED` |
| `EXIT-LOADER`, `LIST-RT-DESCRIPTION UEXPS` | PASSIVE; INITIAL `143B 0B`, NPIT `2B`, APIT `1B`, RING `0`, PRIORITY `101B`; ACTUAL `0B 0B 0B 0B 0 101B`; `START ADDRESS: 0B`; registers 0 |
| `RT UEXPS` | CR LF, then on the console: `ERROR * 15B:16B * 1988-12-16 09:36:00 * UEXPS.47326B` / `SINTRAN III Runtime System` / `Outside segment bounds` / `Page number...........277B` |
| `LIST-RT-DESCRIPTION UEXPS` (10 s later) | PASSIVE; ACTUAL `143B 0B 2B 1B 0 101B`; `START ADDRESS: 0B   LAST STARTED: 37 SECS`; P 047326 X 0 T 020124 A 0 D 012050 L 0 S 000100 B 0 |

So, on lane 2:
- UEXPS starts at 0B on page tables 2 (normal) and 1 (alternative), ring 0.
- After some instructions it fails with "Outside segment bounds", page 277B, at 47326B, and is
  PASSIVE again.
- The segment as WRITE-SEGMENT shows it is 0 to 277777B, with page table 1.

Not measured: which of the two banks the program sees through which page table, and why page
277B is outside the segment's bounds.

The MASS ADDR. here is 21214B. COSPOOL and TCPPS had 17763B on their packs, so this pack has more
segments before it. The number comes from SINTRAN's own segment file.

## Run UE2 (small letters, as UE-LOAD-NO:MODE types them)

| Typed | Lane 2 |
|---|---|
| `new-segment ueseg,,DM,,,` ... `change-rt-descr uexps 101 ueseg,,0,,2,,,` | as in UE1 (segment 143) |
| `EXIT-LOADER`, `RT-LOADER`, `clear-segment ueseg` | CR LF `RT-PROGRAMS ON SEGMENT:` CR LF CR LF ` UEXPS  ` CR LF CR LF `DELETING THIS RT-PROGRAM(S)? ` |
| `NO` | the prompt |
| `CLEAR-SEGMENT UESEG` | the same question, `NO`, the prompt |
| `new-segment ueseg,,DM,,,` and `NEW-SEGMENT UESEG,,DM,,,` | CR LF `PARAMETER NO.  1 IS ILLEGAL` CR LF and the prompt |
| `NEW-SEGMENT QQE1,,DM,,,`, `END-LOAD` | `NEW SEGMENT NO:   144`; `WARNING;  ALLOCATING AN EMPTY SEGMENT!` |
| `WRITE-SEGMENT QQE1,,,`, `CLEAR-SEGMENT QQE1`, `WRITE-SEGMENT QQE1,,,` | each `SEGMENT NOT USED` (the segment is kept) |

## Built from this (ndmonlib, test `rt_loader`; it failed before the change)

- Names in small letters:
  - a segment name in small letters finds the loader segment that has it in capitals;
  - DECLARE-PROGRAM keeps the program's name in capitals;
  - CHANGE-RT-DESCRIPTION finds the program in small letters.

  This settles the plan's contradiction: CLEAR-SEGMENT said "not defined" for `ueseg` while
  NEW-SEGMENT found it.
- NEW-SEGMENT of a name a segment has already: `PARAMETER NO.  1 IS ILLEGAL`. It used to stop by
  name.
- WRITE-SEGMENT and CLEAR-SEGMENT of a segment with no words after END-LOAD: `SEGMENT NOT USED`.
  CLEAR-SEGMENT keeps the segment.
- A blank RING in CHANGE-RT-DESCRIPTION, for a program never set, takes segment one's ring:
  - ring-2 segments gave RING 2 (runs 1 and 3 of `rt-loader-dialogue-2026-12-06.md`);
  - UESEG, ring 0, gave RING 0 here.

  This is read from those two cases only.

## Not built

- **WRITE-SEGMENT of a segment with words.** The MASS ADDR. column is the segment's page in
  SINTRAN's segment file, which sintranx does not have. Question 11 of
  `test-system-layout-2026-12-13.md` (a segment-file page counter of sintranx's own, or leave it
  stopped) has no answer yet, so it still stops by name.
- **RT UEXPS** (NPIT 2, APIT 1, one segment holding a second bank). To match lane 2 the host must:
  - map the segment as SINTRAN does;
  - run UE-PSERVER-C03 until it fails at 47326B;
  - print the "Outside segment bounds" report for an RT program. sintranx does not print that
    report yet (sintranx BUGS.md, the `15B:16B` note).

  Still stopped by name.
