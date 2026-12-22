# The 118 physical-memory stores at displacement 6 (round 36, point A)

Measurements only. No tool was changed; segment-walk.py is unchanged. This page follows round 35 of
README.md (step 3: "the only stores to SGSTA are 5FIX set/clear and SGAND/SGOR - not proved").

Sources used, and nothing else:
- the L07 carved images and their disassemblies in NDInsight, `tools/sintran-segment-carver/versions/L-VSX-500/re/segments-ref/<seg>/<seg>.asm`
  (resident code: `SINTRAN-DATA_commoncode`);
- the L07 symbol lists, NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/L07/*.SYMB.TXT`;
- the NPL sources, NDInsight `SINTRAN/NPL-SOURCE/NPL` and `SINTRAN/NPL-SOURCE-2/NPL`.

Words and addresses are octal. "T:=(CELL)" means T is loaded with LDT I through a literal that holds the
address of CELL, so T gets the run-time contents of CELL.

## 1. How the 118 were found and how many are different

- The instruction word is 1433xx with the displacement in bits 3-5 (the disassembler shows 143360 as
  `LDATX 6`, and 016-S3SRPIT 070425 = 143364 is the `STATX 6` round 35 named). Stores with displacement 6:
  143364 STATX 6, 143365 STZTX 6, 143366 STDTX 6. (143356 `STDTX 5` was also searched: no word in any image.)
- Search of every `.asm`: **118 sites in 22 segment images + the resident image = 23 images**, the count of
  round 35. (resident/SINTRAN-DATA_commoncode.dis holds the same 4 resident sites again and was not counted twice.)
- Pairs: for every site in 025, 026, 013, 062, 061, 066, 071, 076, 121 the 41 words before and 3 after are
  equal to the same address in 016, 017, 003, 030, 060, 065, 070, 074, 120. 077-S3XROU 010570 equals
  075-S3SXROU 130570 (load base 0 vs 120000; same words). Only two windows differ, 074 vs 076 at 135106 and
  135322, in words before a jump (135070-135100), not in the store's own lines. So there are **66 different
  sites**; each row below counts both copies.

## 2. Segment record and where the segment table is

- Record: 5SEGS (5SEGSIZE) = 10 words; SEGLI 0, LOGAD 2, SEGLE 3, MADR 4, FLAG 5, **SGSTA 6**, BPAGL 7
  (SYMBOL-1-LIST). The NPL form is `A*5SEGSIZE+SEGSTART=:X; T:=SEGTBANK` (for example RP-P2-SEGADM 066723-066727).
- SEGTBANK and SEGSTART are resident cells: SEGTB=004320, SEGST=004321 (SYMBOL-1-LIST; GLOBP is also 004320).
  So a record address is not a constant in the words: it is `n*10 + (004321)` in bank `(004320)`.
- **Where they come from** (this answers the round-35 GUESS "the running segment table holds the pack's
  SGSTA"): PH-P2-OPPSTART 047061-047115. At start the table gets physical pages from GETAREA, then
  `A=:SEGTBANK:=D=:SEGSTART+5SEGSIZE=:XSGRT` and "READ IN THE SEGMENT TABLE FROM IMAGE"
  (`"MISGT"+CBLST ... CALL FAR CRDISC`). So the running table is read from the image's table. That it is
  the same table ndtool reads on the pack (SGSTA 062001 for 006) was not checked.
- So the bank of the segment table is decided at start. No word fixes it. A store with T from a different
  cell (5MBBANK, CNBAN, 0, ...) is a store to the segment table only if that cell holds the same bank at run
  time. That was not shown either way for any site.
- Segment 6's SGSTA is at word `6*10 + 6 = 66` past (SEGSTART), in bank (SEGTBANK).

## 3. The sites by routine

T column: where the bank comes from. X column: where the address comes from. "Seg table?" says whether the
words show a segment-table record.

### 3a. T := (SEGTBANK): segment-table stores (14 sites, 7 different)

| site (copies) | what is stored | X, and which segment | NPL source |
|---|---|---|---|
| 003 105744 (+013) | `LDATX 6; BSET ONE 170 DA; STATX 6`: sets **5WPM** in SGSTA | 105734 `SAA 22`, `MPY` 106014 (=10), `ADD I` (004321): **segment 22 octal**, a constant | none found (S3CP; no S3CP source in NPL-SOURCE) |
| 003 105767 (+013) | `BSET ZRO 170 DA`: clears **5WPM** | 105760 `SAA 22`, the same sum: **segment 22 octal** | none found |
| 016 067246 (+025) | `BSET ONE 10 DA` (5FIX=1): sets 5FIX | X:=B=SGADR from `CALL GET1; D0; CALL 0LEGSEG` (caller's segment number; LEGSEG 066715 refuses >SGMAX and 1, ERRNL if SGSTA=0 or 5INHB). **Any segment 2..SGMAX, so 6 too** | RP-P2-SEGADM 067242 `A BONE 5FIX; *STASG SGSTA`, MOFIX (MON FIX). Same address and words |
| 016 067406 (+025) | `BSET ZRO 10 DA`: clears 5FIX | `CALL GET1; IF D0=0 OR A>>SGMAX GO ERRIL`, `A*5SEGSIZE+SEGSTART`. **Any segment 1..SGMAX** | RP-P2-SEGADM 067402, MUNFIX |
| 016 070425 (+025) | sets or clears **5WPM** (K), then the same bit in PROTE of every page in memory (070443-070454) | T on entry = segment table entry. Caller: RP-P2-MONCALLS 104613-104634 DWPROTECT / DWPERMIT: `CALL SYSRT; ZAREG; CALL SEGOK`. SYSRT 104606: refuses unless PASSTYPE><0 (user SYSTEM or RT). SEGOK 104555: segment 2..SGMAX, not 5INHB, SGSTA><0. **Any segment 2..SGMAX, so 6 too** | RP-P2-SEGADM 070422 SGAND/SGOR, "SUBROUTINES TO THE SEGMENT-WRITE-PERMIT AND SEGMENT-WRITE-PROTECT COMMANDS". Same address and words (round 35 step 4) |
| 016 077334 (+025) | FLAG gets 5FIXC and 5OK (bits 5, 0), SGSTA gets 5FIX (bit 1), copied to D for the pages' protect | X = frame word B.27 | RP-P2-MONCALLS 077204-077213 (FIXC, FIXFLAG 0 or 4). **Content only**: the same 11 words, 0121 later in 016 than the listing. SGADR is set at 076234 from the caller's number after `IF D0 BZERO 17<<2 OR A>>SGMAX GO ERRIL`, and at 100223 (4F500) the same way. **Any segment 2..SGMAX** |
| 030 071557 (+062) | builds a record: SEGLE (B.-77), LOGAD 200, FLAG bits 3 and 0, **SGSTA = 142000 + 5FIX = 142002** (5WPM set) | X = frame word B.-2. Not traced. A store to B.-2 is at 147124: `(X.3-1)*2 + (147261: 000422) + 1`, times 10, plus (SEGSTART). That this is the same frame as at 071557 was not shown, and the range of the number was not read | none found. 030-S3SM5 is labelled in its own routine map as ND-500 code; these words decode as coherent ND-100 code with the SEGTBANK/SEGSTART literals. Which is right for this area was not settled |

### 3b. T := (5MBBANK) (004654): ND-500 message buffer bank (42 sites, 21 different)

| site (copies) | X | seg table? | NPL source |
|---|---|---|---|
| 016 127631, 130164, 131600, 131622, 131655 (+025) | frame B.-13, (SWMSG) 110054 + offsets, sums of D | no: bank 5MBBANK, X from SWMSG/X500DF | 131607-131654 match RP-P2-N500 844-856 by address (`T:=5MBBANK; X:=X500DF; ... STDTX`); the others not found |
| 017 047346, 134062, 134346, 134705, 136037, 136623, 137051, 137363, 141063, 141677, 142533, 143410, 145272, 147560 (+026) | (SWMSG) 110054 plus offsets, frame words, `AAX` runs | no, same reason | 134057 `X:=SWMSG; *AAX RETP5; STDTX` and 137046 (SMCNO) in MP-P2-N500 by address; the others not found |
| 060 030354 (+061) | `AAX` run | no | not found |
| resident 023043, 023345 | `AAX` runs | no | not found |

### 3c. T := 0 (`RADD CLD 0 DT`): bank 0, an RT description's area (19 sites, 10 different)

| site (copies) | X | NPL source |
|---|---|---|
| 016 066352 (+025) | X.25 + 10 (RTDLGADDR + BITMAP) | RP-P2-SEGADM 066341-066354 CLRBMAP, "CLEAR THE REENTRANT BITMAP" (`T:=0; STZTX 00 .. 70`). Same address |
| 016 073204 (+025) | X.25 + 10 | RP-P2-1 073155-073210 BMOR (`X:=X.RTDLGADDR+5BITMAP; T:=0 ... STATX 60`). Same address |
| 016 071251 (+025) | frame B.35 (CREBMAP) | RP-P2-SEGADM 071243-071246 "SET WHOLE BITMAP TO 1" (`X:=CREBMAP; T:=0; STDTX .. 60`) |
| 016 105446, 105600 (+025); 017 033443 (+026); resident 014056 | (RTREF) 004007 -> X.25 + 10, or X.25 | not found by address |
| 003 041523 (+013); 017 033020 (+026); 074 132613 (+076) | X.25 (+10), X from a frame or D | not found |

All 19 write the reentrant bitmap of an RT program (field 25, RTDLGADDR, plus BITMAP=10). None is a
segment-table record in the words. Bank 0 is the same as SEGTBANK only if the table was given pages in
bank 0 at start (section 2): not shown either way.

### 3d. T from another named bank cell (7 sites, 4 different)

| site (copies) | T | X |
|---|---|---|
| 030 101650, 101722 (+062) | (CNBAN) 011172 | frame B.-200; 101713-101723 clears 8 words |
| 070 060567 (+071) | (MBPRV) 006630 | `(B.-174 - 1) * (060633) + (APRVT 006631)`: a table based at APRVT |
| resident 006216 | (LOGDB) 006620 | X read from that bank at +6, then indirect through X+73 |

None is a segment-table record in the words. Same bank caveat as 3c.

### 3e. T from a frame word, a register or a carved cell (30 sites, 15 different)

| site (copies) | T | X | note |
|---|---|---|---|
| 004 041403, 041434, 041536, 041561 | frame B.-11 | frame B.-200 | RT loader; writes fields 2-6 of a record; label 7RSTA/RSEGT (RTLO-SYMBOLS) at 041514 |
| 017 100336 (+026) | frame B.37 | frame B.40 | |
| 017 105553 (+026) | frame B.41 | `AAX 3` run | |
| 065 053606 (+066) | frame B.12 | frame B.25 | copies 4 words from (053763):(053764) |
| 065 054047 (+066) | cell 053763 (carved 000000) | swapped with L, `AAX 2` steps | |
| 065 054711 (+066) | X.12 | frame/L | |
| 074 135106 (+076) | not set in the window: 135104 is after a JMP and after words that read as a jump table | frame B.105 | reached only from elsewhere; not traced |
| 074 135322 (+076) | `RADD CLD SX DT` (T:=X) at 135274 | frame B.105 | |
| 074 140447 (+076), 075 130570 (+077) | frame B.32 | X read by LDXTX | |
| 030 053412, 053447 (+062) | `AAT 1` on an older T / not set in the window | `AAX` runs | |
| 120 145172 (+121) | `SAT 7` at 145162: bank 7, a constant | frame B.-172 | the words before (145166-145171: BSTA, STZ 37, SAD 0, USER7) do not read as code; 145172 is a JPL I target. Whether it is code was not shown |
| 003 107415 (+013) | cell 107340 (carved 000002) | cell 107326 (carved 124736), `AAX 7` per loop | 7-word steps, not the 10-word segment record |

### 3f. T not set in the 40 words before (6 sites, 3 different)

| site (copies) | X | note |
|---|---|---|
| 017 134304 (+026) | (5MMES) 111101 + 12 - 12 | the other stores in the same run are to (SWMSG): GUESS, NOT VALIDATED, that T is 5MBBANK |
| 017 137411, 143306 (+026) | `AAX -127, 132, -143` | at 143300-143306 SYMBOL-1-LIST puts the names LDATX, LDXTX, LDDTX, LDBTX, STATX, STZTX, STDTX on seven words in a row; whether 143306 runs as code was not shown |

## 4. Can any of them write segment 6's record or its pages?

**Yes. Four routines can write segment 6's SGSTA, from the words and the source. One of them sets its write
permit.**

1. **SEGMENT-WRITE-PERMIT (DWPERMIT -> SGOR, 016/025 070425).** Sets 5WPM in SGSTA of the segment the caller
   names, and 5WPM in the protect word of every page of it in memory. Conditions in the source: user SYSTEM or
   RT (SYSRT), segment 2..SGMAX, not 5INHB, SGSTA><0. 006 passes all of these when SYSTEM or an RT program asks.
   This is the condition round 35 already named. It is now read in the words and the source, not only by name.
2. **MON FIX (MOFIX, 067246)** and **FIXC (077334)** set 5FIX; **UNFIX (MUNFIX, 067406)** clears it. Any
   segment 2..SGMAX (UNFIX 1..SGMAX). They do not touch 5WPM. FIXC copies SGSTA (5WPM unchanged) into the pages'
   protect. Who may call FIX/UNFIX/FIXC was not read beyond the lines quoted.
3. **030/062 071557** writes a whole record with SGSTA 142002 (5WPM set). Its segment number was not traced
   (section 3a). It stays open.

The 003/013 pair sets and clears 5WPM, but on segment **22 octal** only, a constant. It cannot touch 6.

The other 104 sites (3b-3f) do not show a segment-table record: their T comes from other cells, frame words or
constants, and their X from other tables. **That does not prove they miss it.** The segment table's bank is set
at start (section 2), so a store in bank 0, 5MBBANK, CNBAN, etc. lands in the table if that bank is the same.
For 6 different sites T was not traced at all (074 135106, 030 053412 and 053447 in 3e; the three in 3f).

Also, **displacement 6 is not the only way in.** Any physical store whose bank is SEGTBANK and whose address
is (SEGSTART)+66 writes segment 6's SGSTA, whatever its displacement. A store at displacement 6 can also miss
SGSTA if X is not a record start. This search covers only the 118.

## 5. The other ways from round 35, and what the source shows

| way | what the source shows | condition it would need |
|---|---|---|
| SEGMENT-WRITE-PERMIT | section 4.1 | "no SYSTEM user or RT program ran SEGMENT-WRITE-PERMIT on segment 6" |
| Stores with paging off (POF) | CLRBMAP and BMOR write with T=0 (bank 0, physical). 5P-P2-MON60 030340, 036011 and MP-P2-2 070606 write PIT entries `X:="WNDBF+WNDBF+174000"; T:=0; A:=142000; STDTX` | the address of each such store, against where segment 6's pages and the segment table are. Not done |
| Page-table entries with write permit | 142000 (WPM, RPM, ring 2) is written as a protect word at 5P-P2-MON60 030340, 034026, 036011; MP-P2-2 070606, 071601, 071617, 071635; CC-P2-N500 023251, 023716; MP-P2-N500 141152. The physical page is a buffer window (WNDBF) or a computed page | "none of these names a physical page that holds a page of segment 6". Each page source not read |
| Pages read from disc | the running segment table is read from the image (PH-P2-OPPSTART 047110-047115), pages from disc (IP-P2-SEGADM 041120-041154, round 35) | "the carve equals the pack", as round 35 |
| DMA, the ND-500, other devices | no source read this round | not named; stays open |
| 5WPM set on the record directly | 030/062 071557 (section 4.3) | its segment number; not traced |

**Point A for 006 stays open, as in round 35.** The condition would have to be at least: SEGMENT-WRITE-PERMIT
not run on segment 6, 071557 never builds segment 6's record, no POF store or write-permit page entry names
its pages or its record, and no DMA into them. segment-walk.py is unchanged.
