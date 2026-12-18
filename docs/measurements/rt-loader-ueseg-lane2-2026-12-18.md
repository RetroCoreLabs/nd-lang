# RT LOADER for User Environment's UEXPS on lane 2 (2026-12-18)

Five runs on lane 2 (`tools/image/lane2-commands.sh`):
- the base pack is `~/core36-work/wp2/ND5000.IMG`;
- the work user is SYSTEM;
- `UE-PSERVER-C03:PROG` was put on SYSTEM. It is a two-bank :PROG: Bank 1 is 0 to 153430B, Bank 2 is
  0 to 76762B (header words 2 to 5, read 2026-12-18 in run UE3's check; an earlier version of this page had
  them the other way round).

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
- WRITE-SEGMENT of a segment with words (ndmonlib e64411a): the table as run UE1 printed it, with the
  MASS ADDR. column taken from sintranx's own count of segment-file pages (Ronny's answer to question 11 of
  `test-system-layout-2026-12-13.md`), given at END-LOAD and kept in the RT loader's file.

## Run UE3: where RT UEXPS fails (page faults logged)

Same lines as UE1, with nd100x started with `--trace-nd110=<file>`, which writes one line for every page
fault: the address, the hardware page table, the page, the kind of access (4 fetch, 1 read, 2 write) and P.
The console gave the same report as UE1 (`15B:16B`, `UEXPS.47326B`, `Page number...........277B`).

UEXPS's page faults, all on level 1, in order (P is the address after the instruction for a read, the
instruction itself for a fetch):

| address | table | page | access | P |
|---|---|---|---|---|
| 000000 | 2 | 0 | fetch | 000000 |
| 042516 | 2 | 17 | read | 000016 |
| 026524 | 2 | 11 | read | 000037 |
| 020040 | 2 | 8 | read | 000102 |
| 052505 | 2 | 21 | read | 000135 |
| 047055 | 2 | 19 | write | 000143 |
| 002000 ... 044000 | 2 | 1 to 18 | fetch, one each | the same address |
| 066440 | 2 | 27 | read | 047317 |
| **177777** | **2** | **63** | **read** | **047327** |

What this shows, each point checked against the file `UE-PSERVER-C03:PROG` (header: Bank 1 words
0..153430B, Bank 2 words 0..76762B):

- **Hardware page table 2 holds Bank 2, from address 0.** The instructions just before each read fault
  are memory reads in Bank 2 (`LDT I ,B 124` at 15B, `LDT I ,B 107` at 36B, `AND I 142` at 47316B,
  `AND I ,B 145` at 47326B), while Bank 1 has jumps and skips there (`JMP 10` at 15B, `JMP 3` at 36B), which
  read nothing. Bank 1 at 47326B is `SUB I 64`, whose pointer word is 5, not 177777.
- **So UEXPS, started at 0 with NPIT 2, runs Bank 2, and Bank 2 is not code.** It holds a header and
  message texts (`C03`, `SYSTEM`, `UE-ERMSG-E...`). The reads at 42516B, 26524B, 20040B and 52505B are text
  read as addresses ("EM"-like, "-T", two spaces, "UE").
- **Page 277B is hardware page table 2, page 77B**: SINTRAN numbers the pages of all page tables as one
  row, 100B to 177B table 1, 200B to 277B table 2. The read at 177777B is in it.
- **Why it is outside the segment.** WRITE-SEGMENT shows UESEG as 0..277777B: 140B pages, Bank 1 on pages
  0 to 77B (table 1), Bank 2 on pages 100B to 137B (table 2, pages 0 to 37B; Bank 2 ends at 76762B, page
  37B). Table 2's page 77B would be the segment's page 177B, past its last page 137B. The page 27B read at
  47317B (segment page 127B) was inside and was served.
- The RT description gives APIT 1, yet every data read and write of UEXPS faulted in table 2. This fits
  probe PTA (`test-content-lane2-2026-12-17.md` section 11): status bit 0 is 0 when a program starts, so
  its data goes through the normal page table until the program sets it. Whether UEXPS's own references
  would have set it was not read.

Built from run UE3 (each with a test that failed first):

- ndmonlib 0f474d9: RT of a program on one segment holding two banks, NPIT 2 and APIT 1, goes to the host
  (other page tables with a second bank still stop by name).
- sintranx: the RT host maps the second bank in the normal page table and the first bank in the alternative
  one (test `run/rt_two_banks`, ring 0: a program at 2000B in the second bank reads the second bank's word).

## Runs UE4 and UE5: the report's terminal and bytes

- UE5, `RT UEXPS` typed on the console: after RT's CR LF and the `@`, the console showed CR LF and
  `ERROR   * 15B:16B * 1988-12-16 09:35:23 * UEXPS.47326B`, `          SINTRAN III Runtime System`,
  `          Outside segment bounds`, `          Page number...........277B` (three blanks after ERROR, ten
  before each later line, eleven dots). Afterwards (UE1) PASSIVE with P 047326, the faulting instruction:
  nd100x's fault stop gives that P for a data fault (P - 1, as the CPU had counted P up).
- UE4 typed `RT UEXPS` on a second terminal that was not logged in: it printed nothing and RT did not run, so
  where the report goes for an RT started from another terminal is still not measured.

Built (each with a test that failed first):

- nd100x de05f5f and 5b26c4a: the run result carries the page status register of a page fault
  (`Nd100RunResult.fault_pgs`; test `run_end`).
- sintranx: an RT program that ends on a page fault prints this report on the console, with the program's
  name, the faulting P and the page number from the page status register (bits 9-0), and is left with P at
  the faulting instruction (test `run/rt_outside_segment`: page table 2 page 77B gives `Page number...........277B`).

## Not built

- The report for an RT program started from a terminal other than the console, and after
  SET-ERROR-DEVICE: not measured.
- Not run end to end: UE-PSERVER-C03 itself in sintranx (RT-LOADER, READ-PROGFILE, RT UEXPS) to see the
  same report with UEXPS.47326B.
