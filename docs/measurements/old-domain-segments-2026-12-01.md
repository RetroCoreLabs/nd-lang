# Old-format domains with more than one segment, 2026-12-01

Who and where: the nd-lang session. Lane 1 only (nd500x `--monitor`, a private SINTRAN root with copies of the
HD00_imaged.img users DOMAIN-USER, SIB2-500, DIALOG-SYS, N500-KJEMI and N5000-SUPER-TEST, taken off
with `ndtool -x`; the image was only read). Lane 2 has none of these programs. No real ND hardware.

## Why

nd500x refused 14 programs of HD00_imaged.img with `uses more than one segment`: the old-format
loader read one segment entry and took the segment number from the use bitmap, which works only
when one bit is set.

## What the DESCRIPTION-FILE:DESC holds (read from the three users' DESC files)

Read by dumping every domain entry and its segment entries; offsets are bytes into the 192-byte
segment entry (NDInsight `SINTRAN/File-Formats/DESCRIPTION-FILE-FORMAT.md` section 4).

- **Byte 86, one word: the entry's own segment number**, program segment in bits 15-11, data
  segment in bits 10-6. In every entry of the three files the two are the same, and the set the
  entries give is exactly the domain's use bitmaps: LINKAGE-LOAD-H02 22 (bitmap 00400000H),
  FORTRAN-LIB-K02 30, WP-DUMMY-ENCRYPT 3, WP-PRINT-N08 2, SIB-MAIN-DOM-F04 2, 10 and 25 (02000404H),
  UNIQUE-II-S-C 1, 2, 3, 24 and 25 (0300000EH). The format page lists INDPLOG/INDDLOG at byte 130;
  that word is 0 in every entry here.
- **The domain's own SEGLINK chain is its list of segments.** For UNIQUE-II-S-C (DIALOG-SYS) the
  chain holds copies of other users' entries (`(PACK-ONE:DOMAIN-USER)WP-500-N08`,
  `(PACK-ONE:SIB2-500)SIBAS-LIBRARY-F`, ...) next to its own.
- **The list at byte 132 (ADDSGELEM, 12 bytes an element): segments of other domains.** Bytes 0-3
  the file position of that segment's entry, bytes 6-7 its program segment number here (bits 15-11;
  bits 10-6 are 0). WP-500-N08 (own segment 1, bitmaps 0AH) names WP-DUMMY-ENCRYPT's entry as 3;
  WP-PRINT-N08 (own 2, bitmaps 06H) names WP-500-N08's entry as 1; XTRA-SIBAS-500-C and
  UNIQUE-DOC-S5-C name SIBAS-LIBRARY-F as 24 and SIBAS-MESSAGE-F as 25. The list ends at a zero
  position. COMSEGNO (byte 62) is 0 in all of them. Bytes 4-5 (0186H, 0102H, 0070H, ...) are not
  understood.
- **The word at byte 58:** bit 4B is set on the DESC user's own entries (WP-500-N08 154005B in
  DOMAIN-USER) and clear on the copies another DESC holds (154001B in DIALOG-SYS). A copy keeps its
  element list, whose positions are in the other user's DESC (SIBAS-LIBRARY-F's copy points at
  43000B, which is no entry in DIALOG-SYS's DESC), so elements are followed for own entries only.
  Bit 1B is set where the entry has elements (inference from the files, not used). Bit 20B is set on
  the 11 `...-COM`, `...-COMMON` and `...-FIX` entries of SIB2-500: PSIZE 0, no :PSEG file, and data
  files that do not follow DLB+DSIZE+1 (SIB-MAIN-COM-F04:DSEG is 0 bytes for DSIZE 22AF4H;
  SIB2A-COMMON:DSEG is DSIZE+1 bytes with DLB 4). How SINTRAN loads those is not known.

## What was built (nd500x 5f78390)

The loader walks the domain's chain and the elements of its own entries, loads every segment the
use bitmaps name (each from its own entry's :PSEG/:DSEG, the size checked as before), and refuses by
name: a set of segments that is not the bitmaps, an entry with different program and data numbers,
a segment named twice, an element whose number differs from the other entry's own, and an entry
with flag 20B. The segment attribute words are the ones CONVERT-DOMAIN A03 wrote for the single
segment of the converted samples; that another domain's segment gets the same is inference.
RetroCore's ND-500 has no old-format (DESC) loader, so there was nothing to carry over. Test:
nd500x `old_domain` (a made-up DESC with an element, a copied entry, a 20B entry and a bad bitmap).
ctest 65 of 65.

## Where each program stops now (lane 1, started alone, 20 s)

| Program (user) | Before | Now |
|---|---|---|
| WP-500-N08 (DOMAIN-USER) | refused | runs; prints `You must log in via USER-ENVIRONMENT` and ends (its own check) |
| WP-PRINT-N08 (DOMAIN-USER) | refused | 513B XMSG (on hold) |
| UNIQUE-II-S-C, UNIQUE-DOC-S5-C, XTRA-SIBAS-500-C (DIALOG-SYS) | refused | 513B XMSG (on hold) |
| SERV2A-500-DOM to SERV2L-500-DOM (SIB2-500) | refused | SERV2A: MON 432B, not in ndmonlib's table (SERV2B to SERV2L have the same bitmaps, sizes and start address; that they stop at the same place is inference, only SERV2A was run) |
| SIB2A-500-DOM to SIB2L-500-DOM, SIB-MAIN-DOM-F04, SIB2-DRL-F02, SIB2-DBM-F04 (SIB2-500) | refused | refused by name: a `...-COMMON`/`-COM`/`-FIX` segment (flag 20B), not understood |
| SIBLIB-500-F, SIBAS-MESSAGE-F (SIB2-500) | trap | start address 0: libraries or data, not programs; protection trap at 0 as before |
| FORTRAN-500-K02, LINKAGE-LOAD-H02, NOTIS-ID-B06N (one segment) | as before | as before (FORTRAN banner, `Nll:`, 513B) |
