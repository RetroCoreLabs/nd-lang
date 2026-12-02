# 144B function 1, 75B, 45B and 336B function 12B on SINTRAN III (2026-12-02)

Run by the nd-lang session. "Lane 2" is SINTRAN III VSX/500 L on the nd100x emulator with its emulated ND-5000
(`tools/image/lane2-probes.sh`, `LANE2_LINK_ALL=1`, a fresh copy of nd100x's `ND5000.IMG`, work
user LANE2); "lane 1" is the nd500x `--monitor` shell with ndmonlib. Both are emulators; no real ND
hardware was used. Follows `planc-cobol-io-2026-12-01.md` section 4 (COBOL-85-K01 CIO1 stopped at
144B function 1) and `moncalls-m9-2026-11-30.md` section 2 (144B function 0).

## 1. 144B function 1 (Write-Record) on a disk file: probe G144W

`tools/image/nd500-probes/G144W.PLNC`: `MONITOR_CALL(144B, 1, buf(0), fno, p1, q)` from PLANC-500,
`q` a variable set to 12345 before each call, `buf` byte k = `k MOD 200 + 33`. After each call the
probe prints the case, R (error return) or N, ERRCODE (octal), q, the byte pointer (75B) and the
size (62B). Lane-2 output (the stale bytes of the disk page in cases 27 and 52 are as printed):

| case | call | answer | q | 75B | 62B |
|---|---|---|---|---|---|
| 10-12 | new file G144A, 50B access 2, 76B 2048, 74B 0 | N | - | 0 | 0 |
| 13 | write 2048 | N 0 | 12345 | 2048 | 2048 |
| 14 | 73B 48 | N 0 | 12345 | 2048 | 49 |
| 15 | 74B 0, read 64 | R 234B | 50 | 64 | 49 |
| 16 | 74B 40, read 16 | R 234B | 10 | 56 | 49 |
| 20 | new file G144B, access 2 | N | - | 0 | 0 |
| 21, 22 | write 6, write 6 | N 0 | 12345 | 6, 12 | 6, 12 |
| 23 | 74B 2, write 2 (`AA`) | N 0 | 12345 | 4 | 4 |
| 24 | 74B 20, write 4 | N 0 | 12345 | 24 | 24 |
| 25 | write 5 | R 1005B | 12345 | 24 | 24 |
| 26 | write 0 | N 0 | 12345 | 24 | 24 |
| 27 | 74B 0, read 30 | N 0 | 24 | 30 | 24 |
| 28, 29 | 73B 10, 73B 100 | N | - | 30 | 11, 101 |
| 41 | new file, access 0, write 6 | R 125B | 12345 | 0 | 0 |
| 43 | G144B access 1, write 6 | R 125B | 12345 | 0 | 101 |
| 45 | G144B access 3, 74B 0, write 6 | R 125B | 12345 | 0 | 101 |
| 51 | G144B access 2, write 4 | N 0 | 12345 | 4 | 4 |
| 52 | 74B 0, read 30 | N 0 | 4 | 30 | 4 |
| 61 | new file, access 2, 76B 2048, 74B 0, write 2048 | N 0 | 12345 | 2048 | 2048 |

Case 15 read the 64 bytes `33 34 ... 96` (all from the page, past the size 49). Case 27 read
`33 34 65 65 37 38 33 34 35 36 37 38`, eight old disk bytes, `65 65 35 36`, six old disk bytes:
bytes 4-11 written before the size went down to 4 are still read. Case 52 the same after 4 bytes
at 0.

Rules, function 1 (ND-500, disk file):

- DeviceParam1 is a count of bytes, written from Buffer at the byte pointer; the pointer moves on.
- DeviceParam2 is not written.
- The size becomes the byte after the write, also when that is less than it was.
- Odd count: 1005B, nothing changes. Count 0: success, nothing changes.
- Access 0, 1 and 3: 125B Not open for random write. Access 2 writes.

Rules, function 0, new (reads past the size inside the last page):

- All the bytes asked for are transferred from the page and the pointer moves on by them.
- q gets the bytes up to the size, made even (24, 50, 10).
- When the size ends on an odd byte inside the transfer: the error return with 234B ODD NUMBER OF
  BYTES (RIGHT BYTE IN LAST WORD INSIGNIFICANT).

75B from the ND-500 gives the byte pointer (the column above). 73B 48 gives size 49 at once.

Built: ndmonlib 445adf7 (function 1, function 0 past the size, 75B). Past the size the host file
keeps the bytes until the close; the bytes a disk page held before (cases 27, 52) are not known to
the host and read as 0 there (an emulator choice). Lane 1 with it: G144W prints what lane 2
printed except those old disk bytes.

## 2. What COBOL-85-K01 gets when it opens a file for input: probe G41C

CIO1 on lane 2 and lane 1 makes the same calls for its OPEN INPUT (nd100x MON log with
`LANE2_MON_LOG`, nd500x MON log): 50B access 3, 45B, 62B, 41B, 412B (segment 0, access 2), then it
reads the segment. `G41C.PLNC` writes a file as COBOL does (50B access 2, 76B 4000B, 74B 0, 144B 1
with 2048 bytes, 73B 60B, 43B) and prints the answers of those five calls.

- 45B: TypeRing 40000B, **status 0**, the file number. ndmonlib gave status 1: it read the access
  codes as 0 read, 1 write, 2 read/write. Fixed in ndmonlib 04c9aff (bit 0 is 0 for access 1, 3, 7;
  3 measured, the others by the bit's meaning).
- 62B 61B (49), 412B segment 2: the same on both lanes.
- 41B: the object entry differs in fields ndmonlib does not keep (header 110001B on lane 2, 100000B
  on lane 1; the version words, the access bits, the device word, the open count 2, the file
  pointer). With all those lane-2 bytes put into lane 1's answer for an experiment (not kept), CIO1
  read the same way as before, so they are not what makes CIO1's READ differ (section 4).

## 3. 336B function 12B and the top bit on the terminal: probes G336P, G336Q

COBOL-85-K01's CIO1 printed with bit 7 set on lane 1 when it ran after the ND Linker in the same
nd500x shell, and without it when it ran first. The linker calls 336B function 12B (array 1 0, "set
8-bit unmodified I/O"); ndmonlib set 8-bit mode for the rest of the shell, so the COBOL run-time's
bytes (which carry an even-parity bit) went out whole.

nd100x's terminal card takes bit 7 off every byte before the screen, so the transcript of lane 2
cannot show it. nd100x dae1b10 adds step W to its console trace (`ND100X_INPUT_TRACE`): the whole
byte the CPU writes. With it, on lane 2:

- every program's output (ND COBOL, the linker, CIO1) reached the terminal without bit 7; only the
  echo of typed commands had it (`ND` + 240B for the space);
- G336P: 2B OutByte of 301B and 317B came out as 101B and 117B before 336B 12B, after [1, 0], after
  [1, 1] and after [1, 0] again; 336B 12B with [1, 0] took the error return with **356B NOT 8 BITS
  CHARACTER LENGTH**. G336Q, the next program in the same log-in: 101B and 117B again.

The console line of lane 2 has 7-bit characters (TINFO 58BIT clear, ndmonlib
`mon_terminal_state.h`). ndmonlib 04c9aff answers [1, 0] on the console with 356B while 58BIT is
clear and stops by name for any other array (not measured: what [1, 1] answered was not printed).
After it CIO1 printed no byte with bit 7 on lane 1, also after the linker.

## 4. CIO1 on both lanes

Lane 1 (nd500x 37b8a93, ndmonlib abe78a5), COMPILE, LINKER-B01 and CIO1 in one shell: the run goes
to its end; CIO1-D:DATA is the 49 bytes of lane 2, byte for byte (`cmp`); the console has no byte
with bit 7. The output is lane 2's up to OPEN INPUT, and `END 10` and the run-time error 46 at
the end are the same; the READs differ:

| lane 2 | lane 1 |
|---|---|
| `[` CR LF `FIRST LINE` CR LF `SECONDTHIRD BEFORE` CR LF `FOURTH] 00` | `[` 40 spaces `] 00`, `[FIRST LINE ...] 00`, `[SECONDTHIRD BEFORE ...] 00`, `[FOURTH BEFORE ...] 00` |
| `END 10`, `RECORDS 0001` | `END 10`, `RECORDS 0004` |

Lane 2 gives the first 40 bytes of the file, CR LF included, as one record, then end of file;
lane 1 splits the records at CR LF as ND-60.144.3 5.3.1 describes RECORDING MODE T. Every MON call
COBOL makes for the input file answers the same on both lanes now (section 2; the 41B fields that
still differ were shown not to matter), and the segment page holds the same 49 bytes (the bytes
after them are 0 in COBOL's buffer). Where the difference comes from is not found: it is not in a
MON answer that was looked at. Not looked at: the ND-500 code of the COBOL run-time's READ and the
bytes it sees in the segment on lane 2 (a trace of both CPUs). BUGS.md P15 stays open for it.

Found later the same day (BUGS.md P15, closed): the run-time looks for LF with SLOCA in the segment
page; on lane 2 that page was not in memory, and nd500x's SLOCA (the ND-5000 of nd100x runs the same
CPU code) stored I1 at the end of the record on the page fault, so the restart found no LF. Fixed in
nd500x f8353a1; both lanes now give RECORDS 0004.
