# Lane B round 7: DMAC-1915E, debugger slots, the test system's 70B lines (2026-12-14)

sintranx: `~/repos/sintranx` master 5c874e0 as checked out, ndmonlib from its own folder (a616f0e, then this
round's commits), built Debug into `~/lb7-work/build`. Headless on a copy of the owner's root (`~/lb7-work/root`,
the `link` entry taken out of `SINTRANX/settings/XMSG.json` and checked before every start), MCP port 5895,
`--mon-log`. Each sintranx row: a new terminal, LOGOUT, ESCAPE, SYSTEM and an empty password, then the input, each
step after 2.5 s of quiet. Lane 2: SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh`,
`lane2-nd100.sh`), each run with its own OUT-DIR under `~/lb7-work` and LANE2_TELNET_PORT=auto.

## 1. DMAC-1915E: ERROR 24 AT 126311 on sintranx

Both lanes run DMAC-1915E as SYSTEM, the first program after the log-in, type HELP after the banner
(`lane2-commands/LB7D.cmds`):

| | after HELP |
|---|---|
| lane 2 | runs on; ESCAPE after 40 s: USER BREAK AT 126136B |
| sintranx | `ERROR 24 AT 126311; ILLEGAL INSTRUCTION`, back at @ |
| nd100x shell (`--shell`, same root) | `% **** ERROR AT: 000001 **** ILL. CHARACTER` three times, waits for input |

The monitor calls up to the input are the same on lane 2 (guest MON trace, `ND100X_GUEST_MON_TRACE=1`) and on
sintranx (`--mon-log`): 3B, 4B, the banner through 2B, then 1B. The bytes 1B gives are the same: 110B 305B 314B
120B 215B (even parity). The nd100x shell gives them without the parity bit (110B 105B 114B 120B 015B), so the shell
is not a reference here.

The program's memory at its first 1B (`ND100X_GUEST_MON_DUMP=1@143447:FILE` on both lanes, compared word by word
in 124404B-154000B, the program's area) differs in three words only:

| Word | lane 2 | sintranx |
|---|---|---|
| 136730B, 136731B | 001027B, 000001B | 0, 0 |
| 137110B | 000024B | 0 |

No monitor call writes them. They are the start registers: at DMAC's first monitor call (3B at 142620B) lane 2
has D 124B, T 1027B, X 24B, B 201B; sintranx has D T X B 0. That is the set lane C read for the first program after
a log-in (A 0, D 124B, T 1, X 24B, B 201B, L 1027B, `lane-c-round5-2026-12-14.md` section 1); DMAC has moved L into
T by then. At the first 1B the registers are the same on both lanes (A 0, D 0, T 1, X 127400B, B 127257B,
L 131277B), and the bytes read after it are the same, so these three words are the only difference left in what the
program has. That they make the run after HELP differ is an inference: the run after the input was not traced on
either lane. The start registers are not built: sintranx had D T X B 0
at that call, and the nd100x run library's start (`nd100_run_start_at`, src/ndmon/nd100_run.c) sets only P. On lane 2 the last monitor calls before the program's first
instruction are 4B and 3B at 014122B-014123B in the resident code (B 144200B, L 13743B). Where the registers come
from was carved earlier (`test-system-layout-2026-12-13.md`, the COS-FAU section: the terminal's block at
144330B, P X T A D L S B; ESCAPE and the copy at 017057B/042300B write it; ndmonlib BUGS M99). The ESCAPE case is
built; a log-in keeps the block (ndmonlib bc5e5bf). What lane 2's block holds after a boot is what the pack held,
so sintranx's 0 at its own start is question 10 on that page (Ronny's to decide); DMAC-1915E is now named there.
Copying lane 2's six numbers would be an answer, not the mechanism, so it is not done.

Not settled: why lane 2 with these registers runs on and sintranx with 0 meets an illegal instruction (the word at
126311B is 020052B on both lanes at the 1B, so the illegal word comes later or from another path).

## 2. APPEND-SPOOLING-FILE (ndmonlib BUGS M145): first reading of APPES

S3FS 163235B (NDInsight `versions/L-VSX-500/re/006-S3FS.dis`; 163233B is a second entry that sets SSK first and
joins at 163236B). The literal pool of the body, read with the S3FS and S3CP symbol lists, names these routines and
descriptors:

| Pool word | Value | Symbol |
|---|---|---|
| 163437B | 044105B | DPFNA (loaded into A at 163257B and 163265B) |
| 163440B | 044777B | CLPAR (JPL at 163260B) |
| 163441B | 164033B | no symbol; the JMP I after each failed call (163261B, 163267B, 163276B, 163304B) |
| 163442B | 046233B | DLPAR / FDSTA (JPL at 163266B) |
| 163443B | 061451B | REMCH / BCCOM (JPL at 163270B) |
| 163444B | 165161B | no symbol, S3FS (JPL at 163275B) |
| 163445B | 165307B | no symbol, S3FS (JPL at 163303B) |
| 163447B | 043465B | DFNAM |
| 163450B | 044122B | DNUCO |
| 163453B | 031000B | SINBT |
| 163455B | 040730B | OUTRC |
| 163456B | 031030B | SOUTB |

The names DPFNA, DFNAM and DNUCO read as parameter descriptors (peripheral file, file, number of copies), and
SINBT/SOUTB/OUTRC as byte in and out: that reading of the names is a GUESS, NOT VALIDATED (the descriptors' words
were not read). How the peripheral file's answer is looked up (the step that gave NO SUCH FILE NAME for HELP on
lane 2), what 165161B and 165307B do, and the frame words ,B 40-,B 130 are not read. Not ported.

## 3. MON 205B: two debugger slots (ndmonlib BUGS M113)

`lane2-commands/LB7S.cmds`, SET-AVAILABLE first (without it terminal 39 answered SYSTEM UNAVAILABLE in round 6):

| Step | Result |
|---|---|
| terminal 1 (SYSTEM): DEBUGGER | ERROR 14 AT 7; OUTSIDE SEGMENT BOUNDS, PAGE NO. 100 (and the error report on terminal 1) |
| terminal 39 (LANE2): (SYSTEM)DEBUGGER | the same |
| terminal 1 again | the same |
| terminal 39 again | the same |

So the second terminal got a slot while the first still held one (a full table would have returned at P+1 with
no ERROR 14: NPL GETDSEG `GO FAR RETU` without `MIN ZPREG`). NPL GETDSEG (RP-P2-MONCALLS.NPL 106252B) looks for the
program's slot in 1..MXSDB-1, then for a free one; RELDSEG (function 5) is the only place a slot is freed, not the end
of the program. PH-P2-OPPSTART.NPL 051206B lowers MXSDB at start to 9SGNU/5SEGSIZE - SGNUM (10720B/10B - 1062B = 10B
with the L07 symbol values), so at most 7 slots by the NPL source; the word at 5114B was not read, and a third
terminal was not measured. Built in ndmonlib 8cad3a7: two slots, a third stops by name.

## 4. The test system's round-13 70B lines

Probe `MPBR` (`nd100-probes/MPBR.MAC`), SYSTEM, the first program after the log-in, D T X loaded 1 2 3:

| Case | Line (program) | Lane 2 |
|---|---|---|
| 01 | `TERM-STAT,,,,` (INSTALL-FH-C01) | the table ` LOG.NO  USER            MODE    CPU-MIN OUT OF  LAST COMMAND`, `      1 SYSTEM           COMMAND      0     0  TERM-STAT,,,,`, `    670 SYSTEM           COMMAND      0     0  `; P+1, A D T X as loaded |
| 02 | `LIST-DIRECTORIES-ENTERED 210337,(SYSTEM)TEMP-FILE-37D:TEMP` (INST-BASY-I05), no such file | NO SUCH FILE NAME; P+1, A D T X as loaded |
| 03 | `SET-TEMPORARY-FILE,"(SYSTEM)INSTALL-ADA:TEMP"` (ADA-INST-DD-A00, INSTALL-ADA-A00), no such file | nothing printed; P+1, A D T X as loaded; INSTALL-ADA:TEMP on the pack afterwards |

Built: case 03 in ndmonlib 26c3fa2 (the comma is taken before a name in quotes). Cases 01 and 02 still stop by
name (ndmonlib BUGS M140): TERMINAL-STATUS needs every session's last command, CPU minutes and log-in time; case 02
was measured only with the file missing, and INST-BASY-I05 makes the file first.

The other rows of the list: UE-RUN-NO-B02's empty name is built (ndmonlib 0d18fec) and waits for a sintranx pin
move; UE-LOGIN-C03's LOGOUT through 70B: section 5; UE-MENU-C00's `'UE-RUN'` (a program started through 70B) is
not measured.

## 5. LOGOUT through 70B (UE-LOGIN-C03)

Probe `MPBS` (`nd100-probes/MPBS.MAC`), SYSTEM, the first program after the log-in: 70B with `LOGOUT`. Lane 2 printed
the case header, then ` 09.34.43     16 DECEMBER   1988`, CR LF, `--EXIT--`, CR LF: the time line and --EXIT-- of
LOGOUT at the prompt. The call did not come back (no N or S line); the terminal was logged out, and ESCAPE then
gave the banner and ENTER. Not built: ending the calling program together with the log-out is not in ndmonlib's
70B door (ndmonlib BUGS M140).
