# PLANC handoff, 2026-11-01 (from the WSL session to a PowerShell session that has Ghidra and WSL)

All paths here are relative to the repository root. Windows: the folder of this repository;
WSL: the same folder under /mnt/. Build folders live in /tmp inside WSL and were wiped on
2026-11-01 (the disk had filled); rebuild with
`cmake -S . -B /tmp/cmkg -DCMAKE_BUILD_TYPE=Debug && cmake --build /tmp/cmkg -j8 --target planc_driver planc_unit_tests`.

## State, measured 2026-11-01

- All 28 PLANC gates pass: `tools/run-gates.sh --nd100 /tmp/cmkg` (e2e_nd100 alone takes about 60 minutes).
- NPL 1475 probes equal; MAC mac_unit 770, mac_brf 622. Commits are local, nothing is pushed.
- Not Claude's, leave alone: `vscode-npl/examples/strings.npl` (modified), `vscode-npl/a.out` (untracked).
- Uncommitted by design: `docs/measurements/k5-1-statement-end-2026-11-01.md` (the Ghidra session's file).

## The one open job: K5-1 (PLANC-100 F after a scanner error)

`python3 -I tools/oracle/compare-f-probes.py /tmp/cmkg` gives 20 of 36 equal. The 16 that differ (FSW01-FSW12, FSX05,
FSX06, FSY06, FSZ04) all have an IF or FOR as the first word of the line after a line with a scanner error (`9B =: b`).
Our rule is `next_line_joins` in `src/fe/parse.c` (numbers, names, minus, brackets are built; IF and FOR are not).

Known (measured live or read, details in `docs/measurements/k5-1-live-fsx05-2026-11-01.md`):
- The scanner error exit (`ram:04b6`) zeroes the line buffer cells `13a4`/`13a5`, so the rest of the bad line and its
  line end are lost. Our lexer already does that.
- The first word the reader returns after the error of line 6 is the IF of line 7 (read by the catcher's skip loop at
  `ram:1c4c` through `54cb`/`514b`).
- In FSZ04 the IF routine (`ram:3f8b`) is never entered; in a normal IF it is.
- In FSX05 the first entry of the expression statement (`ram:5b72`) comes after the whole of line 7 is in the token ring.
- NOT known: how the words of line 7 are consumed so that FSZ04 gives MISPLACED STATEMENT "ENDIF" and no warning, while
  FSX05 gives the warning and ILLEGAL SYNTAX "ENDIF" one line later. Section 1b.7/1b.8 hand-runs in the Ghidra file are void.

Next: with Ghidra, trace what the catcher skip loop (`ram:1c3a`) and the statement tail (`ram:1cd7`) do with the words
of line 7 up to the first end of statement, then build the rule in `src/fe/parse.c` and run the compare script until the
16 are equal and `planc_unit_tests` still passes.

## Live debugging of F (works; each stop costs tool calls)

nd100x needs `--debugger -p PORT`; the CPU then starts PAUSED. Run the oracle with `ND100X` pointing at a wrapper that
execs `nd100x -d -p 4712 "$@"` (and `ND100_WORK` a fresh folder per run), then: connect, attach with stop=false,
set ONE instruction breakpoint, continue. The same virtual addresses run in SINTRAN's boot code, so every breakpoint
needs a condition on the first words of the routine, for example `[0x5be2] == 0xf120 && [0x5be3] == 0xc869`.
Real first words (read from the running F): `1599` cd67 ba0f 0003; `1c36` cd67 ba7c 0004; `514b` cd67 ba7a 000b;
`5b72` cd67 ba7b 0005; `6250` cd67 ba7d 0026; `3f8b` cd67 ba70 0003; `5be2` f120 c869.
Read data with `dspace:`. Token ring: `dspace:0x1c43`, four words a node (next, previous, kind, entry); read and write
pointers at `1c41`/`1c42`. Order-check state `1bdf`. Always run a control that must hit before believing a silent run.
Do not kill emulators you did not start; other sessions run their own nd100x. Stopped emulators end by the oracle
script's own timeout.

## Other open work (full list in `docs/TODO.md`, steps 2 to 5)

C2/C9: 7 G probes fail when added to `tests/oracle/MANIFEST` (CSX22, CSX25-CSX29, STD06), each tail needs a rule from
the real G code (`docs/measurements/k5-1-statement-end-2026-11-01.md` section 3 has addresses). C7: no G measurement.
Back ends D, E, F and the host/REAL items are in `docs/PLAN.md`.

## Rules for this repository

No Claude or AI mention in commits or documents; commit with explicit paths; no root-anchored paths in committed files;
no unicode in compiler or assembler inputs; no worktrees or copies of the repository; never kill a process without asking.
