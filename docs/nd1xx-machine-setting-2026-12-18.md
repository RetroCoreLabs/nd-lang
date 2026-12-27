# One setting for the ND-1xx machine sintranx offers: CPU, paging system, floating point (plan, 2026-12-18)

Next: the per-file override (section 2.3), a later item of its own; nd100x first.

**Answers, 2026-12-18:** CPU "100" means ND-100/CX. 32-bit floating point is allowed as a setting; the default
stays 48. The global setting first; the per-file override later, as its own item.

**Built, 2026-12-18 (section 2.1 and 2.2):** ndmonlib dbde187 (262B from `mon_config_set_nd100_machine`, test
`test_262B_machine`), nd500x 0a84685 and nd100x cbd5013 (the ndmonlib pin), and sintranx b71eb36 (the setting
file, read by the core, given to ndmonlib and to the nd100 machine; tests `core_nd100_machine` and
`nd100_machine_setting`), on the pins ndmonlib 3382175 and nd100x c6c293a (sintranx 384364f). Not built: showing the
setting in the system's settings window.

**Measured, 2026-12-18** (`measurements/262b-machine-variants-lane2-2026-12-18.md` and section 4 below):
- **262B bytes 2 and 3 on every model and floating-point size:**

  | Model and floating point | Byte 2 | Byte 3 | Bytes 4:5 |
  |---|---|---|---|
  | ND-100/CX, 48 / 32 | 2 / 3 | 2 | 0 |
  | ND-110/CX, 48 / 32 | 4 / 5 | 7 | 003410B |
  | ND-120/CX, 48 / 32 | 6 / 7 | 8 | 100014B |

  `cpu = 100` gives the same answers as `cpu = ND100CX`. Byte 3 is SINTRAN's count of which instructions do not
  trap, not the paging system.
- **Paging system I (mmu 1) cannot run this SINTRAN.** The pack's start-up code (042674B) writes the paging control
  register with 003606B and 000166B. Both have bit 2 set, which selects the 16-page-table layout, and then it turns
  paging on. A machine with paging system I has no bit 2. It reads 003606B in the 4-table layout: instructions come
  through page table 3 instead of 0. In nd100x the next fetch after `PION` gives zeros (`STZ 0`) from 042710B, where
  the same run on paging system II runs `BSET ONE SSPTM`. SINTRAN L's own page tables are numbered past 3 as
  well: RPIT 10B, SPIT 11B, MPIT 12B, IPIT 15B (L07 symbols). The 4-table layout is the one ND's test program
  manual gives for MMS-1 (ND-830005.3: "With a MMS-1 type, only bits 0,1,7,8,9,10 may be read back"). So `mmu` is
  not offered as a setting: this SINTRAN needs paging system II.
- **A program built for 48 on a 32-bit machine hangs.** SPILL-48 with fpp 32: it printed its first line ("I mellomtiden
  foreslår jeg at du begynner med spillet Othello", where the 48-bit machine says Mastermind), then ran 516 million
  instructions in 65 s with no output and no error, until ESCAPE (`USER BREAK AT 140003B`). SPILL-32 on the same
  32-bit machine and SPILL-48 on the 48-bit machine both reach the game menu.
- **IDB-XREF needs 32 (a real program, not a game; measured 2026-12-18).** `(SYSTEM)IDB-XREF:PROG` in the test root
  turns its XMSG status into text with floating-point instructions (NLZ, FDV, DNZ). With fpu 32 (cpu 100 or 120) it
  prints `" A-DBSERV-IN ", status is  2`, as lane 2 (fpp 32) does; with fpu 48 it prints a 0 byte where the `2`
  belongs. Memory dumps at the digit on both showed no other difference (ndmonlib BUGS M165, closed). A candidate for
  the per-file override.

The owner's answer to test-system-layout question 26 (2026-12-18): "There should be a global setting for what
ND-1xx runs as: CPU 100/110/120 (default 100), MMU1 or MMU2 (default MMU2), FPU 32 or 48 (default 48). FPP code
uses NLZ, if I remember right, to detect which FPP is on the machine and should adapt. But maybe some code is made
for 32 and some for 48. We need to decide up front what we want to be, but in the worst case have an override on
the :PROG or :BPUN file for what to offer."

Section 1 is what was checked before the build; sections 2.1 and 2.2 are built (top of page); 2.3 is still to do.

## 1. What is true today (checked)

### 1.1 How ND code finds out which floating point the machine has

**SINTRAN does it with NLZ, once, at start-up.** `PH-P2-OPPSTART.NPL`, SYSEVAL (061134B):

```
%  32/48 BIT FLOATING?
T:=0; A:=1; *NLZ 20
IF T=0 THEN T:=1 ELSE T:=0 FI
```

The ND-100 Reference Manual (ND-06.014.2A, sections 3.1.2.6 and 3.2.2.1.2) says why this works: the 32-bit
floating accumulator is A and D, and "the T register is not affected by 32 bit Floating Point operators";
NLZ and DNZ "use the same instruction codes as for 48 bit floating point operations, but do not affect the T
register". The 48-bit accumulator is T, A and D, so NLZ puts the exponent in T. T still 0 means 32-bit, and
SINTRAN then sets the low bit of the CPU code in HWINFO(0).

The result reaches programs through **MON 262B GetSystemInfo, byte 2** (Monitor Calls ND-860228.2, page 286):

| Byte 2 | Meaning |
|---|---|
| 2 | ND-100, 48-bit floating point |
| 3 | ND-100, 32-bit floating point |
| 4 | ND-110/CX or ND-120/CX, 48-bit |
| 5 | ND-110/CX or ND-120/CX, 32-bit |

Byte 3 is the instruction set: 0 ND-100 standard, 1 ND-100/CE, 2 ND-100/CX with micro-segment administration
for 4 PITs (page index tables), 3 ND-100/CX, ND-110/CX or ND-120/CX with it for 16 PITs.

**On an ND-110 or ND-120 the floating point is microcode that SINTRAN loads.** `PH-P2-RESTART.NPL` LOCOSTORE
loads the control store at start-up and picks the 32-bit or the 48-bit part of it. The generation parameter
UCLOAD can force one: 40B forces 32-bit, 60B forces 48-bit; otherwise SINTRAN keeps what the CPU has (NDInsight
`SINTRAN/OS/03-CPU-DETECTION-AND-INITIALIZATION.md` section 5, quoting the NPL; the NPL lines themselves were
not re-read for this page).

**User programs do not detect it: they are built for one size.** The games floppy ND-10624A (software archive)
carries seven games twice, `-32` and `-48` (SPILL-32/SPILL-48, DIGGER-32-NO/DIGGER-48-NO, and so on). Disassembled
(NDInsight `tools/boot-floppy/tools/nd100_disasm.py`):
- In both SPILL builds the same code is at the same address, 001224B: `NLZ 16`, then the value is stored. SPILL-32
  stores it with STD (two words) into slots two words apart (-111,B and -109,B), SPILL-48 with STF (three words)
  into slots three words apart (-111,B and -108,B). Every NLZ in the 14 programs is an integer-to-float conversion
  of this kind.
- No program has the SYSEVAL check (T set to 0, NLZ, then a test of T). The six places where a test of T comes
  within three words of an NLZ are ordinary float arithmetic and words that are data.
- The installer, INSTALL-GAMES-NO:PROG, copies both files of every game to user GAMES and has no NLZ in it; the
  user picks which to run.
- INFO-SPILL:TEXT, on the Norwegian ADVENTURE: "denne kan bare kjøre på maskiner med 48 bit floating point" (this
  one can only run on machines with 48-bit floating point).

So the owner's memory is right for SINTRAN itself (NLZ, at start-up) and right that "some code is made for 32
and some for 48". The programs checked do not adapt: a -48 program on a 32-bit machine (or the other way) runs
the wrong code. How a program goes wrong then was not measured.

**Found wrong on the way (not edited; NDInsight belongs to its own session):** NDInsight
`SINTRAN/OS/03-CPU-DETECTION-AND-INITIALIZATION.md` lines 158-159 say "T=0 after the operation means 48-bit". The
NPL and the manual give the opposite (T=0 after means 32-bit); the value table at lines 243-250 of the same page
agrees with the NPL.

### 1.2 What nd100x and its run library have

- `src/ndmon/nd100_run_machine.c`: `Nd100MachineSettings` already has `cpu_type` (default ND100CX), `mms_type`
  (1 or 2, default 2), `fpp_bits` (32 or 48, default 48), `memory_mb` (4). `nd100_run_machine_start` checks
  them and sets nd100x's process variables `g_current_cpu_type`, `g_mms_type`, `g_current_fpp_type` before
  `machine_init`.
- The CPU models are ND100, ND100CE, ND100CX, ND110, ND110CE, ND110CX, ND110PCX, ND120CX (`cpu_types.h`). The model
  decides which instructions exist (`Setup_Instructions`: VERSN and the ND-110 group 140500B-140517B only on
  ND-110/ND-120), and what VERSN answers.
- The 32-bit floating point is built: NLZ, DNZ and the float instructions test `g_current_fpp_type`, and the
  32-bit forms leave T alone (`cpu_instr.c` 3389-3653, `float.c`).
- machine.ini: `[machine] cpu = 100|110|120` or a model name, `fpp = 32|48`, `mms = 1|2`.
- **The three are process-wide, not per CPU.** In the build with many CPUs (`ND100X_CPU_LOCAL`, the one sintranx
  uses) memory and page tables belong to each CPU, but the CPU model, FPP width and paging system are still the
  process variables above, and the instruction table is made once.

### 1.3 What sintranx and ndmonlib do

- sintranx `subsys/nd100/nd100.c` `nd100_bring_up` sets the machine once, from `nd100_run_machine_defaults`
  (ND100CX, MMS2, 48-bit). There is no setting.
- ndmonlib 262B returns 24 fixed bytes measured on lane 2 (bytes 2 and 3 are 2 and 2: ND-100 48-bit, ND-100/CX
  with 4 PITs). It does not look at the machine.
- MULTI-FUNCTION:PROG on lane 2 prints `Computer : Commercial extended with "micro-segadm" (CX)` after its 262B
  call (`measurements/321b-262b-263b-312b-lane2-2026-12-17.md`). Which byte it prints that from was not read.
- Lane 2 does not run the plain ND100 model. `tools/image/lane2-lib.sh` (`lane2_machine_ini`) writes `cpu = ND120CX`
  and `fpp = 48` (`mms` left at its default) unless `LANE2_CPU` is set for one run. ND120CX came in on
  2026-12-01 (commit 40ffc92f9: with `cpu = 100` the NUCLEUS server stopped after every boot), `fpp` went from 32
  to 48 on 2026-12-21 (the owner's decision, comment in the script). The boots print `CPU TYPE: 110` (boot 484's
  session log; boots 161, 302 and 304 by lane 7). An earlier version of this line said lane 2 ran `cpu = 100`; that was out of date when it was
  written. SINTRAN answers byte 3 = 2, the 4-PIT form. Explained since: SYSEVAL counts instructions that do not
  trap (CE set, ICLEP, WGLOB, then VERSN). Why ND120CX, which nd100x gives WGLOB, still answers 2 is NOT VALIDATED
  here; the explanation above (WGLOB to the ND-110/ND-120 models only, so any ND-100 model answers 2) covers the
  ND-100 models only.

## 2. The plan

### 2.1 The setting

One file in the root, beside XMSG.json and LINE-EDITOR.json, made with the defaults when it is missing (the
LINE-EDITOR.json pattern, `shell.c`):

```
SINTRANX/settings/ND100.json
{ "cpu": 100, "fpu": 48 }
```

- `cpu`: 100, 110 or 120. Mapped to nd100x models: 100 -> ND100CX (the owner's answer), 110 -> ND110CX,
  120 -> ND120CX.
- `fpu`: 32 or 48 -> `fpp_bits`, default 48 (the owner's answer).
- No `mmu` key: paging system II always, because this SINTRAN does not run on paging system I (measured, top of
  page). Written in the file's comment text so nobody adds it back by mistake.
- Read once, before `nd100_bring_up` (the kernel thread), into `Nd100MachineSettings`. A value outside the list
  stops the start with the file name and the value, as XMSG.json's errors do. No silent default for a bad value.
- Changed by editing the file and starting again (the machine is made once per process). Still to do: show it
  read-only in the system's settings window.
- As built: sintranx `core/core.c` reads the file at the core's start (`nd100_machine_setting`), gives it to
  ndmonlib (`mon_config_set_nd100_machine`); `subsys/nd100/nd100.c` `nd100_bring_up` takes it from ndmonlib into
  `Nd100MachineSettings` (`cpu_type`, `fpp_bits`). A bad or missing key, or a file that is not JSON, stops the core's
  start with the file named on stderr. ndmonlib 262B stops the program by name for a CPU/FPU pair not in the table.

### 2.2 MON calls that must follow it

- **262B GetSystemInfo:** bytes 2 to 5 from cpu and fpu, the measured table at the top of this page (all six
  combinations measured). The other words stay as they are.
- **MULTI-FUNCTION and every other program** then follow through 262B. No program-specific code.
- **VERSN and the ND-110 instructions** follow by themselves, since nd100x builds the instruction table from the
  model.
- Other calls that give hardware facts: none found so far. The MON-call list gets a search for calls that read
  HWINFO before this is built (NOT VALIDATED that there are none).

### 2.3 The per-file override

A later item of its own (the owner, 2026-12-18: "global setting first, per-file override later"). A key in the
program's `.xat` side file, which ndmonlib already keeps as JSON per host file:

```
PROG-NAME.PROG.xat:  { ..., "nd100": { "fpu": 32 } }
```

- Only `fpu` (and perhaps `cpu`); `mmu` concerns SINTRAN's paging, which no user program sees except through 262B.
- **What nd100x needs first** (today `g_current_cpu_type`, `g_current_fpp_type` and `g_mms_type` are process
  variables, set once by `nd100_run_machine_start`, and the instruction table is made once):
  - **per-CPU model:** the CPU model in each CPU (`Nd100Cpu`), and an instruction table per model (or per CPU), so
    VERSN, the CE/CX instructions and the ND-110 group follow the program's CPU;
  - **per-CPU FPU:** the FPP width in each CPU; the float code (NLZ, DNZ, the float instructions) already tests
    it at each instruction, so this is the smaller change;
  - **per-CPU paging:** the paging system in each CPU. Not needed by user programs (only SINTRAN's own start-up
    code sees it, and this SINTRAN needs paging system II), but it is the same process variable, so it moves
    with the other two;
  - the run library's `Nd100MachineSettings` given per program run instead of once per process.
  That is nd100x work through the external chain (nd100x, then the pin in sintranx).
- **Then sintranx and ndmonlib:** the `.xat` key read when a program starts; 262B must answer from the program's
  own machine, not the global setting (ndmonlib would take the pair per session instead of from MonSystem).
- A tag in the name (`-32`/`-48`) is not used to guess: SPILL-32 has no `-NO` and other programs carry no tag.

## 3. What a wrong setting does (for the decision)

A program built for the other size does not fail with a message: it runs the other floating-point layout (two
words instead of three) and its numbers come out wrong. On the real machines the user had to choose the right
file. With one global setting of 48 (the owner's default), every -48 program and every program built only for 48
runs; -32 programs need either the per-file override or a 32-bit system.

## 4. Measurements

Done 2026-12-18, results at the top of this page. Still open: what MULTI-FUNCTION prints on the ND-110 and ND-120
machines, and SPILL-32 on the 48-bit machine (the other direction).

## 5. Question for the owner

Answered 2026-12-18: the global setting first, the per-file override later as its own item (section 2.3). Until
then a 48-bit system hangs on -32 programs and a 32-bit system hangs on -48 programs (SPILL-48 measured), with no
message.

## Sources

- SINTRAN NPL: `PH-P2-OPPSTART.NPL` (SYSEVAL), `PH-P2-RESTART.NPL` (LOCOSTORE), in NDInsight `SINTRAN/NPL-SOURCE/NPL`.
- ND-06.014.2A ND-100 Reference Manual, 32-bit floating point; ND-860228.2 Monitor Calls, MON 262B, page 286.
- NDInsight `SINTRAN/OS/27-CPU-TYPE-THE-THREE-MEANINGS.md`, `03-CPU-DETECTION-AND-INITIALIZATION.md`.
- Software archive floppy ND-10624A (md5 6b893e31892f8a0876e53a717d298a6f): SPILL-32/-48 and six other pairs,
  INSTALL-GAMES-NO:PROG, INFO-SPILL:TEXT.
- nd100x 334a42f: `src/ndmon/nd100_run_machine.c`, `src/cpu/cpu_types.h`, `src/cpu/cpu_instr.c`,
  `src/machine/machine_config.c`, `machine_config_apply.c`.
- sintranx: `src/subsys/nd100/nd100.c`; ndmonlib: `src/handlers/mon_262B_GetSystemInfo.c`, `src/support/mon_xat.c`.
