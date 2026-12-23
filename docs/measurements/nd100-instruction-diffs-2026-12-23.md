# ND-100 instruction-level differences, sintranx vs lane 2 (2026-12-23)

Instruction lane (lane 9). Programs that end differently on sintranx and on lane 2 with no monitor call
involved. Run and read by an AI session on nd100x (no real ND hardware). nd100x 0c3ce6f (WSL
`~/repos/nd100x`, Debug build), the same build lane 2's `tools/image/lane2-commands.sh` boots.

Method: nd100x `--shell -t` (the same run-one-program library sintranx uses, `src/ndmon/nd100_run.c`) gives an
instruction trace of the program with the start state sintranx gives it; lane 2 was read with the DAP debugger
(instruction breakpoints with the condition `PIL == 1`, registers and memory at each stop).

## 1. F32-MAC-1628C: explained by the start registers, not a CPU fault

**sintranx start state (registers 0).** `RUN-PROGRAM` of the root's `F32-MAC-1628C.BPUN` in nd100x `--shell -t`:
the program starts at 0, runs zero words (`STZ 0`) up to 145000B and then runs its own text as code, with every
register 0. It ends `ERROR 24 AT 145316; PRIVILEGED INSTRUCTION`, the sintranx result. The trace shows why the word
at 145315B is an I/O instruction: `145250 MPY ,X -115` gives A 160000B, and `145255 STD 40` stores A D
(160000B, 0) at 145315B..145316B. 145315B then runs as `IOT` (160000B), a privileged instruction.

**Lane 2 start state.** A one-block :BPUN at 145000B (`LDA`/`COPY SA DB`, `COPY SA DL`, `LDD`, `LDT`, `LDX`, `MON 0`)
was run first in the same shell, so it left A 0, D 124B, T 1, X 24B, B 201B, L 1027B, the registers the core lane
read on lane 2 at 145000B (`dmac-f32-error24-lane2-2026-12-17.md` section 4). nd100x carried them to the next
program (shell `SHOW-REGISTERS` after it, and the trace line at 145000B: `A=000000 D=000124 T=000001 X=000024
B=000201 L=001027`). F32-MAC-1628C, loaded over the setter's words, then ran through the text to `145621 IOT ACT 305`
and ended **`ERROR 24 AT 145622; PRIVILEGED INSTRUCTION`, the lane-2 result.**

So the parting is the start registers alone: the text runs `MPY ,X`, `MIN ,X ,B`, `STD` and so on, which read and
write other words when X, B, D differ. No CPU difference. With Ronny's decision (start registers carry over in
memory only) sintranx keeps giving 145316B for F32 as the first program after a fresh start, and 145622B after a
program that left lane 2's values. Nothing for the core lane to change. A test that could pin this (proposal, not
written): nd100x shell, the setter above then F32-MAC-1628C, expect `ERROR 24 AT 145622`; with no setter, expect
145316.

## 2. DMAC-1915E: lane 2 now gives the same ERROR 24

**sintranx state.** nd100x `--shell -t`, `RUN-PROGRAM SYSTEM/DMAC-1915E.PROG`, input `HELP`: `* DMAC-1915E *`, then
`ERROR 24 AT 126311; ILLEGAL INSTRUCTION`. The same with lane 2's start registers first (so the start registers do
not matter here). The trace after the last `MON 1` (143446B): `137224 LDA I 121` reads the pointer at 137345B
(136753B), whose word is 0; `137247 JPL I -56` jumps through 137171B, which holds 0, to address 0. The program then
runs zero words up to the text at 124507B, `124545 JMP I ,B ,X -111` goes to 126067B, and the text runs to
`126310 140551` (shown as `USER1`), which nd100x calls illegal.

**Lane 2, same nd100x, read with DAP** (`lane2-commands.sh` with `LANE2_DEBUGGER`, DMAC-1915E put as
`LANE2/DMAC-1915E:PROG`, breakpoints set after the banner):

| Stop (PIL 1, PCR 004204B) | Lane 2 | sintranx trace |
|---|---|---|
| 137224B | A 135422 D 0 T 0 X 1 B 127257 L 135422; [137345B] = 136753B, [136753B] = 0 | the same |
| 137247B | [137171B] = 0, low memory 0..17B all 0 | the same |
| 124545B | A 0 D 127676 T 020054 X 1 B 127257 L 124467 | the same |
| 126310B | A 132650 D 132571 T 045523 X 004401 B 127257 L 124467; word 140551B | the same |

Then lane 2 printed **`ERROR 24 AT 126311; ILLEGAL INSTRUCTION`**, and SINTRAN's error device got
`ERROR * 15B:42B * ... BAK01.126311B  SINTRAN III Runtime System  Illegal instruction`. A second lane-2 run without
the debugger (HELP typed straight after the banner) gave the same ERROR 24 AT 126311.

So on today's nd100x the two lanes do not part for DMAC-1915E: the round-table row (lane 2 "waits") is out of date.
Why the 2026-12-17 lane-2 runs waited instead (an older nd100x, or the pack) was NOT VALIDATED. The program
itself is broken on both: it calls through a vector (137171B) nobody sets. Proposed: mark the row SAME.

## 3. Other rows ending in an instruction fault

`round54-vs-lane2-2026-12-23.md`: every other ERROR 24 row (ACCOUN-SERV-PROG, COP-VERIFY-H00, FLOPP-TO-WIN-E00,
FLOPPY-MON-H01, WINCH-TO-FLO-E00, FLOPPY-FU-1986F, MCOPY-HP-1650G, DS-BDSEG-D04, DS-DDSEG-D04, FILE-MAN-EN-C00,
COS-TADADM, INSTALL-FH-C01) is already SAME on that page. Only F32-MAC-1628C and DMAC-1915E differed, both above.
Not re-measured here.

Round 56 (`~/ts56-work/res-r56-1.json` and `res-r56-2.json`, 195 rows when read; the round was still running): the
same 15 ERROR 24 rows, each at the same address as in round 54 (DMAC-1915E 126311, F32-MAC-1628C 145316, the others
as on the round-54 page). No new instruction-fault row. Read again when the round is done.

## 4. Rows whose lane-2 side was "waits": run again on lane 2 (2026-12-23)

Rows on `round54-vs-lane2-2026-12-23.md` and `silent-rows-2026-12-23.md` (round 55) whose lane-2 side is marked as
waiting: DMAC-1915E (section 2), PICDISP-07, UE-FUNC-NO-B01, UE-LOGIN-NO-B00, COS-XFTRA-E02 and FTP-SERVER-C07. The
last two wait in 104B on both sides (silent-rows page, BUGS M194), so I did not run them again. The rest ran on lane 2 with
`lane2-commands.sh` (nd100x 0c3ce6f), each program put as `LANE2/<name>:PROG` from the root, typed, 60 or 90 s, then
ESCAPE:

| Row | Lane 2 now | sintranx round 55 | Now |
|---|---|---|---|
| DMAC-1915E | `ERROR 24 AT 126311; ILLEGAL INSTRUCTION` (section 2) | the same | SAME (was "waits") |
| PICDISP-07 (TAG-NAMES-07:TAGN from the root's RT put in LANE2 too) | `PICD07:  Open error of NORA-07:NORA`, `NO SUCH FILE NAME`, @ | `Open error of TAG-NAMES-07:TAGN`, NO SUCH FILE NAME (the root has the file under RT) | the old "07 waits" is out of date. The difference is still the set-up (where the files lie), not a call |
| UE-FUNC-NO-B01 | nothing; waits; ESCAPE: `USER BREAK AT    2176B`, @ | waits in 1B InByte; ESCAPE: `USER BREAK AT  113566B` | DIFFERS |
| UE-LOGIN-NO-B00 | nothing; waits; ESCAPE not taken (no @) | waits in 1B InByte; ESCAPE not taken | SAME |

**UE-FUNC-NO-B01, the first differing call:** round-55 MON log (`~/ts55-work/mon-logs/g5898-07/UE-FUNC-NO-B01-*.LOG`)
#68 `MON 4B SetBreak` (D 1), then #69/#70 `MON 1B InByte` return to 113567B, waiting. ESCAPE in that wait: sintranx
prints the MON's own address (113566B), lane 2 prints 2176B. ndmonlib already prints 2176B for ESCAPE at a MONED read
with no 300B handler (ea66faf, f2406d8: GREP on lane 2). Why this 1B read does not take that path in sintranx was
not read. NOT VALIDATED: whether the 4B break setting (D 1) is what tells the two kinds of read apart. A monitor-call
case, for MON lane low, not an instruction difference.
