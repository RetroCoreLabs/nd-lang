# The ND-500 oracle in nd500x shell mode (2026-12-11)

Question: can the real PLANC-500 G, ND Linker B01 and the ND-500 test programs run in
`nd500x --monitor` (the shell where ndmonlib answers every MON call and no SINTRAN is booted),
and how fast is it?

## 1. Main finding: it already does

Read in the scripts and the test source, not assumed:

- `tools/oracle/planc500-oracle.sh` starts `nd500x --monitor --user GUEST --sintran-root <private root>`
  for each of its three stages (compile, link, run). No SINTRAN is booted. This is "lane 1".
- `src/ndlink/tests/e2e_nd500.c` (ctest `e2e_nd500`, `tutorial_nd500`) runs our domains the same
  way (`emu_argv`: `--monitor --user --sintran-root`).
- The full-SINTRAN run is "lane 2": `tools/image/lane2-probes.sh`, SINTRAN III VSX/500 booted on
  nd100x with its ND-5000, a pack image, 35 probes per boot. That is the slow one.

So the goldens in `tests/oracle` (`NAME.diag`, `NAME.out`) are lane-1 (shell mode) results.
Lane 2 checked them once: 683 of 728 equal on every point (`lane2-2026-10-14.md`).

## 2. Times (lane 1, measured today, nd500x `build/bin/nd500x`)

| what | time |
|---|---|
| LKN19: compile + link + run, whole oracle script | 0.92 s |
| 18 probes from all 11 folders, one by one | 0.13 s (compile with an error) to 1.03 s (R8A01) |
| all 27 probes of `file` and `filelib` | 47 s in all |
| one program run alone (AD03, R8A01 domains) | below 0.01 s wall |

Lane 2 time was not measured today (it needs nd100x, which other sessions were using).
`lane2-2026-10-14.md` gives no time either.

## 3. Probes compared with the goldens

Command per probe, from a scratch folder:

    ORACLE_WORK=<scratch> SINTRAN_ROOT=<root> tools/oracle/planc500-oracle.sh <probe.PLNC> out/<NAME>

and the `.diag` made with the same extraction as `run-probes.sh`, `output.txt` against `NAME.out`.

- 18 probes, two from each folder (be AD03 BE08K, dcl ADP03 DCL26, exp EXP03 TYP07, file FI03,
  filelib H03, gen GEN03, kw KW03 KW40, lex ENX03 LEX121, pre ASB03 ASE30, real R8A01 RD51,
  traps TRAP3): messages equal 18 of 18 where a `.diag` exists, output equal on all 11 that ran,
  except H03 (see 4.1).
- `file` and `filelib`, all 27: 20 of 21 with a golden `.out` equal; H02 stops (4.2). M01-M05 and
  FI12 have no golden `.out`.

## 4. Stops and differences

### 4.1 MON 221B CreateFile - setup, not an ndmonlib fault

With `SINTRAN_ROOT=~/ND500USERS` (the default), H03 stopped:
`MON halt: CreateFile with a page count: user GUEST has no good ndfs.pages_reserved and
ndfs.pages_used in USERS.JSON`. The script copies the root's `USERS.JSON`, and the one in
`~/ND500USERS` has no page quotas. With the repo's `tools/sintran-users.json` as `USERS.JSON`,
H03 equals its golden. Also: `~/ND500USERS/GUEST/LINKER-AUTO-PLNC.JOB` is missing; the script
falls back to `tools/image/files/LINKER-AUTO-PLNC.JOB` and the links work.

### 4.2 MON 50B OpenFile - stop by name (report to the sintranx session)

| probe | call | what ndmonlib says | what the program expected (golden) |
|---|---|---|---|
| filelib/H02 | 50B OpenFile | `this access code against the file's access word (a tier without all of R, W, A and C) was not measured on SINTRAN III` | the first `OPEN(f,'D','H02DATA','DATA')` after `CreateFile` succeeds ("open"); 28 more lines follow |
| filelib/M02 | 50B OpenFile | the same | no golden `.out` |

Why the access word of the new file lacks R, W, A or C in the private root was not read
(GUESS, NOT VALIDATED: the file rights a fresh `CreateFile` gives in a private root differ from
the root the golden was made in).

### 4.3 Known lane 1 / lane 2 differences (from `lane2-2026-10-14.md`, not re-measured today)

- Traps SINTRAN III raises and nd500x does not (BE19, BE41, BE42, CS09, ND01, DCL06): CPU/MMU,
  not MON calls.
- GEN24: output to logical device 5 - nd500x prints every device on its console.
- DCL31: the compiler stops in a monitor call under SINTRAN III; which call is not known.
- INI02 and 13 others: nd500x ends a program whose input ran out; SINTRAN waits.
- DT01: clock.

### 4.4 Why `tests/ndlink/order` was made with `build-base`

Read in `BUGS.md` (N14) and `how-it-builds.md`: before nd500x 57f6143, MON 422B and 412B in
nd500x gave the linker segments 2 and 3; SINTRAN III gives 0 and 1. The old domains carry 2 and 3
and are compared with `--table-segment 2 --file-segment 3`. A domain made by today's nd500x would
carry 0 and 1, so the old binary was used to keep those goldens. This is a real case of a MON
call answered differently in shell mode, now fixed.

## 5. Proposed change (not made)

The ND-500 oracle needs no move to shell mode. What is missing is the fall-back and the report.

1. **Fall back, automatically.** In `planc500-oracle.sh`, after the run: if the summary says
   `run: stopped ([STOP] MON halt: ...)` (or any stage stops on a MON halt), run the same probe
   through `tools/image/lane2-probes.sh <out> <probe>` and keep lane 2's `diag`/`out` as the
   result, marked `lane: 2` in `summary.txt`. In `run-probes.sh` the same, per probe; lane-2
   probes are gathered and run in one boot at the end (35 per boot), so the slow boot is paid once.
2. **A difference from the full-SINTRAN golden.** Keep, beside each golden, which lane made it
   (a `MANIFEST` column or `NAME.lane`). Probes whose golden came from lane 2 and whose lane-1
   result differs fall back the same way and are listed.
3. **Collect the report.** Each fall-back appends one line to `oracle-out/mon-gaps.tsv`:
   probe, call number, call name, ndmonlib's stop text, and the golden lines the program printed
   after the stop point (what it expected). The sintranx session reads that file; the lines can
   go into `src/docs/not-implemented-stops.md` in the sintranx repository.
4. **Back to shell mode.** When sintranx reports a call built, the probe goes back to lane 1 only
   after a lane-1 run equals its lane-2 golden (diag, out, NRF; domain except LINKLOCK and the two
   segment numbers). Until then it stays on lane 2.
5. **Setup.** Put page quotas into `~/ND500USERS/USERS.JSON` (or let the script use the repo's
   `tools/sintran-users.json` when the root file has none), so 221B does not stop for setup reasons.

The list for the sintranx session today: MON 50B OpenFile, access-code tier (H02, M02).
