# Step back (reverse debugging) for nd100x and nd500x - design study, 2026-11-22

Analysis only. Nothing in nd100x, nd500x, libdap or this repository was changed.
Marks: **[V]** = verified (read in the code or measured), **[I]** = inferred / estimated, not measured.
File references are repo-relative inside the named repository.

Background: `docs/asm-editor-study-2026-11-22.md` section 4. asm-editor keeps a list of changes per
instruction (old and new value of every register and memory write, plus flags), devices keep their own
change lists tied to the same instruction, and the reachable depth is the shortest of all the lists.

## 0. Where things live

- **nd500x's real home is the stand-alone `nd500x` repository.** nd100x carries it as the submodule
  `external/nd500x`, pinned at 6469a3c; the stand-alone repo is at cd7105f, and 6469a3c is an ancestor
  of it (checked with `git merge-base --is-ancestor`). [V]
- libdap already knows the two requests by name (`libdap/src/dap_protocol.c:77-78`), but has no
  handler (`libdap/src/dap_server.c:860-861`, both `NULL`, "Not implemented") and announces
  `supportsStepBack = false` (`libdap/src/dap_server_cmds.c:176`). A client function exists
  (`libdap/src/dap_client.c:1678`). [V]
- DAP spec (from memory of the protocol, not re-read online today) [I]: `stepBack` and
  `reverseContinue` are only sent when the adapter sets `supportsStepBack`; VS Code then shows the
  "Step Back" and "Reverse" buttons. Both answer with a `stopped` event like a forward step.

## 1. The hot paths, and what "off" costs

### ND-100 (nd100x) [V]

| Path | Where | What happens per call |
|---|---|---|
| Instruction loop | `src/cpu/cpu.c:1112` `cpu_run()` -> `private_cpu_tick()` `:803` -> `cpu_do_op()` `:270` -> `g_instr_funcs[operand]` (one table of function pointers, 64K entries) | per instruction |
| Trace ring (already exists) | `ring_record()` `cpu.c:986`, called after every tick `cpu.c:1180`; first line is a flag test that returns | per instruction |
| Virtual write | `cpu_memory_write()` `cpu.c:599` (watchpoint test, gated by `g_watchpoint_count > 0`) -> `mms_write_virtual_memory()` `src/cpu/cpu_mms.c:921` -> page-table walk `mms_map_virtual_to_physical()` `:457` | per CPU store |
| Physical write - **the one choke point** | `mms_write_physical_memory_wm()` `cpu_mms.c:1439`. Splits three ways: shadow page-table RAM (`mms_write()` `:173`, a separate array `g_paging_tables.shadowRam`), a registered bank with its own store (`bank->write`, e.g. the MPM window shared with the ND-500 / Ethernet card RAM, `:1484-1499`), or local RAM `g_volatile_memory.n_Array` `:1508-1523` | every physical write, CPU **and DMA** |
| DMA from devices | `dev_dma_write()` `src/devices/device.c:457` -> `mms_write_physical_memory()`; used by HDLC, SMD, SCSI, Ethernet LANCE, floppy DMA, drum, CDC, Winchester (files listed by grep for the DMA helpers) | per DMA word |
| Registers | plain stores into `struct CpuRegs` (`src/cpu/cpu_types.h:480`): `reg[16][16]` = all 16 register sets of all 16 levels, `reg_STS`, `reg_PCR[16]`, PID, PIE, IIC, IID, IIE, PGS, PEA, PES, ... Macros like `gA` = `g_reg->reg[gPIL][_A]` (`cpu_types.h:600-652`). **There is no setter function** - every instruction in the 7 750-line `cpu_instr.c` writes the fields directly | per instruction |
| IOX | `io_op()` `src/machine/io.c:82` -> device `Read`/`Write`; `IO_Tick()` `io.c:70` ticks devices after every instruction and raises interrupts via `cpu_device_interrupt()` | per IOX / per instruction |
| Faults | a page fault / protection violation `longjmp`s back to `cpu_run()` (`cpu.c:516`, target `:1128`), skipping the rest of the tick | rare |

### ND-500 (nd500x) [V]

| Path | Where |
|---|---|
| Instruction loop | `nd500_cpu_run()` `src/cpu/cpu.c:2485` -> `nd500_cpu_step()` `cpu.c:351`. The step already records PC/domain into a stop ring (`g_pc_ring`, `cpu.c:385-389`) and tests several debug settings per instruction |
| Virtual write | `mmu_write8/16/32()` `src/cpu/cpu_instr.c:90,153,196` -> `nd500_mmu_translate()` (`src/cpu/nd500_mmu.c:1494`, TLB in `nd500_tlb.c`) |
| Physical write - choke point | `nd500_bus_write8()` `src/machine/io.c:321`. `write16/32` (`io.c:490,525`) funnel every byte through `write8` "so all physical watches cover this path too" (comment at `io.c:528`), then do the real store in one go (`ndbus_pool_w32`). DMA also goes through the bus. `write8` already tests two debug settings (FRAMEWATCH, PWATCH) per byte |
| Registers | plain fields in `struct Nd500Cpu` (`src/cpu/cpu_protos.h:72`): PC, I[4], A[4], E[4], L, B, R, TOS, LL, HL, THA, the trap-enable words, ST1, ST2, FLAGS, PSTP, CED/CAD and more |
| Threads | the ND-500 CPU runs on its own host thread (`src/ndbus/ndbus_runner.c:145`, `src/machine/machine.c:162`); its memory is the shared `ndbus_pool`, which the ND-100 also writes (MPM) |

### Speed measured today [V]

Benchmark: nd100x boots SINTRAN III VSX/500 L from a copy of `SMD0.IMG` (copied to a scratch folder,
fresh copy for every run), `--max-instr=N --idle-count=0 --host-cpu=full` (no idle sleeping), stdin
closed. SINTRAN reaches "SINTRAN III RUNNING" well inside the first 50 M instructions; the rest of the
run is mostly the SINTRAN idle loop. Time = the emulator's own "usertime" line. Release builds of
nd100x HEAD 87a8631, made out of tree in a scratch folder, once with the debugger compiled in
(`DEBUGGER_ENABLED=ON`, the normal build) and once without (`OFF`). Debugger **not** attached in either.

| Build | 50 M instr, user s (3 runs) | 300 M instr, user s (3 runs) | Speed (300 M) |
|---|---|---|---|
| debugger compiled in | 2.69, 2.46, 2.43 | 13.57, 12.71, 12.46 | 22.1 - 24.1 M instr/s |
| debugger compiled out | 2.38, 2.34, 2.47 | 12.88, 12.29, 12.49 | 23.3 - 24.4 M instr/s |

What this shows: the debugger build already pays **several "one well-predicted branch" tests** on the
hot path when nobody is attached - per virtual write and read (`cpu.c:604,621`), per physical write and
read (`cpu_mms.c:1390,1442`), per instruction (`gDebuggerEnabled` tests, `cpu.c:1150,1250`, `:870`,
`:883`). Median difference: 12.71 s vs 12.49 s = **about 1.8 %**, while two runs of the *same* build
differ by up to 9 %. So the cost of these branches is **inside the noise of this benchmark**. [V]

Not done, and why: I did not build a prototype with one more branch in `mms_write_physical_memory_wm`.
That needs a patched copy of the source, and the house rules forbid building in a copy of a repository;
the brief forbids changing the repo. The compiled-in vs compiled-out pair above measures the same kind of
cost (several such branches, not one) without touching any source.

ND-500 speed was **not measured**: `--max-steps` does not end an `--ndix` boot (the run sat at the
`login:` prompt for 3 minutes and I killed it by PID), and nd500x prints no instruction count on
interrupt. A fair ND-500 number needs a CPU-bound DOM run with `--run --max-steps`; I did not have one
ready. [V for the failure, nothing measured]

### How recording can be switched off

| Way | Cost when off | Cost when on | Notes |
|---|---|---|---|
| **One flag test at the choke points** (`if (g_undo_on) undo_mem(pa, old)` in `mms_write_physical_memory_wm`, `mms_write`, bank write; `nd500_bus_write8`; once per instruction for the register record) | 1 load + 1 never-taken branch per physical write and per instruction. Measured analog above: below noise (< 2 %) | the record itself (see section 4) | Same pattern the code already uses for watchpoints (`cpu.c:601-603` comment: "1 int compare (branch predictor: always not-taken)") |
| **Two compiled copies of the loop**: build the tick and the write functions twice from one source (a macro `UNDO_RECORD` 0/1), pick the loop by function pointer once in `cpu_run()` when a debugger attaches | zero on the hot path | same | Extra code size and build time; all the write helpers that are `static inline` must be built twice too. A function pointer *per memory access* would cost more than the branch it removes - the switch must be at the loop level only |
| Compile-time only (a separate "debug" binary) | zero | same | Owner has to start a different binary to debug; rejected unless owner prefers it |

Recommendation for this part: the flag test. If a later measurement on a quieter benchmark shows more than
1 %, switch to the two-copies way; the record code does not change between the two.

## 2. Memory and machine state - what must be recorded

ND-100 [V for where, I for the rule]:

- **CPU stores**: old word at the physical address, recorded in `mms_write_physical_memory_wm`. Byte
  writes (`WRITEMODE_MSB/LSB`) record the whole old word - simpler and the same size.
- **DMA writes (disc, HDLC, Ethernet, floppy, SCSI)**: they reach the same function through
  `dev_dma_write()`, so the old word is recorded for free. The record belongs to the instruction during
  whose `IO_Tick()` the DMA happened. Undoing the memory is easy; undoing the *transfer* is not (the
  controller has moved on) - see section 3.
- **Page tables**: they live in a separate shadow array (`mms_write()` `cpu_mms.c:173`), not in
  `n_Array` - must be recorded there as well. Any cached translation must be dropped after an undo.
- **Registered banks (MPM window to the ND-500, Ethernet card RAM)**: written through `bank->write`
  (`cpu_mms.c:1484-1499`). The old value must be read through the bank's `read` first. Another CPU
  (the ND-500 thread, the 68000 on the Ethernet card) can write the same word afterwards - see below.
- **Registers of all 16 levels, PIL, PK/PID/PIE, PCR, STS**: no setters exist, so the cheap way is: at
  the start of each instruction copy the small state (the 16 registers of the *current* level plus the
  global ones: `reg_STS`, PID, PIE, IID, IIE, IIC, PGS, PEA, PES, PK, the locks, `chkit`; about 45 words),
  and after the instruction **and** after `IO_Tick()`/`check_and_switch()` compare and keep only the words
  that changed. Writes to *other* levels' registers (IRW and friends) and to `reg_PCR[]` are few: grep
  finds 25 assignments into `g_reg->reg[<not gPIL>]` and 15 into `reg_PCR[...]`, 11 into PID/PIE,
  4 into `reg_STS` [V counts]. Those get an explicit record call each. The alternative - copy all of
  `struct CpuRegs` (16x16 words + 16 PCR + the rest, about 640 bytes) every instruction - is simpler but
  costs a 640-byte copy and compare per instruction [I].
- **The longjmp fault path** skips the end of the tick (`cpu.c:516` -> `:1128`). The record must be
  closed at the top of the loop (where the code already polls the debugger "because the tail is skipped",
  `cpu.c:1140-1149`), or the fault entry must close it.

ND-500 [V for where, I for the rule]:

- Record in `nd500_bus_write8()`: old byte per byte. For the aligned 32-bit store the four `write8`
  calls run in DEFER mode first, so the old bytes can be taken there before the real store
  (`io.c:529-543`). A record per 32-bit store (address + width + old 4 bytes) is smaller than four
  byte records; coalesce in the recorder.
- Registers: about 45 x 32-bit words in `Nd500Cpu`; same copy-and-compare as the ND-100.
- MMU: page tables and the DIT/PST are in memory (recorded as memory); the TLB (`nd500_tlb.c`) and the
  MMU caches must be flushed after an undo (`nd500_mmu_clear_data_cache_tsb` /
  `_program_cache_tsb` exist, `nd500_mmu.c:1701,1714`). The trap state (`nd500_trap_get_state`,
  in-trap-handler flag, trap sequence stack `cpu.c:1420-1471`) is CPU state and must be in the record.
- **Shared memory (MPM) with the ND-100**: two CPUs on two host threads write the same pool. An undo
  on one CPU that puts back an old value can wipe a later write of the other CPU. Rule: step back is
  only allowed while **both** CPUs are stopped, and an undo that would restore an MPM word that the
  *other* CPU wrote after us stops the step back there and says why. Whether the ND-100 is stopped
  today when the ND-500 debugger stops is **not verified**.

## 3. Devices - what can be undone

| Device class (nd100x `src/devices/`) | Effect of IOX / tick | Undoable? | Proposed rule |
|---|---|---|---|
| RTC (`rtc/`) | counts; **default is host wall clock** (`device_rtc.c:46-54`, since 2026-10-08), `--rtc=ticks` is the deterministic choice | internal state only, but wall-clock time cannot be "un-passed" | do not restore; step back rewinds the CPU, the clock stays where it is (say so in the stop message) |
| Terminal output (`terminal/`, out to stdout `device_terminal.c:400` or telnet) | character has left the machine | **no** | stop the reverse before the IOX that sent it ("character already sent"), or let it pass and mark it as already printed - owner question |
| Terminal input | reading the data register takes the character | yes if the device keeps a push-back | v1: stop at it |
| Disc: SMD, SCSI, Winchester, floppy, CDC, drum | read = DMA into memory (memory is undone by the log); write = **sector written to the image file** | memory yes; image file only with a journal of old sector contents | v1: stop at any disc command; v2: journal old sector content per write (512 B - 2 KB each) |
| HDLC, Ethernet (`hdlc/`, `ethernet/`) | frame sent to the host network; received frames DMA'd in; host threads deliver input (`modem.c:732`, `eth_net.c:1212`) | sending: **never**; receiving: memory yes, the frame is consumed | stop at the IOX that starts a send; stop at any receive completion |
| Line printer, paper tape punch | output left the machine | no | stop |
| Interrupt raised by a device during `IO_Tick` | changes PID/IID - CPU state | yes (in the register record) | recorded; but the device thinks it was served - see below |
| Octobus / ND-500 interface | messages to the other CPU | no (other CPU acted) | stop |

The big limit [I]: devices that tick after **every** instruction (`tickAlways`, `devices_types.h:211`:
RTC, SCSI, HDLC, Ethernet, octobus) keep moving and their internal state is not recorded. After a step
back the CPU is "earlier" than the devices. That is fine for looking (registers, memory, source line), but
**running forward again for real from an earlier point is not the same machine**. Two answers:

1. *Redo from the log*: store the new value too, and while the user is behind the newest point,
   forward steps replay the log instead of executing. No device is touched. Costs about 2 bytes more per
   entry. When the user reaches the newest point, real execution resumes. (asm-editor stores old and new.)
2. Let forward execution continue for real from the earlier point and accept the difference.

Option 1 is the honest one; option 2 silently runs a machine state that never existed.

**Per-device state records** (asm-editor's "journal per device") are possible for the internal registers
of a controller (status, address, word count), but each device needs its own save/restore and nd100x has
no machine save-state today (grep for save-state in `src/` finds only an MPM pool snapshot,
`mfbus_bridge.c:2391-2410`) [V]. That is the largest single piece of work, so it is left out of v1.

## 4. Depth and record size

Record layout (variable length, in a ring buffer of bytes) [I]:

- per instruction: 2-byte header (number of register entries, number of memory entries, flags such as
  "IOX here", "interrupt here", "device DMA here").
- register entry: 1 byte index + 2 bytes old (+2 new for redo) - ND-100; 1 + 4 (+4) - ND-500.
- memory entry ND-100: 3 bytes physical word address (24 bits) + 2 bytes old (+2 new).
- memory entry ND-500: 4 bytes address + 1 byte width + 1-4 bytes old (+ same new).

Typical ND-100 instruction [I, not measured]: P changes always, usually one more register (A, X or STS);
a store in perhaps 10-20 % of instructions. Old values only: 2 + 6 + 0.15 x 5 = about **9 bytes**;
with redo values about **13 bytes**. ND-500 [I]: about 14 / 22 bytes.

| Budget | ND-100 (9 B, old only) | ND-100 (13 B, old+new) | at 23 M instr/s that is | at real ND-100 speed (0.53 M instr/s, `device_rtc.c:45`) |
|---|---|---|---|---|
| 16 MB | 1.9 M instr | 1.3 M | 0.06-0.08 s | 2.5-3.5 s |
| 64 MB | 7.5 M | 5.2 M | 0.2-0.3 s | 10-14 s |
| 256 MB | 30 M | 21 M | 0.9-1.3 s | 40-56 s |

So at full host speed even 256 MB holds about one second of running. For stepping inside one program
that is plenty; for "run to the crash, then go back to where it went wrong" under SINTRAN it may not
be. Proposal: a **memory budget** (default 64 MB) the user sets in the launch arguments, recording starts
when the debugger attaches (or only after the first stop), and the depth reached is reported. A count of
these numbers should be measured from a real record run before the default is fixed.

## 5. Interrupts, level changes, timers, determinism

- An interrupt or level change is just CPU state on the ND-100: PIL is in `reg_STS`, each level has its
  own register set in `reg[16][16]`, PID/PIE change. All of that is in the register record, so stepping
  back across an interrupt entry, a WAIT or a SINTRAN context switch works for the CPU [I]. On the
  ND-500 a trap entry changes registers, the trap stack and memory - also in the record.
- What does **not** come back: the device that caused the interrupt (section 3) and the RTC.
- With an undo log, **replay determinism is not needed** - the log stores the values, nothing is
  re-executed. That is the main reason to prefer it here: the RTC runs on the host clock by default,
  terminal, Ethernet and HDLC input arrive on host threads, and the ND-500 runs on a second thread on
  shared memory. None of that is deterministic [V for the facts, I for the conclusion].
- Snapshot + replay (option C below) needs all of these made deterministic first (`--rtc=ticks`, input
  logged with the instruction number, both CPUs in lock-step), which is a project of its own.

## 6. Fit with the program-bound breakpoints (nd100x 515ad28, 8adda2b)

Today breakpoints and steps can belong to one program, named by its level (PIL) and its PCR without the
ring bits; temporary breakpoints of a step only end on an instruction of that program
(`src/cpu/cpu_bkpt.c`, `src/cpu/cpu_types.h`, commit 515ad28) [V from the commit text and stat].

Proposal [I]:
- **Record everything, on every level** - the log must be one ordered list, or memory would not add up
  (SINTRAN writes the program's pages, the monitor call writes its buffers).
- **Step back** = undo records until the previous instruction *of the session's program* (same PIL and
  PCR test as the forward step). Monitor code and other programs in between are undone as a whole, like a
  step over is grouped in asm-editor.
- **Reverse continue** = undo until a breakpoint of that program is hit, the log is empty, or a stop
  rule from section 3 is reached.
- Step back over a call that waited in SINTRAN (the "D2" case in nd100x BUGS.md history) will cross many
  instructions of other programs and may hit a device stop (terminal, disc) - the user sees why.
- Other programs' time uses up the same budget, so the depth inside one program is shorter than the
  table in section 4.

## 7. "Changed values marked in the debugger"

- **Without any log (cheap, can be done now)**: at every stop, keep a copy of the registers (and the
  watched variables / the variables shown) and compare at the next stop; send the old value with the
  variable (DAP `variables` response: a marker in the value text or `presentationHint`). No hot-path cost
  at all, works for a step and for a long run. It cannot say *which instruction* changed a value or how
  many times.
- **With the log**: the same, plus memory words written since the last stop and the PC that wrote them
  ("History" panel as in asm-editor: "wrote 001234 to A at 000555"). Falls out of the records for free.

Recommendation: build the stop-to-stop comparison first, it is independent of step back.

## 8. Options

### Option A - undo log with a flag test (recommended)

- **How**: ring buffer of change records (section 4) written by the choke points (ND-100:
  `mms_write_physical_memory_wm`, `mms_write`, bank write; ND-500: `nd500_bus_write8`) plus a per-instruction
  register compare in the tick. IOX, device DMA and interrupts set flags in the instruction header. libdap
  gets `stepBack` / `reverseContinue` handlers and sets `supportsStepBack`. Device effects: stop rules
  (section 3). Forward steps behind the newest point replay the log (old+new values).
- **Hot-path cost when off**: one never-taken branch per physical write and per instruction; the
  measured analog is below 2 % and inside the benchmark noise.
- **Cost when on** [I]: copy and compare about 45 words per instruction plus the record writes - expect
  the emulator to run noticeably slower (rough guess 1.3x - 2x) while recording; to be measured.
- **Memory**: the budget (default 64 MB = about 5-7 M ND-100 instructions).
- **Undoes**: all CPU state of all levels, all memory including page tables and DMA'd data.
- **Does not undo**: anything outside (printed characters, disc image writes, sent frames), device
  internal state, the RTC. Stops there and says why.
- **Effort** [I]: ND-100 5-8 days, ND-500 4-6 days, libdap + nd100x/nd500x DAP wiring 1-2 days,
  tests 2-3 days.
- **Risks**: a register written outside the copied set and not given an explicit record call is silently
  not undone - a test that compares the whole `CpuRegs` after "step N forward, N back" against a copy
  taken before is needed for every instruction family. MPM shared with the other CPU (section 2).

### Option B - same log, two compiled copies of the CPU loop

- As A, but the recording code is compiled into a second copy of the tick and write functions, chosen
  once when a debugger attaches.
- **Off cost**: zero. **On cost / memory / undo**: as A.
- **Effort**: A + 2-3 days; build and code size grow; every later change to the write path is built
  twice (no risk of the two drifting, they are one source).
- Worth it only if A measures more than about 1 % on a quieter benchmark.

### Option C - snapshot + deterministic replay

- **How**: full machine snapshot every N instructions (memory, CPU, every device), plus a log of every
  outside input with its instruction number; step back = load the last snapshot and run forward to one
  instruction before.
- **Off cost**: near zero (input logging only). **Memory**: snapshots (local RAM can be several MB each
  plus every device).
- **Undoes**: everything inside the machine including devices - but outside effects would be
  *repeated* on replay (characters printed twice, frames sent twice) unless every outside output is
  muted during replay.
- **Effort** [I]: 15-25+ days: no save-state exists for any nd100x device today, RTC must be switched to
  ticks, host-thread inputs (telnet, Ethernet, HDLC) must be logged, and the ND-500 thread on shared
  memory cannot be replayed exactly without lock-step.
- **Risk**: high; a replay that differs from the original run is silently wrong.

### Option D - small first step: ND-100 CPU and memory only, hard stop at every IOX

- Option A cut down: ND-100 only, no redo (old values only), and step back stops at **any** IOX,
  device DMA or interrupt from a device. Nothing about devices to get wrong.
- **Effort** [I]: 3-4 days plus DAP wiring. Useful for stepping inside a PLANC/NPL program between monitor
  calls; under SINTRAN it stops often (every monitor call that does I/O).
- Grows into A without throwing code away.

## 9. Recommendation

Build **D first, grow it into A**: one flag test at the physical-write choke points and one per
instruction, records of old (and later new) values in a ring with a memory budget, stop at outside
effects and say why, step back bounded to the session's program by PIL and PCR. Do the stop-to-stop
"changed values" marking (section 7) separately and now, it costs nothing on the hot path. Measure the
real cost of recording on, and the real bytes per instruction, before choosing the default budget. Leave
snapshot + replay (C) out.

## 10. Questions only the owner can answer

Answered by the owner on 2026-11-22:
- **When:** step back waits until everything else is done (`docs/TODO.md` phase 8c).
- **Effects that left the machine:** step past them and mark them.
- **Depth:** a 64 MB budget, changeable per debug session.
- **Order:** nd100x first, nd500x after.
- **Speed:** no measurable cost when no debugger is attached.

The questions below that these answers do not cover are still open.

1. **Characters already printed / sectors written / frames sent**: when step back reaches one, should
   it **stop there** (the machine stays consistent with the outside world) or **pass it and mark it**
   ("this character was already sent and stays on the screen")?
2. **Forward again after a step back**: replay the recorded instructions without running devices
   (costs about 40 % more record memory), or run the machine for real from the earlier point (devices
   are then ahead of the CPU)?
3. **Default depth**: a memory budget (for example 64 MB, about 5-7 million ND-100 instructions, a
   quarter of a second at full host speed) - is that enough, and should it be a launch setting?
4. **When recording starts**: as soon as a debugger attaches (slower run to the first breakpoint), or only
   after the first stop?
5. **ND-500 and ND-100 together**: is it acceptable that step back on one CPU requires the other one
   to be stopped too, and stops at a shared-memory word the other CPU wrote?
6. **Scope of v1**: ND-100 only first (option D), or both emulators from the start?
7. **Per-device journals** (disc sector contents, controller registers) as later work, or never?
