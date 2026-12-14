# The last page of a file, and the scratch file's byte count, on lane 2 (2026-12-14)

Two differences the compiler byte comparison found in ndmonlib's file layer
(`test-system-layout-2026-12-13.md`, section "Compiler output, byte comparison (round 10, phase 2)",
points (1) and (3)), measured on lane 2: SINTRAN III VSX/500 L on nd100x, as SYSTEM, each run on its own
copy of the pack (`~/fl1-work/run3` to `run10`). ND-100 probes in `tools/image/nd100-probes/` (FLA, FLB, FLC,
FLD), run with `tools/image/lane2-nd100.sh` (FMAC-1408D and BRF-LINKER-C01 of the pack) or put as :PROG with
`tools/image/lane2-commands.sh`. Result lines: the case, ":", N (back at P+1) or S (skip), then A D T X
after the call, octal; a double word is A (high) D (low).

## 1. Reading at and past the end of the last page

FLA makes `FLR-A:DATA` with access 0 and 20443B (8483) bytes written with 2B: 5 pages, bytes 0-10239.
FLB, the next program, opens it with access 2.

| Case | Call | Lane 2 |
|---|---|---|
| 11 | 62B | S, 0 020443B (8483) |
| 12-15 | 7B ReadBlock blocks 20B-23B (block size 512 bytes, 76B not called) | S each |
| 16 | 7B block 24B (bytes 10240-10751) | N, A 022B No such page; the area not written |
| 17 | 74B to 0 20442B (access 2) | S |
| 20-22, 24-25 | 1B after it | N, A 124B (1B on a file opened with access 2; byte reads not measured here) |
| 23 | 74B to 0 23777B (10239, inside the last page, after the byte count) | S |
| 26 | 75B | S, 0 23777B |

Block 20B: word 0 020041B, word 221B 041257B (high byte 102B is the file's byte 8482, low byte 257B the
first byte after the count), 222B 057257B, 377B 146154B. Blocks 21B and 22B hold other non-zero words, block
23B 046013B then zeros: the bytes after the byte count are what the disc pages held before, not zeros. In
round 10 the file was put on the pack by ndtool, whose pages after the count were 0, so MAC's listing showed
zeros there.

So ReadBlock reads every block that starts inside the page holding the last byte, and the first block after
that page is 022B, as 117B (MONPO, `nd100-compilers-shell-2026-11-30.md` section 9).

## 2. The scratch file's byte count

| Run | Program and case | Lane 2 |
|---|---|---|
| run3 | FLA 01: 62B on 100B at the start (a fresh copy of the pack) | 1 010000B (69632, 34 pages, SCRATCH01) |
| run3 | FLA: 120B on 100B blocks 0-23B, 400B words each; 02: 62B | 1 010000B, unchanged |
| run3 | FLB 01: 62B on 100B, MAC and BRF-LINKER run in between | 1 010000B |
| run3 | FLB 02: 120B block 0, 35B words (58 bytes); 03: 62B; 04: 75B | A 0; 1 010000B; 0 72B |
| run3 | FLB, `FLO-A:DATA` (10240 bytes from FLA) opened with access 2: 120B block 0, 35B words; 62B; closed, opened again, 62B | 0 024000B each time |

A write of 58 bytes from byte 0 does not lower the byte count, on the scratch file and on an ordinary file,
before and after a close. ndmonlib does the same.

run5 (`lane2-commands.sh`, PFLA, PFLC and CC-100-A, CC-COM-100 of the test root, C1S:SYMB of round 10 put
on SYSTEM): FLC prints 62B and 75B of 100B, then 117B block 0 of 40B words (words 0, 1, 34B-37B).

| Step | FLC 62B | 75B | words |
|---|---|---|---|
| at the start | 1 010000B | 0 0 | 046105B 042103B 0 0 0 0 |
| after PFLA | 1 010000B | 0 024000B | 052501B ... |
| after `CC-100-A C1S:SYMB` (Errors: none, Code 14w, Data 13w, Chks 122002) | 0 72B (58) | 0 72B | 021440B 030440B ... 006412B 052501B 052501B 052501B |

So on SINTRAN the C compiler run leaves the scratch file with 58 bytes, while the words after them are still
FLA's: the count went down without the bytes being cleared.

Which step does it, each run after FLA (10240 bytes of 052501B written into the 69632-byte scratch file), the
steps CC-100-A makes on 100B in sintranx's monitor-call log of round 10 (calls #93-#104):

| Run | Probe | 62B in the probe after the write | 62B, 75B in FLC, the next program |
|---|---|---|---|
| run6, run7 | FLD: 62B, 75B, 74B to 0 0, 62B, 75B, 120B **block 0** 35B words, 62B, 75B | 1 010000B (69632), 75B 72B | 1 010000B, 72B |
| run8 | FLB (block 0, no 74B) | 1 010000B | 1 010000B, 72B |
| run9 | FLE: FLD, then the program ends by 70B `PFLC`, as CC-100-A ends by 70B | 1 010000B | 1 010000B, 72B |
| run10 | FLG: FLD with the write at **block -1** (CC-100-A's 120B list holds 177777B as the block, call #103) | 0 72B (58), 75B 72B | 0 72B, 72B; words 0-2 041102B, 35B-37B 052501B |

So a 120B write at block -1 (at the byte pointer, here 0) sets the byte count to the end of the write, at once,
also when the file held more; a write at block 0 keeps the count. That is the step: ndmonlib kept the count
for both, so CC-COM-100 got 10240 from 62B and read zeros. A write at the pointer that starts after byte 0 and
ends before the count was not measured.

## What was changed (ndmonlib 4410298, BUGS.md M141)

- `mon_file_read_block` (7B): every block that starts inside the page holding the last byte is read, 0 after
  the byte count; the first block after that page is 022B. Test `test_file_table` read_block_last_page.
- 120B from an ND-100 program at block -1 sets the byte count to the end of the write (file layer
  `mon_file_set_bytes_in_file`; 62B reads it through `mon_file_bytes_in_file`); starting after byte 0 and ending
  before the count stops by name. Test `test_mon_handlers` test_nd100_120B_at_pointer_sets_end. 5 checks
  failed before the change.
- Pins: nd500x b1ee313, nd100x 89b6ac6.

## The C1S:SYMB case again on sintranx

sintranx master as the checkout stood, built Release against the ndmonlib working tree at 4410298
(`SX_NDMONLIB_DIR`), headless, on a copy of the test root (`~/fl1-work/root`), MCP port 5885 (checked free), as
SYSTEM, on a new terminal (2, scratch file SCRATCH03). SCRATCH03 was first made 10240 bytes (a copy of
SCRATCH02, the file of round 10). `CC-100-A C1S:SYMB` printed the banner, `Errors: none`, `Code: 14w`,
`Data: 13w`, `Chks: 122002`, as lane 2; C1S.BRF is 132 bytes and equal to lane 2's byte for byte. Round 10 had
`"C1S:SYMB", line 5: illegal character: 000 (octal)` and 128 bytes.
