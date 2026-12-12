# Fault loops: LED-NEW, programs that trap and go on, and ND-100 faults (2026-12-02)

Step 1 of sintranx src/docs/plan-crash-dump.md. Lane 1 is the nd500x or nd100x program, lane 2 is SINTRAN III
VSX/500 L on nd100x. No real ND hardware was used.

| Binary | Built | SHA-256 starts |
|---|---|---|
| nd500x `build/bin/nd500x` | 2026-12-02 10:39:09 (checkout 2391329 at 10:50) | 29200622b6ad4b07 |
| nd100x `build/bin/nd100x` | 2026-12-02 10:39:19 (its help text: b1fc0c8-dirty) | 0812071167dd10f2 |

Both were the same at every check, the last at 11:08. At 10:51 no nd500x `.c`/`.h` file was newer than
the binary; in nd100x only generated `*_protos.h` files were. Other work changed sources in both
repositories during the session without a rebuild: the results are for these binaries.

## 1. LED-NEW without its :VTM files (nd500x shell)

`nd500x --monitor` on a private SINTRAN root with only LED-NEW.DOM (SHA-256 5624f7ef...), with
ND500X_TRAPLOG, ND500X_PRIVDBG and ND500X_MONLOG; instructions from `--dom --run --trace-file`.

| Raise | Instruction count | Trap | Program address | Data address | Handler | Inside a handler at dispatch |
|---|---|---|---|---|---|---|
| 1 | 1,508 | 44B protect violation | 08001A2A (1 15052B) | 0 24B | 080200F4 | no |
| 2 | 3,758 | 44B | 08017FA5 (1 277645B) | 0 154B | 080200F4 | no |
| 3 | 5,365 | 34B stack underflow (ignorable) | 08000017 | - | 08020090 | no |
| 4 | 6,844 | 44B | 0801FE63 (1 377143B) | 0 14B | 080200F4 | YES |
| 5 | 8,451 | 43B instruction sequence | 08020104 (1 400404B) | - | 080200E3 | no |
| 6 | 10,141 | 44B | 0801FE63 | 0 14B | 080200F4 | YES |

From raise 4 on, 44B and 43B alternate, 1,607 instructions from 44B to 43B and 1,690 from 43B to 44B:
period 3,297. In a 20 s run (35,625 raises, 58,728,021 instructions) all 17,810 periods of each trap
were exactly 3,297. The largest gap anywhere was 2,250, before the loop.

- Raises 1 and 2 end in a RETT that resumes at 08001A84 and 08000017 with K set. After raise 1 about
  2,250 instructions run before raise 2; this is real progress. After raise 2 the first instruction is
  IFKRET with PREVB 0, which gives 34B. Inference: the handler turns a trap into an error return.
- Loop: the 44B inside the handler is dispatched. Its RETT at 08020104 succeeds, clears the handler
  flag and resumes at 08020104. That second RETT is refused ("Not in trap handler") and gives 43B, whose
  handler takes the 44B again. No other instruction runs outside a handler.
- Each period makes 143B twice and 504B twice (263 bytes written). No call gives it terminal or file input.
- The run-time trap enable is not 0. LED-NEW sets it itself before the first trap: OTE1 = 39007800 hex,
  OTE2 = 1F hex (bits 32 to 36, so 43B and 44B are enabled). The 0 in the header is not the value at the
  fault. Why SINTRAN reports the trap on lane 2 was not measured.
- Speed varied with machine load: about 3 million instructions a second or more in most runs, one shell
  run in ten seconds gave a quarter of that. The shell's limit of 2,000,000,000 is then about 8 to 11
  minutes (estimate).

### Would the rule end it?

| Rule | Result |
|---|---|
| 1,000 fatal traps, "no progress" = no instruction completes with the flag clear, the RETT that clears the flag and the refused RETT not counted | raise 4 is fault 1; fault 1,000 is raise 1,003, at 1,653,654 instructions (counts computed; three runs agreed at raises 999, 1000, 1003 and 1004) |
| The flag read only AFTER an instruction (the returning RETT counts as progress) | never ends: each RETT resets the count |
| The refused RETT counts as completed (it aborts with a trap) | never ends |
| The 10,000 gap alone, no flag rule | ends about raise 1,001 |

Time to raise 1,003: 0.46 s in the shell, output read through a pipe. 1,656,000 instructions with
`--dom --run` took 0.46 s.

## 2. Programs that trap and go on (nd500x)

2,145 runs of :DOM files (three folders, many files in more than one) and 13 ND programs,
`--dom --run`, no input, limit 5,000,000 instructions or 12 s, traps from ND500X_TRAPLOG.
"Run" = fatal traps in a row with gaps of at most 10,000 instructions, with no progress rule, so it is
an upper limit. Where a program is in several folders the row shows its result.

| Program | Fatal traps | Longest run | Ignorable traps |
|---|---|---|---|
| TRAP1, TRAP3 | 0 | 0 | 1 |
| TRAP2 (the existing test) | 0 | 0 | 2 |
| 41 programs whose source names ROUTINEERROR and that had a :DOM | 36 with 0; BE41, ND01, CHAT, CHATMON, CHATSV with 1 | 1 | not tallied |
| PLANC-500-G00 | 0 | 0 | 185 |
| LED-FORTRAN-A01 | 0 | 0 | 2,441 |
| LED-NEW with the :VTM files (no input) | 0 | 0 | 2 |
| every other run with a fatal trap (listed in the sweep) | 1 | 1 | - |
| LED-NEW without the :VTM files, before its loop | 2 | 2 (1 with the progress rule) | 1 |

In the sweep no program raised a second fatal trap. LED-NEW without its :VTM files is the only program
found whose handler takes a fatal trap and returns. The rule ends none of the others measured.

nd500x unit tests (the programs are separate small set-ups, so a run across cases is an upper limit):

| Test | Fatal traps, longest run | Ignorable |
|---|---|---|
| fault_record | 17 | 0 |
| string_abort | 14 | 0 |
| page_straddle | 12 | 0 |
| local_trap_gate | 5 | 0 |
| solo_traps, mmu_translation | 4 | 0, 1 |
| ents_pending_call_trap | 2 | 0 |
| entt_frame_fault, run_stops | 1 | 0 |
| trap_conformance 16, string_outside 15, stack_overflow 10, ote_instructions 3 | 0 | as shown |
| abort_guard, run_mon_thread, mon_calls | no trap raised | |

All exited 0 except test_dom_integration, which exited 1 with no trap raised when run from a temporary folder
(cause not looked at).

### What the numbers should be

1,000 and 10,000 can stay. No well-behaved program came near either: the largest run in a program is 1 (2
for LED-NEW before its loop). 10,000 is 6 times LED-NEW's larger loop gap (1,690). Below 2,250 the gap
before LED-NEW's loop would be read as progress, which is harmless; below 1,690 the loop would not be seen.
1,000 lets LED-NEW write about 130,000 bytes first (263 a period, 500 periods); a limit of 100 would be
10 times less and is still 50 times the largest run seen. The sample is small: one program returns from
fatal traps.

The text of the progress rule needs changing: an instruction counts only if the handler flag was clear
BEFORE it and it was not aborted by a trap. Both LED-NEW RETTs then count for nothing.

Not available without a code change: "the handler flag was clear and the instruction completed" as a count.
The dispatch lines give the flag at a trap (ND500X_PRIVDBG); the rest was read from one instruction trace
of 21,000 instructions.

## 3. The two suspected defects

### nd500x: a debugger read of an unmapped address moves a live program. Reproduced.

LED-NEW under `--dap`, stopped by an instruction breakpoint at 08001A24, then one `readMemory`.

| Read | P after the read | OTE1, OTE2 after | First trap after continue |
|---|---|---|---|
| none | 08001A24 | 7100074000B, 37B | raise at 08001A2A, data 14 hex, count 1,508 |
| 08000800 (mapped) | 08001A24 | unchanged | the same |
| 00000014 (unmapped) | 080200F4 (the handler) | 0, 0 | a 44B was dispatched by the read at 08001A24, count 1,507; next trap 08017FA5 at 3,756 instead of 3,758 |

The read answered success with 4 zero bytes and 0 unreadable bytes. `dap_xlate_addr` clears the trap state, but
by then `raise_trap` has entered the program's handler.

### nd100x: a repeated fetch fault never sees the stop request. Reproduced.

| Run | Work between slices (F12 menu, ESCAPE) | Instruction limit -n 3,000,000 |
|---|---|---|
| bare, `JMP *` (control) | F12 menu seen (385 bytes) | stops |
| bare, paging on, fetch from an absent page | nothing answered | not seen; ended by its 10 s limit |
| shell, memory full of `SAT 1` (control) | F12 menu seen | not run |
| shell, `JMP *` (control) | F12 menu seen | not run |
| shell, memory full of illegal words (140177B) | nothing answered | stops at -n 1,000 |

`cpu_run` does not return, so nothing done between slices happens; `stop_flag` is read in the same place
(reading; it was not set directly). SIGTERM ended all of them. In the bare fetch case -n is not seen, as the
limit test comes after the fetch (inference). The bare case has the interrupt system off. Memory full of
illegal words is the shell case that needs no page table change.

## 4. ND-100 faults: shell and lane 2

Probes of 10 to 14 words as :PROG (bank 1, 0 to 1777B), each printing A, doing one thing, printing B.
Lane 2: a private copy of ND5000.IMG, work user LANE2, ND-120/CX, put with `ndtool --put`, no -p, swapper not
started (a first try stopped in START-SWAPPER with "Other user(s) already logged on ND-500(0)").

| Probe | nd100x shell | Lane 2 |
|---|---|---|
| control, SAA 0 | A B | A B |
| illegal, 140177B | A B, end by MON 0B (after it IID holds 10 hex, bit 4, illegal) | A, then `ERROR 24 AT      5; ILLEGAL INSTRUCTION`, back at @; console `ERROR * 15B:42B * ... BAK01.5B`, `SINTRAN III Runtime System`, `Illegal instruction` |
| privileged, 150200B | A, `[STOP] privileged instruction 150200B at P=000004B` | A, `ERROR 24 AT      5; PRIVILEGED INSTRUCTION`; console `ERROR * 15B:44B * ... BAK01.5B`, `Privileged instruction` |
| read 100000B | A B | A B |
| write 176000B | A B | A B |
| write 146142B (EXIT) to 176000B and call it | A B | A B |
| read 177777B | A B | A B |

SINTRAN prints the address after the instruction (5; the instruction is at 4). In the shell, 14 of 15
other words tried (140177 140277 140500 140513 140577 142000 142700 143100 143177 143400 143577 144010
150077 150777) also ran on to B; 150200B stopped as privileged. That they are illegal was proved only
for 140177B.

Later the same day, lane 2 (`tools/image/lane2-nd100.sh`, user SYSTEM), three programs that print A, then give
the word at 4: 140177B, 141100B and 142501B (groups 1411XX and 1425XX of ND-06.014.2A 3.3.9). Each printed, as
bytes, `A` CR LF, `  ERROR 24 AT      5; ILLEGAL INSTRUCTION` CR LF, CR LF, CR LF, then `@`, and the console
report 15B:42B. Lane 2 is the nd100x CPU, so this shows what SINTRAN does, not which words the hardware refuses.

Page fault and protect violation: no probe produced either, in the shell or on lane 2. In the shell every
page of page tables 1 and 2 is read, write and fetch permitted at ring 0 (nd100x `machine_prog_map_two_bank`),
and changing the tables needs a privileged instruction, so no ordinary program can reach them (reading).
What SINTRAN prints for them was not found by these probes. The probed addresses were outside the
1,024-word file; that SINTRAN supplied those pages itself is inference.

Later again, lane 2 (`tools/image/lane2-nd100.sh`, user SYSTEM): `FLTB.MAC` reads and writes one word in each of the 64 pages of
its space, `FLTA.MAC` the same through the alternative page table (status bit 0 set). Both printed A and B and
ended. So none of the pages of a background program's two tables gave a fault there.

nd100x then ends such a program by name with a dump (`docs/RUN-PROGRAM-LIBRARY.md` item 10, test `run_end_tests`, which changes a
page table entry by hand): `[STOP] page fault at P=001001B, address 150000B`, `protect violation`, `memory out of range`. Before,
the program repeated the instruction for ever. The text is nd100x's own.

## Not measured

- What SINTRAN prints for an ND-100 page fault or protect violation (no program found that gives one).
- ND-500 programs given input, and programs run in the shell other than LED-NEW (the sweep used `--dom --run`).
- Why lane 2 reports LED-NEW's first trap although the program enables it.
- The page-fault (46B) and trap-sink cases, NDIX, and speed with the counter in place.
- `stop_flag` in the nd100x run library directly, and the debugger's other reads (variables, watchpoints).
