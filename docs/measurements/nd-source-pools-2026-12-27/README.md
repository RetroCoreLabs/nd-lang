# Literal pools of three runs of the all-units table (2026-12-27)

Follows `../nd-source-remaining3-2026-12-27/README.md` table 2, rows 4, 8 and 10. For each: which pool cells L07 has
and ours has, and why, proved on the real NPL/MAC (ND-100 oracle lane, FMAC-1408D, `tools/oracle/npl-oracle.sh`).

**How it ran.** A fresh Release build in WSL `/tmp` (deleted after), every npl/mac call under `ulimit -v 2000000` and
`timeout 60`. `../nd-source-all-units-2026-12-26/all_units.py --only U15 --only U33` with the same arguments as
remaining3 (J units, `L07-BUILD-MACROS.MAC`, `IFILL-MACRO.MAC`, `--rounds 20`, `--build-listing s3vs-4.symb`).
L07 words read from the carve (`016-S3SRPIT`, `017-S3SMPIT`). This working tree gives other numbers than remaining3's
(7b60b4194) for U33 (`*65`/`*74` in place of `*53`/`*60`); the difference of 7 cells is the same.

## Results

| Row | Cause, proved | Ours wrong? | Done |
|---|---|---|---|
| 4 U15 g1 `JPL I (9ERR` | ND's line `X:=GOTAB(T); *2BANK; JMP ,X; )FILL`. The real MAC dumps the pool at a `)FILL` after `;` and goes on with the rest of the line (LP10, LP11). Our mac took `)FILL` there as an undefined name: one word 000000, no pool, so the cells went to the next `)FILL`, 147 words on. Our mac then wrote displacement 147 as `*-109` with no error; the real MAC says RANGE EXCEEDED (LP14, LP18-LP20) | yes, both | fixed in src/mac |
| 8 U33 g0 `LDX I (CCBPT` | L07 has 3 more cells in that pool: a second 011065, 011056, 011060. Each is a second NAME with the same address: CCBPT/DCCBP, BD5TU/B5TU1, BCDTI/BCD1T (`DOUBLE DCCBPTERM=CCBPTERM` and `DOUBLE BD5TUSE=B5TU1,BCDTINT=BCD1TI` in DP-P2-VARIABLES). In one assembly the real MAC shares a cell by value: two names of one value, aliases `QB=QA`, labels at one address, a number (LP12, LP13, LP15-LP17). All 6 names are in L07's SYMBOL-2-LIST only. Counting the pool's literals with "a SYMBOL-2-LIST name: one cell per name; any other: one cell per value" gives 26 cells, by value 23: exactly L07's 3 more, at L07's places | no: our mac is right for its input. Our harness defines these names before the unit; in ND's build they behave as names not known at the use (LP01: one cell per undefined name). Why they are not known (separate assembly of the SYMBOL-2 part): GUESS, NOT VALIDATED | not fixed (harness in tools/npl, not this task's) |
| 10 U33 line 978 | ND's source file is damaged there, not our cleaning. `RP-P2-1.NPL` line 761 (075111) is `ZPREG-1=:ZPREG; G` and then the tail `CHECK IF PROGRAM USING ND-500` of line 207, and lines 762-779 are a copy of lines 208-225 (addresses 072514-072620); line 780 goes on at 075115. `s3vs-4.symb` (line 32156) has the same damage. L07 at 075111-075114: `LDA 7,B; AAA -1; STA 7,B; JMP I *33`, the cell 075155 = 010331 = RETST (SYMBOL-1-LIST). So the lost line is `ZPREG-1=:ZPREG; GO RETSTUPR` (version J has `...ZPREG-1=:ZPREG` / `CALL CBUNLOCK; GO RETSTUPR`). The real NPL on the damaged line: `ERROR, ILL. ELEM -,IF-` (PO01); ours: `ERROR IN EXPR. -USING-`. No `%` was lost | no (both refuse it; no post-error matching) | none; the 18 copied lines need repair in the source copy, by whoever owns it |

After the src/mac fix U15 g1's `JPL I (9ERR` is `*55` against L07's `*61`: in reach, pool now at the right `)FILL`.
L07 still differs from 072207 on: L07 has a table of `JMP I *n` words at 072221-072240 where ours has the `"8DIR`
block of line 497. That is code, not pool: not read. U15 equal words 917 of 1097 (before 917 of 1096).

## Rules measured on the real MAC (tests/mac/literal, BRF and console kept)

- `)FILL` after `;` (with or without a blank) is a `)FILL`; statements after it on the line come after the pool (LP10, LP11).
- Cells are shared by value and relocation, not by name: names, aliases and labels of one value share one cell (LP12, LP13, LP15-LP17).
- A reference whose cell is out of -200..177 (octal): `ERROR AT: <counter> **** (`, one diagnostic per reference, the word keeps
  its first form with no AFR, and the object gets one extra LF word holding the location counter that the counter does not
  count, so the next cell's AFR points one place short (LP14, LP18, LP19 three references, LP20). Not measured: the order when
  one cell has references both in and out of reach.

## Changes

- `src/mac/src/mac_stmt.c` line_statements: `)FILL` as a statement after `;`.
- `src/mac/src/mac_cmd.c` cmd_fill: `literal_ref_reaches` (one helper for the AFR and the patch), RANGE EXCEEDED and the extra word.
- `src/mac/src/mac_brf.c` `brf_uncounted_word`, declared in `mac_internal.h`.
- Tests: `tests/mac/literal/LP10..LP20` (.mac, real .brf, .log, .groups), MANIFEST, `mac_brf_literal` 9 -> 20 pairs.
  LP10, LP11, LP14 seen failing before the fix (LP18-LP20 were made after the first step; LP14 failed on the same missing word).
- NPL probes with the real compiler's output: `tests/npl/probes/PO01..PO04` (.npl, .mac, .diag, .list): PO01 the damaged
  line, PO02 the line with `GO`, PO03 `*JMP ,X; )FILL` (the real NPL writes the line as it is), PO04 `DOUBLE D=I` aliases.
  Not in the probe MANIFEST.

`ctest -R 'npl|mac'`: 23 of 23 passed (Release, -Werror).
