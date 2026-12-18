# One setting for the ND-1xx machine sintranx offers: CPU, paging system, floating point (plan, 2026-12-18)

Next: the owner answers the questions in section 5; then the measurements in section 4, then code.

The owner's answer to test-system-layout question 26 (2026-12-18): "There should be a global setting for what
ND-1xx runs as: CPU 100/110/120 (default 100), MMU1 or MMU2 (default MMU2), FPU 32 or 48 (default 48). FPP code
uses NLZ, if I remember right, to detect which FPP is on the machine and should adapt. But maybe some code is made
for 32 and some for 48. We need to decide up front what we want to be, but in the worst case have an override on
the :PROG or :BPUN file for what to offer."

Nothing here is built. Section 1 is what was checked; sections 2 and 3 are the plan.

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
- Lane 2 runs nd100x with `cpu = 100` (the plain ND100 model), `fpp` 48 and `mms` 2 left at their defaults, and
  SINTRAN answers byte 3 = 2, the 4-PIT form. **Not explained:** why the 4-PIT form on a machine with 16 page
  tables. Section 4 measures it.

## 2. The plan

### 2.1 The setting

One file in the root, beside XMSG.json and LINE-EDITOR.json, made with the defaults when it is missing (the
LINE-EDITOR.json pattern, `shell.c`):

```
SINTRANX/settings/ND100.json
{ "cpu": 100, "mmu": 2, "fpu": 48 }
```

- `cpu`: 100, 110 or 120 (the owner's three). Mapped to nd100x models: 100 -> ND100CX, 110 -> ND110CX,
  120 -> ND120CX. ND100CX, not the plain ND100: the run library's default is already ND100CX, and 262B on
  lane 2 says CX. To be confirmed by the measurement in section 4.
- `mmu`: 1 or 2 -> `mms_type`.
- `fpu`: 32 or 48 -> `fpp_bits`.
- Read once, before `nd100_bring_up` (the kernel thread), into `Nd100MachineSettings`. A value outside the list
  stops the start with the file name and the value, as XMSG.json's errors do. No silent default for a bad value.
- Shown read-only in the system's settings window; changed by editing the file and starting again (the machine
  is made once per process).

### 2.2 MON calls that must follow it

- **262B GetSystemInfo:** byte 2 from cpu and fpu (the table in 1.1); byte 3 from cpu and mmu. Only the
  measured combination (2, 2) is known now. Every other combination gets its bytes from a lane-2 run on that
  machine (section 4) before it is built; a combination not yet measured stops by name.
- **MULTI-FUNCTION and every other program** then follow through 262B. No program-specific code.
- **VERSN and the ND-110 instructions** follow by themselves, since nd100x builds the instruction table from the
  model.
- Other calls that give hardware facts: none found so far. The MON-call list gets a search for calls that read
  HWINFO before this is built (NOT VALIDATED that there are none).

### 2.3 The per-file override

Only if the owner wants it (question 2 in section 5). A key in the program's `.xat` side file, which ndmonlib
already keeps as JSON per host file:

```
PROG-NAME.PROG.xat:  { ..., "nd100": { "fpu": 32 } }
```

- Only `fpu` (and perhaps `cpu`); `mmu` concerns SINTRAN's paging, which no user program sees except through 262B.
- **This needs nd100x changed first:** the FPP width (and for `cpu` the instruction table) must move from process
  variables into each CPU (`Nd100Cpu`), so that two programs can run side by side on different settings. That is
  nd100x work for its owner session, through the external chain (nd100x, then the pin in sintranx). The FPP
  width alone is the smaller change: the float code already tests it at each instruction.
- A tag in the name (`-32`/`-48`) is not used to guess: SPILL-32 has no `-NO` and other programs carry no tag.

## 3. What a wrong setting does (for the decision)

A program built for the other size does not fail with a message: it runs the other floating-point layout (two
words instead of three) and its numbers come out wrong. On the real machines the user had to choose the right
file. With one global setting of 48 (the owner's default), every -48 program and every program built only for 48
runs; -32 programs need either the per-file override or a 32-bit system.

## 4. Measurements before code (lane 2, one machine.ini change each)

1. `cpu = ND100CX` instead of `100`: 262B bytes 2 and 3, and what MULTI-FUNCTION prints. Settles the model to map
   100 to.
2. `fpp = 32`: does SINTRAN L start, and 262B byte 2 (expected 3 by the manual).
3. `cpu = 110` and `cpu = 120` (`ND110CX`, `ND120CX`): 262B bytes 2 to 5 (the microprogram version is in 4:5).
4. `mms = 1`: does SINTRAN VSX start at all; 262B byte 3.
5. SPILL-32 on the 48-bit machine and SPILL-48 on a 32-bit one: what the user sees.

## 5. Questions for the owner

1. The default model for "100": ND-100/CX (what lane 2's SINTRAN reports) rather than the plain ND-100?
2. The per-file override: wanted now, or only if a program needs it? It needs nd100x to keep the floating-point
   size per CPU.
3. Should a system with 32-bit floating point (fpu 32) be offered at all, or 48 only with the override for -32
   programs?

## Sources

- SINTRAN NPL: `PH-P2-OPPSTART.NPL` (SYSEVAL), `PH-P2-RESTART.NPL` (LOCOSTORE), in NDInsight `SINTRAN/NPL-SOURCE/NPL`.
- ND-06.014.2A ND-100 Reference Manual, 32-bit floating point; ND-860228.2 Monitor Calls, MON 262B, page 286.
- NDInsight `SINTRAN/OS/27-CPU-TYPE-THE-THREE-MEANINGS.md`, `03-CPU-DETECTION-AND-INITIALIZATION.md`.
- Software archive floppy ND-10624A (md5 6b893e31892f8a0876e53a717d298a6f): SPILL-32/-48 and six other pairs,
  INSTALL-GAMES-NO:PROG, INFO-SPILL:TEXT.
- nd100x 334a42f: `src/ndmon/nd100_run_machine.c`, `src/cpu/cpu_types.h`, `src/cpu/cpu_instr.c`,
  `src/machine/machine_config.c`, `machine_config_apply.c`.
- sintranx: `src/subsys/nd100/nd100.c`; ndmonlib: `src/handlers/mon_262B_GetSystemInfo.c`, `src/support/mon_xat.c`.
