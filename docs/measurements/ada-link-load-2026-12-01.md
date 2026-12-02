# LINK-LOAD-ADA and NO SUCH PAGE on lane 2: the cause (2026-12-01)

Measured by the nd-lang session, 2026-12-01. Lane 2 = SINTRAN III VSX/500 L on nd100x 321b336 (nd500x submodule
07475cb) with its emulated ND-5000. Shell = nd500x ac3101c `--monitor`. No real ND hardware.

## Result in short

- **Update, section 13 (later the same day): the demo runs on lane 2.** nd500x 96850d2 reports a
  trap handler whose page is not in memory as an ordinary instruction-fetch page fault with that page's
  own record (BUGS.md P13, fixed). The handler page comes in, LINK-LOAD-ADA links HANOI into domain
  TEST, and `ND TEST` with 4 discs draws all 15 moves; its output is byte-equal with the nd500x shell's
  run of the same domain.
- **Update, section 12 (later the same day):** the write-back at a process stop is in nd100x 316c82d
  and RetroCore. The swapper now restarts LINK-LOAD-ADA with the trap set, but the loader still ends
  with NO SUCH PAGE: its trap handler's page is not in memory, and that page fault is reported to
  SINTRAN with the previous fault's code and segment (BUGS.md P13). The bullets below are the
  state before the fix.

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

## 9. Follow-up: when does a program-set OTE reach the table, and does the swapper read bit 29 there?

Read by the nd-lang session, 2026-12-01, from the manuals in NDInsight and from the carved ND-500 swapper
(NDInsight `SINTRAN/ND500/swapper/SWAPPER-K01.PSEG`, disassembly `swapper-k01-pseg.asm`, base
08000000H; addresses below are the disassembly's octal form, `1000043270` = 080046B8H). No lane-2 run
was made for this section: on lane 2 the table word is written by nd100x, so watching it would only show
the emulator's own behaviour (section 5 already shows it stays 0), not the real ND-5000's.

### 9.1 Does the swapper decide from bit 29 of the table copy? Partly settled: it reads and tests it.

Raw bytes checked in the PSEG file (file offset = address - 08000000H):

| Address | Bytes (octal) | Instruction | What it does |
|---|---|---|---|
| `1000011105` | `270 317 ...` | `ents` | routine, two arguments (`b.24`, `b.30`) |
| `1000011113`-`11124` | | `b.30 / 10B -> b.40` | which page of the table segment holds domain `b.30` |
| `1000011135` | | `call 1000001422` | gets that page's physical page number (0 = not resident) |
| `1000011154`-`11170` | | `page*4000B + (b.30 & 7)*400B` | physical address of the domain's 256-byte table (8 per 2048-byte page) |
| `1000011172` | `377 030` | `dmof` | paging off |
| `1000011174` | `014 365 226` | `w1 := r2.(226)` | **reads the word at table offset 226B = Own trap enable** |
| `1000011177` | `377 026` | `dmon` | paging on; the word is returned in `b.34` |

The disassembler prints the displacement as `-152B` (it sign-extends the byte 226B); the manual says
"Short, byte and halfword displacements are always treated as unsigned values" (ND-05.009.4 EN page 97),
so the offset is +226B. The twin routine `1000010726` has the same shape and reads the byte at offset
272B (`004 365 272`), "Mother domain" in the same table (page 47) - two table fields at their manual
offsets, so the base really is the domain information table.

The caller (`1000043232`-`1000043302`): calls `1000011105` with `b.44` = halfword at offset 110B and
`b.50` = byte at offset 134B of the process entry in `b.124` (what those two fields are is inferred from
the use, not from a symbol), then

```
1000043261  w move  r.34,b.54        result (OTE1 from the table)
1000043264  w stz   b.2014
1000043270  w2 getbi b.54,$35        bit 35B = 29 (PRT)
1000043274  if = go $6
1000043276  w set1  b.2014
1000043302  w move  b.2014,b.140     b.140 = PRT enabled in the TABLE copy
```

then `b.60` = mother-domain byte non-zero (`1000010726`), `b.74` = bit 6 of offset 44B of `b.24`.
At `1000043463`: if `b.140` = 0 the code goes to `1000043530`; if `b.140` = 1 and (`b.60` or `b.74`)
it returns with K set (`1000043522`: `w1 := b.14; retk`); if `b.140` = 1 and neither, it compares the
halfword at offset 14B of `b.24` with 23B..26B and goes to `1000043530` inside that range, otherwise
returns with K set. The path from `1000043530` keeps a retry counter (offset 334B, limit 12B) and later
sets bit 29 (`putbi @b.2014+,$35` with w3 = 1, at `1000043664` and `1000044027`) in the word at the
start of the process entry.

So it is byte-verified that **the swapper reads OTE1 from the domain information table in memory (not
from the CPU) and branches on its bit 29**. Not decoded yet: which of the two exits ends in "restart
with PRT" and which in error 18, and what the 23B..26B halfword is. Error 18 itself: the MON 377B that
section 3 measured (resume 08008255H) is the call at `1000101077` (4 arguments, next instruction
`1000101125` = 08008255H); its error word is the cell `1000440260` (DSEG 240B0H), stored by the
routine entered at `1000100645` (from w1) and at `1000101247`, `1000103400`. The swapper holds no
constant 22B load, so where the 18 comes from was not found.

### 9.2 When does a program-set OTE reach the table on the real machine? Not settled.

What the manuals say:

- ND-5000 Microprogram Guide ND-05.022.1, page 15, table 1: OTE1+OTE2 and MTE1+MTE2 sit in the CPU
  ("Different gate array"); "The trap handler (THA), the child trap enable (CTE1 and CTE2) and the trap
  enable modification mask (TEMM1 and TEMM2) registers will reside only in the Domain Information
  Table." So on the ND-5000 the live OTE is a CPU register, not the table word.
- ND-05.009.4 page 47: OTE at 226B has category O/M, "set by operating system and read by hardware"
  and "set by hardware at domain call". There is no category for "written by hardware at OTE1:=, at a
  trap or at a process stop".
- Page 239 (RETT): "The OTE register is loaded from the domain information table." Page 68, chapter 6:
  OTE is cleared at trap entry and "reloaded from the domain information table on return".
- ND-500 Micro Program Guide ND-05.012.01, section 13: the ND-100 can read the live CPU registers
  (function 20B "Register read") and ask for a programmed trap (function 42B). Neither says that OTE is
  copied to the table.

No manual found says when, or whether, the CPU writes the live OTE back to 226B. Three readings fit the
text: (a) `OTE1:=` writes the table at once; (b) the microprogram writes it when the process stops or
is switched out; (c) it never writes it, and a program that wants the swapper to see PRT must also
store into its own table word. 9.1 shows the swapper only looks at the table, so for LINK-LOAD-ADA's
`OTE1:=` to work on the real machine, (a) or (b) must hold, or ADA's library writes the table itself
(not checked: whether ADA-LILO-A00 stores to its domain table). This is inference; the evidence does not
pick one.

### 9.3 What is still missing

- The exit of `1000043530` and of the `retk` at `1000043522`, followed to the restart (function 25B /
  status bit 29) and to the error report, to finish 9.1.
- For 9.2: a manual or carve that shows the microprogram's process-stop register save (ND-500 classic
  microcode is not a source here, see the owner's rule); or a check whether ADA-LILO-A00 writes offset
  226B of its own table next to its `OTE1:=` at PSEG 221ECH.

## 10. Second follow-up: the exits of the bit-29 branch, ADA's own code, the manuals on process stop

Read by the nd-lang session, 2026-12-01, static only (same swapper files as section 9; ADA-LILO-COPY:PSEG taken off
floppy 10745A00-XX-02D with `ndtool -x` and disassembled with `nd500-dis`; the floppy file is the same
as ADA-COMMON's ADA-LILO-A00:PSEG by MD5, `ada-install-2026-12-01.md`). No lane-2 run: there is no
ADA pack left on this machine, and building one is the whole floppy install of `ada-install` section 7.

### 10.1 The bit-29 branch inside the swapper's page-fault routine

The code of section 9.1 is part of one long routine, `1000042045` (`ents $2104`, ends before the next
`ents` at `1000046113`). Its only caller is the swapper's message dispatcher at `1000101621`. The
caller's pattern, repeated for every handler there:

```
1000101621  call 1000042045
1000101627  if -k go $10          K clear: go on
1000101631  call 1000101241       K set: the error exit
1000101241  entd ; l=: b.40 ; w1 =: b.14
1000101247  w1 =: $1000440260     the error word
1000101255  clrk ; jumpg b.40
```

and `1000440260` is the error word of the MON 377B at `1000101077` that section 3 measured with 12H.
So **any return of `1000042045` with K set and w1 = 22B gives exactly the measured MON 377B with 18.**
[V for the bytes; that the ADA fault took this caller is inference: it is the only caller of this
routine and the resume address matches.]

The returns of `1000042045` (byte order, all decoded):

| Address | Return | w1 |
|---|---|---|
| `1000042275` | `retk` (error) | constant 2067B |
| `1000043522` | `retk` (error) | `b.14` |
| `1000043553` | `retk` (error) | `b.14`, after more than 12B tries at the same address (count at offset 334B of the process entry) |
| `1000044201` | `ret` (no error) | the end of the path from `1000043530` |

`b.14` is the routine's error cell. It is written by the local helpers `1000042752`, `1000042503` and
`1000044424` (each `w1 =: b.14`) whenever a called routine returns with K set, and at `1000043143` from
a halfword table at DSEG 23FB4H. Helper `1000044424` returns to the caller only for codes 1055B and
4001B; for every other code it jumps (`1000044456: go -1311B`) to `1000043145`, which is the start of
the bit-29 decision. So the bit-29 test is the routine's handling of a **failed** page-in.

The path from `1000043530` (taken when the table copy's bit 29 is 0, section 9.1): retry count, then
at `1000043654`-`1000043674` it sets a bit with `putbi` in the word at the start of the process entry
and stores `b.14` into offset 324B of the process entry, then returns with K clear. The ND-100 side has
`GERRC`, "GET ERROR CODE. USED AFTER A PROGRAMMED TRAP" (`MP-P2-N500.NPL:1934`), which reads and clears
an error word of the process's register block. Saving the error code in the process and returning
without error is the shape of "restart the program with a programmed trap"; but **this contradicts
the measurement**: on this reading the program with bit 29 OFF in the table (LINK-LOAD-ADA) would be
restarted, and the one with bit 29 ON would get the error. Either the condition is the other way round
(the `putbi` index operand `@b.2014+` and the `getbi` `@b.2020+` forms are not decoded with certainty:
the register used for `+` is not known), or the measured fault did not reach `1000043145` at all.

Error 22B itself: `w1 := $22 ; retk` stands at `1000014176` and `1000014717` (routine `1000012543`)
and `1000022505` (routine `1000020763`). A call-graph walk over the whole disassembly (each `call`
assigned to the `ents` before it) finds both reachable from the fault routine by one chain:
`1000042045` -> `1000033100` (call at `1000046031`) -> `1000022751` -> `1000020763` -> `1000012543`.
That call sits after `1000044424` in the routine's late part (`1000045774`-`1000046041`, after a
`call 1000001422` that returned zero: "page not resident"). So the 22B is a "page not found" from the
page-in chain. Whether its K return then goes through `1000044424` to the bit-29 decision (and which
way that decision goes) is the part a static read did not settle.

Also open: the bit-29 code reads the table (`1000011105`) only when the word `1000436554` (DSEG 3DD6CH,
0 in the file, only ever tested in the swapper, so set from outside) is non-zero; when it is zero it
tests a word reached from the process entry instead (`1000043364`-`1000043416`). Which one runs on
lane 2 was not measured.

### 10.2 ADA-LILO does not write its own domain information table

ADA-LILO-COPY:PSEG, routine at PSEG 21E3EH (`ents $0BC`, called with 9 arguments from 22224H):

```
00021E44  ote1=: b.0x3C          read the live OTE
00021E47  ote2=: b.0x40
00021E4A  tha=:  $0x801EAC0
...                               compute the new bits in b.0x3C / b.0x40
000221E4  st1=: r2 ; w2 and b.0x44 ; st1:= r2
000221EC  ote1:= b.0x3C          (FD BB 4F)
000221EF  ote2:= b.0x40          (FD BC 50)
000221F2  ret
```

The routine's one call (22F12H) is ADA's exception-table bookkeeping: no monitor call, no store
outside its own data. In the whole PSEG there are only three OTE instructions (`OTE1:=` at C4C2H and
221ECH, `OTE1=:` at 21E44H) and no operand with displacement 96H (226B) other than two jump offsets.
A user domain has no capability for the domain information table anyway (the swapper reads it with
paging off). So **ADA does not write the word itself**: reading (c) of 9.2 would leave ADA unable ever
to get a programmed trap, on any machine.

### 10.3 What the manuals say about a process stop

Searched every NDInsight manual that names the OTE register (ND-05.009.4, ND-05.012.01, ND-05.017.01,
ND-05.022.1, ND-80.001.2, ND-60.128.5, ND-60.136.04A, ND-860289-2, ND-20034-1):

- ND-05.022.1 page 15 (table 1) lists OTE among the "Registers for each domain", kept in the CPU's
  gate arrays; page 32: SC1 and SC2 "will be included in the context block, where key values to survive
  a process change may be held". That is the only sentence about what survives a process change.
- ND-05.012.01 section 13: the ND-100 messages "Register read" (20B) and "Register write" (21B) reach
  the live registers; nothing about the table.
- ND-80.001.2 (page 140), ND-05.017.01 (the THA and OTE text in its trap chapter), ND-860289-2 (the
  :DOM header, OTE1 at 0360B = the start value): register lists and start values only.

None says what the CPU writes back when a process stops.

### 10.4 Which reading the evidence supports

- (c), "never written back, the program writes the table": **ruled out for ADA** (10.2). (This assumes
  ADA's programmed traps worked on the real ND-500/5000; ADA was a shipped product, but that is not a
  measurement.)
- "ADA writes the word itself": **no** (10.2).
- (a) at `OTE1:=` or (b) at process stop: **both remain**; no manual or carve tells them apart. The
  swapper reads the table (9.1), the CPU keeps OTE per domain in gate arrays and reloads it from the
  table at RETT (9.2), so one of the two must happen on the real machine for LINK-LOAD-ADA to work.
- The swapper's use of bit 29 is byte-verified as a read and a branch, but which way the branch goes is
  **not settled** (10.1 reads it the opposite way to the measurement). Settling it needs an instruction
  trace of the swapper on lane 2 (the ND-500 instructions of the swapper, not microcode) through one
  fault of each kind: the install-time program of section 4 and LINK-LOAD-ADA.

## 11. Third follow-up: the swapper's instructions traced through both faults

Measured by the nd-lang session, 2026-12-01, on lane 2: nd100x 554819f (nd500x submodule 07475cb, Debug build),
unchanged. No emulator code was changed for this; the trace is nd500x's own instruction trace (one
line per ND-500 instruction with I1-I4, flags, B, L, R before it runs), switched on and off from gdb.

### 11.1 The ADA pack is kept

The pack of `ada-install-2026-12-01.md` section 3 was built once more and is kept in WSL, outside any
repository, in `~/lane2-packs/ada-a00/`:

| File | What it is |
|---|---|
| `ADA-A00.IMG` | the SMD pack: ND5000.IMG + reentrant ND-500-MONITOR (J04) + LINKAGE-LOADER H02 + users ADA-COMMON (5000 pages) and ADA-TEST (2000 pages) + ND-Ada A00 installed from the floppies, `(SYSTEM)X-COM-1:MODE` deleted, standard domains `ADA` = `(ADA-COMMON)ADA-COMPILER-A00` and `LINK-LOAD-ADA` = `(ADA-COMMON)LINK-LOAD-ADA`. MD5 81ececcd9036c2c7ca7c36801ba80aac. Nothing run as ADA-TEST yet. |
| `F01D.IMG`, `F02D.IMG` | the two ND-Ada floppies (10745A00-XX-01D, -02D), unpacked |
| `install-transcript.txt` | the console of the install run |
| `nd100x-under-gdb.sh`, `trace-faults.gdb` | the trace setup of 11.2 |

How to use it: **never boot the kept file itself.** Copy `ADA-A00.IMG` to a session folder as
`ND5000.IMG`, write the machine with `lane2_machine_ini` (tools/image/lane2-lib.sh), add
`[runtime]` / `log = mms:info` if the nd100x log is wanted, and boot with `lane2_boot_login` and `U=ADA-TEST`
(or `U=SYSTEM`). `ND LINK-LOAD-ADA`, then `SET-DOMAIN "TEST"` gives the NO SUCH PAGE of section 1 at once;
no compile is needed first.

### 11.2 How the trace was taken

`ND100X=~/lane2-packs/ada-a00/nd100x-under-gdb.sh` for tools/image/nd-session.sh: nd100x runs under
`gdb -batch`, gdb's own output goes to a log file. Two breakpoints (`trace-faults.gdb`; the line
number is for nd100x 554819f):

- `mfbus_bridge.c:1466` (a page fault parked and reported to SINTRAN), only when the fault code is D
  ("0 in PST entry"): `nd500_dbg_set_trace_file_ex(file, 1)` switches the trace on;
- `mfbus_switch_to_process` with a process other than 0 (the swapper) wanted: the trace is closed.

So every code-D fault is traced from the report until SINTRAN puts a user process back on the CPU. The
gdb files write into `/tmp/ndl-ada-trace/`, which must exist first. The emulator under gdb is the child
of gdb; stop it by its PID (`ps --ppid` of the gdb PID that nd-session.sh records).

Run 1 was the install itself (35 code-D faults traced); run 2 a copy of the finished pack, as ADA-TEST,
`ND LINK-LOAD-ADA`, `SET-DOMAIN "TEST"` (same screens as section 1, NO SUCH PAGE).

### 11.3 The two faults, decoded in order

Addresses: the trace prints hex P; the swapper listing is octal (`1000043145` = 08004665H).

Both faults go the same way up to the bit-29 test. The page-in returns K set with **w1 = 22B (12H)**.
The helper `1000044424` (08004914H) compares it with 1055B and 4001B, neither matches, and it jumps
to `1000043145`. So both faults reach the bit-29 decision with error 22B in `b.14`.

| Step | Install-time program (P=B0013D81, address 10000000H, psn 16) | LINK-LOAD-ADA (P=08018F5C, address 18000000H, psn 14) |
|---|---|---|
| `1000043145` `w test $1000436554` | flags after: Z clear, so **the word is non-zero** | Z clear, **non-zero** |
| `1000043153` `if = go $211` | not taken: the table path runs | not taken |
| `1000011105` reads offset 226B; I2 (table base) | 0015C000H | 0015C000H |
| `1000043261` `w move r.34,b.54`: OTE1 from the table | **FC015800H** | **00000000H** |
| `1000043270` `w2 getbi b.54,$35` | I2 = 1: bit 29 on | I2 = 0: bit 29 off |
| `b.140` | 1 | 0 |
| `1000043463` `w test b.140` / `1000043465` `if = go $35` | not taken | **taken, to `1000043522`** |
| `b.60` (mother domain), `b.74` (bit 6 of offset 44B) | 0, 0 | - |
| halfword at offset 14B of `b.24`, compared with 23B..26B | 25B: inside the range, `if <= go $10` to `1000043530` | - |
| `1000043530`.. | first try at this address: the address goes to offset 340B, the count at 334B is set to 1; `$1000507554` is 0 | - |
| `1000043664` `w3 putbi @b.2014+(r2),$35` | w3 = 1, r2 = 20B, base 20000A00H: **bit 29 set in the word at 20000A40H**, offset 100B of the process entry | - |
| `1000043674` | error 22B stored at offset 324B of the process entry | - |
| exit | `1000044201` `ret`, K clear | **`1000043522` `w1 := b.14 ; retk`, K set, w1 = 22B** |
| after | `if -k go`, then the swapper's normal MON 377B; the program is restarted and its handler runs (section 4) | the error exit `1000101241` stores 22B in `1000440260`; MON 377B with 12H = error 18, NO SUCH PAGE (section 3) |

**Section 10.1 read the branch the wrong way round.** The `if = go $35` at `1000043465` goes to
`1000043522` (43465B + 35B), the `retk`, not to `1000043530`. With the trace there is no contradiction
left:

- bit 29 of OTE in the domain information table **off** -> the fault routine returns the page-in error
  (22B) -> MON 377B error 18 -> NO SUCH PAGE;
- bit 29 **on** (and here the halfword at offset 14B in 23B..26B) -> the swapper sets bit 29 (PRT) in
  the word at offset 100B of the process entry, saves the error code at 324B (what GERRC/GERRCOD reads)
  and the program is restarted into its trap handler.

The index register the static reading could not pin down is r2 = 20B (`w2 := $20` at `1000043650`):
`@b.2014+` with index 20B words = byte offset 100B of the process entry.

### 11.4 What this decides

- **Settled:** the swapper decides "programmed trap" against "error 18" from bit 29 of OTE1 **in the
  domain information table** (offset 226B), read after the process has stopped on the fault. The word
  `1000436554` is non-zero on lane 2, so that table path is the one that runs. A program that set PRT
  with `OTE1:=` gets its trap only if that value is in the table by the time the swapper reads it. On
  nd100x it is not (OTE1 = 0 for LINK-LOAD-ADA), so the NO SUCH PAGE is the emulator's fault.
- **Not settled: (a) or (b).** Both put the bit in the table before the swapper's read, so this trace
  cannot tell them apart. What would tell them apart, and was not found: something that reads offset
  226B while the program is still running, or a RETT after a trap taken between `OTE1:=` and the next
  stop. Under (a) that RETT reloads the new OTE; under (b) it reloads the old table value, unless trap
  entry also writes the table. No manual says which (section 10.3). ND-05.022.1 says the ND-5000 keeps
  OTE in a gate array, which suits (b) slightly better, but that is an inference, not evidence.

### 11.5 The fix, described for the owner to approve (nothing changed)

The fix has to put the program's OTE1/OTE2 into its domain information table (offset 226B = OTE1, measured above;
OTE2 at the place `mfbus_load_domain_state_at_start` already reads it from, not checked here) before SINTRAN looks at it.

- **(b), write back at a process stop.** In nd100x `mfbus_bridge.c`, where a process stops and is
  reported to SINTRAN (the trap park around line 1466, the monitor-call park, and the context save in
  `mfbus_save_context` / `mfbus_save_process_state`): write `cpu.OTE1` and `cpu.OTE2` to the current
  domain's table, at the same physical address `mfbus_load_domain_state_at_start` computes. Only the
  process bridge changes; nd500x's CPU stays as it is. RetroCore: the same in
  `Nd500CpuProcessBridge` (the save side of `SwapPendingCallState`), then its ND-500/ND-5000 tests
  before and after.
- **(a), write through at `OTE1:=` / `OTE2:=` (and `SETE`/`CLTE`, which change OTE too).** In nd500x
  `Ote1Set.c` (and the OTE2, SETE, CLTE instructions): after the TEMM check, also store the word at
  table base + 226B (and the OTE2 word), the table the CPU already uses for TEMM. This changes the CPU in
  both nd500x and RetroCore's ND-500 CPU; the bridges need nothing.

The difference shows only in the RETT case of 11.4. Since no manual decides it, this is the owner's
question; the rule "ND-500 CPU fixes from the manuals only" means (a) is not backed by a manual sentence
either.

## 12. The fix of 11.5 (b), and what it shows next

Done by the nd-lang session, 2026-12-01, on the owner's decision of the same day: write-back at a process stop,
11.5 (b). The CPU's instructions are not changed.

### 12.1 What was changed

- **nd100x 316c82d** (`src/machine/mfbus_bridge.c`, `mfbus_store_own_trap_enables`, called from
  `mfbus_save_context`): at every stop - the fault park, the monitor-call park, the answer-copy park,
  the kick and the context switch all go through `mfbus_save_context` - OTE1 is written to
  DITBASE + CED*256 + 226B and OTE2 to + 232B, the two words `mfbus_load_domain_state_at_start`
  reads. Source: ND-05.009.4 page 47, Table 6 ("Own trap enable 226B, 4 bytes"); OTE is 64 bits, OTE1
  the low half (page 25); the table lists 4 bytes and the next row is 236B, so OTE2 at 232B is taken
  from the gap and from the load side, not from a manual sentence. Inside a trap handler the value
  written is the one from before the trap (nd500x `trap_saved_OTE1/2`), because trap entry clears OTE
  and RETT reloads it from the table (pages 51 and 68). The moment of the write is an inference, said
  so in the comment. A line `OTE to the domain information table ... old -> new` goes to the `mms`
  log when the table changes. `test_mfbus_bridge`: 3 new checks, all 3 fail without the call;
  ctest 109 of 109 passed; GitHub CI run 46713448354 passed.
- **RetroCore** (commit only): `CpuND500.StoreOwnTrapEnablesInDIT`, called from
  `Nd500CpuProcessBridge.SaveLoadedProcessContextOnStop` and from the save half of
  `SwitchToProcessIfNeeded` (before the load re-declares the table base). Same rule for a trap
  handler (`ProcessControlBlock.SavedOTE1/2`). Two new tests in
  `Emulated.Tests.ND500/TestND500_OwnTrapEnablesGoBackToTheDit.cs`.
- **nd500x: nothing.** Its own code has no process switch: the context save and restore of a
  SINTRAN process live in nd100x's `mfbus_bridge.c`; nd500x's `ndbus_nd5000.c` names CNTXTSAVE only
  in the comment of kick 6, which it does not model. In the shell (`--monitor`) there is no swapper
  to read the table.

### 12.2 Lane 2 with the fix

nd100x 316c82d (Debug), a copy of `~/lane2-packs/ada-a00/ADA-A00.IMG` (the kept file was not
booted), user ADA-TEST, `mms` log at `info`. `ND LINK-LOAD-ADA`, `SET-DOMAIN "TEST"`:

```
OTE to the domain information table 0x15C080 (PS=10 CED=0): 0x0000000000000000 -> 0x0000001FFC011800
trap 46B raised at P=0x08018F5C addr=0x18000000 (no local handler; THA=0x08061228)
parked on trap 46B at P=0x8018F5C fault=0x18000000 psn=14 mms=0x8000000D
context block: P=0x8018F5C PS=0xA CED=0x0 CAD=0x0 SRF13=0x4C48000A STATUS=0x20000000
trap 46B raised at P=0x08018F5C addr=0x08022E22 (no local handler; THA=0x08061228)
parked on trap 46B at P=0x8018F5C fault=0x8022E22 psn=14 mms=0x8000000D
```

The first fault now goes the other way: the table holds bit 29, and SINTRAN restarts the loader with
PRT set in its status (`STATUS=0x20000000`, the bit the swapper sets at offset 100B of the process
entry, 11.3). **The console still ends with NO SUCH PAGE**, after the same restart and fault 11 times
at `0x08022E22`. So the Hanoi demo was not reached; nothing after `SET-DOMAIN "TEST"` could be run.

### 12.3 Why it still ends: the handler's page, reported with the old fault's code

Run 3, the same, nd100x under gdb (a gdb script like the one of 11.2, deleted afterwards): the nd500x
instruction trace was switched on when SINTRAN switched back to the loader after the fault at
`18000000H`, and off at the next fault. **The trace holds no instruction at all**: the second fault
comes before the first instruction runs. gdb at each park: `OTE1=fc011800 ST1=20000000 inH=0`.

Read from nd500x `cpu.c` (not traced): at activation nd100x calls `check_pending_traps`, which finds
PRT pending and enabled and calls `invoke_trap_handler`. That reads the handler address from
THA + 29*4 and, before jumping there, looks up the handler's page with a non-faulting peek. The page
is not in memory, so it reports a page fault on the handler address (`nd500_stop_on_trap(cpu,
TRAP_PGF, trappingP, handlerAddr)`); `08022E22H` is therefore the loader's PRT handler.

That report goes out without a walk: `trap_saved_info` and `trap_saved_psn`, which the park reads to
build the MMS status word and the segment, are only set by `raise_trap`, and here they still hold the
previous fault's values: code D ("0 in PST entry") and physical segment 14, the data segment 3 of the
first fault. `08022E22H` is in program segment 1; earlier program-page faults (addresses 080xxxxxH) in the same
log are reported with psn 11 and status `8000004FH`. With the old code and segment the handler page
does not come in: the same fault comes back, and after 11 SINTRAN ends the loader with error 18.

The install-time program of section 4 did not meet this because its handler page was in memory.

This is a second, separate emulator fault, in nd500x's trap dispatch (and the same shape may be in
RetroCore's; not checked). It is not fixed here: fixing it changes the CPU's trap path, which the owner's
decision for this task excluded. **nd-lang BUGS.md P13.**

### 12.4 Regressions on lane 2 and lane 1

- Lane 1, `tools/oracle/planc500-oracle.sh tests/oracle/be/AD01.PLNC` (nd500x 3bb682b): compile, link
  and run ok; the output is byte-equal with `tests/oracle/be/AD01.out`.
- Lane 2, `tools/image/lane2-probes.sh` on be/AD01 with that lane-1 result (PLANC-500 G and LINKER-B01
  under SINTRAN III on nd100x 316c82d; the linker's own programmed-trap case of nd100x 70f4854 is on
  this path): `diag=same NRF=same out=same`, link ok, run ok. The :DOM differs from lane 1 only in its
  first two bytes (`00 02` on lane 1, `0C 5E` on lane 2), inside the link-lock word, which is new for
  every link; `dom-diff-kind.py` still expects 0 there on lane 1 and so says `other 1 first=1`.
- RetroCore: see the commit; the counts before and after are in 12.5.

### 12.5 RetroCore tests, before and after (RetroCore 48aac917e, commit only)

| Test project | Before | After |
|---|---|---|
| `Emulated.Tests.ND500` | 2538 passed, 0 failed, 15 skipped | 2540 passed (the 2 new), 0 failed, 15 skipped |
| `HackerCorpLabs.Emulation.CPU.ND5000.Tests` | 2211 passed, 1 failed, 3 skipped | the same |
| `HackerCorpLabs.Emulation.CPU.ND500.Common.Tests` | 12 passed | 12 passed |
| `Emulated.Tests`, filter ND500/Nd500/ND5000/Nd5000 | 28 passed | 28 passed |

The one failure, both times, is `Sweep_EveryGoldenVector_MatchesTheFunctionalCpu` (the microword
ND-5000 against the functional CPU over the golden vector files): 50 files, 1552 diverging and 146
unsupported vectors before and after. The two new tests were not run against the old code (they call
the new method, so without it they do not build).

## 13. The fix of P13: the handler page is an ordinary page fault, and the demo runs

Done by the nd-lang session, 2026-12-01, on the owner's approval of the same day.

### 13.1 The manual rule

ND-05.009.4 (NDInsight `Reference-Manuals/ND-05.009.4 EN ND-500 Reference Manual.md`):

- p.75, 6.5.3.3: PGF "may be caused by all instructions, and is a signal to the I/O processor that
  another page has to be swapped in"; "Page fault is also caused if a memory management table lookup
  gives zero as result". The handler start address is a program address and goes through that lookup.
- p.76, 6.5.4: IR "is used by the paging system microprogram to indicate if there was a page fault on
  an instruction or on a data reference". The handler fetch is an instruction reference.
- p.65: "Fatal trap conditions are always reported directly to the I/O processor." PGF is fatal (p.75).
- p.68: "Before the trap handler is entered, the status bit causing the trap is cleared." p.51: OTE "is
  cleared by hardware at the ENTT instruction and restored when a RETT is executed". A handler that is
  never reached changes neither, and nothing is saved for RETT.
- p.76, PRT: "If the process is not in the active state, as soon as it becomes active the trap will
  occur." With the bit still set, the trap is taken again when the process restarts after the page-in.
- p.67: the saved P equals trapping P for a trap handled before the instruction and is the next
  instruction for one handled after it: the P the process restarts at, so the fault is charged to it.

ND-05.022.1 (ND-5000 Microprogram Guide) names trap handling as one of the three parts of the
microprogram (p.11) but has no text on a page fault during trap entry. No microcode was used.

### 13.2 The fix

- **nd500x 96850d2** (`src/cpu/cpu.c`, `invoke_trap_handler`): the handler's first instruction is
  fetched with `nd500_mmu_translate(cpu, handlerAddr, 0, 1)`, the walk every instruction fetch uses,
  instead of the non-faulting peek and `nd500_stop_on_trap`. An absent page then goes through
  `trap_page_fault` and `raise_trap`, which write the fault record from what this walk latched. For the
  walk only: `cur_instr_pc` is the restart P (from the activation path it otherwise names the
  instruction that ran before the park), `instr_aborted` is 0 (otherwise a stale abort makes
  `mmu_raise_page_fault` record without raising), `trap_dispatch_pending` is 1 (the fault is reported,
  not dispatched to a local handler from inside this dispatch). The three are put back after the walk.
  `test_fault_record` case 7: 6 checks fail on 3bb682b (the address, the segment and the code, with and
  without an ND-100), all 19 pass; ctest 65 of 65. GitHub CI 46724267574 and 46724267351 passed.
- **nd100x 70aa9c5**: external/nd500x to 96850d2; ctest 109 of 109. CI: see 13.5.
- **RetroCore 148277e18** (commit only, see 13.5): its handler fetch already went through the walk, so the record
  was right, but it read the aborted fetch's 0 as "No ENTT" and cleared the trap bit: PRT was lost.
  Same rule there: on a faulted fetch it returns with the bit and OTE kept, the fault charged to the
  resume P, and no local dispatch during the fetch.

### 13.3 Lane 2 with the fix

nd100x 70aa9c5 (Debug), a copy of `~/lane2-packs/ada-a00/ADA-A00.IMG` (the kept file was only read),
`ADA-DEMO-A00:ADA` put into ADA-TEST, `mms` log at `info`. As ADA-TEST: `CREATE-FILE TEST:ALIB,,`,
`ND ADA`, `LIBRARY`, `CREATE-LIBRARY-PARTITION TEST`, `EXIT`, `OPEN-LIBRARY-PARTITION TEST`,
`COMPILE ADA-DEMO 0` (NO DIAGNOSTICS, 13.24 s), `EXIT`; `ND LINK-LOAD-ADA`, `SET-DOMAIN "TEST"`,
`OPEN-SEGMENT "TEST",,`, `ADA-PROGRAM-LOAD HANOI TEST` (every unit loaded, run-time system last),
`EXIT`; `ND TEST`, `4`.

The fault records around the restart, in order (nd100x log):

```
context block: P=0x8018F5C PS=0xE CED=0x0 CAD=0x0 SRF13=0x4C48000E STATUS=0x20000000
CONTEXT SWITCH X5CPU=0 -> 1 (P=0x8018F5C PS=0xE CED=0x0 B=0x8010228 R=0x8017859)
trap 46B raised at P=0x08018F5C addr=0x08022E22 (no local handler; THA=0x08061228)
parked on trap 46B at P=0x8018F5C fault=0x8022E22 psn=15 mms=0x8000004F - reported to SINTRAN
...
pending trap taken at activation: ST1 was 0x20000000, P 0x08018F5C -> handler 0x08022E22
```

The handler fault now carries its own record: an instruction fetch (`4F` = MMINST + "0 in last level
index entry"), physical segment 15, not code D and segment 14. SINTRAN brings the page in, and at the
next activation the PRT handler is entered. In the whole run, psn 15 with `8000004FH` is parked 52
times (this fault among them), the same record as any other instruction page on that segment. **The demo runs to the end:** `How many discs (1-10) ?`, 4, all 15
moves, `@`.

Shell: nd500x 96850d2 `--monitor`, a private root in `/tmp` with ADA-COMMON and ADA-TEST taken off that
lane-2 pack after the run (so the same linked domain TEST), `user = ADA-TEST`, USERS.JSON with ADA-COMMON
slot 11B and ADA-TEST slot 12B as on the pack, SYSTEM a copy of `~/ND500USERS/SYSTEM` with
TEST-REAL:DOM moved out (the shell took `TEST` as its abbreviation). `TEST`, `4`: the same 15 moves,
3,064,710 instructions (the count of the earlier shell run). With NUL, BEL, CR and ESC-[ sequences
removed from both (the cleaning nd-session.sh applies to the lane-2 console), the 769 bytes from
after the `4` to the end are byte-equal. Not compared: the compile and the link in the shell (the
earlier shell run of moncall-237b-214b section 3 did those).

### 13.4 Regressions

- Lane 1, `tools/oracle/planc500-oracle.sh tests/oracle/be/AD01.PLNC` (nd500x 96850d2): compile, link
  and run ok (1376 instructions); output byte-equal with `tests/oracle/be/AD01.out`.
- Lane 2, `tools/image/lane2-probes.sh` on be/AD01 with that lane-1 result (nd100x 70aa9c5):
  `diag=same NRF=same out=same`, link ok, run ok. The :DOM differs only in its first two bytes (`00 01`
  on lane 1, `0A CB` on lane 2), the link-lock word, as in 12.4.

### 13.5 RetroCore tests, before and after (RetroCore 148277e18, commit only)

| Test project | Before | After |
|---|---|---|
| `Emulated.Tests.ND500` | 2540 passed, 0 failed, 15 skipped | 2541 passed (the 1 new), 0 failed, 15 skipped |
| `HackerCorpLabs.Emulation.CPU.ND5000.Tests` | 2211 passed, 1 failed, 3 skipped | the same |
| `HackerCorpLabs.Emulation.CPU.ND500.Common.Tests` | 12 passed | 12 passed |

The one failure, both times, is `Sweep_EveryGoldenVector_MatchesTheFunctionalCpu`: 50 files, 1552
diverging and 146 unsupported vectors, unchanged. The new test
`Nd500ActivationTrapTests.Start_PrtPendingWithTheHandlerPageNotInMemory_ReportsThatPageAndKeepsTheTrap`
(a real program-segment walk onto a zero PST entry) fails on the old code at "PRT is still set"
(ST1 0) and passes on the new.

CI: nd100x 70aa9c5 Build & Release 46724437209 passed after a re-run of its macOS job, which on the
first try got no runner within 15 minutes and was cancelled with no step run.

### 13.6 The kept shell root, and the demo before and after "run one program"

Run by the nd-lang session, 2026-12-01 (evening). No real ND hardware.

**Lane 2.** nd100x a977655 (Release), a copy of `~/lane2-packs/ada-a00/ADA-A00.IMG` (the kept file
only read; its MD5 is still 81ececcd9036c2c7ca7c36801ba80aac), the commands of 13.3. One answer
13.3 does not list: `CREATE-LIBRARY-PARTITION TEST` asks `PARENT-LIBRARY-PARTITION-NAME:`, answered
with an empty line. COMPILE ADA-DEMO 0: NO DIAGNOSTICS, 2587 code bytes, 552 data bytes.
ADA-PROGRAM-LOAD HANOI TEST loads every unit and the run-time system. `ND TEST`, `4`: all 15 moves, `@`.

**The kept shell root: `~/lane2-packs/ada-a00/shell-root/`.** Made once from that lane-2 pack after
the run; do not make it again.

| Path | What it is |
|---|---|
| `ADA-COMMON/`, `ADA-TEST/` | every file of the two users, `ndtool -x` off the pack after the link (ADA-TEST holds the linked domain TEST: TEST:PSEG, :DSEG, :LINK, DESCRIPTION-FILE:DESC) |
| `SYSTEM/` | a copy of `~/ND500USERS/SYSTEM` with TEST-REAL:DOM left out (the shell took `TEST` as its abbreviation) |
| `USERS.JSON` | SYSTEM slot 0, ADA-COMMON 11B, ADA-TEST 12B, as `ndtool -u` gives them on the pack |
| `nd500x.ini` | `sintran-root` this folder, `user = ADA-TEST` |

How to use it: from inside the folder,

    cd ~/lane2-packs/ada-a00/shell-root
    printf 'TEST\n4\nEXIT\n' | <nd500x> --monitor --config ~/lane2-packs/ada-a00/shell-root/nd500x.ini

With ndmonlib 097c039 the run wrote nothing into the folder. With ndmonlib b2575a0 and newer, a
run makes an empty `SCRATCH/` folder there; it can be deleted after the run. The demo's output
did not change: nd500x 914bc63 (ndmonlib 07abb2f) and 958bbc2 (nd500_run_machine_start) give the
same whole console output, byte for byte.

**Before and after.** nd500x 96850d2 (before the change) and e9933e1 (after: 855882a, the run as a
library call, and a docs commit), both Release, built out of tree. Both print the 15 moves and
`-- program exited (3064710 instructions) --`; their whole console output is byte-equal (`cmp`).
Against lane 2, with NUL, BEL, CR and ESC-[ sequences removed from both as nd-session.sh does: from
after `How many discs (1-10) ? ` up to and including the new line before the shell's
`-- program exited` (lane 2: before `@`), 772 bytes, byte-equal. Both sides echo the typed `4`.

**be/AD01.** Lane 1 (`tools/oracle/planc500-oracle.sh`, nd500x e9933e1): compile, link and run ok
(1376 instructions), output byte-equal with `tests/oracle/be/AD01.out`. Lane 2
(`tools/image/lane2-probes.sh`, nd100x 011a5c3): `diag=same NRF=same out=same`, link ok, run ok; the
:DOM differs only in its first two bytes, the link-lock word, as in 13.4.
