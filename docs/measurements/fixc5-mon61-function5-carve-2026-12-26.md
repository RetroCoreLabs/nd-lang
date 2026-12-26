# MON 61B function 5 (FIXC5) in L07: what the 315B function 12B memory request does (carve, 2026-12-26)

Written by the MON lane high for ndmonlib BUGS M135 (315B LAMUFunction, function 12B: make a temporary system LAMU).
Read only: nothing was built and no machine was run. Source: the L07 carve, NDInsight
`tools/sintran-segment-carver/versions/L-VSX-500/re/segments-ref/025-S3IRPIT/025-S3IRPIT.asm`. Marks: [V] read in the
code, [I] a reading not proved, [OPEN] not known.

## Already carved, and still right

The NDInsight folder `re/mon-analysis/315B-LAMUFunction/README.md` has a section "MON 61 function 5: which physical
pages it gives (S3IRPIT 100652, added 2026-12-25)". I read the same code again (100652B to 101050B) and agree with it:
FIXC5 076540B goes through the function table at 077557B and lands function 5 on 100652B; it is a first fit over the
physical pages from the lowest page asked for upward, and it gives the first page of the run in A with a skip return.

So the sentence in ndmonlib BUGS M135 "MON 61B function 5's body (FIXC5 076540B, function table 077557B) was not read"
is out of date. M135 should point to that README section.

## New in this reading: the words and routines function 5 uses

The indirect words after the routine (101033B to 101050B) hold these addresses [V: the words in the image; what each
one is, is from how the code uses it, so [I]]:

| Used at | Word | Points to | Use in the code |
|---|---|---|---|
| 100655 ADD I | 101033 | 004326B | added to the page count before the first check [I: a reserve or offset] |
| 100656 JPL I | 101034 | 101707B | a routine called with A = pages + (004326B); its normal return goes to error 3 at 101011B, its skip return goes on [V for the jumps; what it checks is OPEN] |
| 100670 LDX I | 101035 | 005221B | X := the first slot of the two-word slot table |
| 100671 LDT I | 101036 | 005222B | the end of that table |
| 100674, 101015 LDT I | 101037 | 005220B | the memory bank of that table (T of LDATX/STATX) |
| 100712 LDT I | 101040 | 004162B | the top page (A := min(highest asked, this)) |
| 100731 JPL I | 101041 | 076777B | a routine called with A = the lowest page, T = -1 before the walk [OPEN: what it does; it clears a word in a table at word 7 and sets bit 60B in word 2 of each entry of a list] |
| 100744 LDT I | 101042 | 004322B | the memory bank of the physical page table walked with LDATX 2 |
| 100746 AND | 101043 | 000076B | the "in use" mask on word 2 of each page entry |
| 100772 JPL I | 101044 | 077210B | called when the run is found: walks pages ,B 31 to ,B 32 (4 words each) [OPEN] |
| 100773 JPL I | 101045 | 000215B | called right after it [OPEN] |
| 101013, 101027 JPL I | 101046 | 077416B | called on every way out [OPEN; it starts with MCL PIE] |
| 101014, 101032 JMP I | 101047 | 010331B | the exit |
| 101020 LDA I | 101050 | 004007B | stored in word 1 of the slot (STATX at 101021B) [I: the owner of the run] |

The routine at 101707B starts with IOF (interrupts off), so it changes shared memory tables [V for the IOF].

## What this means for ndmonlib

- The algorithm needs no more carving to be written down: function 5 takes the first run of free physical pages at
  or above the lowest page asked for (100B from RCRS), below the top in 004162B, and marks it in SINTRAN's own
  physical page table. Lane 2 gave 500B (6 pages, probe MPAR) and 577B (1 page, boots 21 and 23).
- It cannot be built in ndmonlib as it is. To give the real answer, something must own the machine's physical pages:
  keep which pages are in use, hand out a run first fit, and later map the run into the program's page table when its
  segments are set up (SLAMU). sintranx and nd100x have no such owner today: the run library maps a program's own
  pages with physical = virtual. That is new host structure, which is Ronny's Question 97 (and Question 4 on the plan
  page, "who owns physical pages").
- Even with an owner, the page number would not match lane 2 unless the free-page state matched SINTRAN's (which pages
  SINTRAN itself holds at that moment). The number is SINTRAN's memory layout, not something a program can compute.
  [I: the two programs seen (TELNET-SERV-B05, XBU0001R) are network programs; whether they use the page number for
  anything other than passing it back to later LAMU calls is OPEN.]
- Until Ronny answers, 315B function 12B keeps stopping by name (mon_work_315B_LAMUFunction), as it does now.

## Open

- The routines 101707B, 076777B, 077210B, 000215B and 077416B: what they check and change.
- What the word at 004326B holds on lane 2 (it changes the page count used in the first check).
- Whether a run is given back when the program ends or the LAMU is deleted (function 2, 065044B).
