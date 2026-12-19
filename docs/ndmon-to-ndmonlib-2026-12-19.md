# nd100x `src/ndmon` to ndmonlib: what moves, what stays, in what order (2026-12-19)

Step 1 of the job: a plan, no code changed. It builds on `nd100x-ndmon-architecture-2026-12-19.md`
(items M1-M7). Read at nd100x `b0dcf0c`, ndmonlib `2ab49d6`.

Ronny's words: "I would like the ndmon code as much as possible to live in ndmonlib. I understand some
glue code is needed in nd100x, and maybe more for shell mode to run and for sintranx to work with
nd100, but don't just fill the nd100x repo without cause with code that should belong somewhere
else." He chose: SINTRAN's own behaviour (the ERROR 24/14 lines, the 310B warning, terminal settings
at program end, registers after ESCAPE) moves from nd100x's run library into ndmonlib.

The rule used for every row:

- **MOVE to ndmonlib**: it is what SINTRAN III does or prints, and it touches no CPU insides.
- **STAYS as glue**: it reads or writes the CPU's registers, page tables, memory or run state. The
  row says which.
- **MOVE OUT of the CPU code**: it sits in the CPU record or the instruction code but only the
  shell, the run library or a debug aid uses it.

Not touched in this job: the browser start (M2, Ronny is being asked), and machine emulation
behaviour.

## 1. `src/ndmon/nd100_run.c` (the run library)

The core lane is changing RT-start code in this file now. Nothing here moves until it reports.

| Function | Verdict | Why |
|---|---|---|
| `stop_text_line`, `nd100_run_stop_text` | STAYS | the host's own "[STOP]" report (not SINTRAN text) |
| `nd100_run_can_open` | STAYS | opens the image through ndlib |
| `start_registers` | STAYS | writes X T A D L B; the values already come from ndmonlib (`mon_nd100_start_registers`) |
| `nd100_run_load` | STAYS, one part MOVES | CPU reset, page tables, P, run mode. **The 310B text moves**: it copies `PROG_BANK2_NOT_ON_FILE_TEXT` (nd100x `ndlib_types.h:212`) into `out->notice`; ndmonlib already has the same text as `LOAD_NOTICE_310B` (`mon_error_text`, used by sintranx `nd100.c:88-97`). nd100x should give only "Bank 2 not on the file" (a flag), ndmonlib the text |
| `nd100_run_load_reentrant`, `_load_rt`, `_restart_rt`, `_load_empty`, `_place`, `_start_at`, `_registers` | STAYS | CPU reset, page tables, memory words, registers |
| `stop_asked`, `RunMon`, `run_mon_call` | STAYS | CPU run mode, the debugger's wait marks, the wait on the program's thread |
| `run_dump_begin/_piece/_end`, `run_mon`, `run_mon_enter`, `run_dump` | STAYS | bring the CPU's dump part to ndmonlib's dump writer on the right thread |
| `run_fault_call`, `run_page_fault_call`, `run_fault_taken` | STAYS | read the CPU's fault stop and restart it; the decision is already ndmonlib's (`mon_nd100_protect_violation`, `mon_nd100_page_fault`) |
| `run_program_end` (terminal echo and break strategies put back) | **MOVE** | only ndmonlib calls inside (`mon_terminal_program_end`) |
| `run_escape_registers_call`, `run_escape_registers` (registers after ESCAPE) | **MOVE** the call; the register read STAYS | nd100x keeps reading P X T A D L S B from the CPU and hands them over |
| `run_error24_call`, `run_error24` | **MOVE** | only ndmonlib inside (`mon_last_error_error24`) |
| the two ERROR 24 lines in `run_bound` ("ERROR 24 AT ...; PRIVILEGED INSTRUCTION" / "ILLEGAL INSTRUCTION") | **MOVE** | SINTRAN's text and its address rule; nd100x keeps reading `cpu_get_privileged_stop` / `cpu_get_illegal_stop` |
| the ERROR 14 line | already in ndmonlib (`mon_nd100_page_fault`) | nothing to move |
| the "page fault / protect violation / memory out of range at P=..." text | STAYS | the host's own stop report: SINTRAN's text for these is not measured |
| `run_poll_handler`, `run_poll` | STAYS | writes the registers for the handler; the decision is ndmonlib's already |
| `run_finish`, `run_bound`, `nd100_run_execute`, `nd100_run_program` | STAYS | the machine loop; they call the one new ndmonlib function in place of the three above |

**The new ndmonlib call (step A below):** `mon_nd100_program_ended(session, how, at, regs[8], text, max)`.
`how` is how the CPU stopped: normal end, privileged instruction, illegal instruction, ESCAPE or
abort. It does what the four MOVE rows do today, in the same order: it writes the ERROR 24 line into
`text` and notes it for 321B function 7, stores the registers after an ESCAPE, and puts the terminal
settings back. nd100x calls it on the thread that makes the ndmonlib calls (`run_mon`), as now.

## 2. `src/ndmon/nd100x_ndmon.c` (the MON glue and the shell's parts)

| Function | Verdict | Why |
|---|---|---|
| `nd100x_ndmon_available` | STAYS | the build flag |
| `ndmon_say`, `stop_line`, `ndmon_stop` | STAYS | the host's stop report with P and the registers; sets the CPU's run mode |
| `nd100_mon_glue_input_ended` | STAYS | moves P, stops the CPU |
| `ndmon_note_fault`, `ndmon_read_word`, `ndmon_read_list_word`, `ndmon_write_word` | STAYS | CPU memory reads and writes, status bit PTM, PGS, `mon_call_fault` |
| `ndmon_segment_in_memory`, `ndmon_pit_write`, `ndmon_pit_read`, `ndmon_page_own_copy`, `ndmon_swap_write`, `ndmon_page_back`, `ndmon_page_unwritten` | STAYS (code); their **state MOVES OUT of the CPU record** (section 3) | physical memory and page-table entries |
| `ndmon_alt_page_table` (33B/34B) | STAYS, the rule could MOVE | writes the PCR. The RT rule (table 1 or 2, `rt->actual.apit`, stop otherwise) is SINTRAN's; it could become an ndmonlib answer "set the alternative table to n" that the glue carries out. Small; last |
| `glue_call` | STAYS | registers in and out, P, skip, CPU time count, the input wait. Its waiting decisions already come from ndmonlib |
| `nd100_mon_glue_call`, `nd100_mon_glue_protect_violation`, `nd100_mon_glue_page_fault`, `nd100x_ndmon_reentrant_enter` | STAYS | bind the CPU, give the page-table hooks |
| `nd100x_ndmon_start_registers`, `nd100x_ndmon_program_loaded`, `nd100x_ndmon_typed_byte`, `nd100x_ndmon_received_byte` | STAYS as one-line wrappers, or callers call ndmonlib directly | no logic of their own; changing callers in sintranx too is not worth a step |
| `nd100x_ndmon_enable` | **MOVE** most of it | the start of ndmonlib (root, user, layout check, `mon_init`, file table, VTM, console, the summary at exit) is host start, the same as nd500x does before its `mon_init` (comment there; nd500x's copy NOT VALIDATED, not read). One ndmonlib call, `mon_host_start(root, user, console)`. Setting the CPU's MON handler STAYS |
| `nd100x_ndmon_set_input` | MOVE to the front end | the shell's own console only (`s_console`) |
| `nd100x_ndmon_set_command_text` | **MOVE** | two ndmonlib calls that belong together (`mon_set_command_buffer`, `mon_ensure_scratch_file`); sintranx calls it |
| `nd100x_ndmon_set_command_line` | MOVE to the front end | joins the shell's argv |
| `command_steps`, `command_program`, `nd100x_ndmon_command`, `terminal_type_line`, `nd100x_ndmon_set/get_terminal_type`, `nd100x_ndmon_job_next`, `nd100x_ndmon_job_running` | **MOVE** the logic to ndmonlib, the printing to the front end | SINTRAN's command line and MODE job on ndmonlib's command layer: no CPU insides (M4). ndmonlib gets one "carry out a typed line" with an ask callback and a console; the shell keeps its `printf`s. Whether nd500x's shell has a copy of the same loop is NOT VALIDATED (not read) |
| `nd100x_ndmon_terminal_types`, `_commands_on`, `_own_clash`, `_parity`, `_dump`, `_is_side_file`, `_call_log`, `call_log_write`, `command_put` | MOVE to the front end (or call ndmonlib directly there) | one ndmonlib call each, shell only |
| `ndmon_start_program`, `nd100x_ndmon_set_starter` | STAYS; the flag it sets MOVES OUT of the CPU (section 3) | |
| `drop_output`, `nd100x_ndmon_drop_other_terminals` | MOVE to the front end | shell only |
| the `#else` copies (build without ndmonlib) | follow their function | |

## 3. Hooks in the CPU record and instruction code (M5, M7)

| Hook (file) | Verdict | Why |
|---|---|---|
| `mon_handler`, `mon_handler_ctx`, `mon_context`, `cpu_set/get_mon_handler(_ctx)`, the handler branch of `opcode_mon_monitor_call` (`cpu_types.h:2579-2581`, `cpu_instr.c:7054-7112, 7254-7263`) | STAYS | this is the one seam: "who answers MON". NULL means SINTRAN does (level 14) |
| `in_mon_call`, `mon_call_fault` and the check in `cpu_interrupt` (`cpu.c:608-616`) | STAYS | changes how an interrupt is taken while host code reads program memory; only the CPU can do that |
| `priv_stop_on` and the stop fields, `cpu_set_privileged_stop`, `cpu_get_privileged_stop`, `cpu_get_illegal_stop`, `cpu_get_memory_fault_stop`, `cpu_get_memory_fault_pgs`, `cpu_memory_fault_restart`, `cpu_note_memory_fault` | STAYS | "stop instead of the level 14 interrupt": a CPU switch for running with no operating system. The text and the decision after the stop are ndmonlib's (section 1) |
| `cpu_reset_keep_memory`, `mms_dma_read_physical_memory`, `mms_alt_page_table`, `cpu_debugger_wait_begin/_end` | STAYS | CPU reset, memory access, PCR, debugger state |
| `mon_cpu_reported` (`cpu_types.h:2553`, reset in `cpu.c:1591, 1761`) | **MOVE OUT** to the glue | the glue's own counter of CPU time given to ndmonlib |
| `program_started` (`cpu_types.h:2582`) | **MOVE OUT** to the glue | a flag between `ndmon_start_program` and `glue_call` |
| `reentrant_segment/_first_page/_count/_next_page`, `swap_words/_pte/_valid`, `overlay_pte/_saved` (`cpu_types.h:2587-2601`, freed in `cpu.c:1697`) | **MOVE OUT** to the glue | bookkeeping of 323B and the swap copy; only `nd100x_ndmon.c` reads them. They must stay one set per CPU (sintranx runs several CPUs): the glue keeps them in a record of its own per CPU. How the glue finds that record without a CPU field (a table keyed by `Nd100Cpu *`, or one `void *host` field in the CPU in place of the 20 now) is a choice to make before that step |
| `shell_mon_from_iot` (IOT 161000B-161177B as MON, `cpu_instr.c:4693-4698, 7084-7104`) | **MOVE OUT** to the run library | it is SINTRAN's level 14 treatment of these IOTs, written into the instruction. With the privileged stop on, the CPU already stops at an IOT with paging on and ring 0 or 1 (the same rule the hook uses); the run library can then give the call to the glue and go on after it, as it does for a protect violation. Needs a test that QED's W command still works (the case the hook was made for) |
| `ND100X_GUEST_MON_TRACE`, `ND100X_GUEST_MON_DUMP`, `cpu_guest_mon_xmsg_bytes`, `g_guest_mon_*` (`cpu_instr.c:7135-7300`, `cpu.c:1302-1420`) (M7) | **MOVE OUT** of the instruction code into a debug file of nd100x, one call left at MON and one in the loop | a debug aid that also works under real SINTRAN, with no ndmonlib: so not ndmonlib. It knows XMSG function numbers (6, 7, 18) |

## 4. Other files

| File | Verdict | Why |
|---|---|---|
| `nd100_run_machine.c` | STAYS in nd100x | machine start, every mode. Its folder (M1, `src/machine/`?) is a separate question, not part of this job |
| `nd100_dump.c` | STAYS | reads page tables, memory and registers for ndmonlib's dump writer |
| `nd100_dump_load.c` | STAYS | writes a dump back into the CPU for the debugger |
| `CMakeLists.txt` | follows the moves | |

## 5. Order of the moves

Each step: ndmonlib first (with its own test, pushed, CI green), then the nd100x change and its
ndmonlib pin, then nd500x and sintranx pins where the chain asks it. After each step the same
results as before from nd100x ctest, nd-lang e2e_nd100 and sintranx ctest (numbers taken before
step A), and CI green. Nothing is removed before its replacement is in and green (Rule 0d).

| Step | What | Waits for |
|---|---|---|
| A | ndmonlib: `mon_nd100_program_ended` (ERROR 24 text and note, ESCAPE registers, terminal settings back) and a 310B text call; tests that compare with nd100x's lines byte for byte | nothing |
| B | nd100x `nd100_run.c`: call A in place of `run_program_end`, `run_escape_registers`, `run_error24` and the two ERROR 24 `snprintf`s, which are removed in the same commit; 310B notice from ndmonlib | the core lane's report on `nd100_run.c` |
| C | ndmonlib: `mon_host_start`; nd100x `nd100x_ndmon_enable` calls it (the old lines removed in the same commit) | nothing |
| D | ndmonlib: the typed-line and MODE-job loop with an ask callback; nd100x's command functions become callers; shell-only wrappers go to `src/frontend/nd100x/` | C |
| E | `mon_cpu_reported`, `program_started`, then the 323B and swap fields out of `Nd100Cpu` into the glue, one group a commit | the choice in section 3 (how the glue finds its per-CPU record) |
| F | IOT-as-MON out of the instruction into the run library | B, E; a test for QED's W first |
| G | the guest MON trace and dump out of the instruction code into a debug file | nothing; last, as it is not ndmonlib work |

Not done in this round: the baseline numbers. They are taken right before step A.
