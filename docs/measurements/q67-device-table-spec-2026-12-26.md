# Question 67: the SINTRAN device-table data file for 244B and 245B (spec, 2026-12-26)

Written by the MON lane high while Question 67 waits for Ronny. Nothing here is built. It says what a data file
would have to hold so that ndmonlib can give the real answers of MON 244B (GetDirEntry) and MON 245B
(GetNameEntry) for an entered directory other than the main one. Every value is marked: [M] measured on lane 2,
[C] read in the L07 carve, [OPEN] not known yet.

## Why a data file

For an entered floppy, real SINTRAN III VSX/500 L07 answers 244B with 21 words (ndmonlib `docs/BUGS.md` M207):

- words 5 to 20 are bytes 2016 to 2047 of the directory's first page [M: APPGB, MON lane low's boot 4; equal to
  the floppy images 00178, 00179 and 210193C02-EN-01D]. sintranx can read these from the image;
- words 0 to 4 and the value in A come from SINTRAN's own table of devices, which is set when the system is
  generated and is not on any disc [M+C: the ND-500 lane, `nd500-registers-2026-12-23.md` sections 27 to 30].

245B gives 14 words of the same device table (M209). So both calls need one table from the system we measure on.

## What the file holds, per device name

One record per device name (FLOPPY-DISC-1, FLOPPY-DISC-2, DISC-SCSI-1, ...), 16 words, the device-name entry's
words 0 to 17B:

| Words | What | Source |
|---|---|---|
| 0-7 | the name, ending with an apostrophe | [M] MHNE: FLOPPY-DISC-1' |
| 10B | 0 | [M] MHNE |
| 11B | 000232B for FLOPPY-DISC-1 (not the image size) | [M] MHNE; meaning [OPEN] |
| 12B | 000400B | [M] MHNE; meaning [OPEN] |
| 13B | 020401B: flags. A of 244B is 3 when bits 10 and 6 are 0, else 1. Bit 8 = floppy | [M] ND-500 lane, GNFLA 050323B [C] |
| 14B | 030656B | [M] MHNE; a transfer routine address [OPEN] |
| 15B | 001146B | [M] MHNE; a semaphore number [OPEN] |
| 16B | 001145B: 244B's word 1 is this plus unit * 10000B | [M] live read D:166352B; boot 4 and APPGB units 0 and 1 |
| 17B | 177623B: the address of a table by unit (ENNNT) | [M] live read; symbol [C] 006-S3FS.symbols.txt line 793 |

Plus one table per device name, by unit: the word found through word 17B. 244B gives it as word 4.

| Device | Unit 0 | Unit 1 | Source |
|---|---|---|---|
| FLOPPY-DISC-1 | 117732B | 117735B | [M] ND-500 lane (unit 0, stepped); APPGB at 051B (unit 1) |

Rule 0c: the file is data taken from the system, not values in the code. Each record names where it was read.

## Where in L07 it is, and how to take it off

- The device-name table starts at 164000B (GNNAM, literal at 133334B) [C]. FLOPPY-DISC-1's entry was read live at
  D:166352B [M]. ENNNT is the word just after the table, 177623B [M].
- The same entries are stored in segment 101-S3DNAM (100-S3SDNAM is byte-identical): FLOPPY-DISC-1 at word 2352B,
  FLOPPY-DISC-2 at 2373B, 17 words apart there, not 16 [C]. Whether the stored copy equals the live one in every
  word is [OPEN].
- 245B copies from an array of 20 entries of 14 words from 127510B (GNAMA: T * 16B + 127510B) [C]. The resident
  image holds 0 there, so it is filled while the system runs. Which code fills it is [OPEN].
- How to take it off: read it on lane 2 with the debugger after a cold start with no floppy entered. For each
  device name read 16 words at its device-name entry, then ENNNT for each unit. Write one JSON file into the test
  root, with the boot number, the pack's md5 and the address of every word. Then check it against 101-S3DNAM.

## What is still open before 244B can be built in full

- 244B word 0: 100000B for a floppy just entered, 150001B for the main pack. ENTER stores 0 at COLDE 133025B. TER20
  counts the low 10 bits up and down while files are used [C]. How bits 15, 14 and 12 get set is [OPEN].
- 244B word 2: 022001B for FLOPPY-DISC-1. The low byte is the name index (GNFLA reads it) [C]. The high byte 022B is
  [OPEN].
- 244B word 3: the directory index * 2 + 2500B [M+C]. sintranx already knows the index.
- Other devices: DISC-SCSI-1 and FLOPPY-DISC-2 have no measured record yet.

## Tests already written

On ndmonlib local branch `mh-q67-tests` (commit d683b30, not pushed): `test_nd100_244B_245B_floppy_record` in
`test/integration/test_mon_handlers.c`. It gives the new fields in `MonDirectoryInfo` (dir_record, device_entry,
unit_data_field) for boot 4's floppy, and expects boot 4's 21 words with A 3, and MHNE's 14 words. It fails 4
checks now, as it should.
