# Handoff, PLANC front end work, 2026-10-15

Everything below is pushed to origin/master. Nothing is left uncommitted by this work. The
plan with the outstanding items is `docs/PLAN.md` (phase K, rows K3 and K4, and the open lists).

## State

- K3 (statement order) is closed. The real order check (`src/fe/order.c`) decides every rule that
  could move onto it. The flags `escape` and `eos_back` stay: they are the real catchers' mechanism.
- K4 is started: the statement table `src/fe/stmt.c` (unit test `stmt.the_table_of_kinds`), the
  unknown-name rules (`docs/measurements/unknown-name-2026-10-15.md`, probes `tests/oracle/dcl/UNK01`-`UNK05`
  and `NPD01`), and the end-of-source rule (the message ILLEGAL MODULE TERMINATION belongs to the `$EXIT` and
  to an included file that ends, not to the end of the main file; probes `tests/oracle/pre/EOF01`-`EOF04`).
- The order check, the statement table and the parser agree on every program of
  `tests/oracle/MANIFEST` and `tests/tutorial/MANIFEST` (`planc --order-shadow`, test
  `diag_text.order_check_agrees_with_the_parser`; `tests/oracle/ORDER-OPEN` is empty).
- Last full run in the shared checkout: 12 gates pass, unit tests 201/201, host tests pass.

## Open, in the order I would take them

1. The other names in `tests/oracle/TEXT-OPEN`: ADP10, CMD08, CMD21, CST01-CST03, LEX77; in `tests/tutorial/TEXT-OPEN`: T0504
   (INCASE 2:4 inside a FOR: the list ends at the 4), T1212 (the real compiler traps), T1508 (a data-element named like a
   standard routine: BUGS.md B2, probes STD01-STD12). Closed on 2026-10-18: DCL16, DCL24, DCL50, DCL64, DCL65, MAC19, LEX54,
   ENM04, LEX78, LEX89, LEX95, T0408, T0503, T0607, T0709, T1013, T1205, T1304, T1403, T1602 (probes ENM, GOP, UPL, ADP, PRM, OUT, MIX, SET,
   EXQ). The unknown-name spec explains TYN13 (TYN12 and UNK05 are closed).
   CMD08: four of five messages match; the fifth (MISPLACED STATEMENT "MODULE") needs the parse state 2 after the
   unknown-name declaration and a refused MODULE, and then the real compiler is silent for the rest of the module
   (no ENDMODULE message), which the order check and catcher notes do not explain. I tried it and took it out:
   ours then gave INVALID ARRAY FOR INISTACK and MISPLACED ENDMODULE that the real compiler does not. CMD21: needs
   the $CONSTANT command code read. Probes pre/CST01-CST03 (real results kept) show that after MISPLACED "KA" the
   FIRST WORD OF THE NEXT LINE is taken into the failed statement: INTEGER (CST01) is swallowed and its colon is
   ILLEGAL SYNTAX, a lone 7 (CST02) gives EXPRESSION DOES NOT STORE A VALUE, MODULE (CMD21, CST03) is ILLEGAL SYNTAX.
   So the failed command line seems not to end its statement. The statement kind 14 goes to 0800614B, which reads
   the name with 0800C652 and raises the error at 0800514A; the symbol reader 0800BF1A has a put-back queue at
   08008FA4/08008FA8. Not read: why the line end is lost. Ghidra has no PLANC-500 G loaded; the text
   nd500/planc-500-g00.asm was used.
2. J7: `e2e_chat_host` flakes now and then. Waiting on output instead of fixed pauses made it worse (8 and 11
   of 20 runs failed; the unchanged test failed 0 of 20): the screen stream depends on when each line is sent.
   See the J7 row in the plan.
3. Not yet built: the table of the lists inside IF, CASE, FOR, DO and ON (`080094E4`); WHILE outside a loop
   (not decided by the order check; read where the real compiler refuses it).
4. K5 (PLANC-100 F: 80 of 563 programs differ from G, grouped in `docs/measurements/planc100-f-vs-g-2026-10-18.md`; the batch is `tools/oracle/run-probes100.sh` on copies, parts of 200, at most 256 files per boot. Built 2026-10-18 for the ND-100 target: USING, packed negative bound, CASE REQUIRE ELSE, x/0 in $IF, type rules, no based numbers. Open: what follows a scanner error (FSZ01-FSZ08, ram:14ef and the token reader at ram:04c9), the inline assembler lines, STD07/STD11, the line limits LEX83-88), C16 (one message table), the other phase K rows.

## Questions for the owner that are still open

Run the real compiler on the ND-5000 microcode CPU for B3 and DCL06; Q3, Q4, Q6-Q11, Q13-Q16, Q18-Q20;
the message table (also with the NPL session). They are in the plan and earlier handoffs.

## How the work was done (so the next session can repeat it)

- Probe first: put a small program under `tests/oracle/<dir>/` with an unused name, run
  `tools/oracle/run-probes.sh` on it with `SINTRAN_ROOT` pointing at the oracle root and `ORACLE_TIMEOUT=60`.
  It writes `NAME.diag` beside the program. Check with `ls` that the name is free first: two existing probes
  were overwritten once and had to be restored with git.
- Edits to `src/fe` were made in a private git worktree on its own branch, tested there, then cherry-picked
  into the shared checkout and gated again before the push. After `git reset --hard` in that worktree the
  `external/ndmonlib` link and the executable bits of `tools/oracle/*.sh` and `tools/image/*.sh` must be set
  again, or the configure step fails and the old build is tested by mistake.
- Gates: the 12 ctest groups of the shared build, plus `planc_grammar`, `host_unit` and `tutorial_host`.
- Commit with explicit paths. The NPL/MAC session works in the same checkout: do not edit its folders
  (`src/npl`, `src/npl_lsp`, `src/mac`, `vscode-npl`, `docs/npl`, `tests/npl`, `tools/npl`,
  `docs/plan-npl-mac-editor.md`). Check `git remote -v` and `git log origin/master..HEAD` before a push.
- Heredocs through Git Bash lose one level of backslashes: write message files from inside WSL, or use the
  file tool.
- A 46 MB trace file named `1.compile` appeared in the repo root from a probe run once; it is not tracked.
  Delete such files after a probe run.

## Local commits in other repositories, not pushed

nd500x, pcc-nd500, norskdata-ndfs and RetroIO have local commits (the nd500x fixes for PKA01 among them).
`/usr/local/bin/nd500-as` is still the old build and needs a sudo install of the fixed one.
