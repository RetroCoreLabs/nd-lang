# Test root: the real access word of each file that has none (app lane, 2026-12-27)

Read only. Nothing in the test root was changed. Applying any of this is a later step, with a backup first.

## Why

In the test root (WSL `~/sintranx-test/root`), 489 files have no access word: 451 have no `.xat` side file, and 38 have
one without `rights` or `ndfs.access_bits`. ndmonlib then gives the file its owner's `ndfs.default_file_access`
from USERS.JSON, or the system default 0x04FF (`mon_rights_of_file` and `default_for` in ndmonlib
`src/support/mon_file_rights.c`). That default was measured only for new files (probe G50R,
[file-access-2026-12-01.md](file-access-2026-12-01.md) section 1). On a real disc every file carries its own word, so
for these files the word sintranx uses was never read.

## Method

- Each root file's bytes were hashed (md5) as they are on the host, and again with bit 7 of every byte cleared.
- Every image below was opened in memory with ndfs-py (`norskdata-ndfs`). For each file of the same byte count, its
  bytes (cut to the object entry's byte count) were hashed the same two ways. The object entry's access word was
  taken from the image.
- Images read: every floppy image of the software archive, every `.img`/`.IMG`/`.ndfs` in the ND archive folder,
  the disc images in the nd100x repository, and the lane-2 pack base8. In all, 1010 distinct images were opened
  as NDFS, and 241 were refused (not NDFS, cut short, over 600 MB, or not readable).
- "same bytes" means the md5 matched with nothing changed. "with the parity bit removed" means it matched only
  after bit 7 was cleared on both sides (the root keeps some text files without parity, see `ndfs.parity`).
- A match is by bytes only, not by name. The table shows one image that holds the file under the same name,
  if there is one, and counts the words over all the images that matched. At most 50 matches were kept per file.
- An access word is written in octal, then as public, friend and own letters (R W A C D, N for none).
- The images are distribution floppies and other machines' discs. Their word is what that floppy or disc had. Where
  the images do not agree, which one is right for the test root is NOT VALIDATED. That is the owner's choice when
  the words are applied.

## Result

| Root files with no word | One word on every image found | Different words on different images | Not found on any image |
|---|---|---|---|
| 489 | 274 | 115 | 100 |

## Where the 100 not-found files came from

Read from each file's host time, the test-system page ([test-system-layout-2026-12-13.md](test-system-layout-2026-12-13.md),
line numbers in the last column of the table) and what the file is.

| Kind | Files | What they are |
|---|---|---|
| Written by sintranx itself | 72 | 19 MON-LOG call logs, 49 SEGMENTS segment files, 2 SINTRANX settings files, SCRATCH/SCRATCH02.DATA, SYSTEM/SYSTEM-OUTPUT-1.SYMB. Not on any disc by nature; they need no source word |
| Made in a round or by a program run | 2 | SYSTEM/LOAD-MODE.BATC (the start-up batch), SYSTEM/OR-DUMP-EN-C00.MODE (written by the OR installer) |
| Copied from the lane-2 pack, not matched | 1 | SYSTEM/SINTRAN.DATA: the page says copied page for page from the lane-2 pack; base8 has no file with the same bytes. Why is NOT VALIDATED |
| Copied off disc images, source not found in the first search | 25 (2 found later in the RC folder, see below) | 19 with file time 2026-12-09 (the page, line 3: every program copied off the ND disc images that day), 6 put in on 2026-12-13 (SYSTEM AIM, COS-TADADM, FMAC-1408D, FMAC-1920C, INST-ENCRYPT-A01, NO-GA LIST-RANKING). Their source image is not among the images read |

For the last 25, the source was not found by md5 in the images read. Possible reasons, none checked: the image is one
of the refused images below, it is in a folder not read (the RC folder was not read), or the root copy's bytes differ
from the image (for example a host length that is not the object entry's byte count).

Checked afterwards for the 23 images ndfs-py refuses with `Block N out of range`: all 23 are software archive floppies,
and ndtool 0.0.9 refuses every one too (`ndtool -t` and `ndtool -x` both answer `Error: cannot open NDFS image:
Filesystem data corrupt`), so this is not an ndfs-py fault. The catalogue lists files for one of them only (image
ecd07e67, ND-10522, 9 hardware-test files, none of the 25). The first 2048 bytes of each of the 25 root files were
looked for in the raw bytes of all 23 images (as they are, and with bit 7 cleared): no hit. So these 23 are not the
source of the 25.

Then the RC folder (186 image files, 125 distinct images opened as NDFS, 7 refused or skipped) was read the same way:
md5 of each file, then the first 2048 bytes in the raw image for the images that do not open. Two of the 25 were found,
both on RC `RonnyTest/ND-5000/HDD/CONVDOM-TEST.IMG`, `RonnyTest/ND-5000/HDD/ND500-TEST.IMG` and a backup copy of the
first, user SYSTEM, same bytes: SYSTEM/FILE-COMPARE.DOM and SYSTEM/TEST-REAL.DOM, both with word 2367B (R,RWA,RWAD) on
all three. The other 23 are found nowhere read so far.

## The refused images

Counted per image path (the 241 above count each distinct image once; here a copy under another path counts again),
with what ndfs-py answers when the image is opened:

| ndfs-py answer | Images | Examples |
|---|---|---|
| `ValueError: Invalid NDFS master block` | 234 | software archive `ND-disk-00055c.img.gz` (image 00ef5106) and other ND-disk-nnnnn floppies |
| `IndexError: Block N out of range` | 23 | software archive `ND-disk-00140.img.gz` (image 06ebe53d) and others: a pointer past the end of the image, so cut short or not NDFS |
| `ValueError: Image too small: must be at least one NDFS page` | 3 | software archive `ND-disk-288-track0.img.gz` (image d41d8cd9, the md5 of an empty file), ND archive `HDD/ide-disk-2b.img` |

No image was over 600 MB, so none was skipped for size.

## Table

| File (user/NAME.TYPE in the root) | What is missing | Found on (one image shown; how matched; number of images) | Access word(s) on the images | Where it came from (not-found rows only) |
|---|---|---|---|---|
| BACKUP-MANAGER/BM-FILERE-B02.DOM | no .xat | software archive image b5b2c0e6, FLOPPY-USER/BM-FILERE-B02:DOM (same bytes; 3 image(s)) | 2367B (R,RWA,RWAD) x2, 2077B (R,R,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/100-ERRCOR-2339B.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/100-ERRCOR-2339B:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/1158-SIMPL-2219A.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/1158-SIMPL-2219A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/ACCOUNTS-2183A.BPUN | no .xat | software archive image 45bf80c1, BPUN-FILES/ACCOUNTS-2183A:BPUN (same bytes; 9 image(s)) | 2377B (R,RWA,RWACD) x4, 1777B (N,RWACD,RWACD) x4, 3367B (R,RWAD,RWAD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/ACCRT-F00.BPUN | no .xat | software archive image 9c8d0f69, FLOPPY-USER/ACCRT-F00:BPUN (same bytes; 15 image(s)) | 77777B (RWACD,RWACD,RWACD) x13, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| BPUN-FILES/ASSEMBLER-500.BPUN | no .xat | software archive image ec1a89cb, FLOPPY-USER/ASSEMBLER-500:BPUN (same bytes; 6 image(s)) | 2367B (R,RWA,RWAD) x4, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| BPUN-FILES/BIG-RAND-1876C.BPUN | no .xat | software archive image 60e6a2fa, FLOPPY-USER/BIG-RAND-1876C:BPUN (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| BPUN-FILES/BIGFUNC-1824I.BPUN | no .xat | software archive image e6798db0, FLOPPY-USER/BIGFUNC-1824I:BPUN (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x1, 2777B (R,RWAC,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/BIMS-1871C.BPUN | no .xat | software archive image e6798db0, FLOPPY-USER/BIMS-1871C:BPUN (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x2 | - |
| BPUN-FILES/BRF-EDITOR-1858F.BPUN | no .xat | ND archive `HDD/BIGDISK0-L.IMG`, BPUN-FILES/BRF-EDITOR-1858F:BPUN (same bytes; 4 image(s)) | 1777B (N,RWACD,RWACD) x4 | - |
| BPUN-FILES/CACHE-2063D.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/CACHE-2063D:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/CARDR-1642A.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/CARDR-1642A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/CHATA-1832A.BPUN | no .xat | software archive image 04ffdbfa, FLOPPY-USER/CHATA-1832A:BPUN (same bytes; 10 image(s)) | 2377B (R,RWA,RWACD) x10 | - |
| BPUN-FILES/CONFI-INV-1672N.BPUN | no .xat | software archive image 60e6a2fa, FLOPPY-USER/CONFI-INV-1672N:BPUN (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| BPUN-FILES/DB-GRAFS.BPUN | no .xat | software archive image b154be0f, LASSE/DB-GRAFS:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/DB-SEGMENT-D.BPUN | no .xat | software archive image 00fef8df, FLOPPY-USER/DB-SEGMENT-D:BPUN (same bytes; 2 image(s)) | 77777B (RWACD,RWACD,RWACD) x2 | - |
| BPUN-FILES/DEBUGGER-F01.BPUN | no .xat | software archive image 6e073738, FLOPPY-USER/DEBUGGER-F01:BPUN (same bytes; 14 image(s)) | 77777B (RWACD,RWACD,RWACD) x12, 3777B (R,RWACD,RWACD) x1, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/DIMS-1453F.BPUN | no .xat | software archive image 60e6a2fa, FLOPPY-USER/DIMS-1453F:BPUN (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| BPUN-FILES/DISC-TEMA-E.BPUN | no .xat | software archive image 631189ec, FLOPPY-USER/DISC-TEMA-E:BPUN (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x2 | - |
| BPUN-FILES/DITAP-1880D.BPUN | no .xat | software archive image 45bf80c1, BPUN-FILES/DITAP-1880D:BPUN (same bytes; 25 image(s)) | 2367B (R,RWA,RWAD) x13, 2377B (R,RWA,RWACD) x11, 377B (N,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/DMAC-1915G.BPUN | no .xat | software archive image 0eb41730, SYSTEM/DMAC-1915G:BPUN (same bytes; 25 image(s)) | 2367B (R,RWA,RWAD) x14, 2377B (R,RWA,RWACD) x9, 1777B (N,RWACD,RWACD) x1, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/DRUMS-1297A.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/DRUMS-1297A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/DS1172-2282C.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/DS1172-2282C:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/DSERV-1395A.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/DSERV-1395A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/DUMPFL-2327A.BPUN | no .xat | software archive image 92ffe145, FLOPPY-USER/DUMPFL-2327A:BPUN (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x2, 1777B (N,RWACD,RWACD) x2 - DIFFERENT words on different images | - |
| BPUN-FILES/ECCTEST-2224B.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/ECCTEST-2224B:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/ERRCOR-2112A.BPUN | no .xat | software archive image 04ffdbfa, FLOPPY-USER/ERRCOR-2112A:BPUN (same bytes; 7 image(s)) | 2377B (R,RWA,RWACD) x4, 3377B (R,RWAD,RWACD) x3 - DIFFERENT words on different images | - |
| BPUN-FILES/ES-PICT-2216A.BPUN | no .xat | software archive image 09eb5f80, FLOPPY-USER/ES-PICT-2216A:BPUN (same bytes; 3 image(s)) | 16377B (RWA,RWA,RWACD) x2, 2377B (R,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/EXTEN-ONE-1519B.BPUN | no .xat | software archive image 631189ec, FLOPPY-USER/EXTEN-ONE-1519B:BPUN (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x2 | - |
| BPUN-FILES/F32-EXTR-2232B.BPUN | no .xat | ND archive `HDD/BIGDISK0-L.IMG`, BPUN-FILES/F32-EXTR-2232B:BPUN (same bytes; 2 image(s)) | 1777B (N,RWACD,RWACD) x2 | - |
| BPUN-FILES/F32-FMAC-1920C.BPUN | no .xat | software archive image 5a63e100, FLOPPY-USER/F32-FMAC-1920C:BPUN (same bytes; 19 image(s)) | 2367B (R,RWA,RWAD) x14, 2377B (R,RWA,RWACD) x4, 43777B (RD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/F32-MAC-1628C.BPUN | no .xat | software archive image 10d6c2c7, FLOPPY-USER/F32-MAC-1628C:BPUN (same bytes; 22 image(s)) | 2367B (R,RWA,RWAD) x14, 77777B (RWACD,RWACD,RWACD) x7, 43777B (RD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/FIL-EXTR-2221B.BPUN | no .xat | software archive image 062b689d, FLOPPY-USER/FIL-EXTR-2221B:BPUN (same bytes; 11 image(s)) | 2777B (R,RWAC,RWACD) x7, 2367B (R,RWA,RWAD) x4 - DIFFERENT words on different images | - |
| BPUN-FILES/FILSYS-INV-2135H.BPUN | no .xat | software archive image 92ffe145, FLOPPY-USER/FILSYS-INV-2135H:BPUN (same bytes; 6 image(s)) | 1777B (N,RWACD,RWACD) x4, 3777B (R,RWACD,RWACD) x2 - DIFFERENT words on different images | - |
| BPUN-FILES/FL-LOOPS-1996A.BPUN | no .xat | software archive image 0c6e95e8, FLOPPY-USER/FL-LOOPS-1996A:BPUN (same bytes; 8 image(s)) | 77777B (RWACD,RWACD,RWACD) x3, 2041B (R,R,R) x2, 3777B (R,RWACD,RWACD) x1, 16377B (RWA,RWA,RWACD) x1, 2377B (R,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/FLOATING-1529D.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/FLOATING-1529D:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/FMAC-1408D.BPUN | no .xat | software archive image 5a63e100, FLOPPY-USER/FMAC-1408D:BPUN (same bytes; 16 image(s)) | 2367B (R,RWA,RWAD) x11, 2377B (R,RWA,RWACD) x4, 43777B (RD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/FOUR-CH-1418E.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/FOUR-CH-1418E:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/FTN.BPUN | no .xat | software archive image d848f74f, SYSTEM/FTN:BPUN (same bytes; 12 image(s)) | 2367B (R,RWA,RWAD) x7, 2377B (R,RWA,RWACD) x4, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/GPM-2365B.BPUN | no .xat | software archive image 062b689d, FLOPPY-USER/GPM-2365B:BPUN (same bytes; 12 image(s)) | 77777B (RWACD,RWACD,RWACD) x8, 2367B (R,RWA,RWAD) x4 - DIFFERENT words on different images | - |
| BPUN-FILES/GRAFS.BPUN | no .xat | software archive image b154be0f, LASSE/GRAFS:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/GREMS-2231G.BPUN | no .xat | software archive image e6798db0, FLOPPY-USER/GREMS-2231G:BPUN (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x1, 2777B (R,RWAC,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/HDLC-2-2370A.BPUN | no .xat | software archive image 106dd27a, FLOPPY-USER/HDLC-2-2370A:BPUN (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x2 | - |
| BPUN-FILES/HDLC-MEGALINK-B.BPUN | no .xat | software archive image 631189ec, FLOPPY-USER/HDLC-MEGALINK-B:BPUN (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x2 | - |
| BPUN-FILES/HPMAG-1523C.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/HPMAG-1523C:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/INSTRUCTION-B.BPUN | no .xat | ND archive `cv/BD.IMG`, EMULATOR/INSTRUCTION-B:BPUN (same bytes; 1 image(s)) | 1777B (N,RWACD,RWACD) x1 | - |
| BPUN-FILES/INTER-T-2233A.BPUN | no .xat | software archive image 09eb5f80, FLOPPY-USER/INTER-T-2233A:BPUN (same bytes; 3 image(s)) | 16377B (RWA,RWA,RWACD) x2, 2377B (R,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/LOOK-FILE-2244E.BPUN | no .xat | ND archive `HDD/BIGDISK0-L.IMG`, BPUN-FILES/LOOK-FILE-2244E:BPUN (same bytes; 2 image(s)) | 1777B (N,RWACD,RWACD) x2 | - |
| BPUN-FILES/LP-TEST-1878D.BPUN | no .xat | software archive image 0c6e95e8, FLOPPY-USER/LP-TEST-1878D:BPUN (same bytes; 6 image(s)) | 16377B (RWA,RWA,RWACD) x3, 3777B (R,RWACD,RWACD) x1, 2041B (R,R,R) x1, 77777B (RWACD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/MAC-1415C.BPUN | no .xat | software archive image 10d6c2c7, FLOPPY-USER/MAC-1415C:BPUN (same bytes; 25 image(s)) | 2377B (R,RWA,RWACD) x12, 2367B (R,RWA,RWAD) x12, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/MAIN-GRAFS.BPUN | no .xat | software archive image b154be0f, LASSE/MAIN-GRAFS:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/MAIN-SEGMENT-D.BPUN | no .xat | software archive image 00fef8df, FLOPPY-USER/MAIN-SEGMENT-D:BPUN (same bytes; 1 image(s)) | 77777B (RWACD,RWACD,RWACD) x1 | - |
| BPUN-FILES/MEMORY-C.BPUN | no .xat | software archive image 631189ec, FLOPPY-USER/MEMORY-C:BPUN (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x2 | - |
| BPUN-FILES/MEMTOF-2326A.BPUN | no .xat | ND archive `cv/BD.IMG`, BPUN/MEMTOF-2326A:BPUN (same bytes; 1 image(s)) | 1777B (N,RWACD,RWACD) x1 | - |
| BPUN-FILES/MINI-LOAD-H00.BPUN | no .xat | software archive image c63d20d5, FLOPPY-USER/MINI-LOAD-H00:BPUN (same bytes; 15 image(s)) | 2377B (R,RWA,RWACD) x12, 3777B (R,RWACD,RWACD) x2, 2077B (R,R,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/MOVER-1863C.BPUN | no .xat | software archive image 60e6a2fa, FLOPPY-USER/MOVER-1863C:BPUN (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| BPUN-FILES/MULTI-1820P.BPUN | no .xat | software archive image 60e6a2fa, FLOPPY-USER/MULTI-1820P:BPUN (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| BPUN-FILES/ND500-MONITOR.BPUN | no .xat | software archive image 766242a2, SYSTEM/ND500-MONITOR:BPUN (same bytes; 10 image(s)) | 2367B (R,RWA,RWAD) x9, 2377B (R,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/NPL-1896D.BPUN | no .xat | software archive image 10d6c2c7, FLOPPY-USER/NPL-1896D:BPUN (same bytes; 25 image(s)) | 2367B (R,RWA,RWAD) x14, 2377B (R,RWA,RWACD) x11 - DIFFERENT words on different images | - |
| BPUN-FILES/NRL-1935I.BPUN | no .xat | software archive image 1c2997e2, FLOPPY-USER/NRL-1935I:BPUN (same bytes; 11 image(s)) | 77777B (RWACD,RWACD,RWACD) x5, 2367B (R,RWA,RWAD) x4, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| BPUN-FILES/ONE-CHECK-1192A.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/ONE-CHECK-1192A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/PAGING-B.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/PAGING-B:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/PARAL-BYTE-1942C.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/PARAL-BYTE-1942C:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/PASCAN-2226A.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/PASCAN-2226A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/PERFORM-2412F.BPUN | no .xat | ND archive `HDD/BIGDISK0-L.IMG`, BPUN-FILES/PERFORM-2412F:BPUN (same bytes; 2 image(s)) | 1777B (N,RWACD,RWACD) x2 | - |
| BPUN-FILES/PFAIL-12-1940B.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/PFAIL-12-1940B:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/PFAIL-1355G.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/PFAIL-1355G:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/PLANC-100-A.BPUN | no .xat | software archive image 60b3f9cb, FLOPPY-USER/PLANC-100-A:BPUN (same bytes; 3 image(s)) | 77777B (RWACD,RWACD,RWACD) x3 | - |
| BPUN-FILES/PROCES-PAN-1865A.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/PROCES-PAN-1865A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/QED-1644L.BPUN | no .xat | software archive image 10d6c2c7, FLOPPY-USER/QED-1644L:BPUN (same bytes; 22 image(s)) | 2367B (R,RWA,RWAD) x13, 2377B (R,RWA,RWACD) x7, 1777B (N,RWACD,RWACD) x1, 43777B (RD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/RGCHK-1543D.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/RGCHK-1543D:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/RTC-12-1902B.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/RTC-12-1902B:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/RTC.BPUN | no .xat | ND archive `cv/BD.IMG`, EMULATOR/RTC:BPUN (same bytes; 1 image(s)) | 1777B (N,RWACD,RWACD) x1 | - |
| BPUN-FILES/S1172-2235C.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/S1172-2235C:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/SCREEN-COPY-K.BPUN | no .xat | software archive image 8c71debf, FLOPPY-USER/SCREEN-COPY-K:BPUN (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x4 | - |
| BPUN-FILES/SMALL-RAND-2448A.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/SMALL-RAND-2448A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/STC-RUNNER-2410B.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/STC-RUNNER-2410B:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/STC-TEST-2411E.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/STC-TEST-2411E:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/SUPER-RAND-2222C.BPUN | no .xat | software archive image 60e6a2fa, FLOPPY-USER/SUPER-RAND-2222C:BPUN (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| BPUN-FILES/SYNC-MODEM-A.BPUN | no .xat | software archive image 0c6e95e8, FLOPPY-USER/SYNC-MODEM-A:BPUN (same bytes; 6 image(s)) | 16377B (RWA,RWA,RWACD) x3, 3777B (R,RWACD,RWACD) x1, 2041B (R,R,R) x1, 77777B (RWACD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/T-32B-FLOA-1860B.BPUN | no .xat | software archive image 09eb5f80, FLOPPY-USER/T-32B-FLOA-1860B:BPUN (same bytes; 3 image(s)) | 16377B (RWA,RWA,RWACD) x2, 2377B (R,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/TANB-MAG-1559H.BPUN | no .xat | software archive image 631189ec, FLOPPY-USER/TANB-MAG-1559H:BPUN (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| BPUN-FILES/TCODR-1299A.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/TCODR-1299A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/TECOD-1451E.BPUN | no .xat | software archive image 035f323c, FLOPPY-USER/TECOD-1451E:BPUN (same bytes; 6 image(s)) | 16377B (RWA,RWA,RWACD) x2, 2041B (R,R,R) x1, 3777B (R,RWACD,RWACD) x1, 2377B (R,RWA,RWACD) x1, 77777B (RWACD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/TERMBUF-1751A.BPUN | no .xat | software archive image 04ffdbfa, FLOPPY-USER/TERMBUF-1751A:BPUN (same bytes; 9 image(s)) | 2377B (R,RWA,RWACD) x9 | - |
| BPUN-FILES/TERMINAL-ASYNC-C.BPUN | no .xat | software archive image 631189ec, FLOPPY-USER/TERMINAL-ASYNC-C:BPUN (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x2 | - |
| BPUN-FILES/TESTMONO-1534A.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/TESTMONO-1534A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/TET2200-A.BPUN | no .xat | software archive image 035f323c, FLOPPY-USER/TET2200-A:BPUN (same bytes; 6 image(s)) | 16377B (RWA,RWA,RWACD) x2, 2041B (R,R,R) x1, 3777B (R,RWACD,RWACD) x1, 2377B (R,RWA,RWACD) x1, 77777B (RWACD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/THREE-CH-1528D.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/THREE-CH-1528D:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/TLINE-1541B.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/TLINE-1541B:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/TNCT-2039B.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/TNCT-2039B:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/TPE-MON-100-B01.BPUN | no .xat | software archive image 01aa5b56, FLOPPY-USER/TPE-MON-100-B01:BPUN (same bytes; 17 image(s)) | 3777B (R,RWACD,RWACD) x7, 1777B (N,RWACD,RWACD) x7, 2041B (R,R,R) x3 - DIFFERENT words on different images | - |
| BPUN-FILES/TREAL-1399B.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/TREAL-1399B:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/TREPU-1269C.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/TREPU-1269C:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/TSTAD-1870B.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/TSTAD-1870B:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/TTEST-1206A.BPUN | no .xat | software archive image 106dd27a, FLOPPY-USER/TTEST-1206A:BPUN (same bytes; 8 image(s)) | 2377B (R,RWA,RWACD) x8 | - |
| BPUN-FILES/TWO-CHECK-1190A.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/TWO-CHECK-1190A:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN-FILES/VERSATEST-2297A.BPUN | no .xat | software archive image 106dd27a, FLOPPY-USER/VERSATEST-2297A:BPUN (same bytes; 2 image(s)) | 2777B (R,RWAC,RWACD) x1, 2377B (R,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| BPUN-FILES/VERSATEST-C.BPUN | no .xat | software archive image b6682207, FLOPPY-USER/VERSATEST-C:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| BPUN/MCOPY-HP-1650G.BPUN | no .xat | software archive image 45bf80c1, BPUN-FILES/MCOPY-HP-1650G:BPUN (same bytes; 9 image(s)) | 2377B (R,RWA,RWACD) x9 | - |
| CVS/DACBM.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, CVS/DACBM:PROG (same bytes; 7 image(s)) | 1777B (N,RWACD,RWACD) x7 | - |
| CVS/FILE-EXTRACT.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 6436,6927,8328,9171 |
| CVS/J.PROG | no .xat | ND archive `HDD/1325.img`, CVS/J:PROG (same bytes; 8 image(s)) | 1777B (N,RWACD,RWACD) x8 | - |
| CVS/MON321.PROG | no .xat | ND archive `HDD/1325.img`, CVS/MON321:PROG (same bytes; 8 image(s)) | 1777B (N,RWACD,RWACD) x8 | - |
| CVS/PREP2B.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, CVS/PREP2B:PROG (same bytes; 7 image(s)) | 1777B (N,RWACD,RWACD) x7 | - |
| CVS/UUU.BPUN | no .xat | ND archive `HDD/c3_2024_1.img`, CVS/UUU:BPUN (same bytes; 7 image(s)) | 1777B (N,RWACD,RWACD) x7 | - |
| DOMAIN-USER/CONVERT-DOM-A03.HELP | no .xat | software archive image 58ef6f66, FLOPPY-USER/CONVERT-DOM-A03:HELP (same bytes; 3 image(s)) | 3777B (R,RWACD,RWACD) x3 | - |
| DOMAIN-USER/CONVERT-DOM-A03.INIT | no .xat | software archive image 58ef6f66, FLOPPY-USER/CONVERT-DOM-A03:INIT (same bytes; 3 image(s)) | 3777B (R,RWACD,RWACD) x3 | - |
| EMULATOR/FLOPPY-FU-1986F.BPUN | no .xat | software archive image 2cb9ffb6, FLOPPY-USER/FLOPPY-FU-1986F:BPUN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| FLOPPY-USER/COP-VERIFY-H00.BPUN | no .xat | software archive image 9957d1fd, FLOPPY-USER/COP-VERIFY-H00:BPUN (same bytes; 14 image(s)) | 2041B (R,R,R) x14 | - |
| FLOPPY-USER/FLOPP-TO-WIN-E00.BPUN | no .xat | software archive image 3302ca23, FLOPPY-USER/FLOPP-TO-WIN-E00:BPUN (same bytes; 5 image(s)) | 2041B (R,R,R) x5 | - |
| FLOPPY-USER/FLOPPY-MON-H01.BPUN | no .xat | software archive image 2b67cb97, FLOPPY-USER/FLOPPY-MON-H01:BPUN (same bytes; 8 image(s)) | 2041B (R,R,R) x8 | - |
| FLOPPY-USER/MCOPY-TANB-P03.BPUN | no .xat | software archive image 3302ca23, FLOPPY-USER/MCOPY-TANB-P03:BPUN (same bytes; 3 image(s)) | 2041B (R,R,R) x3 | - |
| FLOPPY-USER/WINCH-TO-FLO-E00.BPUN | no .xat | software archive image 3302ca23, FLOPPY-USER/WINCH-TO-FLO-E00:BPUN (same bytes; 6 image(s)) | 2041B (R,R,R) x6 | - |
| GAMES/INVADERS.PROG | no .xat | software archive image 03e960c6, GAMES/INVADERS:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| GAMES/LIMERICKS.PROG | no .xat | software archive image 03e960c6, GAMES/LIMERICKS:PROG (same bytes; 2 image(s)) | 2077B (R,R,RWACD) x1, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| GAMES/MAKE-DUNGEON.PROG | no .xat | software archive image 37133598, NILS-M-NILSSEN/MAKE-DUNGEON:PROG (same bytes; 1 image(s)) | 1777B (N,RWACD,RWACD) x1 | - |
| GAMES/SPILL-48.PROG | no .xat | software archive image 6b893e31, FLOPPY-USER/SPILL-48:PROG (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x1, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| GAMES/STAR-TREK.PROG | no .xat | software archive image 41cca73b, NILS-M-NILSSEN/STAR-TREK:PROG (same bytes; 1 image(s)) | 1777B (N,RWACD,RWACD) x1 | - |
| GAMES/TERRANOVA-48-NO.PROG | no .xat | software archive image 6b893e31, FLOPPY-USER/TERRANOVA-48-NO:PROG (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x1, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| GAMES/TRON-48-NO.PROG | no .xat | software archive image 6b893e31, FLOPPY-USER/TRON-48-NO:PROG (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x1, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| GAMES/VALLEY.PROG | no .xat | software archive image 03e960c6, GAMES/VALLEY:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| GAMES/YATZY.PROG | no .xat | software archive image c617dfb8, GAMES/YATZY:PROG (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x1, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| KERMIT/KERMIT.PROG | no .xat | software archive image 0f9be52d, FLOPPY-USER/KERMIT:PROG (same bytes; 8 image(s)) | 43077B (RD,RD,RWACD) x4, 1777B (N,RWACD,RWACD) x3, 77777B (RWACD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| MAG-TAPE/MINTAN.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, MAG-TAPE/MINTAN:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| MON-LOG/CONNECT-TO-20261209-114426-T1-1.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-09 11:44 |
| MON-LOG/CONNECT-TO-20261213-113858-T1-1.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:38 |
| MON-LOG/CONNECT-TO-20261213-114137-T1-2.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:41 |
| MON-LOG/CONNECT-TO-20261213-114358-T1-4.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:43 |
| MON-LOG/CONNECT-TO-20261213-114418-T1-5.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:44 |
| MON-LOG/COS-LIB-IN-B02-20261213-114755-T1-6.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:47 |
| MON-LOG/COS-TADADM-20261213-114803-T36-7.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:48 |
| MON-LOG/CPU-STAT-20261209-114634-T1-5.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-09 11:46 |
| MON-LOG/DS-SERVICE-D04-20261222-175808-T37-2.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-22 17:58 |
| MON-LOG/FIDO-32-NO-20261213-114814-T37-8.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:48 |
| MON-LOG/FIDO-48-NO-20261213-114826-T38-9.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:48 |
| MON-LOG/FILE-MAN-EN-C00-20261213-114834-T39-10.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:48 |
| MON-LOG/FILE-MAN-NO-B00-20261213-114838-T48-11.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:48 |
| MON-LOG/NC-A06-20261209-114654-T1-6.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-09 11:47 |
| MON-LOG/NEW-20261222-175808-T37-1.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-22 17:58 |
| MON-LOG/SKATTEJAKT-20261209-114522-T1-2.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-09 11:45 |
| MON-LOG/XKATTEJAKT-20261209-114526-T1-3.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-09 11:45 |
| MON-LOG/XMSG-COMMAND-L03-20261213-114222-T1-3.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-13 11:42 |
| MON-LOG/Z-20261209-114546-T1-4.LOG | no .xat | not found |  | written by sintranx itself (its monitor-call log, --mon-log), file time 2026-12-09 11:45 |
| N500-USER-TEST/SYSTEM-CONFIG.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, N500-USER-TEST/SYSTEM-CONFIG:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| N500-USER-TEST/X-TEST.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, N500-USER-TEST/X-TEST:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| ND-OPERATIONS/FILE-MAN-NO-C00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, ND-OPERATIONS/FILE-MAN-NO-C00:PROG (same bytes; 3 image(s)) | 3377B (R,RWAD,RWACD) x3 | - |
| ND-OPERATIONS/FM-SIN-NO-C00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, ND-OPERATIONS/FM-SIN-NO-C00:PROG (same bytes; 3 image(s)) | 3377B (R,RWAD,RWACD) x3 | - |
| ND-OPERATIONS/OE-REGIST-A00.PROG | no .xat | software archive image 393f9eb3, FLOPPY-USER/OE-REGIST-A00:PROG (same bytes; 10 image(s)) | 2377B (R,RWA,RWACD) x5, 3377B (R,RWAD,RWACD) x3, 77777B (RWACD,RWACD,RWACD) x2 - DIFFERENT words on different images | - |
| ND-OPERATIONS/OEA-AREAS-A00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, ND-OPERATIONS/OEA-AREAS-A00:PROG (same bytes; 3 image(s)) | 3377B (R,RWAD,RWACD) x3 | - |
| ND-OPERATIONS/OEB-BCKUP-A00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, ND-OPERATIONS/OEB-BCKUP-A00:PROG (same bytes; 3 image(s)) | 3377B (R,RWAD,RWACD) x3 | - |
| ND-OPERATIONS/OEC-EDIT-A00.PROG | no .xat | software archive image 393f9eb3, FLOPPY-USER/OEC-EDIT-A00:PROG (same bytes; 10 image(s)) | 2377B (R,RWA,RWACD) x5, 3377B (R,RWAD,RWACD) x3, 77777B (RWACD,RWACD,RWACD) x2 - DIFFERENT words on different images | - |
| ND-OPERATIONS/OEC-MAIN-A00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, ND-OPERATIONS/OEC-MAIN-A00:PROG (same bytes; 3 image(s)) | 3377B (R,RWAD,RWACD) x3 | - |
| ND-OPERATIONS/OEC-SERVER-A00.PROG | no .xat | software archive image 393f9eb3, FLOPPY-USER/OEC-SERVER-A00:PROG (same bytes; 10 image(s)) | 2377B (R,RWA,RWACD) x5, 3377B (R,RWAD,RWACD) x3, 77777B (RWACD,RWACD,RWACD) x2 - DIFFERENT words on different images | - |
| ND-OPERATIONS/OEF-FUNCT-A00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, ND-OPERATIONS/OEF-FUNCT-A00:PROG (same bytes; 3 image(s)) | 3377B (R,RWAD,RWACD) x3 | - |
| ND-OPERATIONS/OEP-PERFO-A00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, ND-OPERATIONS/OEP-PERFO-A00:PROG (same bytes; 3 image(s)) | 3377B (R,RWAD,RWACD) x3 | - |
| ND-OPERATIONS/OES-MAIN-A00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, ND-OPERATIONS/OES-MAIN-A00:PROG (same bytes; 3 image(s)) | 3377B (R,RWAD,RWACD) x3 | - |
| ND-OPERATIONS/OES-NEXT-A00.PROG | no .xat | software archive image c3e0f721, FLOPPY-USER/OES-NEXT-A00:PROG (same bytes; 10 image(s)) | 2377B (R,RWA,RWACD) x5, 3377B (R,RWAD,RWACD) x3, 77777B (RWACD,RWACD,RWACD) x2 - DIFFERENT words on different images | - |
| ND-OPERATIONS/OEV-VERIF-A00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, ND-OPERATIONS/OEV-VERIF-A00:PROG (same bytes; 3 image(s)) | 3377B (R,RWAD,RWACD) x3 | - |
| ND-OPERATIONS/SSY-MAIN-A05.PROG | no .xat | ND archive `HDD/MacDisk.img`, ND-OPERATIONS/SSY-MAIN-A05:PROG (same bytes; 5 image(s)) | 77777B (RWACD,RWACD,RWACD) x5 | - |
| ND-OPERATIONS/SSY-PSHA-A05.PROG | no .xat | ND archive `HDD/MacDisk.img`, ND-OPERATIONS/SSY-PSHA-A05:PROG (same bytes; 5 image(s)) | 77777B (RWACD,RWACD,RWACD) x5 | - |
| ND-OPERATIONS/SSY-SECO-A05.PROG | no .xat | ND archive `HDD/MacDisk.img`, ND-OPERATIONS/SSY-SECO-A05:PROG (same bytes; 5 image(s)) | 77777B (RWACD,RWACD,RWACD) x5 | - |
| ND-OPERATIONS/SSY-SERVER-A05.PROG | no .xat | ND archive `HDD/MacDisk.img`, ND-OPERATIONS/SSY-SERVER-A05:PROG (same bytes; 5 image(s)) | 77777B (RWACD,RWACD,RWACD) x5 | - |
| ND-OPERATIONS/VISI-SERVER-A05.PROG | no .xat | ND archive `HDD/MacDisk.img`, ND-OPERATIONS/VISI-SERVER-A05:PROG (same bytes; 5 image(s)) | 77777B (RWACD,RWACD,RWACD) x5 | - |
| ND5000-SEMICS/TPE-MON-100-B00.PROG | no .xat | software archive image 55365722, FLOPPY-USER/TPE-MON-100-B00:PROG (same bytes; 7 image(s)) | 3777B (R,RWACD,RWACD) x5, 77777B (RWACD,RWACD,RWACD) x2 - DIFFERENT words on different images | - |
| NO-GA/LIST-RANKING.PROG | .xat, no word | not found |  | put in during a test-system round on 2026-12-13 (file time 2026-12-13 02:22); its source image not found by md5; test-system page lines 2290,7516,8242,9092 |
| NT-NETADM/DEVTEST.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, NT-NETADM/DEVTEST:PROG (same bytes; 7 image(s)) | 77777B (RWACD,RWACD,RWACD) x7 | - |
| NT-START/STIN-CONFIG.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, NT-START/STIN-CONFIG:PROG (same bytes; 7 image(s)) | 77777B (RWACD,RWACD,RWACD) x7 | - |
| OTS-CRS-SOURC-1/CODPRO.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/CODPRO:PROG (same bytes; 7 image(s)) | 3777B (R,RWACD,RWACD) x7 | - |
| OTS-CRS-SOURC-1/IDB-SIMULATOR.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/IDB-SIMULATOR:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/MELD-CONF-BITMSK.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/MELD-CONF-BITMSK:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/PICDISP-01.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/PICDISP-01:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/PICDISP-02.PROG | no .xat | ND archive `HDD/1325.img`, OTS-CRS-SOURC-1/PICDISP-02:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| OTS-CRS-SOURC-1/PICDISP-03.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/PICDISP-03:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/PICDISP-04.PROG | no .xat | ND archive `HDD/1325.img`, OTS-CRS-SOURC-1/PICDISP-04:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| OTS-CRS-SOURC-1/PICDISP-05.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/PICDISP-05:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/PICDISP-06.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/PICDISP-06:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/PICDISP-07.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/PICDISP-07:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/PICDISP-08.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/PICDISP-08:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/PICDISP-09.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/PICDISP-09:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/PICDISP-11.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/PICDISP-11:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/PICDISP-12.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/PICDISP-12:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/PICDISP-22.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-CRS-SOURC-1/PICDISP-22:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| OTS-CRS-SOURC-1/WERRA-TEXT-PROC.PROG | no .xat | ND archive `HDD/1325.img`, OTS-CRS-SOURC-1/WERRA-TEXT-PROC:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| RONNY/CAT.PROG | no .xat | ND archive `HDD/BIGDISK0-L.IMG`, RONNY/CAT:PROG (same bytes; 2 image(s)) | 1777B (N,RWACD,RWACD) x2 | - |
| RONNY/CONFIGURATIO-C08.BPUN | no .xat | ND archive `HDD/BIGDISK0-L.IMG`, RONNY/CONFIGURATIO-C08:BPUN (same bytes; 4 image(s)) | 1777B (N,RWACD,RWACD) x4 | - |
| RONNY/FS.BPUN | no .xat | ND archive `HDD/BIGDISK0-L.IMG`, RONNY/FS:BPUN (same bytes; 4 image(s)) | 1077B (N,RD,RWACD) x4 | - |
| RT/START-OSEBERG.PROG | no .xat | ND archive `HDD/1325.img`, RT/START-OSEBERG:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| RT/TAG-NAMES-07.TAGN | no .xat | ND archive `HDD/1325.img`, RT/TAG-NAMES-07:TAGN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| RT/TAG-NAMES-08.TAGN | no .xat | ND archive `HDD/1325.img`, RT/TAG-NAMES-08:TAGN (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| RT/TAG-NAMES-09.TAGN | no .xat | ND archive `HDD/1325.img`, RT/TAG-NAMES-09:TAGN (same bytes; 12 image(s)) | 2377B (R,RWA,RWACD) x12 | - |
| SCRATCH/SCRATCH01.DATA | no .xat | ND archive `HDD/tingo_raw_debug.img`, SCRATCH/SCRATCH04:DATA (same bytes; 13 image(s)) | 2367B (R,RWA,RWAD) x10, 16377B (RWA,RWA,RWACD) x2, 57367B (RWAD,RWAD,RWAD) x1 - DIFFERENT words on different images | - |
| SCRATCH/SCRATCH02.DATA | no .xat | not found |  | a terminal scratch file written by sintranx, file time 2026-12-09 10:57; test-system page lines 869,7318 |
| SCRATCH/SCRATCH03.DATA | no .xat | software archive image 016307c9, FLOPPY-USER/LINKAGE-LOAD-H02:LINK (same bytes; 25 image(s)) | 2377B (R,RWA,RWACD) x10, 77777B (RWACD,RWACD,RWACD) x5, 17777B (RWA,RWACD,RWACD) x4, 3777B (R,RWACD,RWACD) x2, 2177B (R,RW,RWACD) x2, 3740B (R,RWACD,N) x1, 77B (N,R,RWACD) x1 - DIFFERENT words on different images | - |
| SCRATCH/SCRATCH04.DATA | no .xat | software archive image 016307c9, FLOPPY-USER/LINKAGE-LOAD-H02:LINK (same bytes; 25 image(s)) | 2377B (R,RWA,RWACD) x10, 77777B (RWACD,RWACD,RWACD) x5, 17777B (RWA,RWACD,RWACD) x4, 3777B (R,RWACD,RWACD) x2, 2177B (R,RW,RWACD) x2, 3740B (R,RWACD,N) x1, 77B (N,R,RWACD) x1 - DIFFERENT words on different images | - |
| SCRATCH/SCRATCH05.DATA | no .xat | software archive image 016307c9, FLOPPY-USER/LINKAGE-LOAD-H02:LINK (same bytes; 25 image(s)) | 2377B (R,RWA,RWACD) x10, 77777B (RWACD,RWACD,RWACD) x5, 17777B (RWA,RWACD,RWACD) x4, 3777B (R,RWACD,RWACD) x2, 2177B (R,RW,RWACD) x2, 3740B (R,RWACD,N) x1, 77B (N,R,RWACD) x1 - DIFFERENT words on different images | - |
| SCRATCH/SCRATCH06.DATA | no .xat | software archive image 016307c9, FLOPPY-USER/LINKAGE-LOAD-H02:LINK (same bytes; 25 image(s)) | 2377B (R,RWA,RWACD) x10, 77777B (RWACD,RWACD,RWACD) x5, 17777B (RWA,RWACD,RWACD) x4, 3777B (R,RWACD,RWACD) x2, 2177B (R,RW,RWACD) x2, 3740B (R,RWACD,N) x1, 77B (N,R,RWACD) x1 - DIFFERENT words on different images | - |
| SCRATCH/SCRATCH35.DATA | no .xat | software archive image 016307c9, FLOPPY-USER/LINKAGE-LOAD-H02:LINK (same bytes; 25 image(s)) | 2377B (R,RWA,RWACD) x10, 77777B (RWACD,RWACD,RWACD) x5, 17777B (RWA,RWACD,RWACD) x4, 3777B (R,RWACD,RWACD) x2, 2177B (R,RW,RWACD) x2, 3740B (R,RWACD,N) x1, 77B (N,R,RWACD) x1 - DIFFERENT words on different images | - |
| SEGMENTS/132.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-27 20:51 |
| SEGMENTS/133.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-27 20:51 |
| SEGMENTS/134.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/135.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/136.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/137.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/140.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/141.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/142.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/143.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/144.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/145.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/146.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/147.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/150.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/151.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/152.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/153.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/154.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/155.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/156.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/157.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/160.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/161.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/162.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/163.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/164.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/165.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:58 |
| SEGMENTS/166.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/167.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/170.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/171.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/172.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/173.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/174.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/175.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 17:57 |
| SEGMENTS/176.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-17 17:58 |
| SEGMENTS/177.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-17 17:58 |
| SEGMENTS/200.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-17 17:58 |
| SEGMENTS/201.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-17 17:58 |
| SEGMENTS/202.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-17 17:58 |
| SEGMENTS/203.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-17 17:58 |
| SEGMENTS/204.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-17 17:58 |
| SEGMENTS/205.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-17 17:58 |
| SEGMENTS/206.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-17 17:58 |
| SEGMENTS/207.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-17 17:58 |
| SEGMENTS/210.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 20:51 |
| SEGMENTS/211.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-22 20:51 |
| SEGMENTS/212.SEG | no .xat | not found |  | written by sintranx itself (a segment file of its segment table), file time 2026-12-23 21:59 |
| SINTRANX/RT-LOADER.json | no .xat | not found |  | sintranx's own settings file, file time 2026-12-22 20:51; test-system page lines 1170,1172,1177,1230,1232 |
| SINTRANX/initial-commands.txt | no .xat | not found |  | sintranx's own settings file, file time 2026-12-13 22:34; test-system page lines 1491,4753,7656,7701 |
| SYSTEM/210636C00-IN-EN.PROG | no .xat | software archive image 6fce756d, FLOPPY-USER/210636C00-IN-EN:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/210733C00-IN.PROG | no .xat | software archive image 8bc756c5, FLOPPY-USER/210733C00-IN:PROG (same bytes; 1 image(s)) | 77777B (RWACD,RWACD,RWACD) x1 | - |
| SYSTEM/ACC-CONV-203904A.PROG | no .xat | software archive image e9c99728, FLOPPY-USER/ACC-CONV-203904A:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/ACC-S-32-203900A.PROG | no .xat | software archive image e8584b9d, FLOPPY-USER/ACC-S-32-203900A:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/ACC-S-48-203899B.PROG | no .xat | software archive image 9111dff9, FLOPPY-USER/ACC-S-48-203899B:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/ACCOUN-SERV-PROG.PROG | no .xat | ND archive `HDD/1325.img`, SYSTEM/ACCOUN-SERV-PROG:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/AD-PROD-C00.PROG | .xat, no word | software archive image fdd73270, FLOPPY-USER/AD-PROD-C00:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/ADA-INST-DD-A00.PROG | no .xat | software archive image fa0a2c6f, FLOPPY-USER/ADA-INST-DD-A00:PROG (same bytes; 1 image(s)) | 2041B (R,R,R) x1 | - |
| SYSTEM/AIM.PROG | .xat, no word | not found |  | put in during a test-system round on 2026-12-13 (file time 2026-12-13 02:20); its source image not found by md5; test-system page lines 1607,2148,2248,5376,5742 |
| SYSTEM/ASSEMBLER-500.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 33,2233,7844,8050,8065 |
| SYSTEM/AUTOMAKE-500-C00.DOM | no .xat | nd100x repository `images/ND5000-SMD0.IMG.bz2`, SYSTEM/AUTOMAKE-500-C00:DOM (same bytes; 2 image(s)) | 2367B (R,RWA,RWAD) x2 | - |
| SYSTEM/BACKUP-SYSTEM-B.BPUN | no .xat | software archive image 2c67ca17, FLOPPY-USER/BACKUP-SYSTEM-B:BPUN (same bytes; 9 image(s)) | 2367B (R,RWA,RWAD) x5, 2377B (R,RWA,RWACD) x4 - DIFFERENT words on different images | - |
| SYSTEM/BASIC.PROG | no .xat | software archive image d848f74f, SYSTEM/BASIC:PROG (same bytes; 3 image(s)) | 2367B (R,RWA,RWAD) x2, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/BEREGNING.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, BRF/BEREGNING:PROG (same bytes; 3 image(s)) | 77777B (RWACD,RWACD,RWACD) x3 | - |
| SYSTEM/BRF-EDITOR.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 2106,8051,8068,8652,8915 |
| SYSTEM/BRF-LINKER-C01.PROG | no .xat | software archive image 68dae73b, FLOPPY-USER/BRF-LINKER-C01:PROG (same bytes; 12 image(s)) | 2367B (R,RWA,RWAD) x7, 3777B (R,RWACD,RWACD) x3, 2077B (R,R,RWACD) x2 - DIFFERENT words on different images | - |
| SYSTEM/CAT-CAT5-B06.DOM | no .xat | nd100x repository `images/ND5000-SMD0.IMG.bz2`, SYSTEM/CAT-CAT5-B06:DOM (same bytes; 2 image(s)) | 2367B (R,RWA,RWAD) x2 | - |
| SYSTEM/CC-100-A.PROG | no .xat | software archive image 4bf30edb, FLOPPY-USER/CC-100-A:PROG (same bytes; 7 image(s)) | 2377B (R,RWA,RWACD) x7 | - |
| SYSTEM/CC-BRF-100.PROG | no .xat | software archive image 6265fdd3, FLOPPY-USER/CC-BRF-100:PROG (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x4 | - |
| SYSTEM/CC-COM-100.PROG | no .xat | software archive image 6265fdd3, FLOPPY-USER/CC-COM-100:PROG (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x4 | - |
| SYSTEM/CLEAR-DEVICE.PROG | no .xat | software archive image a2c9f0fa, GRAFS-USER/CLEAR-DEVICE:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/COB-GEN-C00.PROG | no .xat | software archive image 674e0780, FLOPPY-USER/COB-GEN-C00:PROG (same bytes; 1 image(s)) | 2041B (R,R,R) x1 | - |
| SYSTEM/CODE-COVERAGE.DOM | no .xat | nd100x repository `images/ND5000-SMD0.IMG.bz2`, SYSTEM/CODE-COVERAGE:DOM (same bytes; 2 image(s)) | 2367B (R,RWA,RWAD) x2 | - |
| SYSTEM/CONO.PROG | no .xat | software archive image f36c4e59, GRAFS-USER/CONO:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/COS-TADADM.BPUN | .xat, no word | not found |  | put in during a test-system round on 2026-12-13 (file time 2026-12-13 11:58); its source image not found by md5; test-system page lines 1758,2513,2528,3976,4901 |
| SYSTEM/CPU-TYPE.PROG | no .xat | software archive image 2f0b7205, SYSTEM/CPU-TYPE:PROG (same bytes; 4 image(s)) | 2777B (R,RWAC,RWACD) x4 | - |
| SYSTEM/CVS.PROG | no .xat | ND archive `HDD/c3-k-bd-files.img`, SYSTEM/CVS:PROG (same bytes; 11 image(s)) | 2377B (R,RWA,RWACD) x11 | - |
| SYSTEM/DATABASE-GENERAT.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-PICASSO/DATABASE-GENERAT:PROG (same bytes; 7 image(s)) | 2067B (R,R,RWAD) x7 | - |
| SYSTEM/DCON.PROG | no .xat | software archive image a2c9f0fa, GRAFS-USER/DCON:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/DDBTABLES-E.VTM | .xat, no word | software archive image 8bfacec4, FLOPPY-USER/DDBTABLES-E11:VTM (same bytes; 9 image(s)) | 2367B (R,RWA,RWAD) x5, 2377B (R,RWA,RWACD) x3, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/DEBUGGER.PROG | no .xat | ND archive `HDD/BIGDISK0-L.IMG`, SYSTEM/DEBUGGER:PROG (same bytes; 2 image(s)) | 1777B (N,RWACD,RWACD) x2 | - |
| SYSTEM/DESCRIBE-PG-K03.PROG | no .xat | software archive image d0d083a0, MAINTENANCE-NTX/DESCRIBE-PG-K03:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/DITAP.PROG | no .xat | software archive image 5795793b, FLOPPY-USER/DITAP:PROG (same bytes; 6 image(s)) | 2367B (R,RWA,RWAD) x4, 3777B (R,RWACD,RWACD) x1, 77777B (RWACD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/DMAC-1915E.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 97,1576,1703,1858,1917 |
| SYSTEM/DRAW-PDRIVER-B04.PROG | no .xat | ND archive `HDD/MacDisk.img`, SYSTEM/DRAW-PDRIVER-B04:PROG (same bytes; 5 image(s)) | 77777B (RWACD,RWACD,RWACD) x5 | - |
| SYSTEM/E-FORTRAN-100.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, SYSTEM/E-FORTRAN-100:PROG (same bytes; 18 image(s)) | 2377B (R,RWA,RWACD) x14, 2067B (R,R,RWAD) x4 - DIFFERENT words on different images | - |
| SYSTEM/ECHOMA.PROG | no .xat | ND archive `Mega64/nd120/WD0.IMG`, SYSTEM/ECHOMA:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/ECHOPL.PROG | no .xat | ND archive `Mega64/nd120/WD0.IMG`, SYSTEM/ECHOPL:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/ECHOUD.PROG | no .xat | ND archive `Mega64/nd120/WD0.IMG`, SYSTEM/ECHOUD:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/ER-S3WD-LOG-D01.PROG | no .xat | software archive image ae83d8f5, SYSTEM/ER-S3WD-LOG-D01:PROG (same bytes; 6 image(s)) | 2367B (R,RWA,RWAD) x5, 76377B (RWACD,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/ER-S3WD-MANA-D01.PROG | no .xat | software archive image ae83d8f5, SYSTEM/ER-S3WD-MANA-D01:PROG (same bytes; 6 image(s)) | 2367B (R,RWA,RWAD) x5, 76377B (RWACD,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/F32-FMAC-1920C.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 597,1133,1138,1139,1140 |
| SYSTEM/F48-FMAC-1408D.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 8080,8692,8944,9524 |
| SYSTEM/FIL-EXTR-2232B.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, SYSTEM/FIL-EXTR-2232B:PROG (same bytes; 14 image(s)) | 2377B (R,RWA,RWACD) x11, 3777B (R,RWACD,RWACD) x3 - DIFFERENT words on different images | - |
| SYSTEM/FILE-COMPARE.DOM | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 10:53; test-system page lines 8327,8633,9170 Found later in the RC folder: `RonnyTest/ND-5000/HDD/CONVDOM-TEST.IMG` and 2 more, user SYSTEM, same bytes, word 2367B (R,RWA,RWAD) |
| SYSTEM/FILE-HANDLER-C00.PROG | no .xat | software archive image 1cf2eacd, FLOPPY-USER/FILE-HANDLER-C00:PROG (same bytes; 1 image(s)) | 77777B (RWACD,RWACD,RWACD) x1 | - |
| SYSTEM/FILE-MAN-EN-C00.PROG | .xat, no word | ND archive `HDD/BIGDISK0-L.IMG`, SYSTEM/FILE-MAN-EN-C00:PROG (same bytes; 2 image(s)) | 1777B (N,RWACD,RWACD) x2 | - |
| SYSTEM/FILE-PATCHER.PROG | no .xat | ND archive `HDD/MacDisk.img`, SYSTEM/FILE-PATCHER:PROG (same bytes; 5 image(s)) | 2377B (R,RWA,RWACD) x5 | - |
| SYSTEM/FILE-TEST-32.PROG | no .xat | software archive image 20de65a7, SYSTEM/FILE-TEST-32:PROG (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x2 | - |
| SYSTEM/FILE-TEST-48.PROG | no .xat | software archive image 20de65a7, SYSTEM/FILE-TEST-48:PROG (same bytes; 2 image(s)) | 2377B (R,RWA,RWACD) x2 | - |
| SYSTEM/FILE-TEST-H.PROG | no .xat | software archive image 2f0b7205, SYSTEM/FILE-TEST-H:PROG (same bytes; 4 image(s)) | 2777B (R,RWAC,RWACD) x4 | - |
| SYSTEM/FIND-FILE.PROG | no .xat | ND archive `HDD/MacDisk.img`, SYSTEM/FIND-FILE:PROG (same bytes; 19 image(s)) | 2377B (R,RWA,RWACD) x11, 2041B (R,R,R) x8 - DIFFERENT words on different images | - |
| SYSTEM/FINGER.PROG | no .xat | ND archive `Mega64/nd120/WD0.IMG`, SYSTEM/FINGER:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/FLOTE.PROG | no .xat | ND archive `cv/BD.IMG`, EMULATOR/FLOTE:PROG (same bytes; 1 image(s)) | 1777B (N,RWACD,RWACD) x1 | - |
| SYSTEM/FM-SIN-EN-C01.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 2139,2161,2176,2242,3262 |
| SYSTEM/FMAC-1408D.PROG | .xat, no word | not found |  | put in during a test-system round on 2026-12-13 (file time 2026-12-13 02:20); its source image not found by md5; test-system page lines 3284,4459,8056,8080,8081 |
| SYSTEM/FMAC-1920C.PROG | .xat, no word | not found |  | put in during a test-system round on 2026-12-13 (file time 2026-12-13 02:20); its source image not found by md5; test-system page lines 597,1131,1132,1133,1138 |
| SYSTEM/FONTLOAD.PROG | no .xat | ND archive `HDD/MacDisk.img`, SYSTEM/FONTLOAD:PROG (same bytes; 5 image(s)) | 2377B (R,RWA,RWACD) x5 | - |
| SYSTEM/FORTRAN-100-F02.PROG | no .xat | software archive image 5b6a3ad3, FLOPPY-USER/FORTRAN-100-F02:PROG (same bytes; 4 image(s)) | 77777B (RWACD,RWACD,RWACD) x2, 2367B (R,RWA,RWAD) x2 - DIFFERENT words on different images | - |
| SYSTEM/FTN-2090I.PROG | no .xat | ND archive `HDD/tingo_raw_debug.img`, SYSTEM/FTN-2090I:PROG (same bytes; 1 image(s)) | 2367B (R,RWA,RWAD) x1 | - |
| SYSTEM/GPM-2365B.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, SYSTEM/GPM-2365B:PROG (same bytes; 19 image(s)) | 2377B (R,RWA,RWACD) x11, 3777B (R,RWACD,RWACD) x8 - DIFFERENT words on different images | - |
| SYSTEM/GREP.PROG | no .xat | ND archive `HDD/tingo_raw_debug.img`, SYSTEM/GREP:PROG (same bytes; 2 image(s)) | 2077B (R,R,RWACD) x2 | - |
| SYSTEM/IDB-XREF.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-PICASSO/IDB-XREF:PROG (same bytes; 7 image(s)) | 1767B (N,RWACD,RWAD) x7 | - |
| SYSTEM/IN-CONV-XX-A03.PROG | no .xat | software archive image 58ef6f66, FLOPPY-USER/IN-CONV-XX-A03:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/IN-HUFFMAN-D00.PROG | no .xat | software archive image 3a3535b2, FLOPPY-USER/IN-HUFFMAN-D00:PROG (same bytes; 2 image(s)) | 77777B (RWACD,RWACD,RWACD) x1, 2367B (R,RWA,RWAD) x1 - DIFFERENT words on different images | - |
| SYSTEM/IN-LINK-XX-B01.PROG | no .xat | software archive image 1097cc3b, FLOPPY-USER/IN-LINK-XX-B01:PROG (same bytes; 1 image(s)) | 2041B (R,R,R) x1 | - |
| SYSTEM/IN-NLL-XX-H02.PROG | no .xat | software archive image 016307c9, FLOPPY-USER/IN-NLL-XX-H02:PROG (same bytes; 2 image(s)) | 3777B (R,RWACD,RWACD) x2 | - |
| SYSTEM/INDX.PROG | no .xat | software archive image fd990abb, GRAFS-USER/INDX:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/INIT-DATA.PROG | no .xat | software archive image a2c9f0fa, GRAFS-USER/INIT-DATA:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/INST-BASY-I05.PROG | no .xat | software archive image 39598299, FLOPPY-USER/INST-BASY-I05:PROG (same bytes; 2 image(s)) | 16377B (RWA,RWA,RWACD) x2 | - |
| SYSTEM/INST-BG-500-C02.PROG | no .xat | software archive image 43e63316, FLOPPY-USER/INST-BG-500-C02:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/INST-ENCRYPT-A01.PROG | .xat, no word | not found |  | put in during a test-system round on 2026-12-13 (file time 2026-12-13 02:20); its source image not found by md5; test-system page lines 2140,2158,2189,2242,5742 |
| SYSTEM/INSTALL-ADA-A00.PROG | no .xat | software archive image fa0a2c6f, FLOPPY-USER/INSTALL-ADA-A00:PROG (same bytes; 1 image(s)) | 2041B (R,R,R) x1 | - |
| SYSTEM/INSTALL-DS-D.PROG | no .xat | software archive image 73abcb7e, FLOPPY-USER/INSTALL-DS-D:PROG (same bytes; 2 image(s)) | 77777B (RWACD,RWACD,RWACD) x2 | - |
| SYSTEM/INSTALL-FH-C01.PROG | no .xat | software archive image 1cf2eacd, FLOPPY-USER/INSTALL-FH-C01:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/INSTALL-GAMES-NO.PROG | no .xat | software archive image 6b893e31, FLOPPY-USER/INSTALL-GAMES-NO:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/INSTALL-TLX-B01.PROG | no .xat | software archive image 7f6ed9f0, FLOPPY-USER/INSTALL-TLX-B01:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/INSTALL-UNIQ.PROG | no .xat | software archive image 2abd75c5, FLOPPY-USER/INSTALL-UNIQ:PROG (same bytes; 4 image(s)) | 77777B (RWACD,RWACD,RWACD) x4 | - |
| SYSTEM/JEC-B00.PROG | no .xat | software archive image 7cad2622, FLOPPY-USER/JEC-B00:PROG (same bytes; 22 image(s)) | 2377B (R,RWA,RWACD) x11, 3777B (R,RWACD,RWACD) x8, 77777B (RWACD,RWACD,RWACD) x3 - DIFFERENT words on different images | - |
| SYSTEM/K2.PROG | no .xat | ND archive `cv/BIGDISK0-K.IMG`, KERMIT/K2:PROG (same bytes; 1 image(s)) | 1777B (N,RWACD,RWACD) x1 | - |
| SYSTEM/LED-FORTRAN-A01.DOM | no .xat | nd100x repository `images/ND5000-SMD0.IMG.bz2`, SYSTEM/LED-FORTRAN-A01:DOM (same bytes; 2 image(s)) | 2367B (R,RWA,RWAD) x2 | - |
| SYSTEM/LED-NEW.DOM | no .xat | nd100x repository `images/ND5000-SMD0.IMG.bz2`, SYSTEM/LED-CONV:DOM (same bytes; 2 image(s)) | 2367B (R,RWA,RWAD) x2 | - |
| SYSTEM/LINKAGE-LOAD-H02.DOM | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 10:53; test-system page lines 677,734,809,849,1155 |
| SYSTEM/LINKER-B01.DOM | no .xat | software archive image 1097cc3b, FLOPPY-USER/LINKER-B01:DOM (same bytes; 3 image(s)) | 2367B (R,RWA,RWAD) x2, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/LINKER-B01.HELP | no .xat | software archive image 1097cc3b, FLOPPY-USER/LINKER-B01:HELP (same bytes; 3 image(s)) | 2367B (R,RWA,RWAD) x2, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/LINKER-B01.INIT | no .xat | nd100x repository `images/ND5000-SMD0.IMG.bz2`, SYSTEM/LINKER-B01:INIT (same bytes; 2 image(s)) | 2367B (R,RWA,RWAD) x2 | - |
| SYSTEM/LOAD-MODE.BATC | .xat, no word | not found |  | made in the test-system rounds (the start-up batch file named in SINTRANX/initial-commands.txt), file time 2026-12-13 21:48; test-system page lines 1491,3589,4751,4752,4803 |
| SYSTEM/LOOK-AT-IDB.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-PICASSO/LOOK-AT-IDB:PROG (same bytes; 7 image(s)) | 2067B (R,R,RWAD) x7 | - |
| SYSTEM/LOOK-FILE-2244E.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, SYSTEM/LOOK-FILE-2244E:PROG (same bytes; 14 image(s)) | 2377B (R,RWA,RWACD) x11, 3777B (R,RWACD,RWACD) x3 - DIFFERENT words on different images | - |
| SYSTEM/MAC-1415C.PROG | no .xat | ND archive `HDD/tingo_raw_debug.img`, SYSTEM/MAC-1415C:PROG (same bytes; 2 image(s)) | 2367B (R,RWA,RWAD) x2 | - |
| SYSTEM/MAC-1628C.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, SYSTEM/MAC-1628C:PROG (same bytes; 23 image(s)) | 3777B (R,RWACD,RWACD) x11, 2377B (R,RWA,RWACD) x11, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/MACM-1718L.BPUN | no .xat | software archive image 0e6ba1a2, SYSTEM/MACM-1718L:BPUN (same bytes; 3 image(s)) | 5777B (W,RWACD,RWACD) x3 | - |
| SYSTEM/MAKEDRL-F02.PROG | no .xat | software archive image a86bb31b, FLOPPY-USER/MAKEDRL-F02:PROG (same bytes; 1 image(s)) | 77777B (RWACD,RWACD,RWACD) x1 | - |
| SYSTEM/MATCH-IDB.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-PICASSO/MATCH-IDB:PROG (same bytes; 7 image(s)) | 2067B (R,R,RWAD) x7 | - |
| SYSTEM/MELD-LINKER.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-PICASSO/MELD-LINKER:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| SYSTEM/MEMTOF.BPUN | no .xat | software archive image 78a2647e, FLOPPY-USER/MEMTOF:BPUN (same bytes; 2 image(s)) | 16377B (RWA,RWA,RWACD) x2 | - |
| SYSTEM/MERO.PROG | no .xat | software archive image f36c4e59, GRAFS-USER/MERO:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/MTXT.PROG | no .xat | software archive image fd990abb, GRAFS-USER/MTXT:PROG (same bytes; 1 image(s)) | 2377B (R,RWA,RWACD) x1 | - |
| SYSTEM/MULTI-FUNCTION.PROG | .xat, no word | software archive image 02c1a288, SYSTEM/MULTI-FUNCTION:PROG (same bytes; 19 image(s)) | 23777B (RC,RWACD,RWACD) x8, 2777B (R,RWAC,RWACD) x5, 1777B (N,RWACD,RWACD) x3, 3777B (R,RWACD,RWACD) x3 - DIFFERENT words on different images | - |
| SYSTEM/NC-A06.DOM | no .xat | ND archive `500/FraTor/nc/cat-nc-500.img`, CAT-NC-500/NC-A06:DOM (same bytes; 3 image(s)) | 2367B (R,RWA,RWAD) x2, 2377B (R,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/ND-500-MON-J.PROG | .xat, no word | ND archive `Frode2/Studio-54/adventure/nd100x/SMD0.IMG`, SYSTEM/ND-500-MON-J:PROG (same bytes; 6 image(s)) | 2367B (R,RWA,RWAD) x5, 2047B (R,R,RWA) x1 - DIFFERENT words on different images | - |
| SYSTEM/NEW-SYSTEM.PROG | no .xat | software archive image 33a02cb7, SYSTEM/NEW-SYSTEM:PROG (same bytes; 1 image(s)) | 76377B (RWACD,RWA,RWACD) x1 | - |
| SYSTEM/NEW-USER-F05.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, SYSTEM/NEW-USER-F05:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| SYSTEM/NEW.PROG | .xat, no word | ND archive `HDD/c3-k-bd-files.img`, SYSTEM/NEW:PROG (same bytes; 9 image(s)) | 2377B (R,RWA,RWACD) x9 | - |
| SYSTEM/NFS-FSTAD-A00.PROG | no .xat | software archive image 3a3535b2, FLOPPY-USER/NFS-FSTAD-A00:PROG (same bytes; 2 image(s)) | 77777B (RWACD,RWACD,RWACD) x1, 2367B (R,RWA,RWAD) x1 - DIFFERENT words on different images | - |
| SYSTEM/NFS-PLACE-FS-A00.PROG | no .xat | software archive image 3a3535b2, FLOPPY-USER/NFS-PLACE-FS-A00:PROG (same bytes; 2 image(s)) | 77777B (RWACD,RWACD,RWACD) x1, 2367B (R,RWA,RWAD) x1 - DIFFERENT words on different images | - |
| SYSTEM/NFS-PLACE-PC-A00.PROG | no .xat | software archive image 3a3535b2, FLOPPY-USER/NFS-PLACE-PC-A00:PROG (same bytes; 2 image(s)) | 77777B (RWACD,RWACD,RWACD) x1, 2367B (R,RWA,RWAD) x1 - DIFFERENT words on different images | - |
| SYSTEM/NFS-PLACE-PM-A00.PROG | no .xat | software archive image 3a3535b2, FLOPPY-USER/NFS-PLACE-PM-A00:PROG (same bytes; 2 image(s)) | 77777B (RWACD,RWACD,RWACD) x1, 2367B (R,RWA,RWAD) x1 - DIFFERENT words on different images | - |
| SYSTEM/NMN-INSTALL.PROG | no .xat | software archive image e4dfa7ac, NILS-M-NILSSEN/NMN-INSTALL:PROG (same bytes; 1 image(s)) | 1777B (N,RWACD,RWACD) x1 | - |
| SYSTEM/NORA-07.NORA | no .xat | ND archive `HDD/c3-k-bd-files.img`, RT/NORA-07:NORA (same bytes; 22 image(s)) | 2377B (R,RWA,RWACD) x22 | - |
| SYSTEM/NORA-08.NORA | no .xat | ND archive `HDD/c3-k-bd-files.img`, RT/NORA-08:NORA (same bytes; 22 image(s)) | 2377B (R,RWA,RWACD) x22 | - |
| SYSTEM/NORA-09.NORA | no .xat | ND archive `HDD/c3-k-bd-files.img`, RT/NORA-09:NORA (same bytes; 11 image(s)) | 2377B (R,RWA,RWACD) x11 | - |
| SYSTEM/NORA-FRANZ-LINK.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-PICASSO/NORA-FRANZ-LINK:PROG (same bytes; 7 image(s)) | 3777B (R,RWACD,RWACD) x7 | - |
| SYSTEM/NORA-LINKER.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-PICASSO/NORA-LINKER:PROG (same bytes; 7 image(s)) | 2077B (R,R,RWACD) x7 | - |
| SYSTEM/NPL-1896D.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, SYSTEM/NPL-1896D:PROG (same bytes; 14 image(s)) | 2377B (R,RWA,RWACD) x11, 3777B (R,RWACD,RWACD) x3 - DIFFERENT words on different images | - |
| SYSTEM/NRL-1935L.PROG | no .xat | software archive image bce57811, FLOPPY-USER/BG-PART2-B03:PROG (same bytes; 21 image(s)) | 2377B (R,RWA,RWACD) x11, 3777B (R,RWACD,RWACD) x8, 77777B (RWACD,RWACD,RWACD) x2 - DIFFERENT words on different images | - |
| SYSTEM/OR-ADUTILITY-C00.PROG | .xat, no word | software archive image fdd73270, FLOPPY-USER/OR-ADUTILITY-C00:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/OR-COMMAND-C00.PROG | .xat, no word | software archive image fdd73270, FLOPPY-USER/OR-COMMAND-C00:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/OR-DISPLAY-C00.PROG | .xat, no word | software archive image fdd73270, FLOPPY-USER/OR-DISPLAY-C00:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/OR-DUMP-EN-C00.MODE | .xat, no word | not found |  | written by a program run: the OR installer (SYSTEM)210636C00-IN-EN:PROG writes it (page line 1530), file time 2026-12-17 17:58 |
| SYSTEM/OR-EDITOR-C00.PROG | .xat, no word | software archive image fdd73270, FLOPPY-USER/OR-EDITOR-C00:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/OR-INVEDIT-C00.PROG | no .xat | software archive image 8bc756c5, FLOPPY-USER/OR-INVEDIT-C00:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/OR-JULIE-C00.PROG | .xat, no word | software archive image fdd73270, FLOPPY-USER/OR-JULIE-C00:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/OR-MAIN-C00.PROG | no .xat | software archive image 8bc756c5, FLOPPY-USER/OR-MAIN-C00:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/OR-MAIN-EN-C00.PROG | .xat, no word | software archive image 6fce756d, FLOPPY-USER/OR-MAIN-EN-C00:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/OR-UTILITY-C00.PROG | .xat, no word | software archive image fdd73270, FLOPPY-USER/OR-UTILITY-C00:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| SYSTEM/P-BACKUP-25I.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 1512,2233,5026,6984,7058 |
| SYSTEM/P-BACKUP-SERV-I.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 1621,1642,2227,2253,2271 |
| SYSTEM/PC-LINK.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 2151,8420,8684,9263 |
| SYSTEM/PED-ENG-J.BPUN | no .xat | ND archive `HDD/BIGDISK0-L.IMG`, SYSTEM/PED-ENG-J:BPUN (same bytes; 2 image(s)) | 2367B (R,RWA,RWAD) x2 | - |
| SYSTEM/PED-ENG-J.HELP | no .xat | software archive image 33b068e1, FLOPPY-USER/PED-ENG-J:HELP (same bytes; 25 image(s)) | 16367B (RWA,RWA,RWAD) x9, 3777B (R,RWACD,RWACD) x7, 2367B (R,RWA,RWAD) x5, 77777B (RWACD,RWACD,RWACD) x4 - DIFFERENT words on different images | - |
| SYSTEM/PED-ENG-J.PROG | .xat, no word | ND archive `110.2/HD00_imaged - Copy.img`, SYSTEM/PED-ENG-J:PROG (same bytes; 22 image(s)) | 3777B (R,RWACD,RWACD) x11, 16367B (RWA,RWA,RWAD) x11 - DIFFERENT words on different images | - |
| SYSTEM/PG-BATCH-1-K66.PROG | .xat, no word | software archive image 43b83e47, RELEASE-NTX/PG-BATCH-1-K66:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/PG-BATCH-2-K66.PROG | .xat, no word | software archive image 43b83e47, RELEASE-NTX/PG-BATCH-2-K66:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/PG-BATCH-3-K66.PROG | .xat, no word | software archive image 43b83e47, RELEASE-NTX/PG-BATCH-3-K66:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/PG-EDITOR-K66.PROG | .xat, no word | software archive image d0d083a0, RELEASE-NTX/PG-EDITOR-K66:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/PG-JULIE-K66.PROG | .xat, no word | software archive image d0d083a0, RELEASE-NTX/PG-JULIE-K66:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/PG-MAIN-NO-K66.PROG | no .xat | software archive image 43b83e47, RELEASE-NTX/PG-MAIN-NO-K66:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/PG-PAGINATE-K66.PROG | .xat, no word | software archive image d0d083a0, RELEASE-NTX/PG-PAGINATE-K66:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/PG-UTILITY-K66.PROG | .xat, no word | software archive image d0d083a0, RELEASE-NTX/PG-UTILITY-K66:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/PICASSO-COMPILER.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-PICASSO/PICASSO-COMPILER:PROG (same bytes; 7 image(s)) | 2067B (R,R,RWAD) x7 | - |
| SYSTEM/PICASSO-LINKER.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-PICASSO/PICASSO-LINKER:PROG (same bytes; 7 image(s)) | 2067B (R,R,RWAD) x7 | - |
| SYSTEM/PLANC-100-A-I01.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 2402,2694,5859,6565,7284 |
| SYSTEM/PLANC-100-B-I01.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, SYSTEM/PLANC-100-B-I01:PROG (same bytes; 7 image(s)) | 77777B (RWACD,RWACD,RWACD) x7 | - |
| SYSTEM/PLANC-100-C.PROG | no .xat | software archive image 20e7dc2b, FLOPPY-USER/PLANC-100-C:PROG (same bytes; 5 image(s)) | 2367B (R,RWA,RWAD) x4, 77777B (RWACD,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/PLANC-500-G00.DOM | no .xat | nd100x repository `images/ND5000-SMD0.IMG.bz2`, SYSTEM/PLANC-500-G00:DOM (same bytes; 2 image(s)) | 2367B (R,RWA,RWAD) x2 | - |
| SYSTEM/PLANC-GEN-A00.PROG | no .xat | software archive image 3a0a2e81, FLOPPY-USER/PLANC-GEN-A00:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/QED-1644L.PROG | no .xat | software archive image 6b00836c, FLOPPY-USER/QED-1644L:PROG (same bytes; 15 image(s)) | 2377B (R,RWA,RWACD) x12, 3777B (R,RWACD,RWACD) x3 - DIFFERENT words on different images | - |
| SYSTEM/REGISTER-PG-K01.PROG | no .xat | software archive image d0d083a0, MAINTENANCE-NTX/REGISTER-PG-K01:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/RONNY.BPUN | no .xat | ND archive `HDD/COPYTEST.IMG`, SYSTEM/RONNY:BPUN (same bytes; 1 image(s)) | 2367B (R,RWA,RWAD) x1 | - |
| SYSTEM/S3-CONFIG-E01.PROG | no .xat | software archive image d6f5b4df, FLOPPY-USER/S3-CONFIG-E01:PROG (same bytes; 25 image(s)) | 2367B (R,RWA,RWAD) x17, 2377B (R,RWA,RWACD) x7, 2047B (R,R,RWA) x1 - DIFFERENT words on different images | - |
| SYSTEM/S3CFG-COPY.PROG | no .xat | software archive image d6f5b4df, FLOPPY-USER/S3-CONFIG-E01:PROG (same bytes; 25 image(s)) | 2367B (R,RWA,RWAD) x17, 2377B (R,RWA,RWACD) x7, 2047B (R,R,RWA) x1 - DIFFERENT words on different images | - |
| SYSTEM/SERVER-ADM.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 14,22,1611,1612,2141 |
| SYSTEM/SERVICE-PICDISP.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, OTS-PICASSO/SERVICE-PICDISP:PROG (same bytes; 7 image(s)) | 2067B (R,R,RWAD) x7 | - |
| SYSTEM/SIMPLE-MAIN.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 1618,1640,2228,2254,2358 |
| SYSTEM/SINTRAN.DATA | .xat, no word | not found |  | copied page for page from the lane-2 pack (page line 1532), file time 2026-12-17 17:58; not found on base8 by md5: the copy may be from another pack or changed since (NOT VALIDATED) |
| SYSTEM/SNPCAL.PROG | no .xat | ND archive `cv/BD.IMG`, FLOPPY-USER/SNPCAL:PROG (same bytes; 1 image(s)) | 1777B (N,RWACD,RWACD) x1 | - |
| SYSTEM/SORT-MERGE.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 18,2106,5670,8460,8703 |
| SYSTEM/STOP-OSEBERG.PROG | no .xat | ND archive `HDD/c3-k-bd-files.img`, RT/STOP-OSEBERG:PROG (same bytes; 11 image(s)) | 2377B (R,RWA,RWACD) x11 | - |
| SYSTEM/SYSTEM-OUTPUT-1.SYMB | .xat, no word | not found |  | written by sintranx runs (the batch output file the start-up batch writes), file time 2026-12-27 20:51; test-system page lines 1492,3588,3939,4752,6827 |
| SYSTEM/TCCOM.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, CT3/TCCOM:PROG (same bytes; 7 image(s)) | 77777B (RWACD,RWACD,RWACD) x7 | - |
| SYSTEM/TELEFIX-A-RECE-C.PROG | no .xat | software archive image 35acca61, FLOPPY-USER/TELEFIX-A-RECE-C:PROG (same bytes; 25 image(s)) | 2377B (R,RWA,RWACD) x17, 3777B (R,RWACD,RWACD) x8 - DIFFERENT words on different images | - |
| SYSTEM/TELEFIX-A-TRAN-C.PROG | no .xat | software archive image 35acca61, FLOPPY-USER/TELEFIX-A-TRAN-C:PROG (same bytes; 24 image(s)) | 2377B (R,RWA,RWACD) x16, 3777B (R,RWACD,RWACD) x8 - DIFFERENT words on different images | - |
| SYSTEM/TELEX-EN-LOC-B01.PROG | no .xat | software archive image 7f6ed9f0, FLOPPY-USER/TELEX-EN-LOC-B01:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/TEST-REAL.DOM | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 10:53; test-system page lines 120,382,385,386,399 Found later in the RC folder: `RonnyTest/ND-5000/HDD/CONVDOM-TEST.IMG` and 2 more, user SYSTEM, same bytes, word 2367B (R,RWA,RWAD) |
| SYSTEM/TLX-RP0-B00.PROG | .xat, no word | software archive image 7f6ed9f0, FLOPPY-USER/TLX-RP0-B00:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/TLX-RP1-B00.PROG | .xat, no word | software archive image 7f6ed9f0, FLOPPY-USER/TLX-RP1-B00:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/TLX-SERVICE-B01.PROG | no .xat | software archive image 7f6ed9f0, FLOPPY-USER/TLX-SERVICE-B01:PROG (same bytes; 1 image(s)) | 3777B (R,RWACD,RWACD) x1 | - |
| SYSTEM/TRAP2.DOM | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 10:52; test-system page lines 8495,9338 |
| SYSTEM/UE-ERRORS-ENG-A.ERR | .xat, no word | software archive image 33b068e1, FLOPPY-USER/UE-ERRORS-ENG-A:ERR (same bytes; 25 image(s)) | 16367B (RWA,RWA,RWAD) x9, 3777B (R,RWACD,RWACD) x6, 1777B (N,RWACD,RWACD) x6, 77777B (RWACD,RWACD,RWACD) x3, 2367B (R,RWA,RWAD) x1 - DIFFERENT words on different images | - |
| SYSTEM/UE-INST-C07.PROG | no .xat | software archive image 228ca540, FLOPPY-USER/UE-INST-C07:PROG (same bytes; 2 image(s)) | 77777B (RWACD,RWACD,RWACD) x1, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/UE-INSTALL-C.PROG | no .xat | not found |  | root copy of 2026-12-09 (the page, line 3: every program copied off the ND disc images that day); its source image not found by md5, file time 2026-12-09 13:41; test-system page lines 546,656,852,1070,1082 |
| SYSTEM/UE-RENAME-A01.PROG | no .xat | software archive image 1beee8d4, FLOPPY-USER/UE-RENAME-A01:PROG (same bytes; 7 image(s)) | 77777B (RWACD,RWACD,RWACD) x3, 2077B (R,R,RWACD) x2, 2041B (R,R,R) x2 - DIFFERENT words on different images | - |
| SYSTEM/UEER-RENAME-D00.PROG | no .xat | software archive image 3d2408f7, FLOPPY-USER/UEER-RENAME-D00:PROG (same bytes; 6 image(s)) | 2077B (R,R,RWACD) x5, 2041B (R,R,R) x1 - DIFFERENT words on different images | - |
| SYSTEM/UTBILDNING.PROG | no .xat | ND archive `HDD/MacDisk.img`, SYSTEM/UTBILDNING:PROG (same bytes; 5 image(s)) | 2377B (R,RWA,RWACD) x5 | - |
| SYSTEM/XCOM-L02.PROG | no .xat | software archive image 94431c61, FLOPPY-USER/XCOM-L02:PROG (same bytes; 4 image(s)) | 77777B (RWACD,RWACD,RWACD) x4 | - |
| SYSTEM/XMSG-COMMAND.PROG | no .xat | software archive image 0eb41730, SYSTEM/XMSG-COMMAND:PROG (same bytes; 23 image(s)) | 2367B (R,RWA,RWAD) x14, 2377B (R,RWA,RWACD) x8, 1777B (N,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| SYSTEM/Z.PROG | no .xat | ND archive `HDD/c3-k-bd-files.img`, SYSTEM/Z:PROG (same bytes; 11 image(s)) | 2377B (R,RWA,RWACD) x11 | - |
| TCP-IP/FTP-CLIEN-D01.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, TCP-IP/FTP-CLIEN-D01:PROG (same bytes; 9 image(s)) | 3777B (R,RWACD,RWACD) x7, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/FTP-SERVER-C07.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, TCP-IP/FTP-SERVER-C07:PROG (same bytes; 9 image(s)) | 1777B (N,RWACD,RWACD) x7, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/FTPRT-D02.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, TCP-IP/FTPRT-D02:PROG (same bytes; 9 image(s)) | 77B (N,R,RWACD) x7, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/PO-PWRFAIL-D02.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, TCP-IP/PO-PWRFAIL-D02:PROG (same bytes; 9 image(s)) | 77B (N,R,RWACD) x7, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/PO-STOP-D02.PROG | no .xat | ND archive `HDD/1325.img`, TCP-IP/PO-STOP-D02:PROG (same bytes; 10 image(s)) | 77B (N,R,RWACD) x8, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/RSH-CLIEN-D01.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, TCP-IP/RSH-CLIEN-D01:PROG (same bytes; 9 image(s)) | 3777B (R,RWACD,RWACD) x7, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/TCP-SER-B0-D02.BPUN | no .xat | ND archive `HDD/c3-k-bd-files.img`, TCP-IP/TCP-SER-B0-D02:BPUN (same bytes; 12 image(s)) | 77B (N,R,RWACD) x10, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/TCP-SER-B1-D02.BPUN | no .xat | ND archive `HDD/c3-k-bd-files.img`, TCP-IP/TCP-SER-B1-D02:BPUN (same bytes; 13 image(s)) | 77B (N,R,RWACD) x11, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/TCP-SER-B2-D02.BPUN | no .xat | ND archive `HDD/c3-k-bd-files.img`, TCP-IP/TCP-SER-B2-D02:BPUN (same bytes; 25 image(s)) | 77B (N,R,RWACD) x11, 2377B (R,RWA,RWACD) x9, 2077B (R,R,RWACD) x4, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| TCP-IP/TCP-SER-B3-D02.BPUN | no .xat | ND archive `HDD/c3-k-bd-files.img`, TCP-IP/TCP-SER-B3-D02:BPUN (same bytes; 13 image(s)) | 77B (N,R,RWACD) x11, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/TCPIP-MONITOR.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, TCP-IP/TCPIP-MONITOR:PROG (same bytes; 9 image(s)) | 3777B (R,RWACD,RWACD) x7, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/TCPP-D02.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, TCP-IP/TCPP-D02:PROG (same bytes; 9 image(s)) | 77B (N,R,RWACD) x7, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/TELNET-CLIEN-D01.PROG | no .xat | ND archive `HDD/c3_2024_1.img`, TCP-IP/TELNET-CLIEN-D01:PROG (same bytes; 9 image(s)) | 3777B (R,RWACD,RWACD) x7, 2377B (R,RWA,RWACD) x2 - DIFFERENT words on different images | - |
| TCP-IP/TELNET-SERV-B05.PROG | no .xat | ND archive `HDD/tingo_raw_debug.img`, TCP-IP/TELNET-SERV-B05:PROG (same bytes; 2 image(s)) | 2077B (R,R,RWACD) x2 | - |
| USER-ENVIRONMENT/FILE-MAN-PRI-B00.PROG | no .xat | ND archive `HDD/c3-k-bd-files.img`, USER-ENVIRONMENT/FILE-MAN-PRI-B00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| USER-ENVIRONMENT/UE-FUNC-NO-B01.PROG | no .xat | ND archive `HDD/c3-k-bd-files.img`, USER-ENVIRONMENT/UE-FUNC-NO-B01:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| USER-ENVIRONMENT/UE-LOGIN-NO-B00.PROG | no .xat | ND archive `HDD/c3-k-bd-files.img`, USER-ENVIRONMENT/UE-LOGIN-NO-B00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| USER-ENVIRONMENT/UE-MCONV-NO-B00.PROG | no .xat | ND archive `HDD/c3-k-bd-files.img`, USER-ENVIRONMENT/UE-MCONV-NO-B00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| USER-ENVIRONMENT/UE-MEMAIN-NO-B01.PROG | .xat, no word | ND archive `HDD/c3-k-bd-files.img`, USER-ENVIRONMENT/UE-MEMAIN-NO-B01:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| USER-ENVIRONMENT/UE-MEUTIL-NO-B01.PROG | .xat, no word | ND archive `HDD/c3-k-bd-files.img`, USER-ENVIRONMENT/UE-MEUTIL-NO-B01:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| USER-ENVIRONMENT/UE-PMAN-NO-B00.PROG | no .xat | ND archive `HDD/c3-k-bd-files.img`, USER-ENVIRONMENT/UE-PMAN-NO-B00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| USER-ENVIRONMENT/UE-RUN-NO-B02.PROG | no .xat | ND archive `HDD/c3-k-bd-files.img`, USER-ENVIRONMENT/UE-RUN-NO-B02:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| USER-ENVIRONMENT/UE-ST-LAMU-C01.PROG | no .xat | software archive image 0599be63, FLOPPY-USER/UE-ST-LAMU-C01:PROG (same bytes; 13 image(s)) | 2077B (R,R,RWACD) x6, 2041B (R,R,R) x4, 3377B (R,RWAD,RWACD) x3 - DIFFERENT words on different images | - |
| UTILITY/BACKUP-H06.PROG | no .xat | ND archive `HDD/tingo_raw_debug.img`, UTILITY/BACKUP-H06:PROG (same bytes; 1 image(s)) | 2077B (R,R,RWACD) x1 | - |
| UTILITY/BACKUP-SERV-I05.PROG | no .xat | software archive image 39598299, FLOPPY-USER/BACKUP-SERV-I05:PROG (same bytes; 3 image(s)) | 3777B (R,RWACD,RWACD) x2, 2077B (R,R,RWACD) x1 - DIFFERENT words on different images | - |
| UTILITY/BACKUP-SYS-I05.PROG | no .xat | software archive image 39598299, FLOPPY-USER/BACKUP-SYS-I05:PROG (same bytes; 3 image(s)) | 3777B (R,RWACD,RWACD) x2, 2077B (R,R,RWACD) x1 - DIFFERENT words on different images | - |
| UTILITY/ENCOS-MON-II-B01.PROG | no .xat | software archive image 2cdf56ca, FLOPPY-USER/ENCOS-MON-II-B01:PROG (same bytes; 14 image(s)) | 2377B (R,RWA,RWACD) x8, 2077B (R,R,RWACD) x5, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| UTILITY/ENCOS-SER-B0-B01.BPUN | no .xat | software archive image 2cdf56ca, FLOPPY-USER/ENCOS-SER-B0-B01:BPUN (same bytes; 14 image(s)) | 2377B (R,RWA,RWACD) x8, 2077B (R,R,RWACD) x5, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| UTILITY/ENCOS-SER-B1-B01.BPUN | no .xat | software archive image 2cdf56ca, FLOPPY-USER/ENCOS-SER-B1-B01:BPUN (same bytes; 14 image(s)) | 2377B (R,RWA,RWACD) x8, 2077B (R,R,RWACD) x5, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| UTILITY/ENCOS-SER-B2-B01.BPUN | no .xat | software archive image 2cdf56ca, FLOPPY-USER/ENCOS-SER-B2-B01:BPUN (same bytes; 25 image(s)) | 77B (N,R,RWACD) x11, 2377B (R,RWA,RWACD) x9, 2077B (R,R,RWACD) x4, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| UTILITY/ENCOS-SER-B3-B01.BPUN | no .xat | software archive image 2cdf56ca, FLOPPY-USER/ENCOS-SER-B3-B01:BPUN (same bytes; 14 image(s)) | 2377B (R,RWA,RWACD) x8, 2077B (R,R,RWACD) x5, 3777B (R,RWACD,RWACD) x1 - DIFFERENT words on different images | - |
| UTILITY/ENCOSE0-DUMP.BPUN | no .xat | ND archive `HDD/ECC75-TEST.IMG`, UTILITY/ENCOSE0-DUMP:BPUN (same bytes; 1 image(s)) | 2367B (R,RWA,RWAD) x1 | - |
| UTILITY/ERFAR-S.PROG | no .xat | ND archive `HDD/MacDisk.img`, UTILITY/ERFAR-S:PROG (same bytes; 9 image(s)) | 2377B (R,RWA,RWACD) x9 | - |
| UTILITY/KBS-PAD-GATE-A00.PROG | no .xat | ND archive `HDD/MacDisk.img`, UTILITY/KBS-PAD-GATE-A00:PROG (same bytes; 9 image(s)) | 2377B (R,RWA,RWACD) x9 | - |
| UTILITY/OEB-FIRE1-A00.PROG | .xat, no word | ND archive `Frode2/Studio-54/adventure/nd100x/SMD0.IMG`, UTILITY/OEB-FIRE1-A00:PROG (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x4 | - |
| UTILITY/OEB-FIRE2-EN-A00.PROG | .xat, no word | ND archive `Frode2/Studio-54/adventure/nd100x/SMD0.IMG`, UTILITY/OEB-FIRE2-EN-A00:PROG (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x4 | - |
| UTILITY/OWS-MAIN-B00.PROG | no .xat | ND archive `Frode2/Studio-54/adventure/nd100x/SMD0.IMG`, UTILITY/OWS-MAIN-B00:PROG (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x4 | - |
| UTILITY/OWS-UTIL-B00.PROG | no .xat | ND archive `Frode2/Studio-54/adventure/nd100x/SMD0.IMG`, UTILITY/OWS-UTIL-B00:PROG (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x4 | - |
| UTILITY/PC-FT-B00.PROG | no .xat | ND archive `Frode2/Studio-54/adventure/nd100x/SMD0.IMG`, UTILITY/PC-FT-B00:PROG (same bytes; 4 image(s)) | 2077B (R,R,RWACD) x4 | - |
| UTILITY/REMOTE2-B02.PROG | no .xat | ND archive `HDD/MacDisk.img`, UTILITY/REMOTE2-B02:PROG (same bytes; 8 image(s)) | 2377B (R,RWA,RWACD) x8 | - |
| UTILITY/SNA-3270-SW-C032.PROG | no .xat | ND archive `HDD/MacDisk.img`, UTILITY/SNA-3270-SW-C032:PROG (same bytes; 8 image(s)) | 2377B (R,RWA,RWACD) x8 | - |
| UTILITY/TO-B06.PROG | no .xat | ND archive `HDD/MacDisk.img`, UTILITY/TO-B06:PROG (same bytes; 9 image(s)) | 2377B (R,RWA,RWACD) x9 | - |
| UTILITY/XBU0001R.PROG | no .xat | ND archive `HDD/MacDisk.img`, UTILITY/XBU0001R:PROG (same bytes; 9 image(s)) | 2377B (R,RWA,RWACD) x9 | - |
| UTILITY/XCL001FD.PROG | no .xat | ND archive `Frode2/Studio-54/adventure/nd100x/SMD0.IMG`, UTILITY/XCL001FD:PROG (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x4 | - |
| UTILITY/XDA0002.BPUN | no .xat | ND archive `HDD/MacDisk.img`, UTILITY/XDA0002:BPUN (same bytes; 9 image(s)) | 2377B (R,RWA,RWACD) x9 | - |
| UTILITY/XIN0001U-A00.PROG | no .xat | ND archive `Frode2/Studio-54/adventure/nd100x/SMD0.IMG`, UTILITY/XIN0001U-A00:PROG (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x4 | - |
| UTILITY/XMSG-FIDO-L03.PROG | no .xat | software archive image 75382260, FLOPPY-USER/XMSG-FIDO-L03:PROG (same bytes; 18 image(s)) | 2077B (R,R,RWACD) x15, 2377B (R,RWA,RWACD) x3 - DIFFERENT words on different images | - |
| UTILITY/XMSG-HDLC-TEST-L.PROG | no .xat | software archive image 75382260, FLOPPY-USER/XMSG-HDLC-TEST-L:PROG (same bytes; 25 image(s)) | 2077B (R,R,RWACD) x12, 2377B (R,RWA,RWACD) x12, 16377B (RWA,RWA,RWACD) x1 - DIFFERENT words on different images | - |
| UTILITY/XMSG-IN-L03.PROG | no .xat | software archive image 75382260, FLOPPY-USER/XMSG-IN-L03:PROG (same bytes; 17 image(s)) | 2077B (R,R,RWACD) x14, 2377B (R,RWA,RWACD) x3 - DIFFERENT words on different images | - |
| UTILITY/XMSG-KERNEL-L03.BPUN | no .xat | nd100x repository `images/BIGDISK0-K-100.IMG.bz2`, UTILITY/XMSG-KERNEL-L03:BPUN (same bytes; 1 image(s)) | 3377B (R,RWAD,RWACD) x1 | - |
| UTILITY/XMSG-XROUT-L03.BPUN | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, UTILITY/XMSG-XROUT-L03:BPUN (same bytes; 22 image(s)) | 3377B (R,RWAD,RWACD) x22 | - |
| UTILITY/ZSB0001.PROG | no .xat | ND archive `HDD/MacDisk.img`, UTILITY/ZSB0001:PROG (same bytes; 9 image(s)) | 2377B (R,RWA,RWACD) x9 | - |
| UTILITY/ZST0001B.PROG | no .xat | ND archive `HDD/MacDisk.img`, UTILITY/ZST0001B:PROG (same bytes; 9 image(s)) | 3777B (R,RWACD,RWACD) x9 | - |
| UTILITY/ZX-ALL.PROG | no .xat | ND archive `Frode2/Studio-54/adventure/nd100x/SMD0.IMG`, UTILITY/ZX-ALL:PROG (same bytes; 4 image(s)) | 2377B (R,RWA,RWACD) x4 | - |
| X25-NETWORK/X25-CLEAR-C00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, X25-NETWORK/X25-CLEAR-C00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| X25-NETWORK/X25-COMMAND-C00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, X25-NETWORK/X25-COMMAND-C00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| X25-NETWORK/X25-DIAG-C00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, X25-NETWORK/X25-DIAG-C00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| X25-NETWORK/X25-LTEST-C00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, X25-NETWORK/X25-LTEST-C00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| X25-NETWORK/X25-PRINTLOG-C00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, X25-NETWORK/X25-PRINTLOG-C00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| X25-NETWORK/X25-PTEST-C00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, X25-NETWORK/X25-PTEST-C00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| X25-NETWORK/X25P-DEMO-I-C00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, X25-NETWORK/X25P-DEMO-I-C00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |
| X25-NETWORK/X25P-DEMO-L-C00.PROG | no .xat | ND archive `110.2/HD00_imaged - Copy.img`, X25-NETWORK/X25P-DEMO-L-C00:PROG (same bytes; 3 image(s)) | 2377B (R,RWA,RWACD) x3 | - |

## Lane-2 boots whose put file had a non-default word

`tools/image/lane2-commands.sh` puts each file with plain `ndtool --put`, so the file gets its user's default word on
the pack, not the word in its `.xat` (ndtool's put takes only the dates from a `.xat`; ndfs-c `tools/ndtool/image_file.c`
and its README). Three boots were found whose source `.xat` word is not 2377B. Each was read in its transcript
(WSL `~/mlow-keep/b<N>-transcript.txt`) for who ran the program and for any line with "access":

| Boot, row | File put | Source word | Default on the pack | Who ran it | Could the result depend on the word? |
|---|---|---|---|---|---|
| 117 (queue19) | SYSTEM/COS-BAS-IN-E04:PROG | 1777B (N,RWACD,RWACD) | 2377B (R,RWA,RWACD) | SYSTEM, the owner | No. The owner gets only the own tier, RWACD in both words. No "access" error line (the only "ACCESS" lines are the product's own menu text: REMOTE FILE ACCESS, COSMOS FILE-ACCESS) |
| 197 (DOCLO1) | SYSTEM/UE-MEMAIN-C03:PROG | 2077B (R,R,RWACD) | 2377B | SYSTEM, the owner | No. Own tier RWACD in both; no line with "access" |
| 333 (MLC68N) | NOTIS/BG-RAST-C04:PROG | 77777B (all) | 2377B | NOTIS, the owner | No. Own tier RWACD in both; no line with "access" |

None of the three source files has holes in its `.xat`, so the holes the put fills do not apply to them either. No
rerun is needed for these three. A file opened by a user other than its owner would be different; that was not the case
in any of them.
