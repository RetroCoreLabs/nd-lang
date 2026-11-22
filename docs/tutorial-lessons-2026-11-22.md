# Lessons from the tutorial programs (2026-11-22)

What the tutorial `docs/tutorial` and its programs `tests/tutorial` say about our compiler and
tools. Everything below was checked on the host only (no emulator was started): our `planc`
and `planc-run` built from the tree as it stood on 2026-11-22, with the other sessions'
uncommitted changes in it.

Open items only. The out-of-date tutorial text (chapters 1, 16, 19, 20, 21, `index.md`) and
the missing words on how to run `planc` and `planc-run` were fixed in the chapters; what is
left are faults of our compiler and gaps.

## A. Our compiler and tools

1. **Our ND-100 messages for the tutorial are held by no gate.** `tutorial_nd100`
   (`tests/tutorial/nd100-gate.sh`) compares the output of the 11 programs that have a `*F.out`;
   no test compares our `--target 100` messages with the `*F.diag` files (T2014F, T2015F,
   T2105F, T2106F were checked by hand on 2026-11-22).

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
