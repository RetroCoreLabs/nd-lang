# ND-100 calling forms, fourth batch: 142B, 134B, 140B, 237B, 274B, 215B, 244B on lane 2 (2026-12-09)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), `tools/image/lane2-nd100.sh` with the real MAC
(FMAC-1408D) and BRF-LINKER-C01 of the pack, logged in as SYSTEM on terminal 1, on a fresh copy of the base pack,
one boot. Probes `tools/image/nd100-probes/MONWE.MAC`, `MONWF.MAC`, `MONWG.MAC`. Run by an AI session; no real
ND hardware.

Why: in the sintranx sweep these calls stopped ND-100 programs with "no ND-100 calling form": 142B (the four
XMSG-XROU / XMSG-XR-S :BPUN), 215B (UE-RENAME-A00/A01, UEER-RENAME-D00), 244B (FILE-MANAGER), 134B (ACCRT-203074C,
ACCRT-F00, ZSB0001), 140B (BACKUP-SERV-H01/H04), 237B (TLX-SERVICE-B01, SSY-SERVER-A04/A05), 274B (BACKUP-H02/H06).

## 1. The registers the programs used (sintranx headless, `--mon-log`)

sintranx master f343677 built with `make NDMONLIB=~/repos/ndmonlib SX_ND100X_DIR=~/repos/nd100x`, on a copy of
`~/sintranx-test/root`, SDL dummy video, MCP port 5895, user SYSTEM, a new terminal for each program.

| Program | Call | A | D | T | X |
|---|---|---|---|---|---|
| XMSG-XROU-CX-J00:BPUN | 142B | 032463B | 023337B | 000064B | 001434B |
| UE-RENAME-A00 | 215B | 002136B (buffer) | 000037B | 0 | 0 |
| FILE-MANAGER | 244B | 0 | 000024B | 0 | 161733B (buffer) |
| ZSB0001 | 134B | 000020B | 002425B | 000343B | 003614B |
| BACKUP-SERV-H01 | 140B | 003771B (list) | 1 | 003771B | 1 |
| TLX-SERVICE-B01 | 237B | 002426B | 002431B | 002307B | 002312B |
| TELNET-SERV-B05 | 315B | 000055B | 3 | 4 | 000061B |

## 2. MONWE: 215B, 244B, 274B, 140B, 237B

The loop and row form of MONWD.MAC. Each row: the letter, N (back at P+1) or S (skip), A D T X after the call,
then 40B words of the buffer when the row has one (filled with 177777B before the call). The program file's
header is 400B words, so the probe's addresses are the file's word index less 400B: FN1 (FMAC-1408D:PROG') 355B,
FN2 (ZZNOFIL:DATA') 366B, FN3 (FMAC-1408') 376B, FN4 (MONWE:BRF') 404B, the letters R' 412B, RW' 414B,
RWACD' 417B, the buffer 554B.

```
row  call  loaded
a    215B  A buffer, T 0, X 0
b    215B  T 0, X 1
c    215B  T 7 (RONNY), X 0
d    215B  T 0, X 777B
e    244B  T 0, X buffer, A 0
f    244B  T 1
g    274B  X FMAC-1408D:PROG'
h    274B  X ZZNOFIL:DATA'
i    274B  X FMAC-1408'
j    140B  A a list: device 1, input part
k    140B  device 1, output part
l    140B  device 777B, input part
m    237B  X MONWE:BRF', T R', D RW', A RWACD'
n    237B  X ZZNOFIL:DATA', the same letters
```

Rows (A D T X loaded 11 22 33 44 unless the row says otherwise):

```
a S 000554 000000 000000 000000 100000 051511 047124 051101 047047 000000 000000 000000 000000 042101 052101 000000 000000 000007 000040 000000 000000 000000 000000 000000 140714 151130 000000 000000 000000 000000 000000 000077 177777 177777 000000 000001
b S 000554 000000 000000 000001 100000 046501 041515 026501 051105 040447 000000 000000 000000 042101 052101 000001 000001 000007 000040 000000 000000 000001 000000 000000 140714 151130 000000 000000 000000 000000 000000 000100 177777 177777 000000 000100
c S 000554 000000 000007 000000 110000 052105 051524 023400 000000 000000 000000 000000 000000 051531 046502 003400 003400 001777 000010 000000 000000 003400 000000 000002 141155 060447 141155 060457 141155 060447 000000 000003 000000 012333 040000 045570
d N 000305 000000 000000 000777 (the buffer as filled: 177777B)
e S 000001 000000 000000 000554 150004 001100 000000 002500 000000 050101 041513 026517 047105 023400 000000 000000 000000 040000 044374 040000 044376 000000 044044 000000 011572 (then 177777B)
f S 000001 000000 000001 000554 (25B words of 0, then 177777B)
g S 000013 000013 000000 000355
h N 000056 000022 000033 000366
i N 000056 000022 000033 000376
j N 023337 000022 000033 000044
k N 023337 000022 000033 000044
l N 177777 000022 000033 000044
m S 000417 000414 000412 000404
n N 000056 000414 000412 000366
```

What the rows say:

- **215B GetObjectEntry**: A the buffer, T the directory index in the left byte and the user index in the right,
  X the object index. Skip with the 64-byte object entry in the buffer, A D T X as loaded. SYSTEM object 0 is
  SINTRAN:DATA, object 1 MACM-AREA:DATA, RONNY object 0 TEST:SYMB. Words 11 and 12 (next and previous version)
  and word 17 (the object index) hold the user index in the left byte and the object index in the right
  (003400B for RONNY object 0). Object 777B: 305B in A at P+1, the buffer not written.
- **244B GetDirEntry**: T the directory index, X the buffer. Skip, A 1 (the manual: 1 or 5 spare-track
  allocation, 3 none), D T X as loaded, 25B words (42 bytes) written. Directory 0 is PACK-ONE (the name in
  words 5 to 9); directory 1 gave 25B words of 0 and also A 1.
- **274B GetFileIndexes**: X the name. Skip with A the object index (13B), D the object index of the next version
  (13B, the same), T 0 (directory 0, user 0), X as loaded. A file that is not there: 056B in A at P+1, D T X as
  loaded. FMAC-1408' with no type: 056B (the pack has FMAC-1408D:PROG, no FMAC-1408:SYMB).
- **140B ReservationInfo**: A the address of a list (device, input/output flag). Back at P+1 with the status in A,
  D T X as loaded: device 1 input and output part 023337B (BAK01, the background program of terminal 1, where the
  probe ran), device 777B 177777B. The same answers the ND-500 entry gives (probes GTNR, GTNS).
- **237B SetFileAccess**: X the file, T the public letters, D the friend letters, A the own letters, each text
  ended by an apostrophe. Skip with A D T X as loaded; a file that is not there 056B at P+1 with D T X as loaded.
  The access set on MONWE:BRF was not read back.

## 3. MONWF: 134B ExitRTProgram

Prints B, makes MON 134 at address 11B with A 20B D 2425B T 343B X 3614B (ZSB0001's registers), then N or S, then
E. The console (raw log, `cat -A`):

```
@PMONWF^M$
B^M$
USER BREAK AT      12B^M$
@...
```

The program ended in the call: neither return was taken. SINTRAN printed CR LF, `USER BREAK AT`, the address
AFTER the MON (12B) in 8 characters with B, CR LF, and the @ prompt came back. (For ESCAPE in 1B the address
printed is the MON's own, `terminal-settings-program-end-2026-12-07.md`.) Nothing was logged on the console.

## 4. MONWG: 142B ToErrorDevice

Prints B, makes MON 142 at address 7 with A 032463B, T 000064B, D 023337B, X 001434B (XMSG-XROU-CX-J00's
registers), then N or S, then E. The console:

```
@PMONWG^M$
B^M$
  ERROR 00 AT     10; ILLEGAL MONITOR CALL^M$
    142^M$
^M$
@^M$
ERROR   * 15B:0B * 1988-12-16 09:34:54 * BAK01.10B^M$
          SINTRAN III Runtime System^M$
          Illegal monitor call^M$
          Monitor call number...142B^M$
```

The program ended in the call. The address is the one after the MON (10), printed as `AT` and 7 characters, the
form of the ERROR 24 lines (nd100x `nd100_run.c`). The two numbers in A and T do not show. The run script's
40 s wait for @ timed out because the report on the console came after the prompt; the program had ended. The
same end as probe MONOU (`terminal-numbers-2026-12-02.md` section 9).

## 5. Built (ndmonlib 54b9fa0, BUGS M105; NDInsight e142d995 for the YAML master copies)

`calling.nd100` blocks for all seven calls. Work parts:

- 142B: prints the two lines and ends the program (the console report is not written, as for 65B).
- 134B: prints the USER BREAK AT line and ends the program. The ND-500 entry gave -1; it now stops by name.
- 140B: the code of the ND-500 entry, shared.
- 237B: the work of the ND-500 entry (the letters, then `mon_file_set_access`), shared.
- 274B: `mon_file_indexes_of_name` (the lookup of the other file calls, then the object index from USERS.JSON); the
  next version is the object index (the host keeps one version a file). The ND-500 entry gave -1; it now stops by
  name.
- 215B and 244B: the form is generated, every case stops by name. ndmonlib builds an object entry only for an open
  file; a sintranx root keeps no directory entry (BUGS M105).

Stop by name: after a 142B or 134B end the next program's 321B function 7; 237B and 274B texts with no
apostrophe or with bit 7 set; 274B an abbreviated name, another user's file, a user or version in the name, no
type when NAME:SYMB is there. Test `test_mon_handlers` `test_nd100_batch4`: 11 checks failed with the seven
entries taken out of the generated table, 0 with them; ctest 44 of 44 (2 skipped as before).

## 6. The blocked programs before and after (sintranx headless)

sintranx f343677 built against the ndmonlib working tree with 54b9fa0 in it (other sessions' uncommitted changes
in it too), a fresh copy of the test root, user SYSTEM, the MCP `run` tool with 20 s.

| Program | Before | After |
|---|---|---|
| XMSG-XROU-CX-J00, XMSG-XR-S-CX-J00, XMSG-XROU-NX-J00, XMSG-XR-S-NX-J00 (:BPUN) | 142B no form | ended: `ERROR 00 AT  14301; ILLEGAL MONITOR CALL` / `142` (as SINTRAN ends a background program that makes 142B) |
| ACCRT-203074C:BPUN, ACCRT-F00:BPUN | 134B no form | ended |
| ZSB0001 | 134B no form | ended: `END OF FILE`, `USER BREAK AT    3616B` |
| BACKUP-SERV-H01, BACKUP-SERV-H04 | 140B no form | MON 151B: the YAML has the form, the handler has no work part |
| TLX-SERVICE-B01 | 237B no form | ended: `ERROR IN INIT-FILE.` (its own text; the first run went past 20 s, the second ended) |
| SSY-SERVER-A04, SSY-SERVER-A05 | 237B no form | ended: `SPRINT server FATAL error. Can not open backup file`, `No such user name in main directory(s)` |
| UE-RENAME-A00, UE-RENAME-A01, UEER-RENAME-D00 | 215B no form | 215B stops by name: the entry of a file not open is not built (directory/user 0, object 0) |
| FILE-MANAGER | 244B no form | 244B stops by name: no directory entry is kept |
| BACKUP-H02, BACKUP-H06 | 274B (sweep) | 230B GetEscLocalChars on a terminal other than 1 (the run tool opens a new terminal; 274B is after it) |

## 7. MONWH: 215B where no file is (2026-12-09)

Probe `tools/image/nd100-probes/MONWH.MAC`, the row form of MONWE with 215B rows only, run with
`tools/image/lane2-nd100.sh` on a fresh copy of the base pack, one boot, SYSTEM on terminal 1. Run by an AI session;
no real ND hardware. A the buffer (filled with 177777B), D 0, T and X as in the row:

```
row  T     X     what
a    0     200   SYSTEM, past its last file (slots 0-133B, 135B-137B on the base pack)
b    0     134   SYSTEM, free on the base pack (the probe's own MONWH:MAC took it)
c    2     3     UTILITY, past its last file (0-2)
d    10    0     TEST, no files
e    11    0     no user 11B
f    400   0     directory 1
g    7     1     RONNY, past its one file
h    2     0     UTILITY object 0
i    0     377   SYSTEM
j    0     400   SYSTEM
```

Results: rows a, c, d, e, f, g and i: N, A 000247 (247B Object entry not used), D T X as loaded, the buffer not
written. Row j: N, A 000305 (305B Object index too large), as object 777B in MONWE row d. Row b: S, MONWH:MAC, header
100000, words 11, 12 and 17 000134, access 002367, type 10, opened 1 time, pointer 040000 043260. Row h: S,
BACKUP-SERV-I05:PROG, header 110000, words 11, 12 and 17 001000, word 16 0, pointer 040000 041535.

Built in ndmonlib 5359209 (BUGS M108): the entry of a closed file comes from the routine that makes the COSMOS file
server's directory walk entry; 247B and 305B as above; the file pointer's low word (the disc place) is 0. A caller
other than SYSTEM, a directory above 1 and an open file stop by name.

Rerun (sintranx 07c7c05 built against ndmonlib with 5359209, a copy of the test root, user SYSTEM, MCP `run` with
20 s): UE-RENAME-A00, UE-RENAME-A01 and UEER-RENAME-D00 now find SYSTEM's object 0, 100-ERRCOR-2339B:BPUN, and stop
because a program file's open count is not kept (loads are not counted, ndmonlib BUGS M48). Before: 215B stopped
for every file not open (section 6). FILE-MANAGER showed its screen and was waiting for input at 20 s; the area
listing was not reached in this run.

## 8. Not done in this batch

- **315B LAMUFunction** (TELNET-SERV-B05, XBU0001R): not measured.
- **215B** for a closed file and **244B**: measured, not built (section 5); 215B built later (section 7).
- **60B** and **347B**: left for their own work, as asked.

## 9. A difference seen in sintranx (not changed here)

sintranx `src/subsys/nd100/nd100.c` prints a user break as `"\r\nUSER BREAK AT %8oB\r\n"`: a space after AT and
then 8 characters, 9 in all. SINTRAN III printed `AT` and then 8 characters, both here (`USER BREAK AT      12B`)
and in `terminal-settings-program-end-2026-12-07.md` (`USER BREAK AT       1B`, `USER BREAK AT      20B`).
