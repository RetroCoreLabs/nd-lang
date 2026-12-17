# Plan: finish the cross compilers

**Next:** step 1 (the measurement), once the owner has agreed to this plan. Nothing runs before that.

A cross compiler here: a program on the PC that takes an ND source and gives what the real ND tool chain gives -
the same object, byte for byte, and the same program file after linking. The real compilers under nd500x and
nd100x are the reference. Numbers below are from `docs/measurements/work-left-2026-12-14.md` and
`docs/measurements/real-programs-2026-12-14.md` unless a row says otherwise.

## 1. The compilers and where each stands

| Compiler | In | Out | Where it stands | What is left to call it finished |
|---|---|---|---|---|
| PLANC for the ND-500 | PLANC | ND-500 object (NRF), then a `:DOM` with ndlink | 993 of 993 probe objects equal; 996 domains equal; all 12 chat sources equal | inline assembly still refused (row D4, 23 places); REAL leftovers (B3-B6); 450 of 1443 real-compiled probes compared by neither bytes nor output |
| PLANC for the ND-100 | PLANC | ND-100 object (BRF), then `:PROG` | 789 of 789 probes equal; all 12 chat sources equal | set operations not built (8 tutorial programs); nested start values built, not committed (E20); record layout after BYTES (E22); REAL8 (B3, B6); 282 refusal places in the ND-100 back end; 63 tutorial programs refused, 550 of 2125 probes not compared |
| PLANC for the PC | PLANC | C, built with libplanc on ndmonlib | 463 of 463 probes print the same as the ND-500; tutorial passes | 49 refusal places; REAL on the host (B4); 1007 of 1443 probes not on the host list |
| NPL | NPL | MAC text, the same as NPL-1896D | 1475 probes equal; 622 of 622 objects equal; the SINTRAN units equal | nothing open in the compiler itself (`docs/plan-npl-mac-editor.md`) |
| MAC | ND-100 assembly | BRF, the same as the real MAC | BRF equal on its tests | nothing open in the assembler itself |
| ndlink | NRF / BRF and the real ND libraries | `:DOM`, later `:PROG` | 996 ND-500 domains equal | the ND-100 BRF reader and `:PROG` writer, common blocks, debug information (row F7) |
| SIMULA | - | - | only the real TPH SIMULA 4.135 runs (compile listings and errors); no compiler of ours | a decision (section 4) |

## 2. Owner decisions (2026-12-17)

- **Scope: PLANC, NPL and MAC only.** No cross compiler for the other ND languages (SIMULA, FORTRAN, Pascal, COBOL
  and the rest). ND C is not compared or aligned: there is already a C cross compiler for the ND-100 and the ND-500.
- **"Finished" means all four, measured:** (1) nothing refused that the real compiler takes; (2) every saved real
  result compared, or a BUGS.md entry naming why not; (3) ndchat, the tutorial and larger real programs give the
  real object; (4) the gates green on GitHub, all platforms.
- **The ND-500 and the ND-100 first.** PLANC for the PC is finished afterwards, in a focused round of its own.
- **The ND-100 rule:** PLANC-100 F and PLANC-500 G may not take the same language. What decides is the real
  PLANC-100 F: if it compiles a program and the program runs, ours must do the same. What F refuses is not a gap.
- **Later, low priority, after the compilers:** chapters in NDInsight for every ND language (getting started,
  compile and run, example programs); and a research chapter on disk input and output in SINTRAN III - which
  monitor calls create a data file and an index file, read and write at random places, and make a file longer -
  as the base for a database server.

## 3. Why the order starts with a measurement

Today the ND-100 gap list is a guess in one direction: the 63 refused tutorial programs were counted against what
PLANC-500 G takes, and real PLANC-100 F was run on only 15 tutorial programs. 550 of the 2125 ND-100 probes were
compiled by F and never compared. So nobody knows yet:

- which of the 63 F takes at all (those it refuses are not work);
- which of the 550 already equal ours (no work) and which differ (work);
- which groups are largest, which decides the order.

Running real F on everything first costs emulator time and no compiler code, and turns the guess into a list. The
same holds on the ND-500 for its 450 uncompared probes. So step 1 below is the measurement, and the order of the
building steps after it comes from its counts, largest group first.

**Shell mode first (owner 2026-12-17).** The real compilers are run in the emulators' shell mode where it works
(no SINTRAN boot; `tools/oracle/planc100-oracle.sh` already does this by default, about 0.5 s a compile, and falls
back to a booted SINTRAN, writing each fallback to `shell-fallback.tsv`). Every fallback, and every result that
differs between shell mode and booted SINTRAN, is a fault of the emulator or of the monitor-call emulation: it is
written down with the program and the monitor call and sent to the sintranx session, which owns the monitor calls
(ndmonlib). The booted SINTRAN result is the reference until such a fault is fixed.

## 4. Order of work

| Step | What | Done when |
|---|---|---|
| 1 | Measure: real PLANC-100 F on all 212 tutorial programs and the 550 uncompared ND-100 probes; the 450 uncompared ND-500 probes onto the byte lists. Every result sorted into: equal / differs / ours refuses what F takes / F refuses too | a table of groups with counts, in docs/measurements |
| 2 | Commit the half-done ND-100 nested start values (E20) after `e2e_nd100` | E20 committed, gate green |
| 3 | Build group by group, largest first, from the step 1 table, on both machines (candidates already known: ND-100 set operations E21, record layout E22, REAL and REAL8 B3-B6, ND-500 inline assembly D4, the ND-100 refusal places) | each group's programs equal the real object |
| 4 | Larger real programs (phase R), on both machines | table rows equal |
| 5 | ndlink for the ND-100 (`:PROG`) (F7) | our `:PROG` equals the real one for the tutorial |
| 6 | Gates green on GitHub; the four tests of section 2 measured and written down | the ND-500 and ND-100 compilers called finished |
| 7 | Later: PLANC for the PC, in a focused round | the same four tests on the PC |
| 8 | Later, low priority: the NDInsight language chapters and the SINTRAN disk input and output research | chapters written |
Each step: one agent at a time, a progress line every 20 minutes, stopped when silent, checked and committed by the
coordinating session; a running cost note in each report.
