# Lessons from the tutorial programs (2026-11-22)

What the tutorial `docs/tutorial` and its programs `tests/tutorial` say about our compiler and
tools. Everything below was checked on the host only (no emulator was started): our `planc`
and `planc-run` built from the tree as it stood on 2026-11-22, with the other sessions'
uncommitted changes in it.

Open items only. The out-of-date tutorial text (chapters 1, 16, 19, 20, 21, `index.md`) and
the missing words on how to run `planc` and `planc-run` were fixed in the chapters; what is
left are faults of our compiler and gaps.

## A. Our compiler and tools

1. **The ND-100 tutorial programs are held by no gate.** `tests/tutorial/ND100` is read only
   by `fill-chapters.py`; no test compares our `--target 100` messages or output with the
   `*F.diag` / `*F.out` files. Checked by searching `src`, `tests`, `tools` and `CMakeLists.txt`
   for `ND100` and `T2015F`. Two differences were found by hand (items 2 and 3), so a gate
   would catch something today.
2. **`ch21/T2105F`: we give 2 of the real 3 messages.** PLANC-100 F also gives
   `15/MAIN *** WARNING - FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION` for `FOR i IN 3:1`
   (line 15). Ours stops after the two `CASE` errors. With the `CASE` made complete in a
   copy, ours refuses the `CASE` on the ND-100 (`BUGS.md` D41), so whether our ND-100 front
   end gives this warning at all is **not verified**. G gives no message for the same source
   (`ch21/T2105.diag`).
3. **`ch20/T2015F`: ours refuses, F gives a message.** F: `8/MAIN *** ERROR - ILL.
   REFERENCE(S)`. Ours: `not compiled yet: an inline assembly instruction of a form that was
   not measured (BUGS.md A1)`. The real text is known (it is in the `.diag`), but we do not
   give it.
4. **`ch19/T1901F`: our ND-100 build refuses the file routines.** Five lines (13, 17, 23,
   24, 31) give `not compiled yet: this standard routine`. F compiled it with no message and
   it ran (`T1901F.out`). The ND-500 build of `T1901` compiles.
## C. Gaps a new PLANC user would hit (from `index.md`, "To come", not re-checked)

- Routine families, `ALIAS`, `INLINE`/`STANDARD`/`SPECIAL`/`REFERENCE` routines, nested
  modules, `BITS`, and `=` in a declaration are not in any chapter (`index.md` lines 84-86).
  `BITS` appears only as a name that cannot be used (`ch05/T0508`).
- Our host build refuses every `$*` line (`HOST-OPEN`, `BUGS.md` A1), so chapter 20 cannot be
  tried on the host at all; a reader is not told this in the chapter's first section, only
  in "What could not be checked".

## Not done

- No program was run on nd500x or nd100x (not allowed in this pass), so no ND-500 or ND-100
  output of ours was compared here beyond what `tutorial_host` checks.
- The prose of chapters 2 to 15 was not read line by line against the programs; only the
  claims about our compiler and the cross-chapter claims above were checked.
