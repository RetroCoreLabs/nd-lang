# Lessons from the tutorial programs (2026-11-22)

What the tutorial `docs/tutorial` and its programs `tests/tutorial` say about our compiler and
tools. Everything below was checked on the host only (no emulator was started): our `planc`
and `planc-run` built from the tree as it stood on 2026-11-22, with the other sessions'
uncommitted changes in it.

## What was run

- `ctest -R tutorial_host`: passed (every MANIFEST program with a `.out` prints the same, or
  is on `HOST-OPEN`).
- `planc_unit_tests messages_match_tutorial`: 46 programs without an output give the real
  messages word for word, 1 open (`T1212`, on `TEXT-OPEN`).
- Every `<!-- file: ... -->` block in `docs/tutorial/*.md` was compared with the file it names:
  all equal. Not named in any chapter: `ch12/T1212` (named in `new-findings.md` only) and the
  ND-100 copies `T1901F`, `T2015F`, `T2016F`, `T2101F` to `T2108F` (their `.diag` is shown,
  the source is the same as the ND-500 one).
- `planc` was run on all 227 `.PLNC` files (ND-500 for the MANIFEST ones, `--target 100` for
  the `*F` ones) and our messages put beside the real `.diag`.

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
5. **A new user cannot compile the monitor-call programs without knowing about `-I`.**
   `planc ch16/T1603.PLNC` (and `T1604`, `T1901`, `T1903` to `T1906`) gives
   `THE MON-CALL-NAMES FILE WAS NOT FOUND`; with `-I tests/tutorial/ch18` (where a copy of the
   names file lies) they compile and `planc-run --on host` runs `T1603`. The message is the
   real compiler's, so it is right that it says nothing more, but no chapter tells the reader
   where the file is or that `-I` is needed (`18-monitor-calls.md` lines 17-21 only describe
   the emulator set-up).
6. **The tutorial never says how to use our own compiler.** No chapter shows `planc` or
   `planc-run` (searched `docs/tutorial/*.md`; the only mention is `21-the-nd-100.md` line 515,
   "planc --target 100 was run by hand"). `planc-run --on host --planc PATH FILE.PLNC` ran
   `T0101` and printed `Hello, world!`. A reader who wants to try the programs has to find this
   in `src/run` themselves.

## B. Tutorial text that is out of date or wrong

7. **The file routines are built, the text says they are refused.** `19-files.md` lines
   579-585 and `index.md` lines 75-77 say `planc` refuses `OPEN`, `CLOSE`, `FILESIZE`,
   `BLOCKSIZE` and the random `INPUT`/`OUTPUT`, and that `T1901` to `T1905` and `T1907` are on
   `OPEN` and `HOST-OPEN`. Measured: `OPEN` and `HOST-OPEN` hold only `T1905` and `T1907`
   (cause: the `.out` is SINTRAN III's, `BUGS.md` B10); `T1901` to `T1906` compile with
   `-I ch18`; `tutorial_host` passes; the `BUGS.md` B10 title says "built on the ND-500 and on
   the host".
8. **`20-inline-assembly.md` lines 642-645 is out of date.** It says `T2007` and `T2016` are on
   `TEXT-OPEN` and that ours gives no `NOT RECOGNIZED`. Measured: `TEXT-OPEN` holds only
   `T1212`; ours gives `OPERATION   NOT RECOGNIZED` on lines 8 and 9 of `T2007` and line 8 of
   `T2016`, the same as the real `.diag`, and the unit case counts them as matching.
9. **`21-the-nd-100.md` lines 515-517 is wrong for `T2105`.** It says ours gave "the same
   messages as F for T2105 and T2106". `T2106` is equal (8 of 8); `T2105` is not (item 2).
10. **`21-the-nd-100.md` line 528 overstates.** "a `FOR` that counts down by constants [is]
    accepted by G and not by F": F gives a WARNING for it, not an error (`T2105F.diag` line
    15). The program still fails on F, but because of the two `CASE` errors. Whether F with
    only the warning links and runs is **not verified**. (The line also reads "are accepted"
    for a list that ends in a singular.)
11. **Chapter 16 was written before chapters 17 to 21 and was not brought up to date.**
    - line 207-209: "Files, reading from terminals ... could not be run here" - chapter 19
      runs files on nd500x and SINTRAN III;
    - lines 222-224: "This tutorial has not measured which registers may be used freely" -
      chapter 20 line 656 says "The compiler forgets what it held in registers before the line";
      the two should agree or point at each other;
    - lines 261-265: "One line was run ... the ND-100 and MC68000 forms ... no test lane here
      at all" - chapter 20 runs ND-100 `$*` lines on PLANC-100 F and chapter 21 runs eight
      ND-100 programs;
    - line 269: "That is the whole language: sixteen chapters" - there are 21.
12. **`01-hello.md` line 74 says too much.** "Every program in this tutorial shows the same"
    (lines compiled = file lines + 1). Checked over all 227 `.diag` files: true for all but six.
    `T0104`, `T0508`, `T1212`, `T1308` have no summary line at all, and `T1501`, `T1502` count
    the lines of the include file too. Chapter 1 itself says so for `T0104` at line 157, and
    chapter 15 line 62 explains the include case, so only the sentence on line 74 is wrong.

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
