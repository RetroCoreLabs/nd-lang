# SET-FILE-ACCESS at the @ prompt and through 70B from an ND-100 program (2026-12-09)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), each run on a fresh private copy of the base pack, one
boot each. Run by an AI session in WSL; no real ND hardware.

- `tools/image/lane2-commands.sh` with `tools/image/lane2-commands/SFA1.cmds`, logged in as LANE2 (the user the
  script adds). The SYSTEM part at its end did not log in (ESCAPE at @ did not log LANE2 out; "SYSTEM" was then
  taken as a program name), so its last four lines ran as LANE2 too.
- The same script with `SFA2.cmds` as SYSTEM (`ND_WORK_USER=SYSTEM`): the file open for write. The first run used
  file number 100, which SYSTEM's scratch file already had (FILE NUMBER ALREADY USED); the run quoted here used 101.
- `tools/image/lane2-nd100.sh` with probe `tools/image/nd100-probes/MONSF.MAC` (real MAC FMAC-1408D and
  BRF-LINKER-C01 of the pack), as SYSTEM on terminal 1, `RUN_INPUT=RWACD`. The access was read back with
  `ndtool --stat`.

Why: in the sintranx programs sweep 16 installation programs stopped at 70B CallCommand with SET-FILE-ACCESS
(`src/docs/not-implemented-stops.md` in the sintranx repository row 2).

## 1. The line the 16 programs pass

sintranx master built with `make NDMONLIB=~/repos/ndmonlib BUILD_DIR=...` (ndmonlib with the 70B stop changed to
name the whole line), headless, SDL dummy video, MCP port 5896, `--mon-log`, user SYSTEM, a new terminal for each
program, each on a fresh copy of the owner's test root.

All 16 pass one form, on their own MODE file:

```
SET-FILE-ACCESS (SYSTEM)X-COM-36:MODE RWACD,RWACD,RWACD
```

(`X-COM-036` in INST-BASY-I05, WP-INST-100-N08, COS-BAS-IN-E04, IN-CONV-XX-A03, UE-INST-C07, IN-LINK-XX-B01,
UE-INSTALL-C.) A space between the name and the first tier, commas after. The MON log of ADA-INST-DD-A00 shows the
call right after its 50B OpenFile of `"(SYSTEM)X-COM-36":MODE` (file 101, access 0) with no close between: the
file is open for write when the command comes.

## 2. At the @ prompt (SFA1, LANE2; SFA2, SYSTEM)

Each line typed, what SINTRAN printed, and the access FILE-STATISTICS gave after it (public / friend / own).

| Typed | Printed | Access after |
|---|---|---|
| `SET-FILE-ACCESS` | `FILE NAME: ` | |
| answers `SFA1:DATA`, `N`, `R`, `RWACD` | `PUBLIC ACCESS (R,W,A,C,D IN COMBINATIONS OR N): `, `FRIEND ACCESS (...): `, `OWN ACCESS (...): ` | NONE / READ / RWACD |
| `SET-FILE-ACCESS SFA1:DATA RWACD,RWACD,RWACD` | nothing | RWACD / RWACD / RWACD |
| `SET-FILE-ACCESS SFA1:DATA,R,,` | `OWN ACCESS (...): ` (only that one) | (answered with a command line: ILLEGAL CHARACTER IN PARAMETER) |
| `SET-FILE-ACCESS SFA2 R,R,RWACD` | nothing | SFA2:SYMB R / R / RWACD (no type is :SYMB) |
| `SET-FILE-ACCESS ZZNOFIL:DATA,R,R,R` | empty line, `NO SUCH FILE NAME` | |
| `SET-FILE-ACCESS SFA3:DATA,X,R,R` | empty line, `ILLEGAL CHARACTER IN PARAMETER` | |
| `SET-FILE-ACCESS SFA3:DATA,NR,R,R` | nothing | R / R / R |
| `SET-FILE-ACCESS SFA3:DATA,rw,r,rwacd` | nothing | RW / R / RWACD |
| `SET-FILE-ACCESS SFA3:DATA,N,N,N` | nothing | NONE / NONE / NONE |
| `SET-FILE-ACCESS SFA3:DATA,N,N,RWACD` | nothing | NONE / NONE / RWACD (the owner with no D) |
| `SET-FILE-ACCESS SFA1:DATA,R,R`, then an empty answer | `OWN ACCESS (...): ` | R / R / RWACD (own kept) |
| `SET-FILE-ACCESS SFA1:DATA,R,R,R,R` | nothing | R / R / R (the fifth not read) |
| `SET-FILE-ACCESS (SYSTEM)FMAC-1408D:PROG,R,R,RWACD` (LANE2) | empty line, `NOT DIRECTORY ACCESS` | |
| `SET-FILE-ACCESS SFA1:DATA,` | the three ACCESS questions | |
| `SET-FILE-ACCESS (LANE2)SFA1:DATA RWACD,RWACD,RWACD` (LANE2) | nothing | RWACD / RWACD / RWACD |

SFA2, as SYSTEM, on SFB1:DATA (new: R / RWA / RWAD):

| Typed | Printed | Access after |
|---|---|---|
| `CONNECT-FILE SFB1:DATA,101,W`, then LIST-OPEN-FILES | `FILE NUMBER 000101 : (PACK-ONE:SYSTEM)SFB1:DATA;1` | |
| `SET-FILE-ACCESS (SYSTEM)SFB1:DATA RWACD,RWACD,RWACD` (open) | nothing | RWACD / RWACD / RWACD |
| `SET-FILE-ACCESS SFB1:DATA,N,R,RWA` (open) | nothing | NONE / READ / RWA |
| `CLOSE-FILE 101` | nothing | unchanged |

So an open file takes the new access at once; the program's own open MODE file is no obstacle.

## 3. Through 70B from an ND-100 program (MONSF, SYSTEM)

A the text, D T X loaded 1 2 3. Each case: the case number, N (P+1) or S (skip), A D T X after the call.

```
000001: N 000050 000001 000002 000003      CREATE-FILE SF1:DATA,0
000002: N 000065 000001 000002 000003      SET-FILE-ACCESS SF1:DATA RWACD,RWACD,RWACD
000003: N 000114 000001 000002 000003      SET-FILE-ACCESS SF1:DATA,N,R,RWA
000004:
NO SUCH FILE NAME
 N 000136 000001 000002 000003             SET-FILE-ACCESS ZZNOFIL:DATA,R,R,R
000005:
ILLEGAL CHARACTER IN PARAMETER
 N 000161 000001 000002 000003             SET-FILE-ACCESS SF1:DATA,X,R,R
000006: N 000202 000001 000002 000003      CREATE-FILE SF2:DATA,0
000012:OWN ACCESS (R,W,A,C,D IN COMBINATIONS OR N): RWACD
 N 000217 000001 000002 000003             SET-FILE-ACCESS SF1:DATA,R,,  (RWACD typed at the terminal)
```

A in each row is the address of that case's text, so A D T X come back as loaded, at P+1. SF1:DATA afterwards
(`ndtool --stat`): READ / READ / RWACD - case 12's R and the RWACD answered at the terminal, the friend tier left
from case 3.

## 4. What was built (ndmonlib 23fbae1)

`src/support/mon_command_line.c`: the row SET-FILE-ACCESS at the @ prompt and the ND-100 70B door, with the four
questions; the file work is `mon_file_set_access_letters` (`src/support/mon_file_rights.c`), which 237B
SetFileAccess now calls too, so both doors run one routine. Through 70B a parameter left out stops by name (SINTRAN
asks at the terminal; a program door here cannot). ndmonlib `docs/BUGS.md` M109 holds what is open.

## 5. Not measured

- SYSTEM on another user's file, and another user with D access (the code stops by name, as for 237B).
- An empty file name; a name in quotes; a sixth parameter and more.
- Whether the letters or the file are looked at first (021B on a file that is there, 056B with good letters only).
- 70B SET-FILE-ACCESS from an ND-500 program.

## 6. The 16 programs before and after

Headless sintranx as in section 1, the same 16 programs, each on a fresh root copy.

| | ndmonlib | Result |
|---|---|---|
| Before | 7f37f28 working tree, 70B stop naming the line | all 16 stop at 70B `SET-FILE-ACCESS (SYSTEM)X-COM-36:MODE RWACD,RWACD,RWACD` |
| After | 23fbae1 (working tree) | all 16 go past it; 14 stop at "MON 54B: no ND-100 calling form" (INST-BASY-I05, WP-INST-100-N08, COS-BAS-IN-E04, COS-LIB-IN-B02, 210636C00-IN-EN, IN-CONV-XX-A03, XMSG-IN-L03, 210733C00-IN, DOC-IN-S5-C05, INSTALL-FH-C01, UE-INST-C07, IN-LINK-XX-B01, TEXT-SYS-IN, UE-INSTALL-C); 2 at 70B `SET-LOCAL-MODE` (ADA-INST-DD-A00, INSTALL-ADA-A00) |

## 7. Another user's file, SYSTEM and a plain user (2026-12-23)

`tools/image/lane2-commands.sh` with `tools/image/lane2-commands/SFX1.cmds`, `ND_WORK_USER=SYSTEM`, a private
telnet port for terminal 2, a fresh copy of the base pack, one boot. SYSTEM on terminal 1 gave SET-AVAILABLE and
made the users LANE2 and LANE3 (LANE2 cannot give SET-AVAILABLE: PROTECTED COMMAND). LANE2 on terminal 2 made
SFX1:DATA (left as made: NONE / RWACD / RWACD) and SFX2:DATA (set to RWACD / RWACD / RWACD).

| Who | Typed | Printed | Access after (FILE-STATISTICS) |
|---|---|---|---|
| LANE3 | `SET-FILE-ACCESS (LANE2)SFX2:DATA,R,R,R` | nothing | READ / READ / READ |
| LANE3 | `SET-FILE-ACCESS (LANE2)SFX1:DATA,R,R,R` | `NOT DIRECTORY ACCESS` | (FILE-STATISTICS printed nothing) |
| SYSTEM | `SET-FILE-ACCESS (LANE2)SFX1:DATA,N,R,RWA` | `NOT DIRECTORY ACCESS` | (FILE-STATISTICS printed nothing) |
| SYSTEM | `SET-FILE-ACCESS (LANE2)SFX1:DATA RWACD,N,N` | `NOT DIRECTORY ACCESS` | (FILE-STATISTICS printed nothing) |

At the @ prompt, then: a user who is not a friend needed D in the public tier, and SYSTEM (not LANE2's friend) was
refused on SFX1 too. This does not yet agree with the Ada installer, which as SYSTEM took the skip of 237B on
(ADA-COMMON)X-COM-SCRATCH--X:0123 where ADA-COMMON's default is public R (that file's own word was not read). So no
rule for SYSTEM is drawn here. FILE-STATISTICS of a file whose public tier is NONE printed nothing, for SYSTEM too.
Built in ndmonlib (`mon_file_set_access`, BUGS.md M109): the plain-user rows; SYSTEM on another user's file stops by name.
