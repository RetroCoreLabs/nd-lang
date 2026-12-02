# 117B and 120B from the ND-500: odd buffer address and odd byte count, measured 2026-12-01

Who ran it: the nd-lang session, on the emulators only (no real ND hardware). Lane 2: SINTRAN III VSX/500 L on
nd100x with its emulated ND-5000, a private copy of `ND5000.IMG` per run, `tools/image/lane2-probes.sh`
with `LANE2_LINK_ALL=1`. Lane 1: the same real PLANC-500 G, ND Linker B01 and PLANC-LIB on nd500x
(`tools/oracle/planc500-oracle.sh`).

Why: `tests/oracle/filelib/H04` (BUGS.md B10 part 5). Under SINTRAN III the random `OUTPUT` of the
1-byte array `r1` to record 1 and of `r5(3:7)` to record 2 gave `code  516` (1004B) and `FILESIZE`
40; nd500x wrote both and printed 1, 5 and 1050.

## What the library calls

`OUTPUT(f, record, array)` is `#UTFI` of PLANC-LIB, which makes 120B WriteToFile with the file
number, the flag 0, the buffer address, the record number as BlockNo and the length rounded up to
even bytes (`docs/measurements/file-routines-library-2026-10-20.md`). `INPUT` is `#INFI` and 117B
ReadFromFile the same way. The library rounds the count up, so from PLANC `OUTPUT` and `INPUT` only
the address can be odd.

The error table of the ND-500 monitor (ND-60.136.04A ND-500 Loader Monitor, and Appendix A of
SINTRAN III Monitor Calls ND-860228.2): 1004B "ODD BYTE ADDRESS" and 1005B "ODD BYTECOUNT", both
"returned from file access monitor calls".

## The probe

`tools/image/nd500-probes/G120.PLNC`: 221B CreateFile `G120D:DATA` with one page, PLANC `OPEN` with
`WX`, block size 512. `hb(0)` is at an even address and `hb(1)` at an odd one (read from the
answers: every call with `hb(1)` or `rb(1)` gave 1004B). Output of lane 2, the same as nd500x after
ndmonlib 97181b4:

| case | call | buffer | block | count | answer |
|---|---|---|---|---|---|
| 1 | 120B | even | 0 | 4 | N, written |
| 2 | 120B | odd | 1 | 4 | R 1004B |
| 3 | 120B | even | 2 | 3 | R 1005B |
| 4 | 120B | odd | 3 | 3 | R 1004B (the address first) |
| 5 | 120B | even | -1 | 2 | N |
| 6 | FILESIZE | | | | 6: the failed writes wrote nothing and did not move the position |
| 7 | 117B | even | 0 | 4 | N, `ABCD` |
| 8 | 117B | odd | 0 | 4 | R 1004B, the buffer unchanged |
| 9 | 117B | even | 0 | 3 | R 1005B, the buffer unchanged |
| 10 | 117B | odd | 0 | 3 | R 1004B |
| 11 | 120B | even | 0 | 1 | R 1005B |
| 12 | FILESIZE | | | | 6 |
| 13 | 120B | odd | 0 | 0 | R 1004B (also for count 0) |
| 14 | FILESIZE | | | | 6 |

nd500x before the fix answered N for every case and FILESIZE 3005B.

## The fix

ndmonlib 97181b4: one check in the file layer, `mon_nd500_transfer_area` (`mon_file_table.c`), used
by the ND-500 entries of 117B and 120B before the count-0 shortcut. The ND-500 entry of 120B writes
through `mon_file_write_at` like the ND-100 entry. Test `test_g120_odd_address_and_count`. nd500x
e8cf3d3 takes that ndmonlib.

Not measured: where SINTRAN III puts this check against the file-number and access checks (every
case used a file that was open for random write).

## H04

With nd500x on ndmonlib 97181b4, H04 prints `code  516` and `n` 2 for records 1 and 2 and `FILESIZE`
40. A third lane-2 run (a new boot) printed the same bytes as nd500x. `tests/oracle/filelib/H04.out`
was made again from the nd500x run with `tools/oracle/planc500-oracle.sh`.
