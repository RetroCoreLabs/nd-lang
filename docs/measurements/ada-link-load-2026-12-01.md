# LINK-LOAD-ADA and NO SUCH PAGE on lane 2: the cause (2026-12-01)

Measured by Claude, 2026-12-01. Lane 2 = SINTRAN III VSX/500 L on nd100x 321b336 (nd500x submodule
07475cb) with its emulated ND-5000. Shell = nd500x ac3101c `--monitor`. No real ND hardware.

## Result in short

- **It is an emulator gap, not ADA's own fault.** LINK-LOAD-ADA reads a page that SINTRAN's swapper
  cannot supply, and expects to get that as a Programmed Trap (PRT, status bit 29), like the ND linker
  does. It turns PRT on itself with `OTE1:=`. On nd100x that value stays inside the emulated CPU;
  SINTRAN's copy of the domain's trap enables (the domain information table) keeps 0. The swapper then
  ends the program with error 18 (NO SUCH PAGE) instead of restarting it into its trap handler.
- **Not fixed.** The manual says the domain information table is where a domain's OTE is kept and where
  the CPU reloads it from, but it does not say when the CPU writes a program-set OTE back there
  (section 5). Writing a fix without that would be a guess. Owner question.
- The page fault itself is reported correctly: the address, the physical segment and the fault code
  are what the guest's tables say, and the same fault code is served normally many times in the same
  run.

## 1. The run

Fresh private pack copy, steps of `ada-install-2026-12-01.md` section 3 repeated (same screens), the
nd100x log category `mms` at `info`. As ADA-TEST: `COMPILE ADA-DEMO 0` (NO DIAGNOSTICS, 2587 code
bytes), then:

```
@ND LINK-LOAD-ADA
ND-Linkage-Loader /  A D A     24. May        1985 Time: 11:47
Nll: SET-DOMAIN "TEST"

The "DESCRIPTION-FILE" will now be initialized

NO SUCH PAGE

@
```

The first command already ends the loader; the later commands in `ada-install-2026-12-01.md` section 4
ran in a new loader each time and end the same way.

## 2. What the loader does before the fault (nd100x log, in order)

Monitor calls made by LINK-LOAD-ADA (domain 0 of process 1, X5CPU=1), from SET-DOMAIN on:

| Call | Arguments | What it is |
|---|---|---|
| 50B x3 | `DESCRIPTION-FILE` | opens DESCRIPTION-FILE:DESC (file 4FB) |
| 117B / 120B | file 4FB, blocks 0-4 | reads and writes the description file ("will now be initialized") |
| 50B, 76B | `(PACK-ONE:ADA-TEST)SCRATCH-SEG-01`, then `"SCRATCH-SEG-01"` | three opens, files 42B, 43B, 44B, block size 800H |
| 412B | file 44B, segment 0 (first free), access type 1 | FileAsSegment, "uninitialised empty file" |
| 412B | file 43B, segment 0, access type 1 | same |
| 412B | file 42B, segment 0, access type 2 | "primarily sequential" |
| 62B, 117B, 120B | file 4FB | more description-file work |

ADA-TEST's SCRATCH-SEG-01:PSEG, :DSEG and :LINK are 0 bytes (the installer's in ADA-COMMON: 5, 1029
and 0 bytes).

Then the fault:

```
trap 46B raised at P=0x08018F5C addr=0x18000000 (no local handler; THA=0x08061228)
parked on trap 46B at P=0x8018F5C fault=0x18000000 psn=51 mms=0x8000000D - reported to SINTRAN
```

Decoded (nd500x `nd500_mmu.h` and `mfbus_bridge.c`):

- 18000000H: logical segment = bits 31-27 = **3**, offset 0. A data read (bit 31 set, bit 29 clear;
  no 40H instruction bit).
- psn 51: the data capability of segment 3 names physical segment 51.
- Low nibble D: "0 in PST entry" (the guest's physical segment table entry for 51 is zero).

So the loader read the first byte of a file segment it had just connected (one of the empty
SCRATCH-SEG-01 files; which of the three got segment 3 is not decoded). The three segments are 2, 3 and
4: after the end, SINTRAN clears exactly the data capabilities at 15C044H, 15C046H and 15C048H (segments
2, 3, 4 of the table at 15C000H).

## 3. What SINTRAN does with it

The same fault code is normal: the boot, install and compile log has 27 other code-D faults (first
touches of a new segment), and the programs that took them went on to their end. For this one the swapper (X5CPU=0) sends

```
MON 377B X5CPU=0 argc=4 resume=0x8008255 args: 0x1 0x12 0xE0630 0xFFFFFFFF
```

12H = 18 = SINTRAN error 18, "No such page" (ND-60.128.5 error table; `117B_ReadFromFile.yaml`). The
process is never started again: there is no context switch back to X5CPU=1, the swapper copies the
domain information table (256 bytes from 15C000H) to the ND-100 side, then clears the three file
segments, and the terminal shows NO SUCH PAGE.

## 4. The same fault in the same run, served with a trap

During the install (log line 174288), a program in process segment 0DH read 10000000H, a segment whose
page was not there, with the same fault code:

```
parked on trap 46B at P=0xB0013D81 fault=0x10000000 psn=16 mms=0x8000000D
context block: P=0xB0013D81 PS=0xD ... STATUS=0x20000020
pending trap taken at activation: ST1 was 0x20000020, P 0xB0013D81 -> handler 0xB001D289
```

SINTRAN restarted that one with status bit 29 (PRT) set, and its trap handler ran - the case the ND
linker also depends on (nd100x 70f4854, NDInsight `ND-LINKER-PRACTICAL-GUIDE.md` section 8).

The difference between the two programs, from the domain information table SINTRAN wrote at their
start (OTE at table offset 226B = 96H, nd100x `mfbus_load_domain_state_at_start`):

| Program | OTE in the table at start | Bit 29 (PRT) |
|---|---|---|
| install-time program, PS 0DH | 0000001F FC015800H | on |
| LINK-LOAD-ADA | 00000000 00000000H | off |

## 5. LINK-LOAD-ADA turns PRT on itself

In the nd500x shell (private root, user ADA-COMMON, `LINK-LOAD-ADA` then `SET-DOMAIN "TEST"`), with
gdb stopped in `nd500_instr_Ote1Set` (the `OTE1:=` instruction, 0FDBBH):

```
OTE1SET at P=0x080221EC old OTE1=0x00000000 new value=0xDC011800 TEMM1=0xFFFFFA00
OTE2SET at P=0x080221EF
OTE1SET at P=0x080221EC old OTE1=0xDC011800 new value=0xFC011800 TEMM1=0xFFFFFA00
OTE2SET at P=0x080221EF
```

The second load sets bit 29. TEMM1 FFFFFA00H allows it (TEMM1 is what SINTRAN wrote into the table on
lane 2 too: 15C0AEH = FFFFFA00H). The bytes FD BB stand at PSEG offset 221ECH of ADA-LILO-A00, the
same program on lane 2, so the lane-2 run sets OTE1 the same way before its fault (inference from the
same code; the lane-2 CPU's live OTE1 was not logged).

On nd100x the trap enables a program loads are kept in the CPU and carried in a host-side snapshot per
process (`mfbus_bridge.c` around line 2450, ported from RetroCore
`Nd500CpuProcessBridge.SwapPendingCallState`). Nothing writes them into the domain information table,
so the table SINTRAN reads still holds the zero it wrote at the start.

What the manual says (ND-05.009.4 EN, section 4.2.3.3 and chapter 6):

- the domain information table holds "Own trap enable" at 226B, category O/M: "set by operating system
  and read by hardware" and "set by hardware at domain call";
- "Each domain has its own copy of these registers" (6.3);
- "The OTE register is reloaded from the domain information table on return from the trap handler"
  (chapter 6, line 1972 of the NDInsight text);
- `OTE1:=`, `SETE`, `CLTE`: the operand is checked against TEMM "found in the domain description table".

So the table is the home of a domain's OTE. Not stated anywhere found: whether `OTE1:=` writes the
table at once, or the CPU writes the live OTE back when the process stops (a page fault, a monitor
call). Either would let the swapper see bit 29; which one the real ND-5000 does decides how to fix it.

**Inference, marked as such:** the swapper decides between "restart with PRT" and "end with error 18"
from bit 29 of OTE in the domain information table. Evidence: the two cases of section 4, and the
swapper reading the table right after the ADA fault. The swapper's own code (ND-500 code) was not read.

## 6. Other checks

- The nd500x shell does not reach this path: `SET-DOMAIN "TEST"` answers `Process already exists` there
  and connects no segment; in the shell ndmonlib serves 412B itself, so a never-written page reads as
  zeros and no trap is needed. The shell result is no evidence for lane 2 here.
- RetroCore: nd100x's process bridge is a port of RetroCore's `Nd500CpuProcessBridge`, so RetroCore's
  ND-5000 octobus path has the same design (read from the nd100x comment and the class name; RetroCore
  was not run). No RetroCore change, so its tests were not run.

## 7. Open

- Owner question: how the program-set OTE reaches the domain information table on the real ND-5000
  (at `OTE1:=`, or when the process stops). Fix in nd500x (CPU) and nd100x/RetroCore (process bridge)
  after that is known.
- Which of SCRATCH-SEG-01's three files is segment 3 (the 50B type argument was not decoded).
- `COMPILE ADA-DEMO 1` stopping in listing line 1 was not looked at.

## 8. How to repeat it

`ada-install-2026-12-01.md` section 7 for the pack. Add `[runtime]` / `log = mms:info` to machine.ini;
nd100x writes the log to the session's `emulator.err`. After `SET-DOMAIN "TEST"` search that log for
`parked on trap`, `MON 412B` and `pending trap taken`. For section 5: gdb on nd500x with
`break Ote1Set.c:73` and print `value`.
