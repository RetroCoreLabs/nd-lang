# 003-S3CP live: 026000-027777, ENTER, LEAVE, OUTTE (L07), 2026-12-22

Measured on a COPY of nd100x's SMD0.IMG (deleted afterwards), in our own nd100x (`--debugger`, its own port,
`--boot=smd`), never D100/D102. Two boots: run 1 (mapping and live values), run 2 (fresh copy, write watch from the
first instruction). Carve: `<NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500/segments/` (read only).
Banner: `SINTRAN III - VSX/500 L`.

## Commands typed

Both runs: ESC, `SYSTEM`, CR, CR (blank password) -> `OK`; `LIST-FILES` CR CR CR (60 files listed); `XYZZY` CR ->
`NO SUCH FILE NAME`. Run 2 also: one more CR at `@` (to reach the ENTER routine, below).

## 1. Who is mapped at 026000-027777 while S3CP runs

Stop: instruction breakpoint at 050350 with the condition `[050350] == 044067 && [050351] == 146153` (the carve's
words there; 050350 loads B from the pool word 050437 = 144200). It stopped during log-in and again after
LIST-FILES and after `XYZZY`. At the stop: **PIL 1**, PCR 045606 = normal page table **11** (SPIT, segment-facts
says S3CP is pit 11), alternative page table **7** (DPIT), ring 2; B = 144200.

| virtual page | normal page table 11 (instructions) | alternative page table 7 (data) |
|---|---|---|
| 11 (026000-027777) | physical page 163 (octal; word 0x1CC00) | physical page 113 (word 0x12C00), other words |
| 50 (144000-145777) | **not present** | physical page 526 (word 0x55800) |

**Word compare, 026000-027777 through page table 11 with 041-S3IMED.bin: 1,024 of 1,024 words equal.** Done in
the debugger itself: eight expressions `[addr]==word && ...` built from the carve (words 0-819), and one
`(OR of words 822-1023) == 0` (the carve is 0 from 027466 on). Each answered 1. The negative check
`[026000] == 026001` answered 0. The same address read through page table 7 gives other words (000000 025761 ...),
so the expressions read the instruction view, not the data view. A phys read of 0x1CC00 gives the carve's first words.

Which SEGMENT owns physical page 163 was not read (the segment table was not read in this run). What is shown:
its words are 041-S3IMED's, all 1,024. segment-facts names 042-S3ED (page table 11, 026000) for this place; S3ED
has madr 0 and is not carved; that S3ED is a copy of S3IMED is consistent with this, **GUESS, NOT VALIDATED**.

## 2. ENTER (144141), LEAVE (144142), OUTTE (144143)

`JPL I -37,B` with B = 144200 fetches its pointer as DATA, so through the alternative page table 7 (the PT/APT
rule of the ND-100: instructions through PCR bits 14-11, data through bits 10-7). Page table 11 has no page at
144000 at all. Physical addresses (run 1 and run 2, the same):

| name | virtual | physical word | live value | symbol list (L07 SYMBOL-1-LIST) |
|---|---|---|---|---|
| ENTER | 144141 | 0x55861 | **027346** | 3ENTE=027346 |
| LEAVE | 144142 | 0x55862 | **027430** | 3LEAV=027430 |
| OUTTE | 144143 | 0x55863 | **036561** | - |

The same three values were read at log-in, after LIST-FILES and after `XYZZY`, through `dspace:` at PIL 1 and as
physical words. 027346 and 027430 are inside the S3IMED words (both hold 030625); 036561 is in S3CP (146141, then
135741 = `JPL I -37,B`).

**The call itself, run 2:** breakpoint at 027346, 027430 and 036561 with `PIL == 1 && (PCR & 074000) == 044000`.
After CR at `@` it stopped at **027346** with B = 144200 and **L = 026752**; the word at 026751 (S3IMED, and in the
live page) is 135741 = `JPL I -37,B`. So in this run ENTER's call went to 027346 through 144141.

## 3. Who writes them (write watch from boot, run 2)

DAP data breakpoints, physical, write, on 0x55861, 0x55862, 0x55863, set before the first instruction. Every stop:

| # | P (after the write) | level | writer | value in 144141..43 after |
|---|---|---|---|---|
| 1-3 | 060720 | 0 | 060717 `STA ,X` in the loop `LDA ,X / STA ,X / JNC -2` at 060715-060720 (start-up memory pass; X 176141 at stop 1) | 000000 (writes back what it read) |
| 4 | 075707 | 11 | 075706 `IOX 1545` (disk controller; the transfer writes the page) | 146225 146226 144101 |
| 5 | 075707 | 11 | the same `IOX 1545`, after ESC on the console | **027346 027430 036561** |

After stop 5: log-in, LIST-FILES, `XYZZY`: **no stop**. No CPU instruction wrote ENTER, LEAVE or OUTTE in this run;
they came in by a disk transfer into that physical page. (Stops 1-3 show that a CPU store to these words does stop
the watch.)

The live page is not equal to any carve as a whole: of 144000-144077 and 144100-144237 (read), 144140-144143
(015436 027346 027430 036561) equal both S3ISYS and S3ERRS, 144144 = 177777 equals S3ERRS (S3ISYS has 0), and many
other words differ from both (run-time data). Not compared word by word over the whole page.

**The disk page holds them as constants.** In the carve:

| carved segment | 144141 / 144142 / 144143 |
|---|---|
| 045-S3ISYS (Image of system segment, 144000-151777) | 027346 / 027430 / 036561 |
| 054-S3SSYS (Save of system segment; equal to S3ISYS, 3,072 of 3,072 words) | 027346 / 027430 / 036561 |
| 005-S3ERRS (144000-145777, page table 7) | 027346 / 027430 / 036561 |

The values at stop 4 (146225 146226 144101 at offset 140-143) are in S3ISYS at word 2140, i.e. 146140-146143: the
frame held another page of that segment before. The disk image holds the ENTER pattern at offset 140 of 40+ pages
(the first at 2048-byte page 237, then every 133 pages from page 2942). Which of them the transfer read was not
measured (the controller's disk address was not read).

## What is proved and what is only seen

| statement | status |
|---|---|
| 144141-144143 hold 027346 / 027430 / 036561 in the words of S3ISYS, S3SSYS and S3ERRS | **proved from the carve** (constants in those segments' own words) |
| 3ENTE = 027346 and 3LEAV = 027430 | in the L07 symbol list |
| S3CP reaches ENTER through page table 7, not through its own segment | ND-100 rule plus this run's PCR; page table 11 has no page at 144000 |
| page table 11 page 11 = S3IMED, all 1,024 words | **seen in this run** (two boots, the same physical page) |
| ENTER/LEAVE/OUTTE in the live page = 027346 / 027430 / 036561 | **seen in this run** |
| no CPU write to them from boot through log-in, LIST-FILES, a wrong command | **seen in this run** (one boot); the value arrives by disk transfer |
| `JPL I -37,B` at 026751 jumped to 027346 | **seen in this run** |
| which segment owns the physical pages, which disk page was read | not measured |
| the S3CP carve has 000000 at 144100-144237 | the carve; the place is not S3CP's at run time for data |

For the text: the open `JPL I -37,B` / `-35,B` calls can name ENTER/OUTTE as pointers whose values are words of
S3ISYS/S3ERRS (027346, 036561), not of S3CP. That the data page at run time is always that segment's page is seen
in one run, not proved from the words.
