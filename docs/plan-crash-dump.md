# Plan: end a program that faults forever, and a crash dump of every killed program

**Next:** step 1 - record on nd500x, instruction by instruction, what LED-NEW does between two
faults of its endless loop. The limits in section 2 are proposals until that is read.

The owner's order (2026-12-02): detect a program that faults forever and kill it; every killed
program is dumped, as a core dump or a Dr. Watson dump, so the problem can be analysed in a
debugger; one format for the three kinds of program (ND-100, ND-500, sintranx native), with
information a person can read easily.

Facts are from nd100x b1fc0c8, nd500x 0b83f2f, ndmonlib 8908600 and sintranx 38a15eb, by reading the
code; nothing was run for this plan. "Inference" marks what was not seen directly. File and line
are in the repository named.

Words used: a **trap** is the ND-500 CPU's name for an error condition; a **trap handler** is the
program's own routine for it (it starts with the instruction ENTT and normally returns with RETT).
A **fatal trap** is one that stops the instruction (protect violation 44B, instruction sequence
error 43B, illegal instruction, page fault 46B and so on). **Lane 2** is SINTRAN III VSX/500 L on
nd100x.

## 1. What exists today

| Part | Today | Missing |
|---|---|---|
| ND-500, endless identical fault | `raise_trap` stops after 501 identical fatal traps in a row: same instruction, data address and trap (nd500x `src/cpu/cpu.c` 1742-1780) | A loop that alternates (LED-NEW: 43B, 44B, 43B) sets the count back each time. The count never looks at progress, so a program that takes the same fault 501 times and goes on each time is ended too (inference). It is per host thread and is not set back when a new program starts. The text goes to standard error only. No test names it (searched nd500x `test`) |
| ND-500, the stop text | `nd500_run_execute` writes trap, program address, data address (nd500x `src/mon/nd500_run.c` 469-478) | registers, stack, memory |
| ND-100, privileged instruction | stops by name (nd100x `src/cpu/cpu_instr.c` 67-124, `src/ndmon/nd100_run.c` 235-275) | |
| ND-100, illegal instruction, protect violation, page fault | `cpu_interrupt(14, ...)` (nd100x `src/cpu/cpu.c` 465-520) sets the bit and jumps back into `cpu_run`. The interrupt mask is 0 after the reset before a load (`cpu_reset` 1454), and a level change needs the interrupt system on (661-673), so nothing handles it. Inference: the program goes on at the next instruction, or repeats the fetch, unnoticed | A stop by name |
| ND-100, a fault on every fetch | the jump skips the end of the loop, where `ticks` is counted down (`cpu.c` 1156, 1194-1198, 1288). Inference: `cpu_run` never returns and the stop flag is never seen | The same stop by name |
| How a run ended | nd500x seven endings (`src/mon/nd500_run.h` 34-42), nd100x four (`src/ndmon/nd100_run.h` 67-73) | nd100x has one ending for a monitor call stop, a privileged instruction, an ended input and a watchpoint. "Aborted" is one value for ESCAPE, a closed window and an abort (sintranx `src/app/main.c` 179) |
| Program and session state | `MonProgram`, `MonSession`, `MonSystem` (ndmonlib `include/ndmon/mon_session.h` 140, 168, 257): user, terminal, program name, open files, command buffer | Start time, process identity, kept monitor calls, kept console output |
| Monitor call trace | nd100x: one line a call on standard error when ND100X_MON_TRACE is set (`src/ndmon/nd100x_ndmon.c` 168-208). Both: ndmonlib's log (`src/core/mon_dispatch.c` 255, 274) | A ring that is always kept |
| Last instructions | nd500x always keeps 256 addresses per thread (`cpu.c` 132-148, 395); nd100x has a ring of 65,536, off unless asked for (`cpu.c` 1009-1013) | A way to read the nd500x ring from outside `cpu.c` |
| Debugger | Both emulators have a server for the Debug Adapter Protocol (DAP): nd500x `src/debugger/dap_adapter.c` 2334-2371, nd100x `src/debugger/debugger.c` 6443-6535. sintranx has none (no file of that kind under `src`) | Reading from a dump |

### What SINTRAN III offers

- `@DUMP` saves the user's memory as a :PROG file, with start and restart address, for `@RECOVER`.
  It is a command, not something that happens at a failure (ND-60.128.5, page marker 130). The older
  ND-60.050.06 (page marker 52) says it also saves the central registers; ND-60.128.5 does not.
- After "escape", `@STATUS` shows the registers (ND-60.128.5, page marker 155, rule 3), and
  `@LOOK-AT` examines memory. `@GOTO-USER` can go on (page marker 155).
- `@DEFINE-TERMINATION-HANDLING` runs commands after escape, MON 65 or a fatal error (ND-60.128.5,
  page marker 81). SINTRAN's own hook for an abnormal end; its three cases are the base for section 3.
- The ND-500 monitor has LOOK-AT-PROGRAM, LOOK-AT-DATA, LOOK-AT-STACK and LOOK-AT-REGISTER
  (ND-60.136.04, page markers 131-133). Its exception library has a limit of its own: NOEXC, "number
  of traps before program is aborted", -1 for any number (page marker 40).
- The Symbolic Debugger: a disabled fatal trap is reported by the monitor (ND-60158.5, page marker 62).
- Dumps of SINTRAN itself: the Postmortem Investigator, ND-60.110 (named in catalogue ND-40.004.7,
  page marker 82; the manual was not found), and swapper dumps as files of type :DUMP (release information
  ND-860230.8, page marker 34). These are not dumps of a user's program.
- An automatic dump of a failed user program was not found in these manuals. That is a search
  result, not proof.

### What SINTRAN does with LED-NEW

It ends the program: PROTECT VIOLATION at 1 15052B, data write at 0 24B, ERROR * 76B:44B
(`measurements/sintranx-stops-2026-12-02.md` section 1). The trap-enable word is 0 in the
program's header, but LED-NEW sets it itself before the first trap (43B and 44B enabled; measured on lane 1,
`measurements/fault-loops-2026-12-02.md`), so why SINTRAN reports the trap is open. A free-running nd500x keeps
giving it to the handler, on purpose (nd500x `cpu.c` 1840-1870). The owner did not choose to change that rule;
this plan does not.

## 2. A program that faults forever

### The measure (ND-500)

State in the CPU, per program, set to 0 when the program is placed:

1. **Fault count:** fatal traps in a row without progress. Page faults (46B) are counted only
   when the program has no SINTRAN beside it to bring the page in (no trap sink); then they
   never succeed. The ignorable traps (overflow, divide by zero and the rest) are never counted.
2. **Progress** sets it to 0. Any one of:
   - an instruction completes (is not aborted by a trap) and no trap handler was active BEFORE it. The RETT
     that ends a handler and a refused RETT therefore do not count: reading the flag after the instruction
     would let LED-NEW's loop go on for ever (`measurements/fault-loops-2026-12-02.md` section 1);
   - more than 10,000 instructions ran since the previous fatal trap;
   - a monitor call gave the program terminal input or bytes from a file.
   Output is not progress: a loop that prints its own error for ever must still be ended.
3. At **1,000** faults the program is ended: a new stop reason, "faults without end". The text names
   the last 8 traps, each with trap, program address and data address, and how many there were.

The whole rule is checked only inside `raise_trap` (a path that is already an error), plus one
compare in the return from a handler. The "completed instruction" test is a counter that the
return to normal flow updates, not work at every instruction (to be shown by the speed test, step 2).

This replaces nothing on its own. Whether the 501 guard goes is decided after step 2 shows the new
measure ends every case the guard ends; removing it is the owner's to say.

### What it must not end

| Program | Why it survives |
|---|---|
| Takes many traps and returns from each (RETT, or LREGBL that reloads P) to a working instruction | one completed instruction outside the handler sets the count to 0 |
| Leaves its handler by a jump and never returns (an exception library that unwinds) | the "inside a handler" flag stays set (it is cleared only in Rett.c 376 and Lregbl.c 141), so it survives by the 10,000-instruction gap or by input, not by the first rule |
| PLANC `ON ROUTINEERROR` | it is an error return of a call, tested after the call (`be-nd500/code-patterns.md` 2770), not a trap |
| SINTRAN traps used as control flow (programmed trap, breakpoint, single step) | ignorable traps, not counted |
| Page faults as normal operation, with SINTRAN beside the CPU | not counted; no rule runs when a trap sink is set, and NDIX is kept out by a setting that only the run library switches on |
| A debugger is attached | the run stops and shows the state, the program is not ended |

Known limit: a program that leaves its handler by a jump and then takes 1,000 fatal traps, each
within 10,000 instructions of the one before and with no input, is ended wrongly. And a loop longer
than 10,000 instructions between faults, or one that reads a file each turn, is not seen; the
instruction limit (nd500x shell: 2,000,000,000, `nd500x_shell.c` 143) or a user's abort ends it.

### ND-100 and native programs

An ND-100 program run by the shells has no trap handler to loop in: no SINTRAN is there. Stop at the
**first** illegal instruction, protect violation, page fault or memory-out-of-range, the way a
privileged instruction stops today. First measure on lane 2 what SINTRAN prints for each (only the
privileged instruction, ERROR 15B:44B, is measured). There is no count. A native program's fault is one host
fault; whoever runs it decides (sintranx `plan-native-apps.md`, crash wrapper), so there is no count either.

### The setting

`fault-loop limit`: 1,000; another number; 0 switches it off. Given in `Nd500RunRequest` (0 in the
struct must keep meaning "the default", so "off" is -1 there), by a shell option and by a sintranx
setting. The 10,000 is not a setting.

## 3. Which endings make a dump

| Ending | Dump | Today |
|---|---|---|
| Trap not handled, illegal or undecodable instruction | yes | ND500_RUN_FAULT |
| Faults without end | yes | new |
| ND-100 fault, privileged instruction | yes | ND100_RUN_MON_STOP; needs an ending of its own |
| A monitor call stopped by name (not implemented, or a case not measured) | yes | MON_STOP in both |
| Instruction limit reached | yes | ND500_RUN_STEP_LIMIT |
| Abort by somebody else (task manager, another user, a hung program ended) | yes | does not exist apart from "aborted"; needs a reason beside the stop flag |
| ESCAPE by the program's own user | question 3 | ND500_RUN_ABORTED; nd100x shell has no such ending of its own in the run library |
| 65B, 400B: the program ends itself with an error | question 3 | counted as the program's own end (`mon_end_program`, ndmonlib `mon_file_table.c` 930) |
| Normal end (0B), starting another program (70B, 317B) | no | ENDED |
| Window closed, logout, the emulator's own exit | no | ABORTED; needs the reason |
| Input has ended | no | ND500_RUN_INPUT_ENDED; nd100x reports it as MON_STOP and needs its own ending |
| Not placed or not loaded | no (there is no program yet) | PLACE_FAILED, LOAD_FAILED |
| Breakpoint, watchpoint, debugger disconnect | no | the debugger has the live program |
| The emulator process itself crashes | no; the host's own core dump | outside this plan |

## 4. The format

**Recommended: one file. A plain text report first, then binary blocks.** Reasons: a person opens it
in any editor and reads the top with no tool; a program skips the text by its stated length; memory
stays exact and small. All text would make 16 MB of memory into some 50 MB; all binary needs a tool to
see anything; two files get separated; a zip needs a library in three projects.

```
NDDUMP 1 <kind> <text length in bytes>        first line; kind is 100, 500 or snx
... the report, text, lines ended CR LF ...
<FF> <NUL>                                    end of the text
block, block, ... , block "END "
```

A block: 4-letter name, 2-byte version, 2-byte flags, 4-byte length, 4-byte CRC-32, then the data;
high byte first, as both machines. A reader skips a block it does not know. A block that could not be
made is there with a flag and the reason as text. The file version goes up only when an old reader
would read wrongly. Short blocks are JSON (ndmonlib already carries cJSON); memory and tables are
binary. Numbers are strings in octal with B, as the ND tools print.

| Block | Holds | Where it comes from | New work |
|---|---|---|---|
| `PROG` | kind, SINTRAN file, host file's size and date and hash, user, terminal, start time, end time, command line, instructions run | `MonProgram.name`, `MonSession.user`, `terminal_no`, `command_buffer`, run result | start time; command line kept apart, since the command buffer is overwritten by a device-0 line (`nd500_run.c` 225) |
| `STOP` | ending, trap or fault name and number, P of the failing instruction, data address, read or write, the instruction's bytes and disassembly, the monitor call, the text **as the user saw it** | `Nd500Machine.stop_*`, `Nd500Cpu.P1`, run result `text` | nd100x endings |
| `REGS` | all registers, control and trap state | nd500x `Nd500Regs` has no P1, trap_saved_* or pending call: they are added; nd100x `CpuRegs`, all 16 levels | |
| `CALL` | frames: address, B, name and line when the file has symbols | nd500x PREVB/RETA chain (`map_frames`, `dap_adapter.c` 1024); nd100x B chain only with C debug information (`debugger.c` 3813) | the walk must read by peek and stop at a bad or repeated frame; without symbols, addresses only |
| `MAP ` | page tables and segments: ND-100 the page tables and PCR; ND-500 the segment table and the capabilities of the program's domain | nd100x `g_paging_tables`; nd500x `Nd500MmuState` (`nd500_mmu.h` 413) | ND-500: 8,192 + 256 entries, only those in use are written |
| `MEM ` | pages: space, virtual page, physical page, data | ND-100: both 64K-word banks through the page tables. ND-500: every page the domain can reach; a physical page once, zero pages as a flag | |
| `FILE` | open files: number, SINTRAN name, access, position, length, mapped segment | `MonSession.open_files` | **65B and 400B close the files inside the call** (`mon_end_program`), so if they get dumps the list must be copied first |
| `SESS` | terminal modes, break and echo, last error, reservations held | `MonSession`, `MonSystem` | |
| `MONC` | the last 64 monitor calls: number, name, P, arguments, result, error, waited or not | nothing | a ring, see below |
| `CONS` | the last 4,096 bytes written to the terminal | nothing | a ring at the output calls |
| `LAST` | the last 256 instruction addresses (ND-500); ND-100 the same when its ring is on | `g_pc_ring`, `cpu_ring_snapshot` | an accessor in nd500x; nd100x a small always-on ring only if step 2's speed test allows it |
| `VERS` | emulator, version, commit, ndmonlib commit, host system, build options | versions only (nd100x 1.0.22, nd500x 1.0.8, sintranx 0.1.0 in CMake) | the commit at build time |

**The monitor call ring** lives in `MonSession` and is written in `mon_dispatch` and
`mon_nd100_dispatch_call` (`mon_calling.c` 39), before and after the call. ND-100: the registers in
and out, which are the parameters. ND-500: the argument addresses, and the values where the generated
argument fetch has read them already. It must not read guest memory for the ring: the ND-500 reads
(`mon_read_word_cb`, nd500x `nd500_mon_glue.c` 74) go through the translation that raises traps. No text and no buffer contents go into it.

**Native (`snx`):** the kind, `PROG`, `STOP`, `FILE`, `SESS`, `MONC` (its kernel calls), `CONS`, `VERS`
are the same. `REGS`, `CALL` and `MEM` depend on how a native program runs, which is still an open question
in sintranx `plan-native-apps.md`. They are defined when that is answered, and not before.

### What a person reads

The report at the top: the program, user and time; why it ended, in the words on the screen; where (segment and
octal address, as SINTRAN prints it, with a routine name if known); the failing instruction; registers; the call
chain; the last 16 monitor calls; open files; the last 24 lines of output; what is in the blocks
and what could not be taken. About two pages.

### Size, names, how many, who may read

- ND-100: at most 256 KB of memory plus tables. ND-500: at most the machine's 16 MB
  (`nd500_run.h` 122) plus tables; usually what the program touched. Upper limit 32 MB; what does not
  fit is left out, and the report says so. Order: stack and the pages round the registers first.
- Name: the first 10 characters of the program name, `-`, a number 001 to 999, type DUMP
  (`LED-NEW-001:DUMP`). :DUMP is the type SINTRAN used for swapper dumps.
- Keep 10 for each user, then delete the oldest **that this code wrote** (first line checked).
- A dump holds the program's memory, so file contents and text the user typed. Only the owner may read it: SINTRAN
  access "own" only, host file mode 0600. The type-ahead not yet read and the typed input are not blocks of
  their own, but both can be in the memory. It is never sent anywhere.
- Place: question 1. The recommended one is an ordinary SINTRAN file in the user's own folder,
  which agrees with sintranx's decision that logs are SINTRAN files in the user's directory. Not a
  folder of our own under the SINTRAN root: a folder there is a user. Quota: ndmonlib charges only
  contiguous files today (`docs/users-json.md` 58), so a dump is not charged now. When ordinary files are
  charged, a dump that does not fit is refused: the one line to the user says so, with the report's first lines.
  It never takes a user over the quota.

## 5. How it is made

**Where and when.** At the end of the run library call, after the loop has left, on the thread that ran the CPU:
nd500x `nd500_run_execute` after line 478 and before the CPU lock is given up by the caller's release
(`nd500_run_release` puts the page tables back, so it must be before that); nd100x at each of the
three returns of `nd100_run_execute`, through one helper. Both run before the next program resets the CPU
(`nd100_run_load` calls `cpu_reset`). The CPU stands between instructions then; nd500x must hold the CPU lock for
the memory part, or a debugger client can write.

**Two parts.** The CPU part (registers, memory, tables) is copied to a buffer on the CPU's thread. The
session part (files, calls, console) and the writing go through `mon_enter` (nd500x) or the host's handler
thread (sintranx's kernel thread), as every ndmonlib call must. nd100x has no `mon_enter` and needs one.
The kernel thread only copies and writes; compression and other slow work are not done there.

**What it must never do:**

- call a monitor call, or anything that raises a trap. On the ND-500 `nd500_mmu_translate` raises; use
  `nd500_mmu_peek_space` (`nd500_mmu.c` 1391). On the ND-100 use the `Dbg_Read...` functions (`cpu_mms.c`
  1634-1779), which say they raise nothing;
- use `assert` or `exit`, or wait for input, or wait for a lock without a limit;
- run twice: a flag, set at the start. A fault while dumping gives up with a one-line notice. A host memory fault
  in the dumper is not caught by anything; every guest address is checked before it is followed;
- believe the state: every chain (frames, tables, names) has a length limit and a check, and each block is made
  alone, so a broken one does not stop the rest;
- change the run: a program that does not fail pays the two rings and one compare in the trap path.

The debugger's reads translate and clear a trap they caused (`dap_xlate_addr`, `dap_adapter.c` 426-440), but
`raise_trap` also writes P1 and the status bits and can enter the program's handler. Inference: a
debugger read of an unmapped address can move a live program. Same replacement, its own BUGS.md entry.

**Where the code lives.** The container (write, read, report text), the rings and the session blocks go in
ndmonlib, which all three already use and which is MIT (nd500x MIT, nd100x GPL-2 or later). Each emulator gives a table of
functions: registers, regions, read a page, frames, versions. ndmonlib knows no CPU. Writing goes through the shared
file layer; no host file calls elsewhere. It stays equal because there is one writer and one reader, and one
golden dump per kind that all three read in their tests.

## 6. Opening a dump

| Where | What |
|---|---|
| Any editor | the report |
| A small program in ndmonlib, `nddump FILE` | the report, any block, a memory range, two dumps compared |
| nd500x, nd100x shell: `SHELL-DUMPS`, `SHELL-DUMP NAME` | list; show the report. Shell commands, not SINTRAN ones |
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

**The least work that helps first:** steps 2 and 3 give a text report for every killed ND-500 program, read in
an editor. Steps 4 to 6 add memory and the rest.

## 7. Steps

Sizes: S up to half a day, M one to two days, L three to five days (guesses). ndmonlib changes are made in its own repository, then the pins move.
Each CPU change in nd500x is made in RetroCore's ND-500 CPU too, with its variant tests run before and after.

1. **Record LED-NEW's loop** (S). nd500x trace, results in `measurements/`: does a handler ever return, how many instructions between faults, which
   monitor calls. Fix the numbers in section 2. Measure on lane 2 what SINTRAN prints for an ND-100 illegal
   instruction, protect violation and page fault.
2. **Detection** (M). Tests, failing first: a small :DOM that alternates two faults is ended with the new
   text; identical faults are; a program that traps 100,000 times and returns is not; one that
   unwinds by a jump is not; with a trap sink nothing changes; off and another limit work; a second program starts at 0.
   Speed before and after. Then LED-NEW without its :VTM files ends.
3. **ND-100 stops by name, and the endings of section 3** (M). Tests: one program for each fault, the input end, the abort reason.
4. **Container, rings, text report and `nddump` in ndmonlib** (L). Tests: write and read back; truncated and damaged files; unknown block
   skipped; a fixed-input golden file; ring wraps; the 65B case; valgrind.
5. **nd500x and nd100x write dumps** (L). Tests: one program for each "yes" row, and that each "no" row writes none; a stack
   chain that loops, a B register outside memory, page tables broken on purpose; dump count and rights; the run's output is
   byte-equal to before except the one notice line.
6. **sintranx** (M, its own session): the hook on the kernel thread, the notice, the list. Tests: two sessions, one killed, the other runs on;
   ending the app during a dump.
7. **Debugger on a dump, nd500x then nd100x** (L). Test: stop the same program live and from its dump; registers, stack,
   disassembly and memory are equal; every refused request answers.
8. **VS Code and documents** (S). Grammar and extension tests; `editor-features.md`.
9. **Native programs**, after sintranx decides how they run.

## 8. Questions for the owner

1. **Where do dumps go?** (a) In the user's own SINTRAN folder, readable only by that user, as a file of type
   DUMP (recommended): seen and deleted like any other file; later it counts against the user's page quota.
   (b) In a host folder outside the SINTRAN tree: no quota and not seen by programs, but not seen by the user inside SINTRAN either.
2. **How much memory is saved?** (a) Everything the program could reach, at most 32 MB (recommended): any
   question can be answered later; it can hold private file contents. (b) Only registers, the stack and the
   memory round the fault, about 100 KB: less private data, but a fault caused elsewhere may not be explained.
3. **Which of these two also make a dump?** The user pressing ESCAPE to stop a program, and a program that stops
   itself by reporting a file error. (a) Neither (recommended): both are ordinary. (b) The file error only. (c) Both, as SINTRAN's
   own termination handling groups them with fatal errors; then a dump comes at every ESCAPE.
4. **How many dumps are kept?** (a) The last 10 of each user, the oldest deleted by itself (recommended).
   (b) All, until the user deletes them: nothing is lost, the disc fills.
