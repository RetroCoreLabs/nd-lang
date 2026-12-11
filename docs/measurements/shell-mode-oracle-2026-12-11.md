# The real PLANC-100 F, BRF-LINKER and the programs in nd100x shell mode, against the oracle (2026-12-11)

Run by the nd-lang session. Question: can the real ND-100 tools run in `nd100x --shell` (no SINTRAN booted,
the monitor calls answered by ndmonlib) instead of a full SINTRAN session, give the same files, and how
much faster is it. No real ND hardware. nd100x 1.0.22 (git d80384f-dirty, built 2026-12-11 02:21). Every
nd100x run was made under `flock /tmp/nd100-lane.lock`.

The program files came off the oracle's own pack (`BIGDISK0-K-100.IMG` in the nd100x folder):
`(SYSTEM)PLANC-100-F00:PROG` (169984 bytes), `(SYSTEM)BRF-LINKER-C01:PROG`, `(SYSTEM)PLANC-1BANK-F00:BRF`,
taken out with `ndtool -x` into a private folder.

## 1. Times

| Step | Today (full SINTRAN, `tools/oracle/planc100-oracle.sh`) | Shell mode |
|---|---|---|
| one compile of RP08 | 19.8 s wall (script's own summary: boot and log in 14 s, 5 s for the source: compile, load, run) | 0.22 s wall (1 071 743 instructions) |
| 20 compiles, compiler started anew for each | not measured | 10.5 s for all 20 in one nd100x run (0.5 s each; the large sources take longer) |
| load with BRF-LINKER-C01 + PLANC-1BANK-F00 | part of the 5 s above | 0.84 s for two programs in one run |
| run a finished :PROG | part of the 5 s above; `e2e_nd100.c` header says 2.2 s per object for load + run (not measured here) | 0.014 to 0.044 s per program |

## 2. How it is run

A shell root: a folder with `USERS.JSON` (copied from `tools/sintran-users.json`, as `tools/moncall/run-nd100.sh`
does), the program file (`PLANC-100-F00.PROG`) in the root itself, the user's files in `SYSTEM/`. The
source must be stored as SINTRAN stores text: CR LF line ends and even parity in bit 7 (without it the
compiler adds `(PARITY ERRORS)`, measurement nd100-compilers-shell-2026-11-30.md section 11). Commands on
stdin, one line each:

    cd ROOT && printf 'RUN-PROGRAM PLANC-100-F00\nCOMPILE RP08:PLNC,"RP08:LIST","RP08"\nEXIT\n' |
        flock /tmp/nd100-lane.lock nd100x --shell --nd100-root=ROOT --no-boot-status > stdout 2> stderr

Writes `SYSTEM/RP08.BRF` and `SYSTEM/RP08.LIST`. Several programs go in one run: after a program ends with
0B the shell is back at `@` and reads the next line (nd100x b1af591, section 25 of the 2026-11-30 note).
The linker the same way:

    RUN-PROGRAM BRF-LINKER-C01
    PROGRAM-FILE "RP08"
    LOAD RP08
    LIBRARY-MODE ON
    LOAD PLANC-1BANK-F00
    LIST-ENTRIES-UNDEFINED
    EXIT

and a finished program with `RUN-PROGRAM RP08`. The program's output is the console text between the line
`... handing control to the ND-100...` (and the blank line after it) and the next `@ ` prompt, as
`tools/moncall/run-nd100.sh` cuts it.

**Trap found: one compiler start per source.** With all 20 COMPILE commands given to ONE start of
PLANC-100-F00, the compiler kept state from one compile to the next: the line counts added up
(AS2 `30 LINES COMPILED` = RP08's 15 + AS2's 15), CHATLIB and CU7 gave errors they do not have
(`MISPLACED STATEMENT "TYPE"`, `ILLEGAL DATA TYPE "<"`), and CU7.BRF was 139 bytes against 927. Started
anew for each source, as the oracle does (`RUN-PROGRAM PLANC-100-F00`, `COMPILE`, `EXIT` per source),
every one matched (section 3). Whether SINTRAN III shows the same carry-over in one compiler session was
NOT measured; the oracle never does it, so the goldens say nothing about it.

**The progress line.** The compiler prints `LINE:    100` and a bare CR every 100 lines. The comparison
has to drop text in front of a bare CR, as the oracle's `slice_over` does.

## 3. Compared with the goldens: 20 of 20 equal

The real PLANC-100 F in the shell, sources from `tests/oracle100`, one compiler start each. "BRF" is `cmp`
against `tests/nd100-golden/NAME.BRF` (the real compiler's object under SINTRAN); "messages" are the lines
from the COMPILE command to the summary line against `tests/oracle100/NAME.diag`.

| Probe | BRF | Messages |
|---|---|---|
| RP08 AS2 BE01 BKR1 CA1 CB3 CC1 CE1 CHATLIB CP1 CSA XZ3 CU1 CU7 CV1 PQ1 LS EL8 | equal (18) | equal |
| BE09 (3 diagnostics), BE25 | no golden BRF | equal |

CU1 and CU7 carry a warning, BE09 two errors and a warning; CHATLIB is 777 lines. The listing RP08.LIST
equals the oracle's copy once CR and bit 7 are taken out (the shell's file holds the bytes as the compiler
wrote them, CR LF and parity; the oracle's copy has LF and no bit 7 - the oracle takes it off the pack with
`ndtool -x`, whose text conversion was not read here).

BRF-LINKER-C01 in the shell made RP08.PROG and AS2.PROG from the golden BRF files: header and every word up
to the upper address (header word 3) equal to `tests/nd100-golden/NAME.PROG`, the rule of
`e2e_nd100.c` `same_prog`. The bytes after the last word differ, as they also do between two loads under
SINTRAN (e2e_nd100.c header).

Golden programs run in the shell (`RUN-PROGRAM NAME` on `tests/nd100-golden/NAME.PROG`), output against
`tests/oracle100/NAME.out`: RP08 AS2 BE01 BKR1 CA1 CB3 CC1 CE1 CP1 CSA PQ1 LS EL8, **13 of 13 equal**, each
ended with 0B. (XZ3 has no golden .PROG.)

## 4. Stops and differences by monitor call

None in this set. Every run ended with `[STOP] Program exit (MON 0B LEAVE)`; no call stopped as not
implemented and no output differed because of a monitor call. The list for the sintranx session is empty
from this round. NPL-1896D and MAC were not tried in this round (the 2026-11-30 note, sections 7 and 20,
has NPL-1896D and MAC-1415C running in the shell).

Not covered here, so not known: programs that read the terminal while they run (`%in=` probes), programs
with more libraries (XMP-100-1-B02, MON-CALL-1B-A00: the chat programs), programs that use the date or the
time (DT01), and the e2e probes that are in the `open` list.

## 5. Proposed change (not made)

### 5.1 The oracle script

A new lane in `planc100-oracle.sh`, chosen with `ORACLE_SHELL=1` (default off at first):

1. Build a shell root in the run folder: `USERS.JSON`, the compiler, linker and libraries taken off
   `ND100_IMAGE` once with `ndtool -x` (cached), every source written as SINTRAN text (CR LF, even parity),
   `ORACLE_PUT` and `$INCLUDE` files the same way.
2. One nd100x `--shell` run for the whole batch: per source `RUN-PROGRAM PLANC-100-F00` / `COMPILE` / `EXIT`;
   per program the linker lines of the SINTRAN lane; then `RUN-PROGRAM NAME` with ORACLE_INPUT on the next
   lines.
3. Write the same files as today (`diagnostics.txt`, `load.log`, `output.txt`, `summary.txt`, `status`, and
   NAME.LIST/BRF/PROG with LF and no bit 7, as `ndtool -x` gives them), so no caller changes.

### 5.2 Fallback to full SINTRAN, automatic (owner's design point 1)

A source or program falls back to the SINTRAN lane when any of these holds:

- nd100x's stderr has a `[STOP]` line other than `Program exit (MON 0B LEAVE)` (a call stopped by name,
  for example a call with no ND-100 form);
- the run did not come back to `@` within the time limit;
- the source or program is on the **not-trusted list** (5.4): it is run on BOTH lanes and the SINTRAN
  result is the one written.

The fallback items are gathered and run in ONE SINTRAN boot at the end of the batch, so a batch with a few
fallbacks still costs one boot, not one per item. The summary line says which lane gave each result
(`lane: shell` / `lane: sintran (fallback: <reason>)`).

A difference against a golden can only be seen where a golden exists. So the rule for a test harness is:
`e2e_nd100` compares against goldens anyway; when a probe FAILS in shell mode, the harness reruns that
probe on the SINTRAN lane before it reports the failure. Same on SINTRAN = a real fault of ours; equal on
SINTRAN = a shell difference, written into the report (5.3), and the probe counts by its SINTRAN result.

### 5.3 The report for the sintranx session (owner's design point 2)

Each fallback appends one line to a report file in the run folder, `shell-fallback.tsv`, columns:

    probe   step(compile|load|run)   call(octal)   call name   what nd100x printed ([STOP] line + registers)   shell result vs SINTRAN result (first differing line or byte)

The call number and name come from nd100x's `[STOP]` line (ndmonlib names the call); "what the program
expected" is the SINTRAN lane's result for the same step. `tools/run-gates.sh` would collect these files
into one list, sorted by call, for the sintranx session.

### 5.4 Back to the shell only when proven (owner's design point 3)

A list in the repository, `tools/oracle/shell-not-trusted.txt`: one probe or program per line, with the call
and the date it fell back. A line is removed only when the probe has been run on both lanes after the
sintranx fix and the results are equal (the script can do that check itself: `--recheck-shell` runs every
listed item on both lanes and prints which are now equal). Until then the item always runs on SINTRAN.

### 5.5 e2e_nd100

`e2e_nd100.c` asks the oracle for one batch (`--batch`, `ORACLE_NO_LISTS=1`). With 5.1 to 5.4 in the
script, the test needs only one change: pass `ORACLE_SHELL=1` in `rio.env_assign` (line 1542) when an
environment variable such as `E2E100_SHELL=1` is set. The fallback and the report are the script's; the
test keeps judging the same files. Expected gain, from the numbers in section 1: per object 2.2 s
(header claim) against about 0.5 s (compile) + 0.4 s (load) + 0.03 s (run) in the shell; the 14 s boot is
gone unless something falls back.

## 6. The shell lane built, and measured (2026-12-11, later the same day)

Built as proposed in section 5: `ORACLE_SHELL=1` of `tools/oracle/planc100-oracle.sh` (the work is
in `tools/oracle/shell100.py`), the fallback into one SINTRAN boot at the end of a batch,
`shell-fallback.tsv`, `tools/oracle/shell-not-trusted.txt`, `--recheck-shell`, and `E2E100_SHELL=1`
of `e2e_nd100` (a probe that fails in the shell is run again on SINTRAN before it is reported).
Unit tests: `tools/oracle/test_shell100.py` (ctest `oracle_shell100_unit`, 21 tests). Every nd100x
run under `flock /tmp/nd100-lane.lock`; the SINTRAN lane now takes the same lock.

### 6.1 The whole e2e_nd100 in the shell lane

Release build, `E2E100_SHELL=1`, nd100x 1.0.22 (d80384f-dirty):

| | result |
|---|---|
| wall time of the whole test (build, object checks, 5 sessions, reruns) | **18 min 36 s** |
| shell lane, the 5 sessions | 147 + 145 + 132 + 69 + 149 s = 642 s for 1066 items, about 0.6 s an item (compile, load, run of ours and of the real object) |
| stops other than MON 0B, timeouts | **none** (0 items fell back inside the script) |
| probes that failed in the shell and were run again on SINTRAN | **49**, every one passes there: a shell difference, none a fault of ours |
| final result | **655 of 655 match**, 0 failed - the same as the last full SINTRAN run (655 of 655, commit 7a221ff4) |

The full SINTRAN run was not timed today; `docs/setup-new-machine.md` gives 14 minutes. So with 49
reruns (which cost one boot plus about 5 s a probe) the shell lane is NOT faster than SINTRAN
for this test today. Without the 49 it would be about 11 minutes of sessions. The per-item cost in
the shell (0.6 s) is far more than the 0.22 s of section 1 because each item is three nd100x runs
(compile, load, run), each with its own program loads.

### 6.2 What the 49 are

All 49 ended with MON 0B and printed something other than SINTRAN: `run/shell-fallback.tsv` step
`result`. Three were read byte for byte (FO2, R8N01, RQ08): **the SINTRAN output has one more empty
line at the end**. Each of the three ends its last line with `$` in an `OUTPUT` (RQ08:
`OUTPUT(1,'A','$')`); RP08, whose last OUTPUT has no `$`, is equal. That this is the cause of all 49
is a GUESS, NOT VALIDATED: the other 46 were not read. Where the extra line comes from in SINTRAN
(the command processor, the end of the program, or the runtime's 5LEAV) was not measured.

The 49: FO1 FO2 FO3 FO4 GEN05 RF01 RF03 RF04 RF06 RF07 RF09 RF0A RH02 RH06 RK02 RM02 RM03 RM04 RM05
RM07 RM08 RN02 RN03 RP01 RP04 RQ02 RQ06 RQ07 RQ08 RD01 RD90 RD95 R8N01-R8N13 (not R8N14) R8N15
R8N16 R8N30 R8N32.

### 6.3 30 probes through run-probes100.sh, both lanes

The 20 of section 3 and NIN1, NIN5, NINB (typed input), DT01, FO2, DA1, DR1, N100A, TB2, DB1, on
copies in a scratch folder. Shell lane **57 s**, SINTRAN lane **173 s**. All 30 `.diag` equal; 24
`.out` each, **4 differ**:

| probe | shell | SINTRAN |
|---|---|---|
| FO2, NIN1 | | one more empty line at the end (6.2) |
| NINB (`%in=0012.500|0034`) | last line `@ ` | last line `@` (the second input line meets the prompt; the shell's prompt has a blank) |
| DT01 | `DECEMBER 11, 1996` | `JUNE 8, 1988` (the date: ndmonlib's shifted host clock against the oracle pack's clock) |

CHATLIB fell back at set-up (its name is a file of the pack's SYSTEM; the shell root has one folder
for both) and was run on SINTRAN, listed in `shell-fallback.tsv`.

### 6.4 The fallback list for the sintranx session

From MON calls: **empty** - no run in the shell stopped on a call. The differences without a stop:

1. one more empty line at the end of the output on SINTRAN (49 e2e probes; 3 read);
2. the date of the clock (DT01 to DT03);
3. the shell's prompt `@ ` against SINTRAN's `@` when typed text meets the prompt (NINB).

These are on `tools/oracle/shell-not-trusted.txt` as far as measured (DT01-DT03, NIN1, NINB, FO2).

### 6.5 Default: off

`ORACLE_SHELL` stays off by default, and so does `E2E100_SHELL`. Why: the differences of 6.2 to 6.4
end with MON 0B, so the script cannot see them; only a comparison with a golden can. `e2e_nd100`
has goldens and catches them (rerun on SINTRAN), but `run-probes100.sh` WRITES the goldens, and in
the shell lane it would write the wrong `.out` for FO2, NIN1, NINB and DT01 with no warning. And
the full test is not faster today (6.1). Once item 1 of 6.4 is fixed in nd100x / ndmonlib, a
`--recheck-shell` run decides whether the default can change.

## 7. After nd100x 867947e: the shell's prompt as SINTRAN's (2026-12-11, afternoon)

nd100x 867947e (ndmonlib b1c7186, nd500x 6cd9ab6), the binary the lane uses: `nd100x --version`
prints `1.0.22 (git 867947e-dirty, built 2026-12-11 12:28:21)`; the two source files of the
commit were saved before that build.

### 7.1 The bytes

Read from the raw stdout of each `--shell` run of `--recheck-shell` (FO2, RP08, NINB, NIN1, DT01):

| program | last bytes |
|---|---|
| RP08 (last OUTPUT without `$`) | `3.750\r\n@\nShell exited.` |
| FO2 (last OUTPUT with `$`) | `done\r\n\r\n@\nShell exited.` |
| PLANC-100 F, BRF-LINKER | `...\r\n\r\n@\n` |
| start of a run | `\n@Loading .../FO2.PROG...` (the command read from stdin is not echoed) |

So after every program the shell writes CR LF and then `@`, no blank. The SINTRAN lane's
`output.txt` keeps that line end: RP08 `3.750\n`, FO2 `done\n\n`, NIN1 `2\n\n`.

### 7.2 The change

- `tools/oracle/shell100.py` `segments()`: the segment ends in front of the last `@` at the start
  of a line (it looked for `@ `, which no longer comes: every output got a last line `@`).
- `tools/moncall/run-nd100.sh`: stops at a line that is just `@`, and no longer adds a line feed
  (the shell writes it now; with it, every probe had one line feed too many). ctest
  `moncall_nd100`: 18 of 18 equal (0 of 18 on this nd100x before the change).
- `tools/oracle/test_shell100.py`: tests from the bytes of 7.1 (both endings); 4 failed on the
  old code, 22 of 22 pass.

### 7.3 Both lanes

`--recheck-shell` on FO2, RP08, NIN1 (`%in=21`), NINB (`%in=0012.500|0034`), DT01, DT02, DT03:

| probe | result |
|---|---|
| FO2, RP08, NIN1 | equal |
| NINB | shell `34\n@\n`, SINTRAN `34\n@\n\n`: one more empty line on SINTRAN after the second `@` (the second input line is read at the prompt). Why was not measured. |
| DT01-DT03 | the date (`DECEMBER 11, 1996` against `JUNE 8, 1988`), and the BRF/PROG differ |

The whole `e2e_nd100` in the shell lane (Release, `E2E100_SHELL=1`): **708 of 708 match, 481 of 481
designed, 0 failed; 0 probes run again on SINTRAN** (49 in 6.1). The only SINTRAN runs were the
not-trusted items run on both lanes (OFO2, RFO2, ODT01-03, RDT01-03), every one `equal` in
`shell-fallback.tsv`. Wall time 36 min 0 s (18 min 36 s in 6.1); the time was not broken down,
so why it is longer is not known.

`tools/oracle/shell-not-trusted.txt`: FO2, NIN1, ?FO2 and ?DT0[123] removed (measured equal above).
Left: DT0[123] (date), NINB and ?NINB, ?NIN1 (no e2e probe ran it).

### 7.4 Default

Item 1 of 6.4 (the empty line) and the `@ ` of item 3 are gone. Left: the date (DT0x) and NINB's
empty line after a second prompt. Whether `ORACLE_SHELL` / `E2E100_SHELL` go on by default is for
the owner; not changed here. Against it today: the full e2e was slower in this run than in 6.1
(cause not measured), and `run-probes100.sh` in the shell lane would still write a wrong `.out`
for NINB and DT01-DT03 unless they stay on the not-trusted list (they do).

### 7.5 The date is a known difference

The date of DT01-DT03, and the date stamps in their object and program files, differ by design:
the owner decided (2026-12-01, 2026-12-02) that ndmonlib shifts the host clock by whole decades
and stores the shifted date at the first open, so the shell's date cannot match the clock of a
booted pack. These probes stay on `tools/oracle/shell-not-trusted.txt` for that reason, so they
always run on SINTRAN as well; they are not masked. NINB's empty line is with the ndmonlib
session.

## 8. NINB's empty line: the CR INPUT I4 left (2026-12-11, evening)

Measured on SINTRAN (the SINTRAN lane of `planc100-oracle.sh` with `ND100_KEEP=1`, NINB with `%in=0012.500|0034`):
the raw session log ends `0012.500
0034  12.500    34
@

@`. The terminal trace shows every key read
by the driver before the program's output; the CR after `0012.500` was echoed (a CR alone) when the program took
it, the CR after `0034` was never echoed. So INPUT with I4 took the four digits and left the CR in the
type-ahead; the command processor took it as an empty command: the echo CR LF, then the prompt's CR LF and `@`.
An empty line typed at the prompt gives the same `@

@` (`tools/image/lane2-commands.sh`, raw session
log). The shell took the CR as an empty command too but printed nothing for it (`34
@
@`).

Fixed in ndmonlib 8999875 (an empty line, and a line that runs nothing, prints CR LF as CC does), nd500x 9d5ef9c,
nd100x 0898716 (the shell gives empty lines to ndmonlib and echoes a line typed ahead with CR LF). The shell now
gives `34
@

@` for NINB, as SINTRAN does. NINB and ?NINB stay on `tools/oracle/shell-not-trusted.txt`
until `--recheck-shell` says equal.

## 9. The shell lane made the default (2026-12-11, night)

The owner's decision: the shell lane is the default, the not-trusted list stays. nd100x binary
`1.0.22 (git ea2e597-dirty, built 2026-12-11 14:41:38)`; ea2e597 has 0898716 (section 8) in its
history, and only `nd100x.ini` is changed in that checkout.

### 9.1 NINB on both lanes

`planc100-oracle.sh --recheck-shell` on `tests/oracle100/NINB.PLNC%in=0012.500|0034`: **equal**
(shell 1.2 s, then one SINTRAN boot; 23 s in all). Both `output.txt` end `34
@

`. NINB is
taken off `tools/oracle/shell-not-trusted.txt`. `?NINB` and `?NIN1` stay: `e2e_nd100` has no
loaded probe ONINB, RNINB, ONIN1 or RNIN1 (none in its run folder), so nothing measured them.
DT0[123] stays (7.5).

### 9.2 The change

- `tools/oracle/planc100-oracle.sh`: `ORACLE_SHELL` defaults to 1; `ORACLE_SHELL=0` runs the
  SINTRAN lane only. `run-probes100.sh` calls it, so it follows; a listed item still writes
  SINTRAN's `.diag` / `.out`.
- `src/be-nd100/tests/e2e_nd100.c`: the shell lane unless `E2E100_SHELL=0`.
- `tools/oracle/README.md`, `README-ND100.md`, `docs/setup-new-machine.md`.

### 9.3 The whole e2e_nd100 with the new default

Release build in a fresh build folder, no `E2E100_SHELL` set:

| | result |
|---|---|
| result | **728 of 728 match, 486 of 486 designed, 0 open, 0 failed** |
| probes run again on SINTRAN | none ("failed in the shell lane" was not printed) |
| `shell-fallback.tsv` | not written: no item fell back |
| `summary.txt` of the 1454 run folders | every one `lane: shell` |
| wall time | **15 min 13 s** (36 min 0 s in 7.3, 18 min 36 s in 6.1) |

The time per session cannot be read from this run: the test's output is buffered, so every line
came out at the end. Why 7.3 took 36 minutes is still not known.

ODT01-03 and RDT01-03 ran in the shell only: the list holds `DT0[123]`, which does not match the
`O`/`R` names, and `?DT0[123]` was taken off in 7.3. Whether their dates differ from SINTRAN in
this run was not checked.

