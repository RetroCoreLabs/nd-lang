# Plan: what is left of the crash dumps

**Next:** step 1 - sintranx takes the dump: its `mon_enter` for the ND-100 run, the notice, the list.

A program that faults for ever is ended, and a program that a fault ended leaves a dump (nd500x and nd100x,
shells and run libraries). How it works: ndmonlib `docs/dump-files.md`; nd500x and nd100x
`docs/RUN-PROGRAM-LIBRARY.md`. What was measured: `measurements/crash-dump-2026-12-02.md`. This plan holds
what is not built. "Inference" marks what was not seen directly.

## 1. Opening a dump

| Where | What |
|---|---|
| sintranx | the report in a window, and the list in the task manager; "program ended, dump LED-NEW-001" after the stop text |
| `nd500x --dump FILE --dap PORT`, nd100x the same | a debugger server on the dump |

**The debugger server without a running CPU.** Not a second server. The emulator starts, puts the
pages into the same physical pages of a fresh machine, the tables and registers into the CPU, and sets "post-mortem".
Stack, scopes, variables, evaluate, read memory and disassemble work as they are, after they read by peek. Continue,
step, pause, restart, writing memory or registers and breakpoints are refused with a sentence, and the
capabilities say so. The stop event after attach is "exception", with the stop text. Note: nd100x shows a
stack only if its instruction hooks built one or the program has C debug information (`debugger.c` 3813-3824); a dump
gives it one from `CALL`. Symbols and source come from the map file the client names (`mapFile`), as now.

**VS Code:** a `dump` attribute in the two existing debug types (`vscode-npl/package.json` 605-735, "npl" launch,
"planc" attach), which starts the emulator with `--dump`; opening a :DUMP file offers it; and an
editor-features line.

## 2. Open points

- **The older guard of 501 identical traps** (nd500x `src/cpu/cpu.c`) still ends a program that repeats one
  fault, with the plain ending `ND500_RUN_FAULT`, and it does not look at progress: a program that takes the same fault
  501 times and goes on each time is ended too (inference). Removing it is the owner's to say.
- **RetroCore's ND-500 CPU:** the rule lives where a program is run (the run library's setting, the ending and its
  text). RetroCore has no such library, so nothing was changed there. When it gets one, the rule goes with it.
- **ND-100 page fault, protect violation and memory out of range** in a shell run are not stopped by name. The
  illegal and the privileged instruction are. What SINTRAN prints for the others is not measured (lane 2).
- **ND-100 call chain:** a dump names the stop only. A chain exists when the program has C debug information.
- **ND-500 names:** frames are addresses; names and lines need the map file, which the debugger has.
- **The last instruction addresses of an ND-100** are in a dump only when the instruction ring is on.
- **PROG has no size, date or hash of the program file:** the run library knows the name only.
- Known limit of the fault measure: a program that leaves its handler by a jump and then takes 1,000 fatal traps,
  each within 10,000 instructions of the one before and with no input, is ended wrongly. A loop longer than 10,000
  instructions between faults, or one that reads a file each turn, is not seen.
- **Native (`snx`) programs:** PROG, STOP, FILE, SESS, MONC, CONS and VERS are the same; REGS, CALL and MEM depend on how a
  native program runs, which is open in sintranx `plan-native-apps.md`.
- The type-ahead and typed input are not blocks of their own, but both can be in the memory. A dump is
  never sent anywhere.

## 3. Steps

Sizes: S up to half a day, M one to two days, L three to five days (guesses).

1. **sintranx** (M, its own session): the new endings of `Nd100RunEnd`; `mon_enter` for both run libraries; the
   notice and the list; `*_RUN_STOP_DUMP` from the task manager for a hung program. Tests: two sessions, one killed, the
   other runs on; ending the app during a dump.
2. **Debugger on a dump, nd500x then nd100x** (L). Test: stop the same program live and from its dump; registers,
   stack, disassembly and memory are equal; every refused request answers. Next here: nd500x, a dump read into a fresh
   machine (REGS, MAP, then MEM by physical page, the index pages `T` among them). Not there: `TRAP_NUMBER` and the trap
   registers are in REGS, the MMU on/off flags of the two spaces are not (by reading `nd500_dump.c`).
3. **VS Code and documents** (S). Grammar and extension tests; `editor-features.md`.
4. **ND-100 faults by name** (S): the third point of section 2, measured on lane 2 first.
5. **Native programs**, after sintranx decides how they run.

## 4. Owner decisions (2026-12-02)

1. Dumps go in the user's own SINTRAN folder, readable only by that user, as a file of type DUMP.
2. Everything the program could reach is saved, at most 32 MB.
3. ESCAPE and a program that ends itself with a file error make no dump.
4. The last 10 of each user are kept, the oldest deleted by itself (part of the answer to 2).
