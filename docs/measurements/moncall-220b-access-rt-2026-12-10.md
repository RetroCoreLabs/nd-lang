# MON 220B DirectOpen: access codes with the own tier, and RT programs (2026-12-10)

What SINTRAN III VSX/500 L answered to MON 220B DirectOpen (and 50B OpenFile) for the two cases ndmonlib BUGS
M95 had answered without a measurement: access codes 3, 4, 6, 7, 10B and 11B with the file's own tier, and an
RT program started by a user other than SYSTEM. Lane 2: SINTRAN III on nd100x with its emulated ND-5000, a private
copy of the lane-2 pack (`tools/image/lane2-commands.sh`; no telnet port, no D100). No real ND hardware was used.
Claude ran it in WSL.

- Probe: `tools/image/nd100-probes/MONDB.MAC` (ND-100 MAC, the register form of 50B as in MONDA: X the name, A the
  default type, T the access code; JMP on error with the number in A, the skip return with the file number in A;
  each file opened is closed again at once with 43B). One line per case: the case number (octal), `S` or `N`, A.
- Command file: `tools/image/lane2-commands/DOB1.cmds`, run as
  `LANE2_FILES="MONDB.MAC=SYSTEM/MONDB:MAC" tools/image/lane2-commands.sh OUT DOB1.cmds`
  (MONDB.MAC with `)9BEG ... )LINE` and even parity, as `lane2-nd100.sh` makes it).

## 1. The files

LANE2 made K1 to K6, SYSTEM made S1 and S2; FILE-STATISTICS printed:

| File | Kind | Public | Friend | Own |
|---|---|---|---|---|
| `(PACK-ONE:LANE2)K1:DATA` | indexed | NONE | NONE | READ, WRITE |
| `(PACK-ONE:LANE2)K2:DATA` | indexed | NONE | NONE | READ, WRITE, APPEND |
| `(PACK-ONE:LANE2)K3:DATA` | CONTIGUOUS FILE (2 pages) | NONE | NONE | READ, WRITE |
| `(PACK-ONE:LANE2)K4:DATA` | CONTIGUOUS FILE | NONE | NONE | READ, WRITE, APPEND, COMMON |
| `(PACK-ONE:LANE2)K5:DATA` | CONTIGUOUS FILE | NONE | NONE | READ |
| `(PACK-ONE:LANE2)K6:DATA` | CONTIGUOUS FILE | READ, WRITE, APPEND, COMMON | NONE | NONE |
| `(PACK-ONE:SYSTEM)S1:DATA` | (0 pages) | NONE | NONE | READ, WRITE |
| `(PACK-ONE:SYSTEM)S2:DATA` | (0 pages) | READ | NONE | NONE |

## 2. What was printed

The program `PMONDB` (MAC with FMAC-1408D, linked with BRF-LINKER-C01) was run five ways: (1) as SYSTEM; (2) the
same program RT-loaded (`RT-LOADER`, NEW-SEGMENT 140, priority 50, ring 2) and started with `RT MONDB` by SYSTEM;
(3) `(SYSTEM)PMONDB` as LANE2; (4) `(SYSTEM)PMONDB` as user RT; (5) `RT MONDB` typed by user RT. `RT MONDB` typed
by LANE2 printed `PROTECTED COMMAND` and the program did not run (LIST-RT-DESCRIPTION MONDB stayed PASSIVE with
the same LAST STARTED). RT programs got file number 100B, the background programs 101B; below `S` is opened.

| Case | Call, file, access | (1) SYSTEM | (2) RT by SYSTEM | (3) LANE2 | (4) user RT | (5) RT by user RT |
|---|---|---|---|---|---|---|
| 1-6 | 220B K1: 3, 4, 6, 7, 10B, 11B | S S 112 114 102 113 | same | same | same | same |
| 7-14 | 220B K2: 3, 4, 6, 7, 10B, 11B | S S 112 114 102 S | same | same | same | same |
| 15-22 | 220B K3: 3, 4, 6, 7, 10B, 11B | S S 112 114 S 113 | same | same | same | same |
| 23-30 | 220B K4: 3, 4, 6, 7, 10B, 11B | S S S S S S | same | same | same | same |
| 31-36 | 220B K5: 3, 4, 6, 7, 10B, 11B | S 113 112 114 113 113 | same | same | same | same |
| 37-44 | 220B K6: 3, 4, 6, 7, 10B, 11B | 111 113 112 114 113 113 | same | same | same | same |
| 45 | 220B S1 1 | S | S | 111 | S | S |
| 46 | 50B S1 1 | S | 111 | 111 | 111 | 111 |
| 47 | 220B S2 1 | 111 | 111 | S | 111 | 111 |
| 50 | 50B S2 1 | 111 | 111 | S | 111 | 111 |

(Case numbers are octal: 1-6 are 1 to 6, 7-14 are 7 to 14B, and so on. The whole transcript was not kept in the
repository; the table above is every line the five runs printed.)

## 3. What it shows

- **Access codes with the own tier** (220B on LANE2's files, the same in all five runs, also for LANE2 itself):
  3 needs R (111B); 4 needs R and W (113B); 6 and 7 without C give 112B and 114B on every file, indexed or
  contiguous, whatever the other letters; with R, W, A and C (K4) both open. 10B: on a contiguous file R and W
  open (K3, K4) and less gives 113B; on an indexed file R and W, or R, W and A, without C give 102B. 11B needs R, W
  and A (113B), on either kind.
- **RT programs**: started by SYSTEM or by user RT, an RT program gave user RT's answers in every case, and 220B
  gave it the own tier (case 45). With 50B on SYSTEM's files it is not SYSTEM: S1 (own RW) and S2 (public R) both
  111B, as for user RT (4); SYSTEM itself opened S1 (1). So user RT does not get S2's public tier; why (friend list
  of SYSTEM on this pack, or another rule) was not looked at here.
- **RT is refused to other users**: LANE2 typing `RT MONDB` got `PROTECTED COMMAND`. An RT program started by
  another user than SYSTEM or RT was therefore not seen; how one could be started otherwise (MON 100B from a
  background program of another user) was not measured.
- 220B for a public user (LANE2 on SYSTEM's files) answered as 50B (cases 45 to 50).

Built in ndmonlib 7a90165 (`mon_220B_DirectOpen.c`, `mon_rights_open_error` in `mon_file_rights.c`, the open in
`mon_file_table.c`, `MonRtProgram.started_by`; test `test_mon_handlers` `test_nd100_220B_rt_and_codes`). Still
stopped by name (ndmonlib BUGS M95): 220B from an RT program another user started; codes 6 and 7 with C but not all
of R, W, A; 10B on an indexed file with other tiers, or on a file whose kind is not known; 12B and 13B with a tier
other than R, W, A and C.
