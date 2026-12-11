# ND-100 calling forms, second batch: 327B, 254B, 250B, 152B on lane 2 (2026-12-09)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), `tools/image/lane2-nd100.sh` with the real MAC
(FMAC-1408D) and BRF-LINKER-C01 of the pack, logged in as SYSTEM on terminal 1, each run on a fresh copy of
the base pack. Probes `tools/image/nd100-probes/MONWA.MAC` (run twice, on two packs, the same rows),
`MONWB.MAC` (once, after MONWA on the same pack) and `MONWC.MAC` (once). Run by an AI session; no real ND
hardware.

Why: in the sintranx sweep (`sintranx-user-sweep-2026-12-09.md` section 7) 59 ND-100 programs stopped at
"MON nnnB: no ND-100 calling form". The calls these probes cover blocked 8 (327B), 6 (254B), 4 (250B) and
4 (152B) programs.

## 0. How the blocked programs call them (sintranx --mon-log, the registers at the stop)

Headless sintranx (ndmonlib main `7919ccf` with the working tree as it was), user SYSTEM, one terminal per
program:

| Call | Program | A | D | T | X |
|---|---|---|---|---|---|
| 327B | ZSB0001 | 2 | 7000 | 2 | 44714 |
| 327B | GREP | 0 | 11000 | 2 | 13573 |
| 327B | NOTIS-TF-NO-M07/M08/MM06, TF-MAIN-N09 | 100 | 1777 | 1 | the program's |
| 327B | WP-OUT-TO-S-N05 | 0 | 1777 | 1 | 45370 |
| 254B | XMSG-XROU-*, XMSG-XR-S-* (:BPUN) | 240 | 0 | 0 | 0 |
| 250B | UE-RENAME-A00/A01, UEER-RENAME-D00 | 47 | 1 | = X | the text |
| 152B | DS-SERVICE-D03/D04, DS-SUPPORT-D03/D04 | 4764 and others | 6 | 337 | |

All values octal. So 327B is called with functions 1 and 2 only.

## 1. The probe

One loop over a table: each row loads A D T X (11 22 33 44 unless the row says otherwise), stores the MON
instruction (153000B + the call number; read from the first build's program file) at the call site, calls,
and prints the row letter, N (back at P+1) or S (skip), A D T X after the call, and for 327B 16 words of a
buffer at X that held 177777B before the call.

A first version kept its data cells after the call routines; the rows showed the cells never took the values
stored into them, and MAC printed 0 diagnostics for it. Why was not found; the table form has every cell near
the code that uses it.

## 2. Rows (MONWA, the same on both runs)

```
a N 000001 023337 000033 000044     254B
b N 001004 136061 000000 000044     152B, A the list PL (entry 0 the address of a word holding 0)
c S 000000 000022 000000 000365     250B, X the text SYSTEM' (at 365B)
d N 000047 000022 000033 000372     250B, X the text ZZNOUSER' (at 372B)
e N 000400 000022 000033 000044     317B CREATE-FILE QQWA:DATA,0 (A the text at 400B)
f S 000101 000022 000002 000415     50B open QQWA:DATA, T 2
g S 000101 000022 000001 000556 177777 ...                  327B T 1, A 101B
h S 000400 000022 000002 000556 177777 ...                  327B T 2, A 101B
i S 000101 000022 000003 000556 024120 040503 045455 047516 042472 051531 051524 042515
                                024521 050527 040472 042101 052101 035461 023777 177777   327B T 3, A 101B
j N 000132 000022 000002 000556 177777 ...                  327B T 2, A 0
k N 000133 000022 000002 000556 177777 ...                  327B T 2, A 1
l N 000132 000022 000001 000556 177777 ...                  327B T 1, A 0
m N 023337 000022 000033 000044     30B
n N 000000 000000 000033 000044     152B, A 0
o N 023337 000000 000033 000044     152B, A 023337B
p N 001004 136061 000000 000044     152B, A the list PL (the word now holding 023337B)
q S 000000 000022 000000 000365     250B, X SYSTEM' again
```

Row i is "(PACK-ONE:SYSTEM)QQWA:DATA;1" and an apostrophe; the byte after the apostrophe kept its 377B.

## 3. Rows (MONWB, after MONWA on the same pack)

```
a S 000000 000022 000000 000326     250B, X SYSTEM' at 326B
b N 000073 000022 000033 000333     250B, X RT'
c S 000101 000022 000000 000336     50B open QQWA:DATA, T 0
d S 000400 000022 000002 000477 177777 ...   327B T 2, A 101B
e S 000101 000022 000001 000477 177777 ...   327B T 1, A 101B
f N 000116 000022 000001 000336     50B open QQWA:DATA, T 1 (open for write already: 116B)
g N 000132 000022 000002 000477 177777 ...   327B T 2, A 116B (no file open with it)
h N 000133 000022 000002 000477 177777 ...   327B T 2, A 2
i N 000133 000022 000002 000477 177777 ...   327B T 2, A 77B
j N 000132 000022 000004 000477 177777 ...   327B T 4, A 116B
k N 000001 023337 000033 000044     254B
```

## 4. Rows (MONWC)

```
a N 000047 000022 000033 000212     250B, X LANE2'
b N 000047 000022 000033 000216     250B, X GUEST'
c S 000000 000022 000000 000205     250B, X SYSTEM'
```

## 5. What the rows say

- **327B**: T the function, A the file number. Success is the skip return, an error comes back at P+1 with the
  code in A; D T X stay as loaded, nothing is written at X except by function 3. Function 1 on an open file:
  A as loaded. Function 2 on an open file (opened with access 2 and with access 0): A = 400B, the block size in
  words (the file at its first size). Function 3: the full name and an apostrophe, byte by byte at X. File
  number 0 gives 132B; 1, 2 and 77B give 133B; 116B not open gives 132B: the numbers G32C gave on the ND-500.
  Built in ndmonlib for functions 1 and 2 (`mon_work_327B_FileSystemFunction`); function 3 and the rest stop by
  name (ndmonlib BUGS M103).
  Function 3 on an open disk file was built later from row i (2026-12-11, ndmonlib 5f90128, nd500x 095ffda,
  nd100x 9beb06e): the bytes at X as in row i, the byte after the apostrophe kept, A D T X as loaded.
- **254B**: A 1 (the error device) and D 023337B, the RT description address 30B gives (BAK01, terminal 1's
  background program); T X as loaded; P+1. Measured from terminal 1 only. Whose RT description comes back when
  the caller is on another terminal was not measured, so no form was added (BUGS M103).
- **250B**: SYSTEM: skip, A 0, T 0, D and X as loaded (two different string addresses, so X is not written).
  ZZNOUSER, LANE2, GUEST: 047B; RT: 073B; at P+1. With only SYSTEM (index 0) answered, whether the user
  index comes back in A or somewhere else is not known; no form added.
- **152B**: no RT name was seen in any register: A 0 gave A 0 D 0; A 023337B gave A as loaded, D 0; A the
  address of a list gave T 0, A 001004B, D 136061B whatever the list held. The form is not known; no form added.

## 6. Not measured

254B from a terminal other than 1; 250B for a user with a user index other than 0; 327B function 2 on a file
with another block size; 327B functions 4 and up on an open file; 152B in any form that gives a name.

## 7. The blocked programs before and after (sintranx headless)

sintranx master `387af02` built with `make NDMONLIB=~/repos/ndmonlib BUILD_DIR=...` (the ndmonlib working tree,
with other sessions' changes in it), on a copy of `~/sintranx-test/root`, MCP port 5890, user SYSTEM, a new
terminal for each program, 20 s each. Before: ndmonlib `7919ccf`; after: ndmonlib `c9604c1` (327B).

Before, 57 of the 59 programs of section 7 of the sweep stopped at "no ND-100 calling form" (WP-MAIN-NO-M07
now stops at a protect violation, BACKUP-H02 and BACKUP-H06 at 230B on a terminal other than 1).

After, the 7 programs that stopped at 327B:

| Program | After |
|---|---|
| ZSB0001 | stops at MON 134B: no ND-100 calling form |
| GREP | runs (no output in 20 s) |
| NOTIS-TF-NO-M07, NOTIS-TF-NO-M08, NOTIS-TF-NO-MM06 | end: NO SUCH FILE NAME for (NOTIS)NOTIS-WP-NO-M:ERR (the file is not in the root) |
| TF-MAIN-N09 | cannot open (NOTIS)NOTIS-NTX-WP, asks "Do you want to return to NOTIS-WP" |
| WP-OUT-TO-S-N05 | runs, asks "Drawer name" |

The calls 254B, 250B and 152B got no form (section 5), so their 14 programs stop as before.
