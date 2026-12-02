# 76B SetBlockSize: the largest block size, measured 2026-12-01

Who ran it: the nd-lang session, on the emulators only (no real ND hardware). Lane 2: SINTRAN III VSX/500 L on
nd100x with its emulated ND-5000, a private copy of `ND5000.IMG` (MD5
7fa5fbba0c905ca2b828267d0d7e5fd8) per run. ND-500: `tools/image/lane2-probes.sh` with
`LANE2_LINK_ALL=1`, two runs on two boots. ND-100: `tools/image/lane2-nd100.sh`, two runs on two
boots. The two runs of each CPU were byte for byte the same.

Why: `tests/host` H04 expected `100000 BLOCKSIZE` to give 174B. That came from an ndmonlib limit
nobody had measured; ndmonlib 689d6eb raised it to 2 x 177777B bytes, also not measured from the
ND-500 side.

New cases of `tests/moncall/cases/M76.cases`, all on the scratch file 100B:

| case | size (bytes; ND-100: words) | ND-500 | ND-100 |
|---|---|---|---|
| 10 | 100000 | N 0 | - |
| 11 | 65535 (odd) | R 174B | - |
| 12 | 65536 | N 0 | - |
| 13 | 131070 | N 0 | - |
| 14 | 131071 (odd) | R 174B | - |
| 15 | 131072 | R 174B | - |
| 16 | 1048576 | R 174B | - |
| 17 | 2147483646 | R 174B | - |
| 18 | 177777B words | - | skip, A 177777B |
| 19 | 512 (back to the default) | N 0 | skip |

So SINTRAN III takes every even size up to 131070 bytes and refuses 131072 and more with 174B.
There is no even size between the two, so the limit is fixed on both sides. ndmonlib 689d6eb already
had this limit; ndmonlib 0dbb05f only states the measurement, and its test
`test_m18_1B_62B_76B_as_sintran` checks these cases.

H04 (`tests/oracle/filelib/H04`) on lane 2, two boots: `100000 BLOCKSIZE` gave no error code. The
`code  124` line of `H04.out` is gone; the file was made again by `tools/oracle/planc500-oracle.sh`
on nd500x 137005f, which printed the old text without that line. Lane 2 differs from H04.out at
another place too (`BUGS.md` B10 part 5).

Goldens: `tests/moncall/golden/nd500/M76.out` and `nd100/M76.out` (`tools/moncall/save-goldens.sh`).
