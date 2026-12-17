# MON 220B DirectOpen on another user's file: SYSTEM, user RT and an RT program (2026-12-10)

What SINTRAN III VSX/500 L answered when user SYSTEM, user RT and an RT program opened files of another user
with MON 220B DirectOpen and with MON 50B OpenFile. Lane 2: SINTRAN III on nd100x with its emulated ND-5000, a
private copy of the lane-2 pack (`tools/image/lane2-commands.sh`; no telnet port, no D100). No real ND hardware
was used. Claude ran it in WSL.

- Probe: `tools/image/nd100-probes/MONDA.MAC` (ND-100 MAC, the register form of 50B: X the name, A the default
  type, T the access code; JMP on error with the number in A, the skip return with the file number in A; each
  file opened is closed again at once with 43B).
- Command file: `tools/image/lane2-commands/DOP1.cmds`, run as
  `LANE2_FILES="MONDA.MAC=SYSTEM/MONDA:MAC" tools/image/lane2-commands.sh OUT DOP1.cmds`
  (MONDA.MAC with `)9BEG ... )LINE` and even parity, as `lane2-nd100.sh` makes it).

## 1. The files

LANE2 made the three files and set their access; FILE-STATISTICS printed:

| File | Public | Friend | Own |
|---|---|---|---|
| `(PACK-ONE:LANE2)H2F:DATA;1` | NONE | NONE | READ, WRITE |
| `(PACK-ONE:LANE2)H2G:DATA;1` | READ | NONE | NONE |
| `(PACK-ONE:LANE2)H2N:DATA;1` | NONE | NONE | NONE |

## 2. What was printed

Each row: the case letter, `S` (skip return: opened, A the file number) or `N` (normal return: error, A the
error number). The program was run three times: `PMONDA` as SYSTEM (MAC with FMAC-1408D, linked with
BRF-LINKER-C01); the same program RT-loaded (`RT-LOADER`, NEW-SEGMENT 140, LOAD MONDA, priority 50, ring 2)
and started with `RT MONDA` by SYSTEM; and `(SYSTEM)PMONDA` after logging in as user RT (empty password).

| Case | Call, file, access | SYSTEM | RT program | user RT |
|---|---|---|---|---|
| A | 220B H2F 1 | S 000101 | S 000100 | S 000101 |
| B | 50B H2F 1 | N 000111 | N 000111 | N 000111 |
| C | 220B H2F 0 | S 000101 | S 000100 | S 000101 |
| D | 50B H2F 0 | N 000106 | N 000106 | N 000106 |
| E | 220B H2G 1 | N 000111 | N 000111 | N 000111 |
| F | 50B H2G 1 | S 000101 | S 000100 | S 000101 |
| G | 220B H2G 0 | N 000106 | N 000106 | N 000106 |
| H | 50B H2G 0 | N 000106 | N 000106 | N 000106 |
| I | 220B H2N 1 | N 000111 | N 000111 | N 000111 |
| J | 50B H2N 1 | N 000111 | N 000111 | N 000111 |
| K | 220B H2F 2 | S 000101 | S 000100 | S 000101 |
| L | 220B H2F 5 | N 000110 | N 000110 | N 000110 |

After the RT run, LIST-RT-DESCRIPTION MONDA: PASSIVE.

## 3. What it shows

- **220B gives SYSTEM and RT the file's own tier and nothing else**: with own RW, read (1), write (0) and
  read-write (2) opened; append (5) needs W and A and gave 110B. With own N, 111B and 106B even though the public
  tier has READ. With all N, 111B: SYSTEM gets no access beyond the owner's.
- **50B gives them the public tier**, as for any other user (H2G read opened, H2F refused).
- **The same for SYSTEM, user RT and an RT program.** The RT program was started by SYSTEM, so its case does not
  separate "an RT program" from "started by SYSTEM"; an RT program started by another user was not measured.
- The RT program got file number 100B where the background programs got 101B. Why was not looked at here.

Built in ndmonlib 2d17aec (`mon_220B_DirectOpen.c`, `mon_file_open_owner_rights` in `mon_file_table.c`, test
`test_mon_handlers` `test_nd100_220B`); X = 0 (the name from the terminal) still stops by name (ndmonlib BUGS M95).
