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

## 5. UE-FUNC-NO-B01's 2176B: what decides it (lane 2, 2026-12-23)

**The 3B and 4B settings do not decide it.** Probes `tools/image/nd100-probes/UFA.MAC` .. `UFD.MAC` (lane 2,
`lane2-nd100.sh`, SYSTEM, ESCAPE in a `MON 1B` wait on device 1): UFA (3B SetEcho A 177777 and 4B SetBreak A 0 D 1,
as UE-FUNC-NO-B01 calls them), UFB (neither), UFC (4B only), UFD (3B only). All four print the address of their own
`MON 1`: `USER BREAK AT 20B`, `6B`, `14B`, `12B`. So a plain 1B wait after those settings gives the program's
address, as sintranx does.

**UE-FUNC-NO-B01 itself gives 2176B with HELP typed too** (lane 2: the program, HELP, ESCAPE: `USER BREAK AT 2176B`).
So it is not which 1B wait the ESCAPE hits either.

**The branch in ESCER, read with DAP on lane 2** (breakpoint at S3CP 042314B `ESCER`, then at 042341B, 042353B and
042360B; the TERMINAL-ESCAPE carve, NDInsight `re/kernel-carving/TERMINAL-ESCAPE/README.md` section 5): at the
ESCAPE in UE-FUNC-NO-B01's wait, 042335B is `LDA I 62` (word 045062B) through the pointer at 042417B, which holds
144326B (CMDFF). CMDFF read at ESCER's entry: **144450B, not 0**. The next stop was 042360B, with no stop at 042341B
or 042353B. So ESCER took the first exception (CMDFF not 0: clear it, no copy of the program's P), and ESCOP's 002176B
stayed in ESCBL word 0.

**Still open:**
- The control case (ESCER with a probe such as UFB, where the program's P is copied) was not read: in the second
  run the shared DAP debugger tool was taken over by another session's connection (port 4793) part way through, so the
  one stop seen there (042360B at UFB's ESCAPE) cannot be tied to my machine. NOT VALIDATED.
- Which of UE-FUNC-NO-B01's calls sets CMDFF was not found. The carve names two NPL writers of `CMDFFIELD`:
  RP-P2-MONCALLS UDMA 111113-111115 and C3OUTX 112230-112232. The program's calls before the wait are 34B, 312B, 33B,
  1B, 321B (UE administrator), 262B, 143B, 13B, 263B, 16B, 2B, 3B, 4B (round-55 MON log). A write watch on 144326B
  was set but did not fire, so the address space of that watch was probably wrong (a GUESS, NOT VALIDATED).
- Next step: a write watch on CMDFF's physical word, or probes that make one of these calls (321B first, the only
  call UE-specific) before a 1B wait.

**More probes (lane 2, same way): none of the program's calls gives 2176B by itself.** Each prints the address of
its own `MON 1`:

| Probe | Before the 1B wait | USER BREAK AT |
|---|---|---|
| UFE | 321B (A 1, T 0, D 27B, X a 30-word area), as call #12 | 15B (its MON 1) |
| UFF | 143B (A 177777); then the 1B on the device 143B gave in T, as UE-FUNC-NO-B01 reads T 61B | 10B (its MON 1) |
| UFG | 34B, 33B (A 0), as calls #1 and #3 | 11B (its MON 1) |
| UFH | 34B, 312B (A 322B), 33B, the calls before the program's first wait | 14B (its MON 1) |

What the probes leave:
- UE-FUNC-NO-B01 is a two-bank :PROG (header word 4 is 2000B, not 177777B; UE-LOGIN-NO-B00 too). The probes are
  one-bank. Not tested.
- The program's first reads (#4 to #10 on sintranx) are 1B on device 0 (T 0), the line read SINTRAN III does with
  MONED. ESCAPE at a MONED read gives 2176B on lane 2 (`escape-user-break-lane2-2026-12-20.md`: GREP, FONTLOAD).
  sintranx's last wait (#69/#70) is 1B on T 61B, which UFF shows gives the program's address. If lane 2 is still in
  a device-0 (MONED) read when the ESCAPE comes, while sintranx has gone on to the T 61B read, that alone would give
  2176B against 113566B. This is a GUESS, NOT VALIDATED: which 1B lane 2 waits in was not read, because the shared
  DAP debugger tool was in use by another session.
- Next step: on lane 2, a breakpoint at the program's `MON 1` (113566B, PIL 1) and the value of T at each stop (0 =
  MONED, 61B-like = the terminal by number), with HELP typed as in the test system.

**That breakpoint, measured (lane 2, DAP, `MON 1` at 113566B, PIL 1; program typed, 60 s, HELP, 90 s, ESCAPE):**
- Stop 1: T 0, A 0, D 0, X 031042B, B 031232B, L 121432B: a 1B on device 0 (MONED), the same registers as sintranx's
  call #4.
- Stop 2: the same registers again (sintranx's #5, the read that waits).
- After HELP: no further stop at 113566B in 90 s, and HELP was not echoed in this run. Then ESCAPE:
  `USER BREAK AT 2176B`.

So on lane 2 the ESCAPE comes while the program is still in its device-0 (MONED) read. ndmonlib already gives 2176B
for ESCAPE at a MONED read (ea66faf, f2406d8), and ESCER's CMDFF branch matches that. **The 2176B is the MONED
case, not the 4B setting and not the kind of terminal read.** The real parting is earlier: on sintranx that MONED
read returns HELP and CR (#6 to #10, one byte each) and the program goes on to its T 61B read (#69/#70), where
ESCAPE gives the MON's address. On lane 2 the read did not return within 90 s after HELP.

NOT VALIDATED: why lane 2's read did not take HELP. In this run HELP was not even echoed. In the earlier lane-2 run
without the debugger (program, HELP, ESCAPE) the transcript did show `HELP` after the program name, but which call
read it was not traced. Next: the same breakpoint with a breakpoint on the 1B's return as well, and HELP typed a
second time, to see whether lane 2's MONED read takes the line at all.

**Return breakpoints, HELP typed twice (lane 2, DAP port 5974, breakpoints at 113566B, 113567B and 113570B, PIL 1;
program, 60 s, HELP, 60 s, HELP, 60 s, ESCAPE):**

| Stop | Lane 2 | sintranx round 55 |
|---|---|---|
| entry 1, T 0 | return at 113570B (skip), A 215B | #4: skip, A 215B |
| entry 2, T 0 | waits. After the **first** HELP: no return, and no echo in 60 s | #5 waits, #6 gives A 110B |
| after the **second** HELP | `HELP` echoed; returns A 110B, 305B, 314B, 120B, 215B (skip each), one entry each | #6 to #10: the same five bytes |
| next entry | **1B again, T 0, the same registers** (X 031042B, B 031232B, L 121432B) | #11: 312B CheckMonCall, then 321B ... and later the 1B on T 61B |
| ESCAPE | the run ended while stopped at the debugger; no USER BREAK line was read | USER BREAK AT 113566B |

The transport is the same in both: the round runner (`~/ts56-work/scripts/runner.py`) sends `HELP\r` in one write
through sintranx's MCP; `lane2-commands.sh` sends `HELP\r` in one write into nd100x's keyboard fifo
(`nd-session.sh`). Both type it once, about 60 s (lane 2) or 2.5 s of quiet (runner) after the program name.

What this shows, and what not:
- Measured: on lane 2 with the debugger attached, the first HELP typed into the program's waiting device-0 read was
  lost (not echoed, not returned). The second was read with the same bytes as on sintranx. After that line, lane 2's
  program read device 0 once more, where sintranx's went on to 312B.
- In the earlier lane-2 run without the debugger (one HELP), the transcript did show `HELP` echoed, and ESCAPE gave
  2176B. So the lost first line may come from the debugger (the CPU stopped at breakpoints while the terminal
  input arrived). A GUESS, NOT VALIDATED.
- Why lane 2 reads device 0 again after HELP CR (same bytes, same skip returns) was not found. One possibility is that
  the program keeps state from the lost first line. NOT VALIDATED.
- So there is no ndmonlib rule yet. The 2176B itself is the existing MONED case. The open question is why, on lane
  2, the program is still in a device-0 read at the ESCAPE: it is the read after the line, not the 3B, 4B or a T 61B
  read. Next: without breakpoints until after HELP (set them only once the echo is seen), so no input arrives while
  the CPU is stopped.

**Without the debugger: guest MON trace, typed as the round runner types (lane 2, 2026-12-23).**
`lane2-commands.sh` with `ND100X_GUEST_MON_TRACE=1` (nd100x prints every level-1 MON and its answer on stderr). Each
run typed `UE-FUNC-NO-B01` and RETURN as keys, then waited until the console was quiet (2 s), then 1 s, then `HELP`
and RETURN in one write, then 20 s, then ESCAPE. The runner waits 2.5 s of quiet. Three runs in one log-in, and a
fourth as user USER-ENVIRONMENT. Every run: HELP echoed, `USER BREAK AT 2176B`.

The trace of each run (all four the same):
1. 34B, 312B, 33B, then 1B T 0 at 113567B: RETURN (215B); 1B T 0 waits. The MONED read takes HELP through the
   command processor's own 4B, 3B, 1B (S3CP 026106-027153B), echoes it, and the program's 1B returns H E L P RETURN.
   The same as sintranx #4 to #10. **No re-read of device 0 after HELP here.**
2. Then 312B, 321B (A 1), 312B, 262B, **143B**, 13B, as sintranx #11 to #16.
3. **The first difference is the 143B ExecutionInfo answer:** lane 2 `A 0 D 1 T 1 X 11B` (interactive, terminal 1,
   owner index 11B); sintranx round 55 `A 0 D 61B T 61B X 22B` (terminal 61B, owner 22B).
4. After 13B the program goes another way. Lane 2: 312B, 321B A 1, 312B, 321B A 2, then 34B, 312B, 33B and **1B T 0
   (a new MONED read)**, where the ESCAPE comes, giving 2176B. sintranx: 263B GetDeviceType, 16B, the screen in 2B,
   3B, 4B, then 1B on T 61B, where ESCAPE gives 113566B.

So the parting is not the ESCAPE, not 4B and not the typing. It is the program's branch after 143B and 13B. The
inputs that differ there are the terminal number (1 against 61B) and the owner index (11B against 22B). Lane 2's work
user gets index 11B (also when named USER-ENVIRONMENT), so the two cannot be told apart in these runs. Which one the
program tests is NOT VALIDATED. The earlier "HELP lost" was the debugger: without it, HELP is read every time. Next:
sintranx (or nd100x shell) with UE-FUNC-NO-B01 on terminal 1, or lane 2 with the terminal and owner of the test
system, to see which value turns the branch.

**On sintranx, with lane 2's owner index (2026-12-23).** sintranx (the core lane's build, copied from
`~/m2-sxpin/sintranx`), headless, on a private copy of the test root (WSL `~/insn-lane/sxroot`), `--user
USER-ENVIRONMENT --mcp-port 5972 --mon-log`, driven through its MCP (`src/tools/sintranx_mcp.py`): program name and
RETURN, 2.5 s of quiet, `HELP` and RETURN in one write, 20 s, ESCAPE.
- `--open Console` did not give the console as an MCP terminal (`terminal_list` stayed empty), so the run used the
  terminal window `terminal_open` gives. Its 143B answer: `D 45B T 45B`. A run on terminal 1 was not made.
- As in the root: 143B `X 22B` (USERS.JSON `user_index` 18). The program went 263B, 16B, the screen, and ESCAPE
  gave `USER BREAK AT 113566B`, as in round 55.
- With USER-ENVIRONMENT's `user_index` set to 9 in the private copy (143B `X 11B`, lane 2's value): **the same path**
  (263B, 16B, the screen, 113566B).

So the owner index does not decide the branch. Of the 143B answer only the terminal number is still different (45B
or 61B on sintranx, 1 on lane 2). ndmonlib's 143B gives the session's terminal number and the USERS.JSON index
(`mon_143B_ExecutionInfo.c`), as documented, so ndmonlib is not wrong here. NOT VALIDATED: that terminal number 1
alone turns the program to lane 2's path, because sintranx was not run on terminal 1. It could also come from a later
call that takes the terminal number, such as 13B, 263B or 16B. The difference is the test set-up (which terminal
the program runs on), not a monitor call.

**Lane 2 on terminal 39 (2026-12-23): the terminal number decides it.** `lane2-commands.sh` with
`ND_WORK_USER=SYSTEM`, `LANE2_TELNET_PORT=5973`, `ND100X_GUEST_MON_TRACE=1`, the program put as
`SYSTEM/UE-FUNC-NO-B01:PROG`. `SET-AVAILABLE` on terminal 1, then on terminal 39 (the telnet client): log in as
SYSTEM, the program name, 3 s, `HELP` and RETURN in one write, 20 s, ESCAPE.
- 143B: `A 0 D 47B T 47B X 0` (terminal 39 = 47B; owner SYSTEM, index 0).
- **The next call is 263B GetDeviceType** (`A 1 D 47B T 47B`; answer skip, `A 0 D 5 T 1`): sintranx's path, not
  lane 2's terminal-1 path (312B, 321B ...).
- This run then ended at @ after HELP, and the error device got `ERROR * 15B:35B * ... BAK02.117257B SINTRAN III
  Runtime System File-system error 10066B` (as SYSTEM, a user the program is not meant for; not followed here).

So on lane 2 itself the program takes sintranx's path on terminal 39, and the terminal-1 path on terminal 1. Only the
owner index also changed in this run (0 against 11B), and the owner was shown above not to decide. **The terminal
number decides the branch.** UE-FUNC-NO-B01 tells terminal 1 (the console) apart from other terminals, and the test
system runs it on terminal 45B/61B. Nothing for ndmonlib: sintranx's answer is right for the terminal it runs on.

**sintranx on its Console window (terminal 1): not reached.** As the core lane's runner does: `terminal_open`,
`menu_open {"row": "Console"}`, the one new window number (3), `terminal_close` of the first. The Console window
showed only `BATCH NUMBER =      1`, and neither ESCAPE nor typing changed it in 20 s, so no program could be started
there. Why the console holds a batch line in this root copy was not read.

**Why: the boot text, and the console not logged in (read, then run, 2026-12-23).** The root's
`SINTRANX/initial-commands.txt` holds `BATCH` and `APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1`.
sintranx carries them out at the start as SYSTEM in a session of its own, and sends their text to terminal 1's
console (`src/services/initial_commands.c` around line 215). `BATCH` prints `BATCH NUMBER =      1` (ndmonlib
`src/support/mon_command_line.c`, the BATCH command, `"\r\nBATCH NUMBER =%7u\r\n"`). So the line is the start-up job's
output, not a batch running on the console. The window takes no input because the console is not logged in: the
client's `console_log_in(user)` chooses "Log in on console" in the window's Terminal menu, presses ESCAPE and logs in
(`src/tools/sintranx_mcp.py`). Plain `terminal_send` before that went nowhere.

**UE-FUNC-NO-B01 on sintranx's console, terminal 1** (`console_log_in("USER-ENVIRONMENT")`, then the program,
2.5 s of quiet, `HELP` and RETURN in one write, 20 s, ESCAPE): 143B `A 0 D 1 T 1 X 22B`; then 13B, **312B, 321B, 312B,
321B, 34B, 312B, 33B, 1B on device 0**: lane 2's terminal-1 path. ESCAPE: **`USER BREAK AT 2176B`**, as on lane 2.
The comparison is closed: on terminal 1 both lanes give 2176B, and on another terminal both take the 263B path
(sintranx 113566B; lane 2 terminal 39 ended earlier, as SYSTEM). The round row differed only because sintranx ran the
program on terminal 45B/61B and lane 2 on terminal 1.

## 6. Round 56, finished (`~/ts56-work`, 253 rows)

The ERROR 24 rows are the same 14 as in round 54, at the same addresses: ACCOUN-SERV-PROG 67402, COP-VERIFY-H00 11512,
FILE-MAN-EN-C00 1404, FLOPPY-FU-1986F 5073, MCOPY-HP-1650G 5725, WINCH-TO-FLO-E00 54214, DMAC-1915E 126311 (ILLEGAL
INSTRUCTION), F32-MAC-1628C 145316, DS-BDSEG-D04 17505, DS-DDSEG-D04 72235, COS-TADADM 110211, FLOPP-TO-WIN-E00
60037, FLOPPY-MON-H01 3, INSTALL-FH-C01 24373. No new instruction-fault row. Also: in round 56 UE-FUNC-NO-B01 ends
after HELP (states `waits in 1B InByte`, `ended`, `ended`; the ESCAPE text is only CR LF @), where round 55 broke
at 113566B. Why it changed was not read. UE-LOGIN-NO-B00 is `running` in all three states.

## 7. UE-FUNC-C03 on the sintranx Console (2026-12-23)

The file: `(USER-ENVIRONMENT)UE-FUNC-C03:PROG` in the shared test root, md5 3c5c33df4d96c4dfad74b6a141e725d3
(the floppy original). Lane-2 reference: the application lane's console run (terminal 1, logged in as SYSTEM,
`SET-TERMINAL-TYPE ,93`, then `UE-FUNC-C03 START`, then `93` and CR typed), read from its MON trace.

sintranx run: private copy of the m2-sxpin build and of the test root, Console window (terminal 1) after
"Log in on console", the same typing. Two runs:

- **Logged in as USER-ENVIRONMENT:** no 263B. MON 143B gives X = 22B (the user's index); the program prints
  "Sorry - You must be SINTRAN user SYSTEM to execute this function." and ends. Lane 2 was logged in as SYSTEM
  (143B X = 0), so this run is not comparable; it differs by log-in, not by sintranx.
- **Logged in as SYSTEM:** no 263B. 143B gives A 0, D 1, T 1, X 0, as on lane 2. The program goes round its wait
  loop (104B, 262B, 143B, 321B, 30B, 200B ...) 25 times, as lane 2 does (25 rounds, counted on the 262B call
  at 125611B), prints "W A I T ... ILLEGAL PARAMETER" and "User Environment has NOT started.
  Press any key to continue", then 13B, 4B, 3B, 310B (waits, then gets '9'), three 22B, 72B, 0B. Lane 2 ends with
  the same calls from the same addresses (310B at 161006B, 22B at 116124B, 72B at 122645B, 0B at 122640B). The
  left-over "3" then gives "NO SUCH FILE NAME" at @ on both.

The 25 rounds take longer on sintranx: a first run that typed `93` after 60 s was still in the loop, so 240 s was
used. sintranx makes 4 calls to 104B per round where lane 2 makes 2; why was not read.

Result: the extra 263B is gone on the Console. Logged in as the same user on terminal 1, UE-FUNC-C03 runs the same
call path as lane 2.

The 104B count above is settled by MON lane high: the count is the same on both sides, because sintranx's MON log
writes each wait twice (the call, and the call made again after the wait).

## 8. Rows compared on a different terminal or user, rerun on the sintranx Console (2026-12-23)

Rows on the test-system plan page whose lane-2 reference was taken on terminal 1 as user LANE2 while sintranx ran
them on terminal 36 as SYSTEM (the "Phase 1" table: lane 2 `~/app-l2/sys-FILE-MAN-EN-C00`,
`~/app-l2/sys-XMSG-FIDO-L03`; 143B there gives T 1, X 33B). sintranx rerun: private copy of the m2-sxpin build and of
the test root, a user LANE2 added to the copy's USERS.JSON (a free user number, 5000 pages, as lane 2 adds its work
user), both programs copied into LANE2, Console window logged in as LANE2, `SET-TERMINAL-TYPE ,93`, then
`(LANE2)<program>`, 20 s, ESC twice (the lane-2 typing).

| Row | lane 2 (terminal 1, LANE2) | sintranx Console (terminal 1, LANE2) | Result |
|---|---|---|---|
| FILE-MAN-EN-C00 | `ERROR 24 AT 1404; PRIVILEGED INSTRUCTION`, @, then `ERROR * 15B:44B * <date> * BAK01.1404B` / `SINTRAN III Runtime System` / `Privileged instruction`, @ | the same lines, block included | SAME on matching terminal and user |
| (UTILITY)XMSG-FIDO-L03 | `XMFIDO: Set_Privileged, position: 2, error # 16920` / `XMFIDO: ABORTS, cannot initialize.`, @ | the same two lines, @ | SAME on matching user; the sintranx `USER BREAK AT 114426B` was from running it as SYSTEM |

Seen on the way, not compared with lane 2: with the program in both LANE2 and SYSTEM, typing the bare name gave
sintranx's own text `program name: not done: the name fits a :PROG of the own user and of SYSTEM`. What lane 2 does
in that case is NOT VALIDATED.

**Lane-2 probe for the bare name (2026-12-23).** Pack: `lane2-commands.sh` on the default lane-2 pack, logged in as
LANE2 on terminal 1. `LANE2/FILE-MAN-EN-C00:PROG` = the probe PUFB (a 1B wait; ESCAPE breaks at 6B),
`SYSTEM/FILE-MAN-EN-C00:PROG` = the real program. Typed `FILE-MAN-EN-C00`: the probe ran (`S`, then ESCAPE gives
`USER BREAK AT 6B`). Typed `(SYSTEM)FILE-MAN-EN-C00`: `ERROR 24 AT 1404` and the console block. So lane 2 takes
the own user's program, as ND-60.128.5 says. sintranx refuses the same bare name ("not done: the name fits a :PROG
of the own user and of SYSTEM"): a sintranx difference.

## 9. Round 56's 22 "SINTRAN error" rows on lane 2, same user (2026-12-23)

Lane 2: `lane2-commands.sh` on a private copy of the default pack (FLOPPY-USER given 500 pages so a file can be
put there), terminal 1, the row's round-56 user (`ND_WORK_USER`), the program put under that user,
`SET-TERMINAL-TYPE ,93`, then the line round 56 typed (`LOAD-BINARY NAME` for a :BPUN, the bare name otherwise),
40 s, ESC twice. Raw runs in WSL `~/insn-lane/err`. sintranx side: round 56's results (`~/ts56-work/res-r56-*.json`).

| Row | User | Lane 2 | Result |
|---|---|---|---|
| ACCOUN-SERV-PROG | SYSTEM | ERROR 24 AT 67402 | SAME |
| COP-VERIFY-H00 | FLOPPY-USER | ERROR 24 AT 11512 (the page's older "CHECKSUM ERROR" is out of date) | SAME |
| COS-FSART-E02, COS-COSP-VSX-E02 | UTILITY | not rerun: the plan page has them SAME as UTILITY | SAME (plan page) |
| COS-TADADM | SYSTEM | not rerun: the plan page has it SAME | SAME (plan page) |
| DEBUGGER | SYSTEM | ERROR 14 AT 7, PAGE NO. 100 | SAME |
| DEBUGGER-F01 | BPUN-FILES | ERROR 14 AT 7, PAGE NO. 100 | SAME |
| DMAC-1915E | SYSTEM | section 2 | SAME |
| DS-BDSEG-D04, DS-DDSEG-D04 | NOTIS | not rerun: the NOTIS lane has them SAME | SAME (NOTIS lane) |
| F32-MAC-1628C | BPUN-FILES | section 1 | differs only by the start registers |
| FILE-MAN-EN-C00 | SYSTEM | section 8 (as LANE2 on both sides) | SAME |
| FLOPP-TO-WIN-E00 | FLOPPY-USER | ERROR 24 AT 60037 | SAME |
| FLOPPY-FU-1986F | EMULATOR | ERROR 24 AT 5073 | SAME |
| FLOPPY-MON-H01 | FLOPPY-USER | ERROR 24 AT 3 | SAME |
| INSTALL-FH-C01 | SYSTEM | ERROR 24 AT 24373 | SAME |
| MCOPY-HP-1650G | BPUN | ERROR 24 AT 5725 | SAME |
| TCPP-D02 | TCP-IP | with the root's six `(SYSTEM)AIP-*:SYMB` files on the pack: the gateway line, ERROR 00 AT 102321, 125 (without them: "No Eth. controller found in AIP-CONFIG file" in a loop) | SAME with the same files |
| TEST-REAL:DOM | SYSTEM | bare name: NO SUCH FILE NAME (sintranx starts a :DOM by bare name by Ronny's decision); through `ND-500-MON`: `"(SYSTEM)FORTRAN-LIB-K02:SEG"` / `FREE SEGMENT NOT FOUND`. sintranx adds `TEST-REAL.DOM:` before the quoted name | SAME through ND-500-MON, apart from that prefix |
| UE-PSERVER-C03 | USER-ENVIRONMENT | with `(SYSTEM)UE-ERMSG-EN-D00:ERR` on the pack: the same ISAM error text and ERROR 00 AT 146252, 105 | SAME with the same files |
| WINCH-TO-FLO-E00 | FLOPPY-USER | ERROR 24 AT 54214 | SAME |
| XMSG-XROUT-L03 | UTILITY | ERROR 00 AT 21661, 142 | SAME |

TCPP-D02's gateway line: in the round-56 log its 71 2B calls all go to device 2 (T 2), the error device. On
sintranx's Console (terminal 1, as TCP-IP) the line shows, as on lane 2's terminal 1. That run also shows no error
block (`ERROR * 15B:0B ... Illegal monitor call / Monitor call number...125B`) after ERROR 00, where lane 2 prints
one. ndmonlib 9433440 (M105) builds it; it is not in the m2-sxpin build used (md5 f876db24781523d2f2c36ab9022a4446).
Waiting on the rebuild, then rerun on the Console.

**Round 57's two changed rows.** STAR-TREK (GAMES): with `GAMES/DDB999-G02:VTM` on the pack, lane 2 prints NO SUCH
FILE NAME, then the terminal-type list, as round 57's sintranx. The program opens `VTM'DDB093'` (no such file, so
the 64B warning) and then `DDB999`; the change came with the terminals now starting at type 93. SAME.
TRON-48-NO (GAMES): lane 2, typed with the round runner's bytes (the name, CR; HELP CR with even parity: H 305B
314B P 215B; ESC): `USER BREAK AT 2176B`, as round 56. Round 57's `ERROR 24 AT 150343` (call #1953, 1B on device 0,
answered P+1 error 0) did not come back on the same binary (my run: USER BREAK AT 2176B at #1953). With MON lane low.

**TCPP-D02 rerun on the rebuilt sintranx** (`~/m2-sxpin` = sintranx b59df9f, ndmonlib f9d6099, md5
1813b13b9c5683a55f8187b666a4f538), on the Console as TCP-IP: the gateway line, `ERROR 00 AT 102321; ILLEGAL
MONITOR CALL 125`, then `ERROR * 15B:0B ... BAK01.102321B / SINTRAN III Runtime System / Illegal monitor call /
Monitor call number...125B`. The error block is there now. SAME.

## 10. Round 57's 25 "stop on a file" rows on lane 2, same user (2026-12-23)

Each row ran on lane 2 (`lane2-commands.sh`, terminal 1, after `SET-TERMINAL-TYPE ,93`) as round 57's user, with
the root's program file put on the pack, typed as the round runner types it (the name, CR; HELP CR with even
parity; ESC). The files the program then asks for were looked up on lane 2's pack and in the floppy catalogue.

| Row(s) | User | Lane 2 | Result |
|---|---|---|---|
| ACC-S-48-203899B, ACC-S-32-203900A | SYSTEM | NO SUCH FILE NAME and an error block; the block names the terminal's background program (BAK01 on lane 2, BAK16 in round 57) | SAME |
| DATABASE-GENERAT, MELD-LINKER, NORA-FRANZ-LINK, NORA-LINKER, PICASSO-LINKER | SYSTEM | `PICASSO-DABAS:DATA` is missing on both sides; PICASSO-LINKER ends with the same `USER BREAK AT 26151B` | SAME |
| IN-LINK-XX-B01, IN-CONV-XX-A03, IN-NLL-XX-H02 | SYSTEM | DIRECTORY NOT ENTERED on both | SAME |
| INSTALL-DS-D | SYSTEM | stops after the first failed COPY-FILE with `Error Message:` DIRECTORY NOT ENTERED; sintranx goes on to the second copy | DIFFERS: MON 321B function 7 (below) |
| PICDISP-01 .. -22 (11 rows), IDB-SIMULATOR | OTS-CRS-SOURC-1 | the same open errors (`TAG-NAMES-nn:TAGN`) | SAME; PICDISP-02's three leading bytes are the time of day (below) |
| UE-MEMAIN-C03 | USER-ENVIRONMENT | `UE Menu Editor. Error in: Open NDPF file`, status 46D, NO SUCH FILE NAME | SAME |

**INSTALL-DS-D: MON 321B function 7.** The calls after the failed `COPY-FILE` (317B) are the same on both sides,
with the same registers: 143B, 312B, 321B with A=7 and X=520B, then output. On lane 2, at a debugger stop just
after that 321B (P=1311B), the program's data space (level 1 uses PT 1 for instructions, APT 2 for data) holds
`000026B 000003B` at 520B..521B. The program then loads 520B (P=502B, EA=520B, A=26B), takes its error path and
calls MON 64B with A=26B. sintranx's 321B with A=7 writes 0,0 there, so the program sees no error and goes on.
Writing 0,0 into the instruction-space words at 520B on lane 2 changed nothing: those are not the words the
program reads. Read through the data page table at every 321B A=7 call: 520B..527B are all 0 before each call
and after the two calls that follow commands that worked (TERMINAL-MODE, SET-LOCAL-MODE, CREATE-FILE ...); they
are still 0 just before the call after the failed COPY, and `000026B 000003B` just after it. The program makes no
321B call with A=6 (0 of 47 in the lane-2 trace). So SINTRAN's function 7 gives the last command's error, 0 when
it worked. Sent to MON lane high and the NOTIS lane.

Where the words come from (lane 2, VSX/500 L, write watches and the CPU trace ring). The NOTIS lane found the
same instruction words in the L07 carve: the writer is ERLIS (060033B) in segment 014-S3ERRP, the word is RERNU
(144104B), the second word is RERPR (144105B), and function 7 starts at 065747B (an earlier count put it at
066521B, which is why a first breakpoint there never fired):

1. When COPY-FILE fails, SINTRAN's error-report routine stores the error number into the running program's own
   datafield: P=060043B `STA ,B -74` with A=26B and B=144200B, so the word is 144104B (level 1, PT 9, L=060041B,
   X=142045B). Just before, 060042B stores the same number at X+30. The routine then calls MON 261B at 060070B and
   prints the error text.
2. Function 7's loop (065755B `LDA ,B -74` ... 065757B `STA I ,X 123`) copies from that word onward into the buffer
   at 145513B, and a MOVEW at 001765B (level 1, PT 7, APT 2) copies two words to the caller's X.
3. After the copy, function 7 clears the word: P=066070B `STZ ,B -74`.

So MON 321B function 7 returns the last command error SINTRAN reported and then sets it back to 0. NOT VALIDATED:
where the second word (3) comes from (144105B was not watched), the error routine's entry point and name, and the
answer after other failing commands.

The 143B answer (D = T = 52B in round 57, 1 on lane 2) is the terminal number: round 57 ran on terminal 42, and on
sintranx's Console the answer is 1. SAME.

**PICDISP-02's leading bytes.** The program calls MON 113B (current time) with A=107614B, and that word holds 1,
so SINTRAN writes the seven time words at 000001B..000007B, over the start of the text it then prints. The printed
bytes are the low bytes of the seconds, minutes and hours words: round 57 (13:41:56) `8` `)` CR, lane 2 (09:35:46)
`.` `#` TAB, both after the same `+`. Same call, same registers, same place. SAME.

**Files the root does not have** (none is on any catalogued floppy; nothing copied): `PICASSO-DABAS:DATA`;
`TAG-NAMES-01, -02, -03, -05, -06, -11, -12, -22:TAGN` (07..09 are under RT); the NDPF file UE-MEMAIN-C03 opens.

Lane-2 runs: `~/insn-lane/sof/{SYS,OTS,UEM}` and `~/insn-lane/dbg/run` (transcripts and MON traces).

## 11. Round 57's 17 "END OF FILE at load" rows on lane 2, same user (2026-12-23)

Each file is the root's copy (`~/ts57-work/root-src`), put on lane 2's pack under the row's user and started with
`LOAD-BINARY NAME` as that user. None of the 17 is on a catalogued floppy. Lane 2 printed `END OF FILE` for every
one: all SAME. The reason was read by walking each file the way ndmonlib's loader does (`mon_binary.c`: six-digit
octal numbers until 125001B, the start address, bytes until `!`, the block address, the word count, the words,
the checksum), which follows the S3CP code it cites.

| Cause | Rows (user) | What the file holds |
|---|---|---|
| A. No octal preamble: the file starts with zero bytes and `!` (RTC: binary words), so no 125001B is ever read and the file ends while the loader still looks for it | ENCOS-SER-B0/B1/B2/B3-B01, ENCOSE0-DUMP, XDA0002 (UTILITY); TCP-SER-B0/B1/B2/B3-D02 (TCP-IP); FS (RONNY); DMAC-1915G, RTC (BPUN-FILES) | 13 files, 124 to 131205 bytes |
| B. The block's word count reaches past the file | RONNY (SYSTEM): count 150000B, file has 43814 words, 18870 bytes short; CONFIGURATIO-C08 (RONNY): count 055314B, 550 words, 45390 bytes short; INSTRUCTION-B (BPUN-FILES): count 054731B, 22041 words, 1922 bytes short; MEMTOF-2326A (BPUN-FILES): count 002000B, 64 words, 1922 bytes short | 4 files |

For Question 61 (the page tail past the byte count): none of these 17 is such a case. Group A has no preamble at
all. In group B the missing bytes do not fit in the rest of the file's last page either: RONNY is 43 full pages,
INSTRUCTION-B has 538 bytes left on its last page against 1922 missing, MEMTOF-2326A 1484 against 1922, and
CONFIGURATIO-C08 lacks 45390. Keeping whole pages would not make any of them load. NOT VALIDATED: what the disc
copies hold past their byte count; these files are not on any catalogued floppy, so it was not read.

Lane-2 runs: `~/insn-lane/eof/{UT,TCP,RON,BPF,SYS}/transcript.txt`.

## 12. Round 57's 24 "SINTRAN error" rows (2026-12-23)

Round 57's first lines for these rows (`~/ts57-work/res-r57-*.json`) were compared with round 56's
(`~/ts56-work/res-r56-*.json`), whitespace folded. 22 are the same text. UE-PSERVER-C03 differs only in its time
stamp (11:52:32 against 13:52:10), and INSTALL-FH-C01 only in the CPU-MIN column of the
`LOG.NO USER MODE CPU-MIN ...` table it prints first (0 against 1, in the row for log number 15). sintranx's text for these rows did not change, and lane 2 is the same
machine, so the lane-2 comparisons in section 9 stand for round 57: the same results, the same causes (start
registers for F32-MAC-1628C, files the pack lacked for UE-PSERVER-C03 and TCPP-D02, the bare-name start for
TEST-REAL). TCPP-D02's error block is now there too (section 9, rerun on the rebuilt sintranx), STAR-TREK and
TRON-48-NO are in section 9's end note, and DMAC-1915E is in section 2. OR-INVEDIT-C00 is with the silent-rows lane
(its silent-rows page). No new difference, nothing to route.

## 13. Round 57's "prints nothing" rows whose text changed (2026-12-23)

Split with the silent-rows lane: it keeps the rows it compared on lane 2 for round 55 and the rows that differ from
round 56 only by the USER BREAK address or a leftover `OK @`. This section has the 10 whose printed text changed
from round 56 (`~/ts55-work` is gone, so round 56 was the base). Each was run on lane 2 as the row's user with the
root's own `:PROG` put on the pack, typed on the console (terminal 1), then HELP after 240 s, then ESC after 60 s.
Each row has a boot of its own where needed: SNA-3270-SW-C032 and OR-ADUTILITY-C00 ignore ESC on lane 2, so a row
typed after them goes to the program, not to SINTRAN. Runs: `~/insn-lane/pn/*/transcript.txt`.

| Group | Rows | Lane 2 | Result |
|---|---|---|---|
| Same text | ECHOUD, PC-FT-B00 (from its own boot, echo checked whole; the `C-FT-B00` echo was in an earlier boot where the name went into SNA-3270, which had not let go of the terminal), NFS-PLACE-PC-A00, SNA-3270-SW-C032 | ECHOUD `SLinit status 20229`; PC-FT-B00 `NO ROUTINEERROR HANDLER, ERRETURN=041677B`; NFS-PLACE-PC-A00 `NO SUCH USER NAME IN MAIN DIRECTORY` and `NFSPC RT : Error 39D` (sintranx sends the second line to the Console, its terminal 1, which is where lane 2's run was typed); SNA-3270 the same `PL10\PL20\PL30\PL40\` screen and, on HELP, `Denna funtion kan ej anv{ndas (nu) UeFel Avbrott` | SAME |
| Break address only | UE-FUNC-NO-B01 | HELP echoed, ESC `USER BREAK AT 2176B` (sintranx 113566B) | SAME, address |
| ESC ignored | OR-ADUTILITY-C00, OR-DISPLAY-C00 | nothing; ESC gives no answer at all. sintranx round 57 ends the program on ESC and runs the typed-ahead HELP (`@HELP COMMAND:`); round 56 gave nothing, like lane 2 | the loop group's ESC answers, already open as BUGS M129 |
| CLEAR-DEVICE command | CLEAR-DEVICE | `LOGICAL UNIT NUMBER (OCT):`, then HELP gives `ILLEGAL PARAMETER` and `@` | DIFFERS: sintranx answers `CLEAR-DEVICE: not done: CLEAR-DEVICE with a parameter of this form (not measured)`. sintranx runs its own command here (no MON log for the :PROG). Lane 2's answer for a parameter that is not a number is now measured |
| Ends at once on sintranx, keeps running on lane 2 | UE-RUN-NO-B02, UE-PMAN-NO-B00 | no text; ESC `USER BREAK AT 2176B` after 5 minutes | not settled, see below |

UE-RUN-NO-B02 and UE-PMAN-NO-B00, lane 2 with `ND100X_GUEST_MON_TRACE=1` against round 57's sintranx MON logs: the
calls match up to MON 143B. There, sintranx answers D=T=17B (UE-PMAN: 67B), the runner's terminal, and X=22B.
Lane 2, typed on the console, answers D=T=1 and X=11B. The program then calls MON 13B with that terminal number.
sintranx goes on to 263B, 16B and its output; lane 2 goes back to the program's first call (MON 34B) and repeats
the same 34B..13B run 38753 times in 5 minutes. The two runs were on different terminals, so this does not show a
sintranx defect yet. The X answer (22B against 11B) is NOT VALIDATED as to meaning. To settle it, both sides need
the same terminal: sintranx on its Console (terminal 1), or lane 2 on a terminal other than the console.

## 14. UE-RUN-NO-B02 and UE-PMAN-NO-B00 on the same terminal; ESCAPE in the 323B loop (BUGS M129), lane 2 (2026-12-23)

**Same terminal.** Both rows were run again with both sides on terminal 1: sintranx on its Console (`~/m2-sxpin`,
sintranx 6dacbf0, md5 6f7d2ef7..., port 5972, a private copy of `~/sintranx-test/root`), lane 2 on its console.
Both machines then run the same loop and neither program ends: 34B, 312B/321B, 260B, 262B, 143B, 13B, then the
program's first call (34B) again (sintranx: 132792 rounds for UE-RUN-NO-B02 and 196135 for UE-PMAN-NO-B00 in about
5 minutes; lane 2: 38753 rounds for UE-RUN-NO-B02). Round 57's "ends at once" came from sintranx running on the
runner's terminal, not from a defect. Two things differ:
- MON 143B: D and T are 1 on both sides, but X comes back 22B on sintranx and 11B on lane 2. The first differing
  answer. The meaning of X is NOT VALIDATED.
- ESCAPE during that loop (which makes no 323B): lane 2 breaks, `USER BREAK AT 2176B` for both programs; sintranx
  prints nothing.
Logs: `~/insn-lane/sxc/log-*/head.LOG` (first 3000 lines; the full logs were 600-700 MB), `~/insn-lane/pn/TR`, `TP`.

**ESCAPE in the 34B/33B/27B/323B loop.** Lane 2, each program as its row's user with the root's :PROG, ESCAPE typed
240 s after the name and then every 30 s, with an instruction stop at ESCAP 007050B (resident common code; the
L07 carve, NDInsight `TERMINAL-ESCAPE/README.md`) through the nd100x debugger on port 5974. Every stop was on level
12 (PIL 14B), P=007050B, L=055135B (the call at 026-S3IMPIT 055134B), B=146045B (terminal 1's input datafield),
D=033B. The words were read in data space (`D:`); the carve's offsets are octal:

| Program | ESCAPEs in the program | Broke | CESCP B-16 | DFLAG B-12 | LAST B-7 | B+0 | B+1 | B+3 | B+22 | B+24 | FLAGB B+42 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| IR-EDIT-SW-G03 (NOTIS) | 1 | yes, `USER BREAK AT 37313B` | 33 | **0** | 33 | 53607 | 53622 | 114040 | 2 | 23337 | 40 |
| OR-ADUTILITY-C00 (SYSTEM) | 5 | none | 33 | **20000** | 33 | 53607 | 53622 | 114040 | 2 | 23337 | 40 |
| OR-DISPLAY-C00 (SYSTEM) | 5 | none | 33 | **20000** | 33 | 53607 | 53622 | 114040 | 2 | 23337 | 40 |

(IR-EDIT-SW-G03's 4 later ESCAPEs were typed at the `@` after its break, so they are not counted.) In 11 of 11
the only word that differs is DFLAG bit 13 (5IESC): set, the ESCAPE is kept as a byte and nothing breaks; clear,
it breaks. B+3 bit 11 is set in all, so ESCAP takes word 1 of the block at B+0 (53607B) for its first test; that
word was not read. FLAGB bit 8 is clear in all.

The MON trace (`ND100X_GUEST_MON_TRACE=1`) shows OR-ADUTILITY-C00 and IR-EDIT-SW-G03 (OR-DISPLAY-C00's trace was not compared) making the same calls up to the loop and the
same loop afterwards. The first registers that differ: at the loop's first 27B and 323B, D=6 in OR-ADUTILITY-C00
and D=0 in IR-EDIT-SW-G03 (A=3, T=47B, X=26B in both). Whether that D is what leaves 5IESC set is NOT VALIDATED;
by the 323B carve, ESPLRE clears 5IESC only when it was clear on entry, so once something sets it before a 323B,
it stays set through the loop. Which call set it in the two OR programs was not found. Runs: `~/insn-lane/esc/`
(`*.dap` = the readings, `*/emulator.err` = the MON traces, `*/transcript.txt`). Sent to MON lane high.

## 15. Round 57 "prints nothing" reruns, second half (job29-job35 of the silent lane's split), lane 2 (2026-12-23)

Lane 2, one boot per job, each row as its user with the root's :PROG, `SET-TERMINAL-TYPE 1,93`, the name, 300 s,
ESCAPE twice; every typed line echo-checked. The silent lane's command files (job29 to job35); runs in WSL
`~/insn-lane/r57re/jobNN/transcript.txt`. Rows in progress are added as their boots end.

| Row (user) | Lane 2 | Against round 57's sintranx (nothing printed) |
|---|---|---|
| PICDISP-04 (OTS-CRS-SOURC-1) | nothing in 300 s; ESCAPE gives `@` | SAME |
| WERRA-TEXT-PROC (OTS-CRS-SOURC-1) | In job29, typed after PICDISP-04 in the same boot: `ERROR 24 AT 120312; PRIVILEGED INSTRUCTION` at once (the file's word at 120311B is 160003B, IOT 3; SINTRAN prints the address after the instruction). In a boot of its own (`~/insn-lane/r57re/wtrace`, MON trace on): nothing; one MON 34B from 120146B (in A=074000B D=000124B T=000001B, back P+1 unchanged), then a loop at 120152B (124000B, which nd100x's disassembler reads as JMP with displacement 0); ESCAPE: `USER BREAK AT 120152B` | SAME when run alone: sintranx 8b76e8c (`~/m3-sxpin`) makes the same one MON 34B and gives `USER BREAK AT 120152B`. Its 34B came in with D=0 T=0 where lane 2 had D=124B T=1, without changing the path. What the earlier PICDISP-04 run left behind that sent lane 2 on to 120311B is NOT VALIDATED |
| FMAC-1920C (SYSTEM) | nothing; ESCAPE: `USER BREAK AT 75766B` | SAME |
| INST-BG-500-C02 (SYSTEM) | nothing; `USER BREAK AT 104130B` | SAME |
| INSTALL-TLX-B01 (SYSTEM) | nothing; `USER BREAK AT 1171B` | SAME |
| MAKEDRL-F02 (SYSTEM) | the `@` back at once, no text | SAME |
| NFS-FSTAD-A00 (SYSTEM) | `Return status from TAD-LOGIN module:` / `Terminal access not running or unknown port name`, then `@` | DIFFERS, parked: XMSG terminal access (TAD), cause not traced |
| OR-UTILITY-C00 (SYSTEM) | nothing; ignores ESCAPE (the 5IESC case of section 14) | SAME |
| FTP-SERVER-C07 (TCP-IP) | nothing in 300 s; the first ESCAPE: `NO ROUTINEERROR HANDLER, ERRETURN=000056B` | SAME (silent); ESCAPE compare parked (network, Phase 4) |
| TELNET-SERV-B05 (TCP-IP) | nothing in 300 s; the first ESCAPE: `TN: MtResMb : 000025B: You are not authorized to do this`, `--- TELNET-SERVER ABORTED ---`, `USER BREAK AT 12231B` | SAME (silent); ESCAPE compare parked (network, Phase 4) |
| UE-LOGIN-NO-B00 (USER-ENVIRONMENT) | nothing; ignores ESCAPE | SAME |
| COS-FA-SERV-E04 (UTILITY) | nothing; `USER BREAK AT 37313B` | SAME |
| COS-XFTRA-E02 (UTILITY) | nothing; `USER BREAK AT 57163B` | SAME |
| OWS-MAIN-B00 (UTILITY) | nothing; ignores ESCAPE | SAME |
| X25-CLEAR-C00 (X25-NETWORK) | the `@` back at once, no text | SAME |

The rows typed after a program that ignored ESCAPE (OR-UTILITY-C00, UE-LOGIN-NO-B00, OWS-MAIN-B00) and job31's eight rows
(its boot was broken by an edit of `lane2-commands.sh` while it ran: `syntax error ... line 135`) were run again, one boot per
row (`~/insn-lane/r57re/r1` to `r17`), all echo-checked clean:

| Row (user) | Lane 2 | Against round 57's sintranx (nothing printed) |
|---|---|---|
| PG-JULIE-K66, PG-PAGINATE-K66, PG-UTILITY-K66, TLX-RP1-B00, PG-BATCH-2-K66, PG-BATCH-3-K66 (SYSTEM); UE-MEUTIL-NO-B01, UE-PMAN-EXT-C03 (USER-ENVIRONMENT); OWS-UTIL-B00 (UTILITY) | nothing in 300 s, nothing on ESCAPE | SAME |
| UE-RENAME-A01, UEER-RENAME-D00 (SYSTEM); UE-MEMAIN-NO-B01 (USER-ENVIRONMENT) | nothing in 300 s; ESCAPE gives `@` | SAME |
| Z (SYSTEM) | an empty line and the `@` at once | SAME |
| LOAD-BINARY XMSG-KERNEL-L03 (UTILITY) | nothing; `USER BREAK AT 107224B` | SAME |
| XBU0001R (UTILITY) | `XBU0001R, Text=Rutinfel, status=21` at once, then `@`. With the MON trace (`~/insn-lane/xbu/l2`): MON 34B, then MON 315B from 027526B (in A=004052B D=3 T=4 X=004056B) comes back P+1 with A=000025B: that 25B is the "status=21" | SAME on sintranx 8b76e8c (`~/m3-sxpin`, `~/insn-lane/xbu/sx-monlog.txt`): the same text, and the same MON 315B (LAMUFunction) with the same inputs answers "error 25B", A=000025B. Round 57's silence came from an older build |
| XMSG-FIDO-L03 (UTILITY) | `XMFIDO: ` / `Set_Privileged, position: 2, error # 16920` / `XMFIDO:  ABORTS, cannot initialize.`, then `@` | DIFFERS, parked (XMSG) |
| TCCOM (SYSTEM) | `Reading from socket 0`..`3`, `SLrecv data error = 47403[TCCOM]:`, `(tail) start is odd number`, `Duplicated message`, over and over (50268 lines by the end of the boot). The runner does not look at the screen during its 300 s wait, so whether it began before ESCAPE is NOT VALIDATED | DIFFERS, parked (network, Phase 4) |

## 16. Two things found about the dap-debugger MCP tool on lane 2's nd100x (2026-12-24)

Found while trying to read DFLAG (terminal 1's input datafield word 146033B) around OR-ADUTILITY-C00's first MON 323B, with
nd100x's debugger on a private port and the dap-debugger MCP tool. The point itself was dropped by MON lane high (M129 has what it
needs), so neither is chased further here.

1. **`dspace:ADDR@N` did not read through level N's page table.** At a stop on level 1 (the program's MON 323B at 000303B) and at a
   stop on level 14 (072175B, PT 10, APT 7), `dspace:0xCC1B@12`, `dspace:0xCC1B@14` and `D:0xCC1B` all gave C806, in a block that
   holds the text `UE-LOGIN'`. At a level-12 stop in another boot (a DFLAG write watch, EA=146033B, B=146045B), the same address gave
   0001. The tool's reply shows the address without the `@N`. nd100x's own `cmd_read_memory` (src/debugger/debugger.c) does take a
   PIL for `dspace`; whether the `@N` is lost in the MCP tool or on the way is NOT VALIDATED. The section 14 readings came from a
   separate DAP client stopped on level 12 itself, and are not affected.
2. **A condition on a memory watch is not applied.** A write watch on `dspace:0xCC1B@12` with the condition `bit 13 -> 1` stopped at
   a write that left 0001 (bit 13 clear). Stopping on every write (each echoed key writes DFLAG) held the CPU while keys were typed:
   the typed program name was lost in one boot, and the log-in failed in the next (`lane2-commands: no log in as SYSTEM`). The tool
   also refused an empty list or a register watch (`No valid data breakpoints could be set`), so the watch could not be cleared
   without disconnecting.

## 17. Round 57 vs round 58: the rows that differ only in terminal-1 text (2026-12-24)

The core lane's list `~/ts58-work/cmp-r57-r58-partial.txt` has 11 rows marked "on terminal 1". The text
compared is `term1` in `~/ts57-work/res-r57-*.json` and `~/ts58-work/res-r58-*.json`. The other 3 lines in
that file (CLEAR-DEVICE, ECHOUD, NFS-PLACE-PC-A00) are rows that changed state, not terminal-1 rows.

**Noise, 7 rows:** the text is the same apart from the clock time. These are ACC-S-32-203900A, ACC-S-48-203899B,
DEBUGGER-F01, DEBUGGER, FTPRT-D02, PO-PWRFAIL-D02 and XMSG-FIDO-L03.

**Real, 4 rows:** round 57 printed nothing on terminal 1; round 58 prints a runtime "Illegal monitor call" report.
Lane 2 has one boot per row, `~/insn-lane/r58/<row>`: 60 s after start, then ESCAPE.

| Row (user) | Round 58 sintranx | Lane 2 | Which is right |
|---|---|---|---|
| COS-COSP-VSX-E02:BPUN (UTILITY) | `Illegal monitor call`, `Monitor call number...142B`, BAK07.10261B | `ERROR 00 AT 10261; ILLEGAL MONITOR CALL` / `142`, then the same runtime report at BAK01.10261B | round 58 |
| COS-FSART-E02:BPUN (UTILITY) | the same, 142B at BAK09.20474B | the same, 142B at 20474B (BAK01) | round 58 |
| TCPP-D02:PROG (TCP-IP) | banner, then `Illegal monitor call`, `Monitor call number...125B` at BAK09.102321B | banner, `TCPP0-SOCKMAN No Eth. controller found in AIP-CONFIG file`, `TCPP: Audit: SLinit : 20229`, both twice; it runs until ESCAPE gives `USER BREAK AT 407B`. No illegal-call report | lane 2: sintranx DIFFERS at MON 125B ForceRelease, run as user TCP-IP |
| XMSG-XROUT-L03:BPUN (UTILITY) | 142B at BAK13.21661B | not run | parked (XMSG) |

Two things are NOT VALIDATED: whether the BAK segment number (01 on lane 2, 07/09 on sintranx) matters, and
whether lane 2's `ERROR 00 AT` line is also on round 58's user terminal.

## 18. Round 58's 22 "SINTRAN error" rows on lane 2 (2026-12-24)

The rows come from `~/ts58-work/res-r58-*.json` (the start text). Lane 2 has one boot per row, `~/insn-lane/se/<row>`,
with only the program file put on the pack. The row's command was typed, then 60 s of waiting, then ESCAPE.

**SAME, 13 rows:** the same error at the same address. ERROR 24 (privileged instruction):

| Row | Address |
|---|---|
| ACCOUN-SERV-PROG | 67402 |
| COP-VERIFY-H00 | 11512 |
| FILE-MAN-EN-C00 | 1404 |
| FLOPPY-FU-1986F | 5073 |
| MCOPY-HP-1650G | 5725 |
| WINCH-TO-FLO-E00 | 54214 |
| DS-BDSEG-D04 | 17505 |
| DS-DDSEG-D04 | 72235 |
| FLOPP-TO-WIN-E00 | 60037 |
| FLOPPY-MON-H01 | 3 |
| INSTALL-FH-C01 | 24373, after the same user list and File Handling notice |

ERROR 14 (outside segment bounds, page 100): DEBUGGER-F01 and DEBUGGER, both at 7.

**Section 17:** COS-COSP-VSX-E02 and COS-FSART-E02 are SAME (MON 142B). TCPP-D02 DIFFERS: sintranx reaches MON 125B
and lane 2 never does. MON lane low traced it on lane 2 (`~/mlow-tcpp/run`) and holds it.

**Parked (XMSG/TAD), 2 rows:** XMSG-XROUT-L03 and COS-TADADM.

**Already compared on other pages, 2 rows:** `dmac-f32-error24-lane2-2026-12-17.md` covers both.
- **F32-MAC-1628C:** ERROR 24 at 145316 on sintranx, at 145622 on lane 2 here. That page's section 4 has the core lane's lane-2 breakpoint run.
- **DMAC-1915E:** both machines print `* DMAC-1915E *` and wait for input. On sintranx the error comes after HELP is typed; this lane-2 run typed nothing.

**Not settled, 2 rows:**
- **UE-PSERVER-C03:** both end with `ERROR 00 AT 146252; ILLEGAL MONITOR CALL` / `105`. The text before it differs: sintranx gives
  "ISAM error ... Open User Profile Database ... 56B No such file name", lane 2 "Cannot open the error message file:
  UE-ERMSG-EN-D:ERR". This lane-2 pack lacks the user-environment files, so the text is NOT a fair compare.
- **TEST-REAL:DOM:** typing the bare name on lane 2 gives `NO SUCH FILE NAME`, because an ND-500 domain is not started that
  way. NOT COMPARED: sintranx gives `"(SYSTEM)FORTRAN-LIB-K02:SEG"` / `FREE SEGMENT NOT FOUND`.

## 19. TEST-REAL:DOM and UE-PSERVER-C03, compared properly (2026-12-24)

**TEST-REAL:DOM: SAME.** Lane 2 ran as SYSTEM, with the domain put as `SYSTEM/TEST-REAL:DOM` and started as
`ND TEST-REAL`, the form in `core-round33-2026-12-14.md`. Run folder: `~/insn-lane/tr`.
- Lane 2 prints `"(SYSTEM)FORTRAN-LIB-K02:SEG"` / `FREE SEGMENT NOT FOUND`, the same as sintranx round 58.
- This also measures core-round33's open case, a SYSTEM domain started by SYSTEM: the name keeps the `(SYSTEM)`
  prefix. It is not printed bare.

**UE-PSERVER-C03: the difference is in the files, not in a monitor call.**

Lane 2 ran on a copy of the NOTIS lane's pack, which has User Environment installed: `~/notis-lane/base/wp1w-dsid-rg.img`,
md5 438d034f474a62de81c245de9ff4f552, unchanged after the runs. User USER-ENVIRONMENT, MON trace on, folder `~/insn-lane/uept`.
- Lane 2 prints `UE P.SERVER: Error in:` / `You must be user SYSTEM when running in back-gr.` / `You are not authorized to do this`.

sintranx ran on 8b76e8c (`~/m3-sxpin`), on a copy of `~/sintranx-test/root`, with the MON log in `~/insn-lane/uesx/sx-monlog.txt`.
- sintranx prints `ISAM error in: UP Isopf: Open User Profile Database` / `000056B: No such file name`, as in round 58.

Both machines end with `ERROR 00 AT 146252; ILLEGAL MONITOR CALL` / `105`.

The call lists part at the program's first MON 50B (from 153155B), the same call with the same inputs on both:
- On sintranx, `(USER-ENVIRONMENT)UE-LOG-FILE:DATA` answers error 56B (no such file name).
- Then both MON 220B calls (from 146366B), for `(USER-ENVIRONMENT)UE-IS75B-POOL:DATA`, also answer 56B.
- On lane 2 the open works, and the file is read (76B, 117B) and closed (43B).

So the sintranx test root lacks the data files that the User Environment install creates. The row cannot be compared
until a sintranx root has the same User Environment files as the lane-2 pack.

Not validated: whether lane 2's "must be user SYSTEM" check would also stop the program on sintranx once those files exist.
Status: waits on the UE install. When the application lane's UE installer finishes on sintranx and writes those files, run this row again. Per the NOTIS lane (its run l2/nwp3), SINTRAN normally starts the server with
`@MODE (USER-ENVIRONMENT)UE-LOAD:MODE,,,` and then `UE-FUNC-C START-PROFILE-MANAGER`, not by typing its name; that run
printed "UE P.server is started". The UE error-message files are under SYSTEM on that pack. For the rerun, use a copy of the NOTIS lane's fully set-up
lane-2 pack, `~/notis-lane/base/wp1w-ue1.img` (md5 b4f8d613dedcfacd4201ffde03a18d03). On it the profile server is
already started.

Later: the core lane reports that sintranx m7 now prints the same lines as lane 2 for UE-PSERVER-C03. See that row on
the plan page (plan commit 840c2e569). That is the core lane's measurement; this page has not run it again.

## 20. Round 58's 25 "stop on a file" rows on lane 2 (2026-12-24)

Method as section 18: one lane-2 boot per row, `~/insn-lane/sf/<row>`. Each row's start text was compared with round
58's (`~/ts58-work/res-r58-[12].json`), ignoring clock times.

**SAME, 23 rows:** ACC-S-48-203899B, ACC-S-32-203900A, DATABASE-GENERAT, IN-LINK-XX-B01, IN-CONV-XX-A03,
IN-NLL-XX-H02, INSTALL-DS-D, MELD-LINKER, NORA-LINKER, NORA-FRANZ-LINK, PICASSO-LINKER, IDB-SIMULATOR, and PICDISP-01,
-02, -03, -05, -06, -07, -08, -09, -11, -12 and -22.
- On sintranx, both ACC-S rows print the runtime error report on terminal 1; lane 2 prints it on the program's own
  terminal, which is terminal 1 there.
- PICDISP-02 only looked different. The three bytes after `+` ^C are the clock's seconds, minutes and hours:
  - sintranx: MON 113B GetCurrentTime returns 013 006 020, and the program writes 013 006 020 (`~/insn-lane/sxrow/PICDISP-02`);
  - lane 2 (clock 09.35.17) writes 021 043 011, which is 17, 35 and 9 in decimal.

**The terminal type, 2 rows.** Lane 2 starts every terminal at type 0; the test root starts them at 93 (DEVICES.JSON,
question 54, kept on purpose). Both rows wait for a lane-2 boot with `SET-TERMINAL-TYPE 1,93` typed first; the memory
gate is holding it (commit 126-143 GB).
- **STAR-TREK (GAMES):** sintranx's MON 16B returns type 135B (93). The program then opens `DDB093:VTM` with MON 50B,
  gets 56B, and prints NO SUCH FILE NAME and the terminal-type list (`~/insn-lane/sxrow/STAR-TREK/sx-monlog.txt`).
  At type 0, lane 2 prints nothing for 60 s.
- **UE-MEMAIN-C03:** at type 0, lane 2 shows the terminal-type list; sintranx sets up its type-93 screen.

## 21. Round 58's "starts" rows on lane 2, round 1 (2026-12-24)

**Rows.** 103 rows start on sintranx in round 58.
- 16 are parked as XMSG/network: the 6 TCP-IP rows, XCOM-L02, COS-FAU-VSX-E03, NFS-PLACE-PC/-FS/-PM-A00,
  ECHOMA, ECHOUD and ECHOPL (socket SLinit), FINGER and SNA-3270-SW-C032.
- The other 87 ran on lane 2 in 21 boots (`~/insn-lane/st`, `jobs.txt`, one user per boot, up to 8 programs).

**Method.**
- Each boot types SET-TERMINAL-TYPE 1,93 first, because round 58 ran at type 93. Then each program is typed
  (LOAD-BINARY for :BPUN, `ND name` for :DOM), followed by 30 s of waiting and ESCAPE.
- The sintranx side is round 58's start text (`~/ts58-work/res-r58-[12].json`).
- The comparison (`~/insn-lane/st/compare.txt`) ignores clock times and dates, ESC and BEL characters, and the
  `ESC [ ...` screen sequences, which lane 2's transcript drops.
- Only the program file was put on the lane-2 pack.

**SAME, 35 rows:** TNCT-2039B, CONVERT-DOM-A03, XKATTEJAKT, SPILL-32, TRON-48-NO, KERMIT, TPE-MON-100-B00, CASTLE,
OEA-AREAS-A00, OES-MAIN-A00, IR-SPADOK-SW-G03, TF-LIB-COMPRESS, BACKUP-SYSTEM-B, FM-SIN-EN-C01, GREP, INST-BASY-I05,
INSTALL-GAMES-NO, INSTALL-UNIQ, STOP-OSEBERG, ADA-INST-DD-A00, GPM-2365B:PROG, NC-A06, DRAW-PDRIVER-B04,
ER-S3WD-LOG-D01, P-BACKUP-25I, BACKUP-SERV-I05, ERFAR-S, PC-FT-B00, XIN0001U-A00, TO-B06, GPM-2365B:BPUN,
TPE-MON-100-B01, STAR-TREK, plus IR-UPDATE-SW-G03 and UE-INST-C07 (only the printed date differs).

STAR-TREK needed its terminal table `DDB999-G02:VTM` on the pack, in boot b19; sintranx opens it as `DDB999:VTM`.
UE-MEMAIN-C03 (section 20) is SAME at type 93: the same screen set-up and `Open NDPF file` / 46D / NO SUCH FILE NAME.

**DIFFERS, real, 3 rows: the CPU type.** Lane 2 runs as an ND-120CX; sintranx answers MON 262B as an ND-100, the word
the MON lane low found for TCPP-D02. This is not a sintranx defect, and nothing gets built for it. sintranx's default
is the ND-100/CX 48-bit, per Ronny's answer to Question 26. Plan-page Question 66 (an ND-120 machine file in the test
root, which only Ronny can approve) blocks these three rows, and the core lane is adding them to its evidence.

| Row | Lane 2 | sintranx |
|---|---|---|
| SYSTEM-CONFIG (N500-USER-TEST) | `Local CPU......: Illigal !!` | `Local CPU......: ND-100/CX - 48 bit` |
| NEW-SYSTEM (SYSTEM) | `Computer : ND-120 with 48 bit floating point arithmetic` | `Computer : ND-100 with 48 bit ...` |
| MULTI-FUNCTION (SYSTEM) | `Computer : Commercial extended (CE)` | `Computer : ND-100 with 48 bit ...` |

**Not settled, 50 rows.** Their lane-2 run is not a fair compare. Three reasons:
- **The boot was spoiled.** A program before them kept the terminal, so their command reached that program:
  - b07 after OEA-AREAS-A00, where the echo is `@EC-MAIN-A00`;
  - b10 after BG-UI0-EN-C04, then `No such command`;
  - b13 after FM-SIN-EN-C01, then nothing;
  - b20 after TPE-MON-100-B01, then NO SUCH FILE NAME.
- **The pack lacks what the program needs:** NOTIS segments (`NO SUCH SEGMENT NAME`), BM-FILERE-XX-B02:SEG, files
  (SPRINT error 56, FILE-MAN error 46 against 59, ZSB0001 `Error in read`), UE set-up (UE-LOGIN, UE-RUN,
  UE-FUNC, UE-MENU, NCALC, WP-MAIN, NOTIS-DS) or a floppy directory (UE-INSTALL-C).
- **The text is longer on one side:** SPILL-48 and BACKGAMMON start the same but print more on sintranx within the time.

The rows are listed in `~/insn-lane/st/compare.txt`. Round 2 runs each of them alone. A NOTIS row runs on a copy of
the NOTIS lane's NOTIS/UE pack, and any other row with its user's whole folder put on the pack.

## 22. RT-LOADER's DUMP-SEGFILE-BITMAP, carved from the lane-2 pack (2026-12-24)

Source: the lane-2 base pack. The RT-loader is two SINTRAN segments on it (`ndtool --segments`):
`037 S3RTD` (base 000000, holds the command texts and the loader's data) and `004 S3RTL` (base 030000, holds the
code). Names are from the L07 `RTLO-SYMBOLS` list (NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/L07`). The pack is
SINTRAN version L, and every name below lands on code or text that fits it.

**Marking:** **[C]** = carved, read in the bytes. **[G]** = a guess, NOT VALIDATED.

### Where the command is

- [C] The command table is in S3RTD. Each entry is three words: a flag, the text address, and the handler address.
  The entry at 002241-002243 is `000000 003456 053010`, and the text at 003456 is
  `DUMP-SEGFILE-BITMAP  (<SEGMENT FILE NO.>) (<OUTPUT FILE>)`.
- [C] The handler at 053010 is `DUBIC` (RTLO `DUBIC=053010`). It runs to 053211 and returns with `JMP I ,B 154`.
  Its pointer pool is 053212-053230.

### Where the bit map comes from: no MON call in the command itself

- [C] `DUBIC` has no MON instruction. It reads a bit map that the loader already holds in its own memory:
  - `SGTBI` (001171) is a table of word addresses, indexed by segment-file number. The map for file `n` is the words
    from `SGTBI[n]` up to, but not including, `SGTBI[n+1]`. On disc, `SGTBI[0]` = 013510 and the rest are 0.
  - `SIZF` (001145) holds the number of pages in each segment file. It is 0 on disc, and 0 also means
    "not defined".
- [C] `MAPR` (041077) builds the map. It is called from `7LOAD` and `INBDR`, which is when the loader starts. Step by step:
  1. It fills the buffer 013510-023510 with 177777, so every page reads as used.
  2. For each file 0-4 it sets `SGTBI[n+1] = SGTBI[n] + ceil(SIZF[n]/16)`.
  3. It calls `ISMAP` (041046), which clears the bits for pages 0 to `SIZF[n]`-1, so those pages read as free.
  4. It walks the segment table and calls `SSEGM` (040776) for each entry. `SSEGM` reads three words of the entry
     with `LDATX 3`, `LDATX 4` and `LDATX 5`, and sets the bits for those pages back to used. [C] Word 5 shifted
     right 13 gives the segment-file number, and an entry is skipped unless that number is below 3.
     [G] Word 3 is the length and word 4 is the first page: this is read from how the loop uses them. What
     `LDATX` reads (which memory, which page table) is NOT VALIDATED. Which flag bits `MAPR` tests before calling
     `SSEGM` (041163-041172) is NOT VALIDATED.
- [C] Page `p` is bit `p & 15` of word `p >> 4`. A bit that is 1 means used.
- [C] `SIZF[n]` is written in `FOPEN` (042320). For each file 0-3 that has an entry in `SGFTA` (001206):
  - it opens the file (`OPENF`) and gives MON 76B (SETBS) at 042370;
  - it reads word `+24B` of a record with `DLOAD` (041601), and stores the low word in `SIZF[n]`.
  - [G] That record is the file's object entry, and word 24B is its page count. NOT VALIDATED: the routine that
    fills the record is reached through `004177`, which has no RTLO name.

### What `DUBIC` does, in order

1. [C] It reads the segment-file number with the prompt text `TPSGF` (010552, `SEGMENT FILE NO.: `). It calls the
   routine pointed to by B+145 for this.
   - [G] That routine is the loader's parameter reader.
   - The two characters `IO` stored in front of the prompt text are NOT VALIDATED: they may be flag bytes, not text.
2. [C] Bit 1 of B+15 picks the mode:
   - **Bit 1 is 0 (one file):** the number must be 0-3, or the command takes the error exit `JMP I ,B 144`.
     A negative number fails `JAN`; for the upper limit, `SKP IF DT GRE SA` with T=3 means 3 >= number.
   - **Bit 1 is 1 (every file):** the number is set to 0, and files 0, 1, 2 and 3 are done in turn.
   - [G] Bit 1 is set when no number was typed. NOT VALIDATED.
3. [C] It calls `RSFIL` (040526), stores the result in B+12, then calls B+123.
   - `RSFIL` is a wrapper: it calls B+166 with A=B+11, T=B-27, X=B+64.
   - [G] What `RSFIL` reads, and whether B+123 starts a new line, is NOT VALIDATED.
4. [C] For each file, if `SIZF[n]` = 0, it prints `TSFNU` = `$SEGMENT FILE NO.`, then the number in octal (`NOCTU`,
   T=3), then `T2SFN` = ` NOT DEFINED$`, and moves on to the next file.
5. [C] If the file is defined and the mode is "every file", it prints the header `TSFNO` = `SEGMENT FILE NO:`, then the
   number (`NOCTU`, T=2). In one-file mode no header is printed.
6. [C] The rows. Each bit-map word is shown as one octal value (`OCTO`), eight words to a row.
   - Before every eighth word, starting with the first, it calls B+123 and prints `word_index * 16` (`SHA 4`), which is
     the first page of the row, in octal (`NOCTU`, T=5). A row covers 128 pages.
   - [C] The printed word is the map word with its bits MIRRORED. Bit k of the map (k = 0-15) is tested with
     `EXR 175205+10k`, and a used page sets bit 15-k with `EXR 174371-10k`. So the octal value reads from left to right
     in page order, and a 1 means used.
   - [C] The words beyond the file's size stay 177777 (step 1 of `MAPR`). They print as used and are not counted as
     free.
   - [G] B+123 is the newline. How `OCTO` pads its number, and the spaces between words, are NOT VALIDATED.
7. [C] While walking the rows it keeps three counts:
   - the free pages (B-172, plus 1 for each 0 bit);
   - the current free run (B-173, plus 1 for each 0 bit, set to 0 on each 1 bit);
   - the longest run (B-171, updated on each 1 bit and once more after the last word).
8. [C] Then the three totals:
   - `TXXSZ` = `$NUMBER OF PAGES IN SEGMENT FILE:`, then `SIZF[n]` (`NOCTU`, T=6);
   - `TFRPA` = `$FREE PAGES ON SEGMENT FILE:     `, then the free count (`NOCTU`, T=6);
   - `TLASE` = `$NUMBER OF CONTINUOUS FREE PAGES:`, then the longest run (`NOCTU`). [G] For this last one T is not
     set again, so its width is whatever T was left at. NOT VALIDATED.
9. [C] In "every file" mode, if the number is below 3 it adds 1, calls B+123 and loops back to step 4. At the end it
   calls B+123 and returns.

### Not settled by the carve

- [G] That `$` in the loader's texts means a new line when `MESS` prints them. NOT VALIDATED.
- [C] `DUBIC` never uses the `(<OUTPUT FILE>)` parameter. Where the output is sent is decided outside it.
  [G] The command layer decides it. NOT VALIDATED.
- Whether the numbers print as octal digits only, or with a `B`. `NOCTU` and `OCTO` were not carved.

These open points need the lane-2 run that MON lane low asked for. It needs three forms: no number, file 0, and the
form the NOTIS DS job types. The output must be read back byte for byte. `OCTO` (037553), `NOCTU` (037570), `MESS`
(037201) and the routines behind B+123 and B+145 can be carved next, if the screen leaves a question open.

## 23. Round 58's "starts" rows on lane 2, round 2: one row per boot (2026-12-24)

Round 2 ran the 50 rows that round 1 did not settle, one row per lane-2 boot, from 21:40 to 23:01. Each row's
sintranx side is round 58's start text, and the comparer is round 1's (CSI sequences, ESC, BEL and times stripped).
Each lane-2 boot got only the program's user folder (SYSTEM rows: the program alone). The NOTIS and
USER-ENVIRONMENT rows ran on a copy of the NOTIS lane's pack with NOTIS and USER-ENVIRONMENT installed. The per-row
result is in `~/insn-lane/st2/compare.txt` (WSL), and each boot's transcript is in `~/insn-lane/st2/rNN/`.

**23 rows did not run at all: my setup, not a result.** These are all the rows on the NOTIS/USER-ENVIRONMENT pack:
- r09-r12 (UE-LOGIN-C03, UE-MENU-C00, UE-FUNC-C03, UE-RUN-C03);
- r22-r40 (NOTIS-DS-SW-D04, WP-MAIN-N09, NCALC-S1-SW-D03, NOTIS-ID-B06N, TF-MAIN-N09, WP-PRINT-N09, DRAW0-B04,
  BG-PR0-EN-C04, DS-BACKUP-SW-D04, ID-SERVICE-B03, ID-TSSERVER-B03, BG-UI0-EN-C04, DS-SERVICE-D04, DS-SUPPORT-D04,
  ID-SETLNG-1-B03, ID-USSERVER-B03, IR-MAIN-SW-G03, IR-SERVICE-SW-G3, NOTIS-BG-SW-B02).

That pack's terminal 1 starts in the USER-ENVIRONMENT login, which shows "Available terminal types are:" and then
`Projektl|senord :`. My typed commands went into that form, never to `@`. Every one of these boots ended with
`NO USER` and `lane2-commands: no ENTER prompt after ESCAPE` (rc 2). They need a start that gets through the
USER-ENVIRONMENT login first.

**The 27 rows that ran: 14 SAME, 13 DIFFERS.**

SAME: ACCOUNTS-2183A, F32-EXTR-2232B, LOOK-FILE-2244E (BPUN); BACKUP-SYS-I05, UTBILDNING, INSTALL-ADA-A00,
ND-500-MON-J, PLANC-100-C, CLEAR-DEVICE, IDB-XREF, OEC-MAIN-A00, OEV-VERIF-A00, SPILL-48 (PROG); BM-FILERE-B02 (DOM).

DIFFERS. Each row shows the first line that differs. A row marked **setup** shows a file missing on lane 2 that the
sintranx test files have, so it is not a fair comparison yet:

| Row | Lane 2 | sintranx (round 58) | Note |
|---|---|---|---|
| DUMPFL-2327A:BPUN | `BOOTSTRAP LOAD ADDRESS (FROM FILE): 066000 (OCT)`, then `** ERROR ** OCCURED DURING INBT FROM FILE!` | `... 002000 (OCT)`, then `ERROR 000056 OCCURED WHEN TRYING TO OPEN: FLOPPY-1` | The two read different bootstrap data. Which file, NOT VALIDATED. |
| PED-ENG-J:BPUN | `UE-ERRORS-ENG-A:ERR missing, PED terminated` | the PED screen | **setup**: that file is under SYSTEM in the test files, and the row put BPUN-FILES only |
| GRAFS:BPUN | ` - STACK OVERFLOW -      L=055702B` | `... L=057327B` | Both overflow; the return address differs |
| ZSB0001:PROG | ` ZSB0001> Error in read`, then `END OF FILE` | `END OF FILE` | Lane 2 has one more line. Which read failed, NOT VALIDATED. |
| BACKUP-H06:PROG | nothing for 60 s; after ESCAPE `NO SUCH FILE NAME`, `USER BREAK AT 2176B` | `BACKUP-SYSTEM / H06  87.01.17`, `Ba-sy:` | **setup** is likely: lane 2 says a file is missing. Which one, NOT VALIDATED. |
| UE-INSTALL-C:PROG | an echoed `COPY-FILE UE-INSTALL-C:PROG (210518:FL-US)UE-INSTALL:PROG` | `DIRECTORY NOT ENTERED` | Depends on a floppy directory |
| FONTLOAD:PROG | `USER BREAK AT    2176B` | nothing | |
| OR-MAIN-EN-C00:PROG | nothing | `NTX: NTX-EN-J:INIT- No such file name` | |
| BACKGAMMON:PROG | line 53 `Ditt kast er  3  og  4` | `Ditt kast er  3  og  2` | Dice; the first 52 lines match |
| SSY-SERVER-A05:PROG | `SPRINT server error:  56  (octal)` | `SPRINT Spooling System` and its screen | |
| FILE-MAN-NO-C00:PROG | `Errorcode:   46` | `Errorcode:   59` | |
| OEB-BCKUP-A00:PROG | `Feil 000312B. ...` | the backup form (`Sikkerhetskopi`) | |
| OEP-PERFO-A00:PROG | column 519: `Cause: Missing file(s) used by OEP.` | `Cause: Unexpected SINTRAN III error message (se below).` | **setup** is likely: lane 2 says files are missing |

None of these 13 is routed yet. In at least three, lane 2 itself says a file is missing, and the rest may have the
same cause: the lane-2 copy holds one user's folder, while the sintranx test files hold every user's files. So a
difference here is not yet proved to be a sintranx difference. The fair test is round 3:
- put every file the sintranx test files have for SYSTEM and the program's own user on the lane-2 copy (quota
  permitting);
- add the USER-ENVIRONMENT login step for the 23 NOTIS rows;
- route only what still differs.
BACKGAMMON's dice may come from a random seed; that is NOT VALIDATED.

## 24. GPM-2365B: the RETURN after `N` goes to the next read on lane 2 too (2026-12-24)

The application lane asked whether lane 2 keeps the RETURN typed after `N` at "CR/LF TO BE IGNORED ON INPUT?" for
the program's next read. It does. GPM's own calls (B=000201) from the guest MON trace (`~/insn-lane/gpm/run/emulator.err`), in order:
1. 1B at P=000006 gets 116B (`N`).
2. 1B at P=000233 gets 215B (the RETURN).
3. 50B at P=000305 takes the error return with A=57B.
4. 64B prints `AMBIGUOUS FILE NAME`.
5. 0B ends the program.

On screen, `OUTPUT FILE NAME: ` is followed by `AMBIGUOUS FILE NAME` at once, then `@`, with no more keys typed.
sintranx does the same (1B gets 215B, then 50B fails with 57B), so the row is real behaviour, SAME. The application
lane checked it and closed the row. GPM's first 1B at P=000006 appears twice in the trace, and why is NOT VALIDATED.

## 25. Round 3: the 13 DIFFERS rows again, and the NOTIS rows in a User Environment session (2026-12-25)

Run folder `~/insn-lane/st3`, one folder per boot. Results compared with sintranx round 58
(`~/ts58-work/res-r58-[12].json`) as in section 23, ignoring clock times; the comparison is `~/insn-lane/st3/compare.txt`.

**Set-up.** Each DIFFERS row ran on a copy of the lane-2 base pack with the user's own files and 20 SYSTEM files
that the pack was missing (no program files among them). The NOTIS rows ran on a copy of the NOTIS lane's pack
`~/notis-lane/base/wp1w-dsid-rg.img` (md5 438d034f474a62de81c245de9ff4f552), logged in to User Environment as SYSTEM
by the NOTIS lane's route (section 19), then left to SINTRAN with menu choice 7.

**Measured: ESC does not end UE-LOGIN-C03's form on lane 2.** After `(USER-ENVIRONMENT)UE-LOGIN-C03` the program shows
its log-in form (ND-210518-C03). ESC does not bring `@` back. The program names typed next land in the form's name
field, and the form answers `Okänt användarnamn/lösenord` (unknown user name or password).
Evidence: `~/insn-lane/st3/n00/transcript.txt`, lines 133-158. So every other NOTIS row ran in a boot of its own.

### The 13 DIFFERS rows

| Row | Result | First different line (lane 2 / sintranx) |
|---|---|---|
| PED-ENG-J:BPUN | SAME | - |
| BACKUP-H06:PROG | SAME | - |
| DUMPFL-2327A:BPUN | DIFFERS | `BOOTSTRAP LOAD ADDRESS (FROM FILE): 066000` / `002000`; then lane 2 stops with an INBT error at byte 2611, sintranx with `ERROR 000056 ... OPEN: FLOPPY-1` |
| GRAFS:BPUN | DIFFERS | `- STACK OVERFLOW - L=055702B` / `L=057327B` |
| ZSB0001:PROG | SAME (corrected, see "Inputs" below) | lane 2 prints ` ZSB0001> Error in read` before `END OF FILE`; sintranx prints it on terminal 1, not on the row's terminal |
| UE-INSTALL-C:PROG | DIFFERS | lane 2 prints `DIRECTORY NOT ENTERED` once; sintranx twice |
| FONTLOAD:PROG | DIFFERS | lane 2: `USER BREAK AT 2176B` (still running at the ESC); sintranx prints nothing |
| FILE-MAN-NO-C00:PROG | DIFFERS | `Errorcode: 46` / `Errorcode: 59`, both then `Error in texts` |
| BACKGAMMON:PROG | not comparable | the dice differ (`4 og 6` / `3 og 2`); the board before is the same |
| OR-MAIN-EN-C00:PROG | DIFFERS (see "Files" below) | sintranx stops on `NTX-EN-J:INIT- No such file name`; lane 2 printed nothing in 60 s |
| SSY-SERVER-A05:PROG | not comparable | lane 2: `000056B: No such file name` (a file missing on lane 2); sintranx: `000073B: No space in default directories` |
| OEB-BCKUP-A00:PROG | DIFFERS (see "Files" below) | lane 2: error-message library `UE-ERMSG-NO-C` not found; sintranx: a backup-stopped screen |
| OEP-PERFO-A00:PROG | not comparable | lane 2: `Cause: Missing file(s) used by OEP.` |

"Not comparable" means one machine stopped on a file the other has: the two runs did not start from the same files.
Not validated: that BACKGAMMON's dice come from the clock; it is listed as not comparable only because every line
before the first throw is the same.

The six real DIFFERS rows have no MON-call trace (round 3 ran without one). Proposed test for each: run the row
once more on lane 2 with `ND100X_GUEST_MON_TRACE=1`, and on sintranx with its MON log, and compare the call lists up
to the first call that answers differently. Which call that is, is NOT VALIDATED for every row.

### Files: what each of the five "not comparable" rows stops on

Sources: the lane-2 transcripts in `~/insn-lane/st3`, round 58's sintranx MON logs (`~/ts58-work/mon-logs`; only
the last 64 KB of each was kept, so only the last opens are seen), `ndtool -t` of the lane-2 base pack, the round-58
root (`~/ts58-work/root-src`) and the floppy catalogue (`catalog/floppies.json` in the software archive).
Round 3 had no trace on lane 2, so a file lane 2 does not name in its own output cannot be named here.

| Row | File it stops on | Lane 2 pack | sintranx root | Copy in the catalogue |
|---|---|---|---|---|
| BACKGAMMON | none: no file is involved, only the dice | - | - | - |
| OR-MAIN-EN-C00 | sintranx names `NTX-EN-J:INIT` and `(WORKFILES-NTX)TABFIL-EDITOR`; its last opens, both answered 56B, are a `NORTX-SEM-...:DATA` file (the full name is not in the log) and `AD-SETUP:DATA` | none of them (no user WORKFILES-NTX either) | none of them | `NTX-EN-J`: nowhere (only `NTX-EN-L00:HELP`/`:TAB`). `TABFIL-EDITOR-K7:DATA` (user WORKFILES-NTX) on floppy 210800L05-XX-02D, md5 cb7fcb83ad8732da9bdb7b727a07e705. `NORTX-SEM-<language>-L07:DATA` (user RELEASE-NTX) on 210800L05-EN-03D, md5 7d49345caa0e05825ec24c42d65fd5c7. `AD-SETUP`: nowhere |
| SSY-SERVER-A05 | lane 2: a file in the routine "read groups", answered 56B; the name is not printed | (unknown which) | (unknown which) | - |
| OEB-BCKUP-A00 | `UE-ERMSG-NO-C` (an abbreviated name, type ERR); both machines name it | missing | missing: 257B answers 56B, then 50B answers **73B** | `UE-ERMSG-NO-C06:ERR` on 210079N08-NO-02D (md5 381c04cb707278dc16f7eedbbb4dfa34) and four other floppies; `UE-ERMSG-NO-C03:ERR` on 211005C05-NO-01D (md5 20d14c064f5627cada2533bd8d07c5c7) |
| OEP-PERFO-A00 | lane 2: "Missing file(s) used by OEP", then `AMBIGUOUS FILE NAME`; the name is not printed | (unknown which) | sintranx opens `UE-ERMSG-EN-...:ERR` and the open works | - |

**Corrected: OR-MAIN-EN-C00 and OEB-BCKUP-A00 are not "not comparable".** The files they stop on are missing on both
machines, so the runs started from the same files and the output still differs:
- OEB-BCKUP-A00: on sintranx, MON 50B for the missing `UE-ERMSG-NO-C` answers 73B ("no space in default
  directories"), after 257B for the same name answered 56B. sintranx's SSY-SERVER-A05 run also prints 73B. What lane 2's
  50B answers for this name is NOT VALIDATED (no trace).
- OR-MAIN-EN-C00: sintranx stops on the missing NTX files; lane 2, with the same files missing, prints nothing in 60 s
  and is at `@` after the ESC.

Not validated: that OEP-PERFO-A00's "AMBIGUOUS FILE NAME" on lane 2 comes from the four `UE-ERMSG-EN-*:ERR` files
that copy holds (C05 from the pack, B00, C09 and D00 added). That is a guess from the order of the lines only.
SSY-SERVER-A05 and OEP-PERFO-A00 stay "not comparable" until a lane-2 run with the trace names their file.

**Later, FONTLOAD:** the core lane reports that on sintranx m8, given lane 2's inputs (nothing typed, ESC after
60 s), FONTLOAD prints nothing before the ESC and then `USER BREAK AT 2176B`, the same as lane 2. Round 58 had typed
`HELP` into the program, so its row was not run with the same inputs. Its MON log is
`~/core-f60/mon-logs/g5901-00/FONTLOAD-20261225-012820-T37-1.LOG`. That is the core lane's measurement; this page has
not run it again.

### Inputs: what each machine was given

Read from the round-3 command files (`~/insn-lane/st3/dNN.cmds`, run by `tools/image/lane2-commands.sh`) and from
the round-58 runner (`~/ts58-work/scripts/runner.py`, lines 206-262) with its results (`res-r58-[12].json`).

| Step | Lane 2, round 3 | sintranx, round 58 |
|---|---|---|
| Terminal | the console, terminal 1 | a terminal of its own; terminal 1 is read as well (`term1`) |
| Before the program | `SET-TERMINAL-TYPE 1,93` | nothing |
| Program line | the name (`LOAD-BINARY name` for a BPUN) | the same |
| After it | nothing for 60 s, then ESC | as soon as the program ends or waits for input (at most 60 s): `HELP`, then ESC |

So every row differs in two ways: the terminal it runs on, and `SET-TERMINAL-TYPE 1,93` on lane 2 only.
Whether the terminal type changes any of these programs' output is NOT VALIDATED. Rows where the inputs also
differ inside the program, because sintranx typed `HELP` into it while it waited:

| Row | sintranx state when HELP was typed | Effect on this comparison |
|---|---|---|
| FONTLOAD | waiting for input | with lane 2's inputs, m8 gives lane 2's answer (core lane, above) |
| OR-MAIN-EN-C00 | waits in MON 1B at `Type CR to continue` | HELP went in as the answer; the lines after it are not comparable |
| OEB-BCKUP-A00 | waits in MON 310B at `Trykk en tast for } fortsette` | HELP went in as the key; the lines after it are not comparable |

For DUMPFL-2327A, GRAFS, UE-INSTALL-C and FILE-MAN-NO-C00, the program had ended before HELP was typed, so only the
terminal and the terminal type differ.

**ZSB0001 corrected to SAME.** On sintranx, ` ZSB0001> Error in read` goes to terminal 1 (the runner's `term1`,
device 2 as the runner's own comment says); on lane 2 the row ran on terminal 1, so it shows in the same transcript.
Counting terminal 1, the two runs print the same lines. Section 25's first compare left terminal 1 out.

Rows that need a same-input rerun before anyone traces them: all of DUMPFL-2327A, GRAFS, UE-INSTALL-C,
FILE-MAN-NO-C00, OR-MAIN-EN-C00 and OEB-BCKUP-A00 (same terminal, same terminal type, nothing typed into the program).

### The NOTIS rows

Five rows ran: UE-LOGIN-C03, UE-MENU-C00, UE-FUNC-C03, UE-RUN-C03, NOTIS-DS-SW-D04. All five are **not comparable**:
lane 2 ran them inside a User Environment session, logged in as SYSTEM (Swedish menus), while round 58 ran them on
sintranx from a plain `@`, where UE-LOGIN-C03 shows `Security check ...` and NOTIS-DS-SW-D04 answers
`Error occured when trying to communicate with UE server: 16962`. On lane 2, NOTIS-DS-SW-D04 answers
`NO SUCH SEGMENT NAME`. They can be compared once sintranx runs them in the same kind of session.

The other 18 NOTIS rows did not run within the time cap and wait at the end of the machine queue:
`~/insn-lane/st3/jobs-single.txt`, rows s05-s22. They ran in round 4 (section 26).

## 26. Round 4: the 18 NOTIS rows, four no-MON files, PED then FTN-2090H, WERRA (2026-12-25)

Lane 2 (SINTRAN III VSX/500 L on nd100x), 11 boots in 95 minutes, every boot rc 0. Runner and job lists:
`~/insn-lane/st3/tools/insn-r4run.sh`, `~/insn-lane/st3/jobs-r4p.txt`; transcripts in `~/insn-lane/st3/p01`..`q02`.
The sintranx side is round 58 (m8: sintranx bf37f09, nd100x 70cf1f4) unless a row says otherwise.

### PED then LOAD-BINARY FTN-2090H: real SINTRAN resets the page table, sintranx does not

On m8, a :BPUN started by LOAD-BINARY in a terminal that had run PED-ENG-J printed zero bytes where FTN-2090H's
banner should be. Read in the code (not run): sintranx starts a LOAD-BINARY program with `nd100_run_start_at`
(src/subsys/nd100/nd100.c, the `j->binary` branch), which sets P only, so the PCR PED left stays. PED's last
page-table call is MON 33B, which on lane 2 sets the alternative page table to 2 (nd100x machine.c, measured in
lane-c-round5-2026-12-14.md). The block is written through page table 1 (`nd100_run_place`); FTN's data
references go through page table 2.

Lane 2, boot q01, one terminal: `(SYSTEM)PED-ENG-J`, then `LOAD-BINARY (SYSTEM)FTN-2090H`.
- PED gave 34B, 33B, 34B, 33B (the last at P=153553B), then 76B and 50B, printed
  `UE-ERRORS-ENG-A:ERR missing, PED terminated` and ended with MON 0B at P=152305B, D=000033B. The UE error file
  was not on the plain pack; PED still gave its 33B calls first.
- FTN-2090H then printed `NORD 10/100 FORTRAN COMPILER FTN-2090H` and `$`. Its first MON 2B had A=000116B ('N')
  and D=000033B, PED's D.

So on lane 2 the registers carry over from PED (as on sintranx), but the data references see the loaded block.
**DIFFERS**, owner sintranx/nd100x (the LOAD-BINARY start path). What SINTRAN sets (the PCR, or the page table
behind it) is not read: S3CP's start at 070555B -> 014220B is not carved.

### WERRA-TEXT-PROC with nothing run before it

Boot q02, after FILE-EXTRACT and F32-FMAC-1920C in the same terminal, with a memory dump at its first 34B
(P=120147B, `ND100X_GUEST_MON_DUMP`). The dump holds the program (120146B = 153034B MON 34, 120150B = 046003B
LDA ,X 3). Virtual 000000B-000007B are 0 in both the fetch and the data space. Bit 2 of word 000002B is therefore
0, and WERRA stopped in the loop: `USER BREAK AT 120152B`, as sintranx does when WERRA runs first. This confirms
the silent lane's finding: the word is what the program before left, and the earlier lane-2 ERROR 24 at 120312B
followed UE-MEMAIN-NO-B01 (its virtual 000002B is 000614B, bit 2 set). Not a defect.

### The four no-MON files

| Row | Lane 2 (boot q01/q02) | sintranx m8 | |
|---|---|---|---|
| LOAD-BINARY XMSG-KERNEL-L03 | nothing printed, `USER BREAK AT 116537B` | nothing, USER BREAK at 113266B | SAME output; break address depends on timing |
| LOAD-BINARY XMSG-KERN-CX-L03 (floppy 210373L03-XX-01D) | nothing, `USER BREAK AT 75B` | not run | its block begins with zero words |
| LOAD-BINARY DB-GRAFS | nothing, `USER BREAK AT 150B` | nothing, USER BREAK at 0B | see below |
| (CVS)FILE-EXTRACT | nothing, `USER BREAK AT 65645B` | nothing, USER BREAK at 145660B | SAME output |
| (SYSTEM)F32-FMAC-1920C (floppy ND-BFLY-SIN-J01) | `- MACF -`, `IMAGE-FILE : `, waits, `USER BREAK AT 160066B` | not run | |

DB-GRAFS: the file is the same as the floppy copy on GRAFS-1 (md5 cf1340af...): one block at 0B, 28672 words,
checksum right, and the file ends after the checksum with no action word. Lane 2 ran it (P was at 150B at the ESC).
sintranx's break at 0B and nd100x's shell refusal ("Could not load the :BPUN file", load_bpun.c returns false when
the action word is missing) are two different answers; whether sintranx ran the program is not read from its log.

FMAC-1920C: the test root's FMAC-1920C.PROG is 30720 bytes with 5769 bytes different from the floppy
F32-FMAC-1920C:PROG (28792 bytes, the exact size its header asks for). The floppy copy waits for its image file on
lane 2 at 160066B, the same place it waits in the nd100x shell. The root copy runs into zero words. Where the root
copy came from is not known.

### The 18 NOTIS rows

Lane 2 ran each pair after a User Environment log-in as SYSTEM (UEPASS, menu 7 "to SINTRAN"); round 58 ran them on
sintranx from a plain `@` with no UE log-in. So the inputs differ, and most rows are not comparable yet.
Compare file: `~/insn-lane/st3/compare-r4.txt`.

| Group | Rows | Lane 2 | sintranx (round 58) |
|---|---|---|---|
| Same lines | IR-SERVICE-SW-G3, NOTIS-BG-SW-B02, ID-SETLNG-1-B03, WP-PRINT-N09 | | |
| Not on lane 2's pack | BG-UI0-EN-C04, BG-PR0-EN-C04, DS-BACKUP-SW-D04, DRAW0-B04, NOTIS-ID-B06N | `NO SUCH SEGMENT NAME` | runs |
| Needs the UE log-in on sintranx | WP-MAIN-N09, TF-MAIN-N09 | WP initialises; TF prints its banner | `You must log in via USER-ENVIRONMENT`; `Failed to read Conversation Language from User Environment` |
| XMSG server look-up | DS-SUPPORT-D04, DS-SERVICE-D04 | banner and form | `Unknown name (of server or system)` |
| Error-file open | ID-USSERVER-B03, ID-TSSERVER-B03 | `UNABLE TO OPEN THE FILE UE-ERMSG-SW-C. ERROR CODE IS : 56B`; `NO SUCH FILE NAME` | `NO ROUTINEERROR HANDLER, ERRETURN=000123B` |
| Text | ID-SERVICE-B03 | prompt `ID-Service:` | prompt `ID:` |
| Nothing printed | IR-MAIN-SW-G03 | `@` | its screen |
| Void | NCALC-S1-SW-D03 | the ESC before it did not end WP-MAIN's form, so its name was typed into WP (`Unknown command`) | |

The DS rows ask XMSG for a server, and XMSG work is parked. The ID-USSERVER and ID-TSSERVER rows open a UE error
file that neither machine has, and answer it differently: worth a same-input rerun first. Every row in this
table needs sintranx run after the same UE log-in before it is traced.

## 27. The 18 NOTIS rows on sintranx m10, on a root made from the lane-2 pack (2026-12-25)

**Root.** A private sintranx root made from a copy of the lane-2 pack `wp1w-dsid-rg.img`: every user's files
taken out byte for byte with ndtool 0.0.9, and `USERS.JSON` from the pack's 12 users (slot, password word, pages
reserved and used, default access, dates, friends). The script is kept in the instruction lane's work folder
(`insn-mkroot.sh`); the rows were run with the sintranx MCP client `src/tools/sintranx_mcp.py`. Build: m10
(sintranx c888df2, md5 ba3e9749...).

**The UE log-in is not reached on sintranx.**
- `@MODE (USER-ENVIRONMENT)UE-LOAD:MODE` runs through, as on lane 2.
- `UE-FUNC-C START-PROFILE-MANAGER` prints `VÄNTA -- Detta tar lite tid att utföra.` and then loops on MON 104B.
  Its RT program UEXPS, the UE P.server, has stopped by name at its 24th call:
  `ExecutionInfo (143B): the current user has no directory and user index in USERS.JSON`.
- Lane 2 prints `UE P.server is started` at that step.
- `UE-AUTOMATIC-LOGIN` on: not built (where the log-in reads the bit is not carved).

So the rows below ran with the plain log-in only: SYSTEM with an empty password, `SET-TERMINAL-TYPE ,93`, then each
program, then ESCAPE. Lane 2's rows ran after the UE log-in (section 26). A row whose program needs the User
Environment can therefore differ for that reason alone; the table says so where the text shows it.

| Pair | Program | Lane 2 (after the UE log-in) | sintranx m10 (plain log-in) | Verdict |
|------|---------|------------------------------|-----------------------------|---------|
| p01 | WP-MAIN-N09 | the NOTIS-WP editor menus | `You must log in via USER-ENVIRONMENT`, @ | differs: needs UE |
| p01 | NCALC-S1-SW-D03 | void (typed into WP's form) | `NCALC-xx-D:NDPF ERRCODE = 56B`, @ | not comparable |
| p02 | NOTIS-ID-B06N | `NO SUCH SEGMENT NAME` | starts: the NOTIS-ID information text | DIFFERS |
| p02 | TF-MAIN-N09 | banner `NOTIS-TF version N09 ND-210079 1988-12-06`, `Drawer name:` | `Failed to read Conversation Language from User Environment`, then the same banner and prompt | differs by one line: needs UE |
| p03 | WP-PRINT-N09 | `SPRINT not started.` | `SPRINT not started.` | SAME |
| p03 | DRAW0-B04 | `NO SUCH SEGMENT NAME` | starts: `DRAW: Initializing` and its screen | DIFFERS |
| p04 | BG-PR0-EN-C04 | `NO SUCH SEGMENT NAME` | escape codes only, no text | DIFFERS |
| p04 | DS-BACKUP-SW-D04 | `NO SUCH SEGMENT NAME` | nothing | DIFFERS |
| p05 | ID-SERVICE-B03 | banner, `Error occurred, but no error message available ...` | the same text | SAME (first lines) |
| p05 | ID-TSSERVER-B03 | `NO SUCH FILE NAME`, `ERROR * 15B:35B * ... BAK01.67052B` | the same | SAME |
| p06 | BG-UI0-EN-C04 | `NO SUCH SEGMENT NAME` | starts: `Cannot find the BG-PRINTERS file ...`, the BG menus; ESCAPE did not end it | DIFFERS |
| p06 | DS-SERVICE-D04 | banner `NOTIS-DS Service Program Version D04`, `Missing mandatory parameter` | void: BG-UI0 was still running | not comparable |
| p07 | DS-SUPPORT-D04 | banner, `Database directory // :` | `Unknown name (of server or system)`, then the same banner and prompt | differs by one line (XMSG, parked) |
| p07 | ID-SETLNG-1-B03 | `Binary file (:D100):` | `Binary file (:D100):` | SAME |
| p08 | ID-USSERVER-B03 | `UNABLE TO OPEN THE FILE UE-ERMSG-SW-C. ERROR CODE IS : 56B` | the same | SAME |
| p08 | IR-MAIN-SW-G03 | nothing, @ | banner `NOTIS-IR-100 - Ver. G03`, `Formulärsdatabasen finns inte`, `IR:` | DIFFERS |
| p09 | IR-SERVICE-SW-G3 | the IR-SERVICE function list | the same | SAME |
| p09 | NOTIS-BG-SW-B02 | `< NOTIS-BG VERSION B02 85-12-15 >`, `DIAGRAM FILE NAME :` | the same | SAME |

Seven SAME, three that differ because sintranx has no UE log-in (WP-MAIN, TF-MAIN) or no XMSG server (DS-SUPPORT),
two not comparable, and six DIFFERS.

**Correction (later the same day): the six DIFFERS came from the test root, not from sintranx.** The guess above was
wrong. Each of the six programs first calls MON 322B GetSegmentNo for its own segment (DRAW0-B04 asks for NDR3B,
IR-MAIN-SW-G03 for IRDBSWG, NOTIS-ID-B06N for ID2B, BG-PR0-EN-C04 for PREN1C, BG-UI0-EN-C04 for BGEN2C). The root's
`SEGMENTS.JSON` had been copied from an older test root that holds those NOTIS segments, so 322B found them. The
lane-2 pack's own segment table (`ndtool --segments`, 117 segments) has none of the five names. The script now makes
`SEGMENTS.JSON` and the `SEGMENTS/` page files from the pack's own table (`insn-pack-segments.py`, called by
`insn-mkroot.sh`). The pack's reentrant-subsystem table is not read by any tool yet, so the new root lists no
reentrant subsystems. Rerun of rows p02, p03, p04, p06 and p08 on that root:

| Program | Lane 2 | sintranx m10, pack segments | Verdict |
|---------|--------|-----------------------------|---------|
| NOTIS-ID-B06N | `QPL10\PL20\PL30\PL40\NO SUCH SEGMENT NAME` | the same text (with the screen codes) | SAME |
| DRAW0-B04 | `NO SUCH SEGMENT NAME` | the same | SAME |
| BG-PR0-EN-C04 | `NO SUCH SEGMENT NAME` | the same | SAME |
| DS-BACKUP-SW-D04 | `NO SUCH SEGMENT NAME` | the same | SAME |
| BG-UI0-EN-C04 | `NO SUCH SEGMENT NAME` | the same | SAME |
| IR-MAIN-SW-G03 | nothing, @ | nothing, @ | SAME |
| WP-PRINT-N09 | `SPRINT not started.` | `NO SUCH SEGMENT NAME` (SAME in the first run) | DIFFERS, new |

So the program-start code (ndmonlib `mon_command_program`) and 322B do what lane 2 does on these six; nothing is to
be built for them. On lane 2 the 322B answer itself is not in the trace (only the registers going in are logged),
so "322B fails there" is read from the pack's table and the printed text, not measured on lane 2.

**New DIFFERS: WP-PRINT-N09.** Its 322B asks for WPMAINN, which is segment 152B in the pack's table and in the new
`SEGMENTS.JSON`, as entry 98 of 111. sintranx answers P+1, A 177777B. ndmonlib keeps at most 64 segments
(`MON_SEGMENTS_MAX` in `mon_segments.h`), and its reader passes over every entry after the 64th without saying so
(`mon_segments.c`, `ready()`). The pack has 111 named segments, so 47 of them, WPMAINN among them, are not found.
Owner: ndmonlib, the segment table (MON lane high). Proposed test: a `SEGMENTS.JSON` with more than 64 segments and
322B for the last one; it must find it, or the load must stop by name. How many segments SINTRAN L's table can
hold is not read here.

Source: the instruction lane's run folder `sx10` (`sx-p0N.noue.out` and `sx-p0N.noue-monlog/`; the rerun's log `run-seg.log`); lane 2 in `st3/p0N/`.

## 28. Section 25's 13 rows on sintranx m10, segments and reentrant table from the pack (2026-12-25)

**Root.** The round-58 test root (`~/ts58-work/root-src`) with `SEGMENTS.JSON` and `SEGMENTS/` replaced by
`insn-pack-segments.py` from a copy of the lane-2 base pack (`ND5000.IMG` of the nd100x repository): 85 named
segments, 76 with pages. Each row logged in as the user lane 2 used (BPUN-FILES, UTILITY, SYSTEM, NO-GA,
ND-OPERATIONS). The reentrant list was still empty in this run (see below). Build m10, so the build changed
as well as the segments since section 25 (round 58).

| Row | Section 25 (sintranx round 58) | sintranx m10, pack segments | Lane 2 | Now |
|---|---|---|---|---|
| DUMPFL-2327A | load address `002000` | the same | `066000` | DIFFERS, unchanged |
| PED-ENG-J | SAME | PED screen and `PED:` | the same | SAME |
| GRAFS | `L=057327B` | the same | `L=055702B` | DIFFERS, unchanged |
| ZSB0001 | `Error in read` on terminal 1 | ` ZSB0001> Error in read`, `END OF FILE` on the row's terminal | the same | SAME |
| BACKUP-H06 | SAME | banner, `Ba-sy:` | the same | SAME |
| UE-INSTALL-C | `DIRECTORY NOT ENTERED` twice | four times | twice | DIFFERS, changed |
| FONTLOAD | nothing | `USER BREAK AT 2176B` | the same | SAME, changed |
| OR-MAIN-EN-C00 | stop on `NTX-EN-J:INIT` | nothing, @ | nothing in 60 s | SAME, changed |
| BACKGAMMON | dice differ | the board | the board | not comparable (dice) |
| SSY-SERVER-A05 | `000073B: No space in default directories` | the same | `000056B: No such file name` | not comparable, unchanged |
| FILE-MAN-NO-C00 | `Errorcode: 46` / `59` | `Errorcode: 59` | `46` | DIFFERS, unchanged |
| OEB-BCKUP-A00 | a backup-stopped screen | a screen ending in `Feil` | `UE-ERMSG-NO-C` not found | DIFFERS, changed text |
| OEP-PERFO-A00 | not comparable | `Loading Control Store`, `Loading Swapper` | `Missing file(s) used by OEP.` | DIFFERS, changed |

Neither FONTLOAD nor OR-MAIN-EN-C00 asked 322B for a missing name on m10 (one 322B call in OR-MAIN's 20 logs).
So which of the two changes (pack segments or build m10) made them SAME is NOT VALIDATED.
The UE-INSTALL-C count of four includes CR LF repeats on the screen, and is not split per call here.

**The reentrant table.** `insn-pack-segments.py` now fills the `"reentrant"` list from segment 3 (S3CP), word
014002, as carved in NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/REENTRANT-TABLE.md`.
An entry whose segment word is 177777 is an ND-500 standard domain. It is printed and not written, because
ndmonlib's reader has no form for it.
- Base pack `ND5000.IMG`: CAT-CAT5-B and NC-A (standard domains), then BACKUP-SYSTEM-I 130B 0 1.
  This is not the table carved in NDInsight (QED, REMOTE, ... FS-ADMINISTRATOR): the carved segment is from
  another pack.
- NOTIS pack `wp1w-dsid-rg.img`: the same three, then UE-MENU-C 133B, UE-RUN-C 135B, UE-LOGIN-C 136B, UE-FUNC-C
  137B, UE-PMAN-C 140B, UE-ME-C 142B, WP-PRINT 143B, NOTIS-WP 152B, NOTIS-TF 153B, NOTIS-DS 160B,
  DS-BACKUP-EN-C02 163B, NOTIS-RG-EN-C 164B, NOTIS-RP-EN-C 166B. All class words 0.
- Lane 2's LIST-REENTRANT (the NOTIS lane's run `nwp10`) prints the same lines in the same order, except
  UE-LOGIN-C 136B, which it does not list. Whether `nwp10` ran on the same pack state is NOT VALIDATED; a
  LIST-REENTRANT on the `wp1w-dsid-rg` pack itself settles it.

Open: the standard-domain entries are not carried into `SINTRANX/STANDARD-DOMAINS.json`, and the rows above ran
before the reentrant list was filled.

Source: the instruction lane's run folder `sx11` (`sx-dNN.out`, `sx-dNN-monlog/`, `run.log`, `run2.log`);
lane 2 in `st3/dNN/`.

## 29. Standard domains from the pack; where DUMPFL, FILE-MAN and GRAFS part from lane 2 (2026-12-25)

**Standard domains.** `insn-pack-segments.py` now also writes `SINTRANX/STANDARD-DOMAINS.json` (the form
ndmonlib `mon_standard_domains.c` reads: name, file, p, tha, dom). For each S3CP reentrant entry whose segment
word is 177777 it reads the record of the same name in segment 20B (S3SDT5): the name from record word 1, P in
words 13B-14B, THA in words 15B-16B. On both packs: CAT-CAT5-B P 08000004 THA 0802357C, NC-A P 08000004 THA
0801E0F0, the values the ND-500 lane measured on lane 2. The file names come from the strings
`(PACK-ONE:SYSTEM)CAT-CAT5-B06:DOM;1` and `(PACK-ONE:SYSTEM)NC-A06:DOM;1` in the same segment. Which record
points to which string is NOT carved: the script matches them by order and stops if the counts differ. The two
entries are equal to the hand-made `STANDARD-DOMAINS.json` the ND-500 lane keeps. Its third entry,
LINKAGE-LOADER, is in neither pack table, so the script does not write it. Where lane 2's LIST-STANDARD-DOMAINS
finds it is open.

**DUMPFL-2327A: the test root, not sintranx.** DUMPFL opens `MEMTOF:BPUN` (MON 50B, call 25 of the sintranx MON
log). As BPUN-FILES, sintranx opened `(SYSTEM)MEMTOF:BPUN`, a file of the round-58 root that the lane-2 pack does
not have. The file lane 2 read is `(BPUN-FILES)MEMTOF-2326A:BPUN`; the two files differ (md5 7c61a7ad... and
292d0b90...). Rerun on a copy of the root without `(SYSTEM)MEMTOF:BPUN`: `BOOTSTRAP LOAD ADDRESS (FROM FILE):
066000`, checksum `061245`, `ERROR OCCURED DURING INBT FROM FILE! BYTE NO:2611=000000; BYTE NO:2612=100003`,
`016047 STOP 2`, as on lane 2. Open, not measured: which file SINTRAN opens when both exist (the user's own
abbreviated name or SYSTEM's exact name). Proposed lane-2 test for MON 50B: put `(SYSTEM)MEMTOF:BPUN` on the
pack and run DUMPFL as BPUN-FILES.

**FILE-MAN-NO-C00 (59 against 46): the test root.** Its second MON 50B, for `(ND-OPER)FM-PICS-NO-C00:NDPF` (a
file on neither machine), answers 073B (59) on sintranx and 056B (46) on lane 2. In the root ND-OPERATIONS has
no pages reserved, and ndmonlib gives 073B for a missing file of a user with no pages, as measured on lane 2
(`mon_file_table.c`, nd-lang R232). The lane-2 run made ND-OPERATIONS with 6000 pages (the row's `useradd.log`).
With 6000 pages in the root: `Errorcode: 46`, `Error in texts`, SAME. The same set-up also makes
OEB-BCKUP-A00 SAME (`Feil 000312B. Feilmeldingsbibliotek UE-ERMSG-NO-C' ikke funnet`). SSY-SERVER-A05 becomes
the same up to `SPRINT server error in routine read groups.`. After that line, lane 2 prints
`timeout in ssyse_waitreq` and sintranx `USER BREAK AT 111051B`. OEP-PERFO-A00 still differs: lane 2 prints
`AMBIGUOUS FILE NAME`, `NO FILE OPEN WITH THIS NUMBER`, and sintranx `Loading Control Store`. These last two
are not chased yet. The NO-GA row (BACKGAMMON) was also made with 6000 pages on lane 2; the root's NO-GA was not
changed.

**GRAFS: not settled, needs lane 2.** GRAFS's input file is the same on both machines (md5 4f1bf6db...). On
sintranx its first MON call is 167B AttachSegment (A 167130B, T 002000B, X 5, return P+1). Then it prints
`- STACK OVERFLOW - L=057327B` with 2B, D holding 057327B. Lane 2 printed `L=055702B`. The row had no MON trace
on lane 2, so it is not known whether 167B already answers differently there or whether the CPU parts
earlier. Proposed: one lane-2 boot of the row with `ND100X_GUEST_MON_TRACE=1`, then compare the registers going
into the first 2B. If they are the same up to there, the next step is an instruction trace (nd100x
`--trace` on lane 2, sintranx's own on m10) from the program's start. Owner until then: the instruction
lane.

Source: `sx11` and `sx12` in the instruction lane's work folder; lane 2 in `st3/dNN/`.

## 30. OEP-PERFO-A00 and SSY-SERVER-A05 after the page fix (2026-12-25)

Both rows ran as ND-OPERATIONS with 6000 pages (section 29). Lane 2 had no MON trace for either row.

**OEP-PERFO-A00.** On m10 the program:
- opens `VTM` (MON 50B, call 13);
- sends `TERMINAL-MODE,,,N,,` with 317B and sets the command buffer to `CC <OEP-PERFORMANCE> CC` (12B);
- calls MON 60B N500M once (call 57; A 056062B, answer A 002007B, P+1);
- prints `> Loading Control Store` and `> Loading Swapper`;
- opens `(ND-OPERATIONS)OEP-STRUC-A00:DATA`, which answers 056B.

The two `Loading` lines are the ND-500 monitor's own start-up text (nd100x README, "ND-500(0) support": the first
time the monitor is entered after a cold start). Lane 2 printed neither line. It printed the same `NgN``...`
screen bytes, then `AMBIGUOUS FILE NAME` and `NO FILE OPEN WITH THIS NUMBER`, then OEP's own error report
(`Error location: MAIN`).

So the two machines part at or before that 60B call, on the ND-500 side. Which name lane 2 found ambiguous
is not known: OEP-STRUC-A00 is on neither machine, and the lane-2 run printed no file name. ND-OPERATIONS holds
only `OEP-PERFO-A00:PROG` on both. NOT VALIDATED: that the 60B call is where they part. Proposed: one lane-2 boot
of the row with the MON trace, after the base-pack set-up and useradd ND-OPERATIONS 6000. Owner until then: the
ND-500 lane (60B and the ND-500 monitor's start).

**SSY-SERVER-A05.** After `SPRINT server error in routine read groups.` the program goes into MON 200B XMSG calls
and MON 267B TimeOut waits (A pointing to 24B units of unit 2). On m10 none of the three waits before the
ESCAPE is followed by output, and the ESCAPE came during the fourth wait (`USER BREAK AT 111051B`). Lane 2
printed `timeout in ssyse_waitreq` twice in its 60 s. Where the program decides to print that line depends on
what 200B and 267B answered, which lane 2 did not trace. XMSG work is parked, so this row is parked with it.
NOT VALIDATED: that the 200B answers are the reason.

## 31. Lane 2 with the MON trace: DUMPFL, GRAFS, OEP-PERFO-A00 (2026-12-25)

Three boots of the lane-2 base pack (`ND5000.IMG`) with `ND100X_GUEST_MON_TRACE=1`, set up as in section 25
(run folders `st3/e00`, `e02`, `e12`). Each trace shows the registers going into every MON call and its answer.

**DUMPFL-2327A: SINTRAN takes the user's own file.** `(SYSTEM)MEMTOF:BPUN` (the round-58 root's file) was put
on the pack beside `(BPUN-FILES)MEMTOF-2326A:BPUN`. As BPUN-FILES, DUMPFL's open of `MEMTOF:BPUN` read the user's
own file: load address `066000`, checksum `061245`, the INBT error, `016047 STOP 2`. In the same case sintranx m10
opens SYSTEM's exact name (load address `002000`, section 29). So MON 50B on lane 2 looks in the logged-in
user's directory first, abbreviation included, before SYSTEM's exact name; ndmonlib does it the other way round.
Owner: ndmonlib's file-name lookup (MON lane low). Test: an exact name in SYSTEM, a longer name in the user's
own directory, 50B with the short name as that user; the user's file must open.

**GRAFS: the two machines part at the program's start.** Into its first MON call, 167B AttachSegment:

| | P | A | T | X | D | B | L |
|---|---|---|---|---|---|---|---|
| lane 2 | 167222B | 167130B | 002000B | 5 | 000124B | 000201B | 001027B |
| sintranx m10 | 167222B | 167130B | 002000B | 5 | 0 | 0 | 0 |

Both answer P+1 with A T X unchanged. Then the program writes `- STACK OVERFLOW - L=` with 2B: on lane 2 D is
055702B and B is 044315B, on m10 D is 057327B and B is 000200B. So D, B and L at the LOAD-BINARY start differ.
The LOAD-BINARY carve (NDInsight `CARVE-ANSWER-LOAD-BINARY-START-STATE-2026-12-25.md`) has LRB 10 load all
level-1 registers from the saved block, with only P rewritten. So lane 2's D, B and L are what that block held,
and m10 starts with 0. NOT VALIDATED: what writes those three words into the block before the load, and whether
the core lane's nd100x bcbe24b covers them. m10 is older than bcbe24b. Owner: the core lane (the LOAD-BINARY
start state).

**OEP-PERFO-A00: the first call that answers differently is MON 60B.** The calls before it are the same:
50B `VTM` (answer 101B), 317B `TERMINAL-MODE,,,N,,`, and 12B. Then:

| | Registers into 60B | Answer |
|---|---|---|
| lane 2 | P 031013B, A 056062B, D 000033B, T 000337B, X 056067B | skip, A 0 |
| sintranx m10 | the same | P+1, A 002007B, and the ND-500 monitor prints `Loading Control Store` |

Then both open `(ND-OPERATIONS)OEP-STRUC-A00:DATA` and get 056B. Lane 2's next open (P 173170B, a name that
starts `UE` and ends `C`) answers 057B, and 64B prints `AMBIGUOUS FILE NAME`; m10 opens the same name with
answer 101B. Owner of the 60B answer: the ND-500 lane. The 057B open is a second difference, after the first.
Which file m10 opened for it is not read here.

CI of sections 28-30 (new-planc 9f7d0b0b9, 77291e8cd, 5caa1e6d3): build and docs site green; the cancelled
build of 77291e8cd is covered by the green build of 5caa1e6d3, which contains it.
