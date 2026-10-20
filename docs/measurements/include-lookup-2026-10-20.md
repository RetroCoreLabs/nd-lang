# `$DATE` on the ND-100 and the `$INCLUDE` look-up (2026-10-20)

Plan rows C14 and C15. Lanes: **ND-100** = PLANC-100 F under real SINTRAN III in nd100x
(`tools/oracle/run-probes100.sh`); **ND-500** = PLANC-500 G in nd500x (`tools/oracle/run-probes.sh`),
where the file layer is the emulator's, not real SINTRAN.

## 1. `$DATE` on PLANC-100 F

Probes `tests/oracle100/DT01` (`BYTES : built(0:40) := $DATE`), `DT02` (`BYTES : built := $DATE`), `DT03`
(`$DATE =: b`); each prints the text. All three give `JUNE 8, 1988` and 0 diagnostics: the same form as the
ND-500 (month in capitals, day with no leading zero, comma, four-digit year). The object holds the text in 6
words (12 bytes), so the text is as long as it is (`DT01.CODE`: `JU NE  8 , 1 9 8 8` and then zeros for the
rest of the 41 bytes of DT01).

The date is the one of the SINTRAN clock of the machine. The oracle machine runs with `rtc = ticks` and
starts on the date of the pack, 1988-06-08; two runs gave the same text. SINTRAN of this pack has no
`SET-DATE`, `SET-TIME`, `TIME-SET` or `DATE` file (all answered `NO SUCH FILE NAME`), so no other day could
be made: **a day of two digits, and a month other than June, are not verified on the ND-100.** The ND-500
probe `pre/DT01` shows them on that compiler.

Built: `$DATE` is now the same string token on both targets (`src/fe/lexer.c`, `date_text`; the day from
`SOURCE_DATE_EPOCH`, else the clock of the machine). `e2e_nd100` sets `SOURCE_DATE_EPOCH` to 1988-06-08 and
has DT01 to DT03 in its `must` list (object, program file and output equal to the real ones; the real
objects are `tests/nd100-golden/DT01..03.BRF/.PROG`).

### A bare `$DATE` statement (both compilers)

Probes `tests/oracle/pre/DT02` (outer level), `DT03` (in a body), `DT05` (blank line and comment behind it),
`DT06` (two in a row), and the ND-100 twins `tests/oracle100-fe/DT04`, `DT05`, `DT08`, `DT09`:

- the outer level gives `MISPLACED STATEMENT ""` (the name is empty) and `EXPRESSION DOES NOT STORE A VALUE`;
  a body gives the warning only;
- the warning is on the line AFTER the `$DATE` line. With a blank line and a comment behind the `$DATE` it is
  still the next line (`DT05`: `$DATE` on line 6, the warning on 7). Two `$DATE` lines in a row: the warnings
  stand on the lines behind each;
- a string in quotes in the same place is the same text, `MISPLACED STATEMENT ""`, and the warning stays on its
  own line (`pre/DT04`, `oracle100-fe/DT06`). Before this work ours wrote the string in the message
  (`MISPLACED STATEMENT "ABC"`) and gave no warning at the outer level; that is fixed with the `$DATE` case
  (`src/fe/parse.c`, `error_named`, `misplaced_value`, `diag_no_store`).

Not built (BUGS.md A23): `n + $DATE` and `n + 'ABC'` are `ILLEGAL DATA TYPE "+"` on both compilers
(`pre/DT07`, `pre/DT08`, `oracle100-fe/DT10`, `DT11`); ours gives the warning only. For `$DATE` the error is
one line later, as the warning is.

## 2. How the `$INCLUDE` look-up was measured

`tools/oracle/planc100-oracle.sh` got `ORACLE_PUT` (files put on the pack copy exactly where they are named:
`USER/NAME:TYPE=HOSTFILE`) and, for it, one more object block and a friend entry for each user named
(`ndtool --giveobjblocks`, `--friendadd USER:NPC:RWACD`; SYSTEM of the pack holds 253 of the 256 files one block
allows, and a file of another user can be read only by a friend: without the friend entry the compile said
`NOT READ ACCESS`). `tests/oracle-include/gen.sh` makes the probes; `tests/oracle-include/RESULTS.txt` holds
the table.

## 3. What the real compilers do

Both lanes gave the same answer for every probe asked on both (19 probes on the ND-100, 17 on the ND-500):

| written | found in | not found in |
|---|---|---|
| `(ANNA)N` | the directory of ANNA | SYSTEM (IA2), the user who compiles (IA3), another user (IA4) |
| `(ANNA)N`, file under ANNA and under SYSTEM | ANNA's (IA5) | |
| `N` | the user who compiles, then SYSTEM; the own file wins (IB4) | another user (IB3) |
| `N` with no type | type SYMB | any other type (IC4: only `N:DEFS` exists) |
| `ic6`, `N:DEFS` | lower case is fine (IC6); a written type is used (IC5) | |

So the owner's wording for C15, "the named user's directory, then SYSTEM", is NOT what the compilers do for a
name WITH a user: there is no step to SYSTEM. For a name without a user it is right (the own user, then SYSTEM).

When the file is not found (ND-100, `compile.log`): the SINTRAN text on a line of its own, `NO SUCH FILE NAME`
(also for a user that exists but has no such file), `NO SUCH USER NAME IN MAIN DIRECTORY` (a user that is not
on the pack), `NOT READ ACCESS` (a file of another user that the compiling user is no friend of); then `*EXIT`,
`ILLEGAL MODULE TERMINATION` and no summary line. The ND-500 compile writes nothing between `*EXIT` and
`ILLEGAL MODULE TERMINATION` (as probe PRE05).

One thing not understood (BUGS.md A22): in the first version of the probes, where the include had the name of
the source, an ND-100 include with no type and no `N:SYMB` read `N:PLNC` of the compiling user, the source
itself.

## 4. What was built, what stays

`planc_include_find` (`src/fe/support.c`) already did what the table says, except that after the strict steps
it also tries `DIR/FILE` for a name with a user (a plain folder of include files; `tests/corpus/include`). That
is the only difference and BUGS.md A22 names it. The 12 chat sources compile with this mapping (`corpus_*`
tests, `e2e_nd100`, `e2e_host`). A unit case pins the measured rows (`t_include_names`, `tests/unit/
test_diag_text.c`). Not built: the compile stopping at a missing file with the SINTRAN text (A22 2), the
type fallback (A22 1).

## 5. Gates

Before: `planc_unit_tests` 202 or more passed; after: 214 cases, 214 passed (run 2026-10-20 with
`tools/run-gates.sh`: `ctest -E "npl|mac|e2e_nd100"` 24 of 24, 100 percent). `e2e_nd100` (about 36 minutes
under load): 535 of 538 probes matched, the 3 that failed were DT01 to DT03 with a `$ND100-EXTENDED ON` line that
the back end refuses by name; the line was taken out of the probes, the real objects made again, and
`E2E100_ONLY=DT01:DT02:DT03` then gave 3 of 3 byte for byte. The 3 open ones are the written differences
RC03 (D12), KGJ (D25) and ELA (D26). The whole list was not run again after that last change.