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
