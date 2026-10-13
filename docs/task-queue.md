# Task queue

**Next:** card T1. One card at a time. When a card ends, the next one starts in a NEW agent with an empty context.

## How the queue is run (owner's rule, 2026-10-13)

- One card is one narrow task. One agent takes one card, does it, writes the result, and EXITS.
- A card has a stop rule: about 60 tool calls. At the limit the agent stops and reports what is left. The left-over becomes a new, smaller card. No agent works through a list.
- The agent prompt is short: the card text, the standard rules below, nothing else. It does not read the whole plan, the whole skill file or the whole `BUGS.md`; the card names the exact files.
- The coordinator launches the next card only when the previous one has reported and its result is committed. It never sends a running agent a second instruction.
- XMSG work (`runtime/ndlibxmsg`, `ndxmsgd`, XMP routines) is on hold. No card touches it.
- A card that needs an owner decision does not start. The decision list is in `PLAN.md`.

## Standard rules for every card (put these lines in the prompt, no more)

- **Copy the real compiler** (owner, 2026-10-13): ours always does what the real compiler does, and the
  difference with the manual is documented (manual sentence and source, probe, real behaviour, manual
  behaviour, ours). Only when 100% sure (proved by a probe run on the real compiler). Every case gets new
  unit tests for both sides: a unit case for ours and the probe with its real object and printed output
  for the oracle (byte test and e2e test). Not sure: stay refused by name and open a `BUGS.md` entry.

- Repo is the current folder, in WSL. Verify before stating; a document is a claim. No workaround: fix at the root or write the open problem into `BUGS.md` by name.
- Plain short words. Keep every true comment; add comments. No drive letters or home paths in repo files. No mention of any AI in files or commit messages.
- Never kill by process name, only by PID of a process you started. Never delete a folder without listing it first.
- Scratch output goes under your own folder in the WSL home, never inside the repo. Own build folder, Debug with `-fsanitize=address,undefined`. Run ctest only with stdin from `/dev/null`. A gate that says Skipped was not tested.
- Never commit. Final message: outcome first, short sentences, numbers with gate names, what is left.

## Cards

Each card: id, task, files, done when, gates.

### ND-500

- **T1. Entry of a local subroutine, trace.** Task: trace the real PLANC-500 G on two probes (one with a local subroutine, one without; add `--trace-file` to the `run_shell` line of `tools/oracle/planc500-oracle.sh`) and list the addresses executed only in the first. Files: `tools/oracle/planc500-oracle.sh`, `docs/be-nd500/byte-differences.md` section 22 (hand-over note exists). Done when: the routine addresses are written into section 22, with the first six steps read. Gates: none.
- **T2. Entry of a local subroutine, rule.** Needs T1. Task: read the routine found in T1 in the disassembly, write the rule, fix the wrong comment in `val_sub` (`src/be-nd500/regs.inc`). Done when: the comment is true and cites the addresses. Gates: unit.
- **T3. Local subroutine, positions.** Needs T2. Task: probe a local subroutine first, last, between statements, nested depth 2, with and without parameters; compare with ours; one probe per differing case. Gates: unit, bytes_nd500, domains_nd500, e2e_nd500.
- **T4. Packed `:=:` on a signed component.** Probe, then build or hold as a written difference. Gates as T3.
- **T5. Packed FOR variable (signed, enumeration, counting down).** Same method. Gates as T3.
- **T6. Packed uses on records not in a module.** Same method. Gates as T3.
- **T7. MONITOR_CALL value with a call behind an array parameter.** Same method. Gates as T3.
- **T8. PKU10, PKU11, PKA01: measure and write down only.** No code change (needs Q3).
- **T9. Re-check the open ND-500 entries of `BUGS.md`, part 1 (A and B series).** Run each against the current tree; close those proven; write what blocks the rest. Gates: the ones the entry names.
- **T10. Same, part 2 (C series).**
- **T11. `nd500-as` C16 experiment.** Try every text we can write for the BE22 constant `CE0080/CD80`; write the evidence into `BUGS.md` C16. No code change in the other repository.

### ND-100

- **T20. D15: arrays of records.** Probe on the real PLANC-100 F, build. Files: `src/be-nd100/emit100_rec.inc`. Gates: unit, brf_unit, e2e_nd100 (set the ctest timeout to 7200 first: that is T29).
- **T21. D15: arrays and BYTES inside a record.**
- **T22. D20: NOT, shifts, ABS, `**` on 32-bit values.**
- **T23. D20: a 32-bit FOR variable; a WRITE parameter that is an element.**
- **T24. D33 to D35.**
- **T25. D13 leftovers: arrays of 32-bit elements and records in a routine.**
- **T26. D31: ON OVERFLOW per operator** (measured in `docs/be-nd100/handler-patterns.md` 1.8).
- **T27. STANDARD routines** (measured NS1 to NS3, `docs/be-nd100/routine-patterns.md` 13).
- **T28. D44 and D9: decide by the standing rule and write it into `BUGS.md`; D3 try.**
- **T29. e2e_nd100 under ctest:** set the TIMEOUT property to 7200 in the CMake test definition so the gate can run under ctest.

### Housekeeping

- **T40. Windows H10** (`-Werror=clobbered` in `nd500_emit`, `src/be-nd500/emit.c`). Root cause, fix, build on Windows with `build.bat` Release.
- **T41. Windows H11** (`%lu` for a 64-bit value in `src/ndlink/tests/e2e_nd500.c`). Fix, build Debug on Windows.
- **T42. Repo hygiene table** (`docs/repo-hygiene.md`): list what lives only outside the repo, with sizes; `.gitignore` check; drive-letter and home-path check.
- **T43. Comment audit, part 1** (texts P1 to P15 of `docs/comment-audit-2026-10-12.md` section 7): comment-only edits, proof that the compiler output of the corpus is unchanged.
- **T44. Comment audit, part 2** (P16 to P31).
- **T45. Comment audit, part 3** (F1 to F16; F15 is out of date).
- **T46. Tutorial test:** a ctest entry that compiles every tutorial program for the ND-500 and the host; failures listed in `tutorial/OPEN`.

### Front end and editor (needs Q17 and Q18 first, not started)

- **T60 to T66:** see `docs/tools/editor-plan.md`; each step becomes a card when Q17 is answered.

### Left for the owner (no card)

Q1 to Q20 in `PLAN.md`, the NPL layout, the NDInsight commit, BYTES with a negative lowest index, and everything about XMSG.
