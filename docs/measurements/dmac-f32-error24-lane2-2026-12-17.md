# DMAC-1915E and F32-MAC-1628C: where lane 2 and sintranx part (2026-12-17)

Plan page Phase 0 (`test-system-layout-2026-12-13.md` lines 55 and 675): DMAC-1915E ends in sintranx with `ERROR 24
AT 126311; ILLEGAL INSTRUCTION` after HELP, while lane 2 waits; F32-MAC-1628C ends with ERROR 24 at 145316 in
sintranx and at 145622 on lane 2. Run and read by an AI session (MON lane 1); no real ND hardware.

## 1. DMAC-1915E: the input bytes are the same

**Probe `tools/image/nd100-probes/INPAR.MAC`** (lane 2, `lane2-nd100.sh`, `RUN_INPUT=HELP`, SYSTEM on terminal 1):
MON 3B and 4B with A 2 (DMAC-1915E's first two calls), then five MON 1B from device 1, printed in octal:

```
<HELP
000110 000305 000314 000120 000215
```

sintranx round 16 (`~/ts16-work/mon-logs/g5897-01/DMAC-1915E-*.LOG`, calls #24 to #28) gave DMAC-1915E the same five
bytes: 110B 305B 314B 120B 215B (even parity in bit 7). The 3B, 4B, 2B and 1B answers before the stop are all ones
that lane 2 gives too. So the difference is **not in a monitor-call answer**.

**DMAC-1915E itself on lane 2** (`lane2-commands.sh`, the root's `SYSTEM/DMAC-1915E.PROG` put as
`LANE2/DMAC-1915E:PROG`): `* DMAC-1915E *`, then HELP, then nothing for 60 s. ESCAPE gave `USER BREAK AT 126143B`
(the plan page's earlier run: 126155B).

**What is at those addresses.** I ran nd100-dis on the :PROG (header words 124404B to 154000B, bank 1 from byte
0x200). 126100B to 126330B is a text table (`020040` words are two blanks), not code. On lane 2 the program is
stopped by ESCAPE inside that table (126143B, 126155B), and on sintranx it fails inside it (126311B). **On both
lanes, after HELP and RETURN, the CPU is running text as instructions.** Lane 2 runs on round in it, and sintranx
reaches an instruction it calls illegal. Which jump leads into the table, and why the two then part, was NOT
VALIDATED. Both use the same nd100x CPU code, so the difference has to be in the memory or registers the program
finds (words the program does not load, the start registers). That is a GUESS, NOT VALIDATED.

## 2. F32-MAC-1628C

`BPUN-FILES/F32-MAC-1628C.BPUN`: one block at 145000B, 33000B words (the start word after the sum was not decoded
here). The disassembly:

- lane 2's address 145622B comes right after `145621 IOT 705`, an I/O instruction a user program may not run.
  So `PRIVILEGED INSTRUCTION` there is the program's own code doing I/O.
- sintranx's address 145316B is inside text (`145301`..`145320` are blanks and letters). So sintranx starts or
  jumps somewhere else and runs text.

Lane C round 11 named the start registers (or the start address LOAD-BINARY uses) as a possible cause. NOT
VALIDATED: it was not checked this round.

## What is needed

Nothing in ndmonlib can be named yet: no monitor-call answer before either stop differs. The next step is a CPU
trace of the last jumps before the stop on both lanes: on lane 2 with nd100x `--trace`/`--ring-dump` (skill
`nd100-debug`), and on sintranx with the same nd100x build. Compare where each program comes from into 126xxxB and
1453xxB, then the registers and memory words that jump used.

Not reached this round: WP-PRINT's protect violation at P=164000B, and DS-LOAD-SW-D04 `SET-PAGE-TABLE 2`.

## 3. Second round (same day): traces

**nd100x `--shell` (nd100x 70413c8, Debug build, `-t`):** DMAC-1915E from a copy of the root's SYSTEM folder and
USERS.JSON, stdin `DMAC-1915E`, `HELP`. Output: `* DMAC-1915E *`, `HELP` echoed, then three times
`% **** ERROR AT: 000001 **** ILL. CHARACTER`, then `@` (the input ended). No ERROR 24. The trace shows MON 1B gave
**110 105 114 120 015**, with no parity bit. Bytes with bit 7 set on stdin (`\305` etc.) came out the same, with bit 7
taken off. Lane 2 (probe INPAR) and sintranx gave **110 305 314 120 215**. So the nd100x shell's terminal input
differs from lane 2 (bit 7). Where bit 7 is lost (nd100x's stdin path or ndmonlib's terminal input buffer) was NOT
VALIDATED. This is a third outcome, not the sintranx one.

**The code after the read** (nd100-dis on the :PROG): after `MON 1` at 143446B the byte is stored (SBYT at 143515B),
then `AND` with the word at 143572B (= 177B), so the program takes off bit 7 itself before it compares with CR (15B)
and its other separators. So bit 7 alone does not explain the parting. What it does with the stored (unmasked) bytes
later was not read.

**Lane 2 with a breakpoint:** nd100x with `--breakpoint=0126143 --ring-dump=4000` (a wrapper set as ND100X for
`lane2-commands.sh`) stopped after HELP, at instruction 163 616 076: `--- CPU stopped: breakpoint at 126143 ---`.
No register line and no ring was printed (emulator.err and session.log hold only that line). So there is no
evidence of which level or page table reached 126143B, or how. A bare-address breakpoint also stops in any page
table. NOT VALIDATED that it was DMAC-1915E's own code. Why nd100x printed no ring here was not looked at.

**Status:** the first difference between the lanes has not been found. No change to ndmonlib or nd100x, and no
BUGS entry, because the evidence names no defect yet. Next: the same breakpoint through DAP with a condition on PIL 1
and the program's page table (skill `nd100-debug`, "SINTRAN KERNEL BREAKPOINTS"), registers at the stop, then single
steps back from the first word executed in 126000B-126400B. For F32-MAC-1628C, first decode the BPUN's start address
and compare it with the start address sintranx used (LOAD-BINARY).

## 4. F32-MAC-1628C on lane 2 with breakpoints (core lane, 2026-12-23)

Lane 2 (`lane2-commands.sh`, `LANE2_DEBUGGER`, the root's `BPUN-FILES/F32-MAC-1628C.BPUN` put as
`LANE2/F32-MAC-1628C:BPUN`, LANE2 logged in, `LOAD-BINARY F32-MAC-1628C` typed after the start-up job had ended).
Instruction breakpoints at 145000B, 145316B and 145621B with the condition PIL 1, and the CPU ring on.

- **Stop at 145000B** (page table PCR 004204B): memory at 145000B is A40C A3EC 0012 2020 ..., the same words as the
  BPUN file's block (block header at byte 921: address 145000B, 33000B words). So this is F32-MAC-1628C. The ring
  before it is `STZ 0` at 144764B..144777B: the program starts below its block and runs through zero words up to
  145000B. Registers there: **A 0, D 124B, T 1, X 24B, B 201B, L 1027B**. `STZ 0` changes no register, so these are
  the registers the program was started with (how far below 145000B it started was not read).
- **Stop at 145316B:** lane 2 reaches it through the text too (145306B `LDX 124`, 145307B `MIN ,X ,B 122`, 145310B
  and 145311B `STZ 0`, 145312B and 145313B `MPY ,X`, 145314B `STZ 51`, 145315B `STZ 0`); the word at 145316B is 0.
  Lane 2 goes on, and stops next at 145621B (the `IOT 705`).
- **So both lanes run text as code**, and lane 2 does it with the command processor's registers, where sintranx
  starts the program with registers 0 (BUGS M99; nd100x `src/ndmon/nd100_run.c`). Instructions in that text address
  through X and B (`MIN ,X ,B 122`, `MPY ,X -36`), so other registers mean other words read and changed. That this
  register difference is what makes sintranx stop at 145316B is NOT VALIDATED: sintranx has no instruction trace
  (plan page question 45), so its own path was not read.
- An earlier try on this page's method, with the breakpoints set before the start-up job had ended, stopped at
  145316B and 145621B in another PIL 1 program (memory at 145000B was C435 A810 ..., not this file). A bare address
  with PIL 1 is not enough on lane 2 while other programs run.

Next: M99 (the start registers, MON lane low's carve of the command processor) decides it.
