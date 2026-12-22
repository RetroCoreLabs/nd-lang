# MON 33B and 34B as PED-ENG-J gives them (lane 2, 2026-12-22)

MON lane low. Why: nd100x carries out 33B AltPageTable and 34B NormalPageTable itself (`src/cpu/cpu_mms.c`
`mms_alt_page_table`); its comment said what SINTRAN leaves in the registers was not known. Earlier lane-2
facts: `lane-c-round5-2026-12-14.md` section 2 (33B sets the alternative page table to 2 and leaves status
bit 0 at 0).

## How it was run

`tools/image/lane2-commands.sh`, user SYSTEM, a private copy of the base pack with `(SYSTEM)PED-ENG-J:PROG`
from the sintranx test root, nd100x with its debugger on a private port. Breakpoints at words 4, 6 and 7
were set after the log-in, just before `PED-ENG-J` was typed. The words at 0 were PED's own (124004B,
124016B, 0, 124041B, 153034B, 044034B, 153033B), so the stop was in PED. The emulator was stopped by its
recorded PIDs.

## Result

| Point | P | A | D | T | X | B | L | STS | PCR |
|---|---|---|---|---|---|---|---|---|---|
| before MON 34B | 4 | 0 | 124B | 1 | 24B | 201B | 1027B | 170444B | 004204B |
| after MON 34B | 5 | 0 | 124B | 1 | 24B | (not read) | 1027B | 170444B | 004204B |
| after LDA | 6 | 210B | | | | | | | |
| after MON 33B | 7 | 210B | 124B | 1 | 24B | 201B | 1027B | 170444B | 004404B |

So 34B with the alternative table already equal to the normal one changed nothing. 33B changed only the
PCR, from 004204B to 004404B. Both came back at P+1 with every register as it was. The PCR words are
lane 2's own layout (bit 2 set). Where its fields sit was not checked in the manual.

PED then printed `UE-ERRORS-ENG-A:ERR missing, PED terminated` (that file is not on the pack). This does
not touch the two calls.

## Not measured

- 34B with status bit 0 set before it, and 34B after a 33B.

## Carve note

The L07 carve's 33B folder puts the worker MALTN at 037246B in segment 003-S3CP. The words there decode as
text (050124B 042515B 041105B 051040B = "PTEMBER "), not code. So the segment read for that address is not
the one MCTAB[33B] runs in. Not followed further.
