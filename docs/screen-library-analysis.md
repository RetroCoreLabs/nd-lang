# Screen library from ND's terminal tables: analysis

The owner's request (2026-12-05): a screen library written in PLANC. It reads ND's own terminal
table file `DDBTABLES-n:VTM` the way the real VTM does. One chat client source then builds for
.snx, ND-100 and ND-500 with our planc, and keeps the VTM and PLANC-SCREEN routine names and
parameters that the chat calls. Only TDV 2200 and VT100 matter. The C# chat client does not use it.

This file holds what has been measured so far, and what is still to be found before any code.

## The versions of the table file (C, D, E, G) and who picks one

### What ND's documents say

- **The letter is the VTM version; the digits are the file's revision code.** ND-211464 (VTM
  program description, 88.09.08), section 2: "Version A of VTM uses the file called DDBnnn-A:VTM"
  (one file per terminal type, DDB999-A holding the standard types); "Version B onwards uses one
  composite file. In version B, this file is called DDBARRAYS-B:VTM, and in version C onwards it is
  called DDBTABLES-n:VTM. These files contain quite similar data, so if version B is to be used, one
  will be able to rename the file". ND-895067 (product information): the file is copied to SYSTEM
  "if the revision code is higher than the files that already exist on user SYSTEM. There can only
  be one file of the same version of these files on user SYSTEM; you cannot have both
  DDBTABLES-G03:VTM and DDBTABLES-G06:VTM." ND-210793 (NOTIS-BG install): "The VTM-file
  accompanying NOTIS-BG/C has version number G03." Product install descriptions list the file as
  `DDBTABLES-E<rev>:VTM` (ND-210530, ND-211419, ND-895092).
- **Why there are so many:** each product shipped the table file of the VTM version it was built
  with, at the revision current then (G03 with NOTIS-BG/C, G06 later, E00, E08, E11, ...). Installing
  a product added its file to SYSTEM; an install program (`UE-RENAME-A01:PROG`, ND-895045 and the
  NOTIS-DS manual 210691C) "deletes old revisions of DDBTABLES-G:VTM ... and renames the :NEW files to
  :VTM". Older versions stay because older programs still open them.
- The ND documents quoted are the OCR transcriptions in NDInsight, under
  `Installation/Installation-Description/` and `Reference-Manuals/Notis/`.

### The files, as measured (2026-12-06)

On the lane-2 SYSTEM user (md5 of each file; each index read with the readers described here):

| file | bytes | same as | holds |
|---|---|---|---|
| `DDBTABLES-C11:VTM` | 28562 | D, D11, byte for byte | 19 terminal types, one record each |
| `DDBTABLES-D:VTM`, `DDBTABLES-D11:VTM` | 28562 | C11 | the same |
| `DDBTABLES-E:VTM`, `DDBTABLES-E11:VTM` | 30610 | each other | the same 19 types, 7 records changed |
| `DDBTABLES-G06:VTM` | 72186 | - | the same 19 types, a new index with up to 5 records per type |

C11 is the same file as D: a new letter did not always mean new contents.

Record by record (each type's record compared byte for byte; for G every record of the type):

| types | D against E | G06 |
|---|---|---|
| 2, 3, 6, 132, 134, 135 | same | 1 record, the same as E |
| 53, 80, 83, 121, 131, 999 | same | 1 record, changed (1034, 1085, 1061, 917, 1011, 392 words) |
| 90, 93, 106, 110, 113 | changed; E longer (90: 946 to 1100 words, 93: 820 to 1044, 106: 870 to 878, 110: 880 to 1083, 113: 918 to 1097) | 2 records |
| 100, 103 | changed (100: 948 to 1023, 103: 868 to 1049) | 4 records |

So D to E changed only the TDV types (90-113); G changed most types and added variants.

### ND's own per-terminal files, and what each version is built from (found 2026-12-06)

The disk image `HDD\BIGDISK0-L.IMG` (user VTM-COMPOUND) holds ND's table builder
`VTM-COMPOUND-E08:PROG` and `-G03:PROG`, the tables `DDBTABLES-C08/D08/E08/G03:VTM`, the link objects
`VTM-ARRAYS-*:NRF` and `VTM-1B/2B-ARRAY-*:BRF`, the type list `VTM-ALL-TYPES:VTM` (text), and one file
per terminal type and variant, `DDBnnn-x:VTM`. Each per-terminal file is ONE record, byte for byte the
same as inside a table (measured for type 103):

| file | bytes | found inside |
|---|---|---|
| `DDB103-O` | 1736 | DDBTABLES-C08 and -D08 (at byte 0x5318) |
| `DDB103-N` | 2098 | DDBTABLES-E08 (0x56A4) |
| `DDB103-7S` | 2138 | DDBTABLES-G03 (0xA9C4) |
| `DDB103-7B` | 3736 | DDBTABLES-G03 (0xB220) |
| `DDB103-8S` | 2014 | DDBTABLES-G03 (0xC0B8) |
| `DDB103-8B` | 3542 | DDBTABLES-G03 (0xC898) |

So C and D are built from the `-O` records ("old"), E from the `-N` records ("new"), and G from four
records per type: the 7-bit and 8-bit variants, each in an `S` and a `B` form - the four slots seen in
the G index. What `S` and `B` stand for is NOT known (GUESS, NOT VALIDATED: small and big, from the
sizes). The builder only adds and removes whole types, writes the link objects and edits the type
names in `DDB999:VTM`; its texts name no field inside a record, so it does NOT document the layout.

**What E changed for type 103 (`DDB103-O` against `DDB103-N`, byte compare 2026-12-06).** The part
offsets in the header (words) are O `1A 1B 97 D7 1E1 1F4`, N `26 27 A3 E3 252 265`; the lines/columns
word is `1950` in both. So N has 12 more words before part 0 (the bytes from 0x0E: both start
`00 00 00 7F 00 00 61 7D 00 FF 00 1F 61 7D EC 67 ...`; N's extra 24 bytes are short groups such as
`FE 03 A0 C5 D5 EB FA FE 01 A0 EA 04 A9 BC ...`, meaning NOT known). Part by part:

| part | O bytes | N bytes | compare |
|---|---|---|---|
| 0 | 2 | 2 | differ |
| 1 | 248 | 248 | only the first 9 bytes differ; the key list (from part 1 + 12) is identical |
| 2 | 128 | 128 | equal |
| 3 | 532 | 734 | differ (N 202 bytes longer) |
| 4 | 38 | 38 | the first 6 words differ (O `018F 018E 01EB 01EC 01FD 01FE`, N `049E 049F 0559 055A 04E9 055B`), the rest equal |
| 5 | 736 | 872 | differ (N 136 bytes longer) |

So the TDV's key decoding is the same in C, D and E; E changed the head bytes, part 3, part 5 and six
words of part 4. What those parts hold is NOT known yet.

### The G format (decoded 2026-12-06 from DDBTABLES-G06)

- **Words 0-3:** `0`, `1`, `0`, `19` (0x13); the entry count is word 3 (C, D, E: words 0-4 zero,
  word 5 = 19). GUESS, NOT VALIDATED: word 1 = 1 marks the new format.
- **Bytes 8-0x3B:** CR LF "This terminal type is unknown" CR LF "Terminal type? " (C, D, E: without
  the first CR LF, from byte 0x0C), then zeros to byte 0x77.
- **From byte 0x78: the index, 64 bytes per entry** (C, D, E: 16 bytes), 19 entries, the last of
  type 999, ending at byte 0x538. An entry is 16 big-endian 32-bit words: word 0 the type, then five
  slots of three words (word offset, word length, 0) at words 1, 4, 7, 10 and 13; an empty slot is
  all zeros. Offsets count 16-bit words from the start of the file, as in C, D and E. The first
  record (type 2) starts at word 0x29C = byte 0x538, right after the index.
- **Each record has the layout of a C/D/E record:** the 7-word header (6 rising part offsets, then
  lines<<8 | columns: 0x1950 = 25 x 80 for the TDV records, 0x1850 = 24 x 80 for type 6). Slot 1 of
  types 2, 3, 6, 132, 134 and 135 is byte for byte the E record.
- **The slots of type 103** (read from the bytes):

  | slot | words | escape sequences | extra |
  |---|---|---|---|
  | 1 | 1069 | 7-bit: `ESC [` (`1B 5B`) | - |
  | 2 | 1868 | 7-bit: `ESC [` | a table of character pairs (`p q!r"s#t$u%...`, twice) |
  | 3 | 1007 | 8-bit: the single byte `9B` (CSI) in place of `ESC [` | - |
  | 4 | 1771 | 8-bit: `9B` | the same pair table |

  Types 90, 93, 106, 110 and 113 have slots 1 and 2 only (7-bit, without and with the pair table).
  What the pair table is for, and how a program picks slot 2, 3 or 4, is NOT known: no program that
  reads G has been read yet (the ND Linker `LINKER-B01:DOM` holds the name `DDBTABLES-G:VTM`).
  NDInsight `Installation/Software/VTM-TERMINAL-TABLES-INSTALL-GUIDE.md` says G06 names types 80 and
  90 "ND-NET" and 100 "2200/9S 25 ND-NET" - not checked here.

### Who chooses the version: the library, with one fallback in the ND-500 library

The program's own VTM library opens the file by a name written into it. SINTRAN gives the terminal
TYPE (VTINIT asks with MON 16B GetTerminalType; 103 on the TDV 2200 test terminal) and finds the
file for the name. A program cannot ask for another version at run time.

- **ND-500 (`COBOL-85-LIB:NRF`, the library the chat links):** the only table name in it is the text
  `DDBTABLES-E     :VTM`. Measured in my sintranx test root (2026-12-06, probe VTPRB, files moved
  away and put back, MON log read):

  | files on SYSTEM | opens (MON 50B) | result |
  |---|---|---|
  | all | `DDBTABLES-E` | E read, VTINIT status 0 |
  | E11 but not E | `DDBTABLES-E` | opened (sintranx found E11 for the name `DDBTABLES-E`), status 0 |
  | no E file | `DDBTABLES-E` (error 56B), then `DDBTABLES-D` | D read, status 0, the same output as with E |
  | no C, D or E (G06 there) | `DDBTABLES-E`, `DDBTABLES-D`, both error 56B | prints `'DDBTABLES-D/E   :VTM' FILE DOES NOT EXIST`, VTINIT status 56B; G is never tried |

  So the E library falls back to D by itself (the D name is made by its code; it is not stored as
  text) and reads a D file with the same reader. The second row depends on how SINTRAN matches a
  short file name, and sintranx is ndmonlib's emulation, not real SINTRAN. ND's rule that only one
  revision of a version may be on SYSTEM, and the K-102 test in the NDInsight install guide above
  (`DDBTABLES-G` matched as a prefix; a second G file gave AMBIGUOUS FILE NAME), point the same way.
  That name matching is the one thing SINTRAN itself does for the version: `DDBTABLES-E` finds
  whichever single E revision is on SYSTEM.
- **ND-100 (`VTMR:BRF`):** the only name is `DDBTABLES-D     :VTM`. Unit 68 calls MON 50 from one
  place (word 347B, the unit's only MON50 reference); on an error the code at 366B-371B returns to
  the caller (read in the disassembly; no second open). So the ND-100 VTM opens D only, with no
  fallback.
- **The D file against the E file (compared and measured 2026-12-08):** both have the same header and
  the same 19 types in their index. The records of types 2, 3, 6, 53, 80, 83, 121, 131, 132, 134, 135
  and 999 are equal byte for byte; those of the TDV types 90, 93, 100, 103, 106, 110 and 113 differ (the
  D records are shorter: type 103 has 1736 bytes in D, 2098 in E). With the E files of the sintranx root
  hidden, probe SCROUT (every output routine) built with the real VTM and built with
  `src/planc/runtime/screen-planc/VTLIB.PLNC` both tried `DDBTABLES-E`, opened `DDBTABLES-D`, and sent the same 50
  writes on type 103 and on type 6. The library opens E then D on the ND-500 and D only on the ND-100
  (`src/planc/runtime/screen-planc/500/VTFILE.DEFS`, `100/VTFILE.DEFS`). What the shorter TDV records in D leave
  out has not been read.
- **SINTRAN's own code:** the carved SINTRAN segments (K, L and M VSX-500, NDInsight
  `tools/sintran-segment-carver/versions/`) hold no table file name, except segment 134 SNA3270 of
  L-VSX-500 (the IBM 3270 terminal part): the text `DDBTABLES-      :VTM FILE DOES NOT EXIST` with a
  blank letter field, next to `(AMBIGUOUS FILE)`. It is one more user of the file, like VTM, not a
  chooser for other programs; which letter it fills in has not been read.

### Still open

1. How a G reader picks slot 2, 3 or 4, and what the pair table of slots 2 and 4 is (read the reader
   in `LINKER-B01:DOM` or another G program).
2. Which letter the SNA3270 segment puts in the blank.
3. SINTRAN's exact rule for a short file name with several revisions present, measured on lane 2
   (real SINTRAN), not only in sintranx.
4. What the extra words of the E records do compared with D (the edit-and-run method below, on
   both files). Measured so far (2026-12-06, types 103 and 90, part by part, part n = from header
   word n to header word n+1): part 2 is the same in D and E; part 0 (1 word), part 1 (124 / 118
   words) and part 4 (19 words) keep their length but differ; part 3 is exactly 101 words longer in
   E for both types (103: 266 -> 367 words, 90: 318 -> 419); part 5 grows (103: 368 -> 436, 90:
   373 -> 425); the space between the header and part 0 grows (103: 19 -> 31 words, 90: 22 -> 23).
   In part 3 of type 103, E is D's 266 words with 101 words added at the end, and in nearly every
   word they share the high byte changed from `01` to `04` with the low byte kept (`0x011A` ->
   `0x041A`, ...); a few changed by other amounts (`0x05BC` -> `0x0CBC`, `0x08BA` -> `0x10BA`). The
   words `0x80FF` and `0x80nn` appear in both. What part 3 encodes is NOT known yet.
   **Keys, measured 2026-12-06 (probe 3, VTPRK: MON71 to turn off the ESC break, VTINIT, then six
   VTINBT calls; keys typed through the sintranx MCP; type 103, file E):**

   | key typed | sent | code (octal) | NDInsight's real-SINTRAN figure for type 53 |
   |---|---|---|---|
   | A, B, C | `A`, `B`, `C` | 101, 102, 103 | - |
   | F1 | `ESC [50_` | 204 (132) | 132 |
   | HJELP | `ESC [46_` | 277 (191) | 191 |
   | ANGRE | `ESC [30_` | 330 (216) | 216 |

   - On the ND-500 the code comes back in the TOP byte of the 32-bit INTEGER (`A` read as
     `10100000000B`): VTINBT stores one byte at the address of argument 3, and the ND-500 is big
     endian. A program on the ND-500 has to take that byte, not the whole word. (The chat's own
     VTINBT routine, `pollKey` in CHAT.PLNC, is declared but never called, so the chat is not hit.)
   - Without MON71 (DisableEscape) the ESC of `ESC [50_` stopped the program as a user break: VTINIT
     does not turn the break off; the program must, as KEYPROB and the chat do.
   - **Where the decoding comes from (edit-and-run with this probe):** the codes 204, 277, 330 sit in
     part 1 (record bytes 0x4E-0x145) and again in part 3. Flipping byte 0xFF (part 1) changed F1 to
     205, flipping 0xF7 changed HJELP to 276; flipping their copies in part 3 (0x36F, 0x2CD) changed
     nothing. So part 1 is the decode table for these keys: for `ESC [ n _` the code is the low byte
     of the word at record byte 0x9A + 2n (n = 30: byte 0xD6 `80 D8`; 46: 0xF6 `80 BF`; 50: 0xFE
     `80 84`; the rule fits all three, proved by edit for 46 and 50). More keys `ESC [ n _`, one per
     run, followed by `A`s (2026-12-06):

     | n | codes returned (octal) | word at 0x9A + 2n |
     |---|---|---|
     | 0, 1, 2 sent as ONE digit (`ESC [0_`) | the raw bytes `33 133 6x 137`: not decoded - but a real TDV never sends that form | `80 9A`, `80 96`, `80 C6` |
     | 00, 01, 02 sent as TWO digits, as the TDV does (RetroTerm `TDV2200KeyRegistry.cs`: MERK `ESC [00_`) | 232, 226, 306 (154, 150, 198) - equal to the table words | `80 9A`, `80 96`, `80 C6` |
     | 87 | ONE code: 236 (158) | `00 27` - does NOT match |

     **All of n = 68-87, measured 2026-12-06** (keys6.py, type 103, every run ended with HJELP and
     the 277 anchor checked; codes octal, decimal in brackets):

     | n | codes |
     |---|---|
     | 68-81 | two codes each: 237 (159), then n - 67 (1 for 68 ... 14 for 81) |
     | 82 | one code: 5 |
     | 83 | one code: 2 |
     | 84 | one code: 255 (173) |
     | 85 | one code: 247 (167) |
     | 86 | one code: 215 (141) |
     | 87 | one code: 236 (158) |

     **The whole key table, n = 00-87, is one list of words at record 103 byte 0x9A + 2n**, and the high
     byte says how a word is used (worked out 2026-12-06 from the record bytes and every measurement
     above; it fits all 88 keys):

     - high byte `80`: ONE code, the low byte. n = 00-67, and n = 82-87 (words `80 05 80 02 80 AD
       80 A7 80 8D 80 9E` at byte 0x13E = 0x9A + 2*82; an earlier reading took n = 68 and up as a
       different list, which was wrong).
     - high byte `00`: TWO codes, 159 and then (low byte + 1) / 2. n = 68-81, words `00 01`, `00 03`
       ... `00 1B`: 1 ... 14. This also fits the edit tests above (`19` -> `18` at n = 80 changed
       its output).

     **Proved by edit (2026-12-06):** key 70's word `00 05` changed to `00 0B` gave 159 then 6, and
     changed to `80 05` gave the single code 5 (file restored and compared after each run). Not read
     in VTM's code: why the second code is (low + 1) / 2, and what
     159 means to a program, are NOT known.
     | 10, 20, 29, 31, 51, 60, 67 | 304, 337, 210, 321, 301, 331, 376 | `80 C4`, `80 DF`, `80 88`, `80 D1`, `80 C1`, `80 D9`, `80 FE` - all equal |
     | 68 | two codes: 237, then 1 | `00 01` |
     | 80 | two codes: 237, then 15 (13) | `00 19` - does NOT match |

     So the rule holds for n = 00 to 67 when the number is sent with two digits (measured
     2026-12-06; the earlier "0-2 not decoded" came from sending one digit). The TDV sends n = 00 to 87
     (RetroTerm's key list), so n = 68-87 matter. How n = 68 and up are coded (237 = 0x9F first; then 1 for 68 and 13 for 80,
     which is n - 67 for both, but the table word at n = 80 holds 0x19), is NOT known yet.
     Edit tests on that (keys `ESC [68_`, `ESC [80_`, then `A`s; normal: `237 1 237 15 101 101`):
     flipping any of the 14 head bytes of part 1 (0x4E-0x5B) changed nothing (F1 also unchanged);
     0x122, 0x12F and 0x13A changed nothing; 0x123 (`01` -> `00`) gave `237 15 101 101 101 101`
     (one `237 x` pair less); 0x13B (`19` -> `18`) gave `237 1 0 2 237 15`. So the words from
     n = 68 on (`00 01`, `00 03`, ... rising odd numbers) are used, but not as plain codes - read as
     the measured facts only, the meaning is NOT known. The high byte `80` of those
     words, the start of part 1 (`AB AB B0 B8 BB CF E0 FE ...`) and what the part 3 copies are for
     are NOT known yet.
   **Keys as functions (owner 2026-12-06: the chat reads HJELP, SLUTT and the page keys "through the
   VTM decoding library for PLANC").** VTINBT codes measured on type 103: HJELP `ESC [46_` 277 (191),
   SLUTT `ESC [48_` 243 (163), ROLLUP `ESC [28_` 234 (156), ROLLDN `ESC [32_` 213 (139) (sequences from
   RetroTerm's TDV 2200 key registry, `TDV2200KeyRegistry.cs`). The codes are per terminal type
   (VT100 PAGE UP 201, NDInsight `VTM-KEY-CODES.md`; on type 103, 201 is the code of `ESC [13_`, shifted
   KOPI). The VTM library has a routine `VTFUNC` ("function keys"; its data module holds
   `VTF1F01`..`VTF1F25`, `VTFUNC1`, `VTFNCTNO`, `VTBITFUNC` - NDInsight `VTM-API-REFERENCE.md`), with no
   known caller and no known parameters. **Read 2026-12-06 in VTMR:BRF (unit 61, 61 words, nd-lang
   brfdump + nd100-dis):** VTFUNC takes one number n (at B-172B); n <= 0 or n > 24B (20) returns an
   error; otherwise it takes entry n - 1 of the terminal's output function table (VTOTTFM, the same
   table VTCLLIN uses) and hands it to the template interpreter VTINTER, which writes into the output
   buffer (VTOUTBU, VTOUTST). Its references are only these output parts (VTOTTFM, VTOTTVM, VTOTTVO,
   VTOUTBU, VTOUTST, VTINTER, VTIMPLF). So VTFUNC SENDS output function n of the record to the
   terminal; it does not decode keys, and it is not a key-to-function mapping. No routine in VTMR has
   been found that gives keys a terminal-independent meaning; so far VTM's key answer is the
   per-terminal code VTINBT returns. Still to check: the rest of the record (parts 0, 2, 3) for a
   table naming key functions, and VTMR's other input units.

   **VTM's codes ARE one shared set, at least for the cursor keys (measured 2026-12-06, probe VTPRK,
   `@SET-TERMINAL-TYPE ,6` or `,103` first):**

   | key | VT100 (type 6) sends | VT100 code | TDV 2200 (type 103) sends | TDV code |
   |---|---|---|---|---|
   | up | `ESC [A` | 34 (28) | byte 34 (28, 0x1C) | 34 (28) |
   | down | `ESC [B` | 13 (11) | byte 13 (11, 0x0B) | 13 (11) |
   | right | - | - | byte 30 (24, 0x18) | 30 (24) |
   | left | - | - | byte 10 (8) | 10 (8) |
   | PREV / NEXT SCREEN | `ESC [5~`, `ESC [6~` | 311 (201), 305 (197) | - | - |
   | ROLLUP / ROLLDN | - | - | `ESC [28_`, `ESC [32_` | 234 (156), 213 (139) |

   (TDV bytes from RetroTerm's TDV 2200 key registry; NDInsight `VTM-KEY-CODES.md` has right 24, left 8
   for the VT100.) So VTM turns a VT100's escape sequences into the codes a TDV keyboard sends itself:
   the codes are ND's own key codes, and a program compares against those, not against bytes. That is
   the "VTM mapping". The page keys do not meet in one code: the VT100's 201/197 is, on the TDV, the
   code of `ESC [13_` / `ESC [15_` (shifted KOPI / FLYTT in RetroTerm), not ROLLUP/ROLLDN.

   **The VT100 record also holds HJELP's and SLUTT's codes:** `80 BF` (191) at record byte 0x103 and
   `80 A3` (163) at 0x105, beside `80 9C` (156) and `80 8B` (139). Which VT100 keys give them is NOT
   found yet. Measured on type 6 so far: PF1 `ESC OP` 35 (29); VT220 HELP `ESC [28~` 303 (195), DO
   `ESC [29~` 315 (205); `ESC [17~`..`ESC [34~`: 314, 334, 335, 232, 306, 320, 323, 327, 304, 325, 207,
   376, 226 (17, 18, 19, 20, 21, 23, 24, 25, 26, 31, 32, 33, 34). None is 191 or 163.

   **FOUND (2026-12-06): on the VT100 the numeric keypad (application mode, `ESC O` + letter) stands
   in for the TDV function keys, with the TDV's codes:**

   | VT100 keypad key | sends | code | the TDV key with that code |
   |---|---|---|---|
   | 0 | `ESC Op` | 330 (216) | ANGRE (`ESC [30_`) |
   | 1, 2, 3 | `ESC Oq`, `Or`, `Os` | 232, 306, 320 | - |
   | 4, 5, 6, 7 | `ESC Ot`, `Ou`, `Ov`, `Ow` | 304, 303, 315, 241 | - |
   | 8 | `ESC Ox` | 277 (191) | **HJELP** (`ESC [46_`) |
   | 9 | `ESC Oy` | 243 (163) | **SLUTT** (`ESC [48_`) |
   | , | `ESC Ol` | 213 (139) | **ROLLDN** (`ESC [32_`) |
   | - | `ESC Om` | 234 (156) | **ROLLUP** (`ESC [28_`) |
   | . | `ESC On` | 5 | - |
   | ENTER | `ESC OM` | 215 | - |

   So VTM's codes mean the same FUNCTION on both terminals: help is 191, exit 163, roll up 156 and
   roll down 139 whichever terminal type sent the key. A program binds those VTM codes and never sees a
   terminal byte. The VT100's PREV/NEXT SCREEN (201/197) are other functions in that code set (on the
   TDV the codes of `ESC [13_` / `ESC [15_`). `ESC [n~` on type 6: the code for n is the word at
   record byte 0x8E + 2n (fits n = 17-21, 23 as measured); for n = 1-6 (FIND, INSERT HERE, REMOVE,
   SELECT, PREV, NEXT SCREEN: 130, 133, 129, 160, 201, 197) the codes are the words at 0xD6 + 2(n-1)
   instead (`80 82 80 85 80 81 80 A0 80 C9 80 C5`, read from the record 2026-12-06; proved by edit:
   byte 0xDF `C9` -> `30` made `ESC [5~` return 48, the keypad-8 anchor still 191, file restored), so type 6 keeps at least two `~` lists; SINGLE CONTROL KEYS on type 6 go through a word list too: the code for byte c
   (0-31) is the word at record byte 0x44 + 2c. The words are `80 c` except c = 8 (backspace) and
   c = 24 (Control-X), which hold `80 7F`; measured 2026-12-06: backspace and Control-X return 127,
   Control-W 23, Control-G 7, Control-Z 26 (on type 103 backspace stays 8); proved by edit: byte
   0x4F `05` -> `41` made Control-E return `A` (file restored). The cursor keys `ESC [A`..`[D` give codes equal to
   the words right after this list (0x86-0x8C: 28, 11, 24, 8); proved by edit: byte 0x87 `1C` -> `41` made `ESC [A` return 65, `ESC [B` still 11 (file restored). KEYPAD keys `ESC O L` on type 6: the code is the word at record byte
   0xEA + 2(L - 'l'), read from the record 2026-12-06 for `l` 139 (ROLLDN), `m` 156 (ROLLUP), `p` 216
   (ANGRE), `x` 191 (HJELP), `y` 163 (SLUTT); proved by edit: byte 0xED `9C` -> `41` made `ESC Om`
   return 65, `ESC Ol` still 139 and `ESC Ox` still 191 (file restored). Only those five letters
   checked; the rest of the keypad is NOT checked. `ESC [57~` .. `ESC [60~` and the TDV's
   `ESC [46_` / `ESC [48_` are not decoded on type 6.
5. Where the UE (User Environment) G reader is: the Linker holds `DDBTABLES-G:VTM` right next to
   `UE-ERMSG--C:ERR` (UE's message file), so GUESS, NOT VALIDATED: G is read by the UE library
   linked into the Linker, not by VTM.

For our library: the ND-500 chat links `COBOL-85-LIB:NRF`, so it reads E (or D when no E is there);
the ND-100 build reads D. Both use the same record layout, so one reader covers both; G needs the
other index reader and a slot choice.

## The table file, as measured

Measured on `(SYSTEM)DDBTABLES-E11:VTM` (30610 bytes) from the lane-2 COBOL500 pack. The same
file is on the other lane-2 packs. Other versions seen: C11, D11 (28562 bytes), G06 (72186) and
E07/E09 (floppy and run images).

- **All offsets and lengths in the file count 16-bit words, not bytes.** Proof: type 6 starts
  at word 0x32B (byte 0x656), and the next record starts at word 0x5FB (byte 0xBF6). The gap is
  0x5A0 bytes = 720 words, which is the length the index gives.
- **Words 0-5:** zero, then 0x0013 (19). 19 is the number of index entries.
- **Bytes 0x0C-0x4B:** text sent when a type is missing:
  "This terminal type is unknown" CR LF "Terminal type? ".
- **From byte 0x4C:** the index, 16 bytes per entry, as four 32-bit big-endian words:
  terminal type, record offset (words), record length (words), 0. The last entry is type 999.

| type | record (word offset, length in words) | terminal (NDInsight `Developer/MON/Monitor Calls.md`) |
|---|---|---|
| 6 | 0x32B, 720 | DEC VT100, 80 columns |
| 53 | 0x5FB, 744 | Tandberg TDV 2200/9 ND-NOTIS |
| 80 | 0x8E3, 835 | Tandberg TDV 2200/9 ND-NET |
| 83 | 0xC26, 733 | TDV 2200/9 V2 ND-NOTIS |
| 90, 93 | 0xF03, 0x134F | TDV 2200/9S ND-NET, ND-NOTIS |
| 100, 103 | 0x1763, 0x1B62 | TDV 2200/9S 25 lines, ND-NET, ND-NOTIS |

The file also holds types 2, 3, 106, 110, 113, 121, 131, 132, 134, 135 and 999.

## Inside one record (VT100, type 6): what can be seen, NOT yet decoded

These are readings of the bytes. No field below is confirmed by the VTM code yet:

- A header of about 20 words. Inside it, 0x18 0x50 could be 24 lines and 80 columns.
- A 128-entry input table of words 0x80nn, one per received character.
- A table of character replacements: 0x81 followed by an ASCII character, for national and
  graphic characters the terminal does not have.
- Output strings, each a count byte followed by the bytes:
  - `03 1B 5B 4A` = ESC [ J;
  - `04 1B 5B 31 4A` = ESC [ 1 J;
  - `04 1B 5B 32 4A` = ESC [ 2 J;
  - ESC [ K and its variants in the same way.
- Escape-sequence templates with parameters: `8800 1B00 5B01 ...`.
- A line-drawing table, `8E71` / `8E78` / ... (the VT100 special graphics characters q, x, ...).
- The terminal's start-up string: ESC > ESC [ q ESC < ESC [ ? 3 l ESC = ESC ( B ESC ) 0.

The record is a packed set of tables. Which field is where can only be learned from the code that
reads it. Guessing from the bytes is not allowed (house rule: no guess without validation).

### The record header: 7 words (measured on all 18 terminal records of DDBTABLES-E11, 2026-12-06)

Every record starts with 6 word offsets into the record, then one word of screen size:

| type | words 0-5 (offsets, in words) | word 6 |
|---|---|---|
| 6 (VT100) | 1C 3C 0 AA 210 223 | 0x1850 = 24 lines, 80 columns |
| 103 (TDV 2200/9S 25) | 26 27 A3 E3 252 265 | 0x1950 = 25 lines, 80 columns |
| 106 (Nokia 301) | 19 1A 9B DB 1D8 1EB | 0x1B50 = 27, 80 |
| 134 | 1C 3C 0 AA 210 223 | 0x1884 = 24, 132 |

In every record the six offsets go up (a 0 where a part is missing) and all are below the record's
length; word 6 is lines in the high byte, columns in the low byte (type 2, a paper terminal, has
0x148 there). Record 999 is text. What each of the six parts holds is NOT yet tied to the code. In
record 103 two things are already placed by the measured run:
- the start-up string VTINIT sent is at byte 0x76E of the record: a count byte 0x35 (53) and then
  the 53 bytes;
- in both records the start-up string sits after header offset 5 (VT100: count 15 at byte 0x590,
  word 0x2C8 > 0x223; type 103: count 53 at byte 0x76E, word 0x3B7 > 0x265), in a run of
  count-prefixed strings that follows the bytes `01 00 6E 01 01 00` in both records. In the VT100
  record two strings come first (`03 0E 10 80` and `05 ESC > ESC [ q`), in record 103 none, so the
  start-up string is not "string number k" of a fixed list; how VTINIT finds it is not known yet.
  Walking count-prefixed strings from any of the six header offsets does not reach it, so each part
  starts with something other than such strings;
- **Proved by changing the file (2026-12-06):** in my sintranx test root, byte 0x517 of record 103
  in `DDBTABLES-E:VTM` (a `4B`, "K") was changed to `5A` ("Z"), the probe was run, and the file was
  put back (checked equal to DDBTABLES-E11 afterwards). VTCEOL then sent `ESC [0Z` instead of
  `ESC [0K`. So VTCEOL's sequence is read from that byte. This edit-and-run method maps any byte of
  a record to the routine that uses it, without reading the code.
- **Part 5 is a list of templates (layout read from records 6 and 103; the edit above proves one
  entry):** part 5 starts with 12 bytes (`00 01 EE 6D 00 ED 00 F8 F9 00 01 00` in record 103,
  `00 05 EE 6D 00 49 00 43 01 00 01 00` in record 6), then templates follow one after another. A
  template's first byte has bit 7 set and its low 6 bits are the template's length in bytes,
  counting that first byte (`8C` = 12, `8A` = 10, `C8` = 8, `C6` = 6); the bytes after it are
  mostly pairs, `00 xx` for the character xx. Record 103 has 23 templates (`ESC N`, `ESC O`,
  `ESC [`, four `ESC [ ...` with a `03` item, `ESC A` .. `ESC L`), record 6 has 15. VTCEOL on type
  103 is template 7 (bytes 0x510-0x517: `C8 00 1B 00 5B 03 00 4B`). What the `01`, `02`, `03` items
  are (parameters) and how a routine picks its template number is still to be found - the
  edit-and-run method can do it one template at a time;
- **The cursor sequence's last letter is in header part 4 (proved 2026-12-06, same method):** byte
  0x4B3 of record 103 (an `H`, in `05 5B 00 01 E6 48 00 FC` at bytes 0x4AE-0x4B5, before part 5) was
  changed to `Z`, the probe run, and the file put back (compared equal to the backup). VTINIT's home
  then sent `ESC [1;1Z` and VTPCUR(5,10) `ESC [5;10Z`, VTCEOL still `ESC [0K`. So both cursor moves
  take their final letter from that byte. Where the `;` comes from is not found yet: record 103 has
  no `;` in part 4 or part 5;
- **A sweep of bytes 0x4A9-0x4B6 (2026-12-06):** each byte in turn had its lowest bit flipped, the
  probe was run, and the file was put back (equal to the backup at the end). Only three bytes
  changed the output:

  | byte | normal | changed to | VTINIT home, VTPCUR(5,10) | VTCEOL |
  |---|---|---|---|---|
  | 0x4B1 | `01` | `00` | `1;1H`, `5;10H` - the `ESC [` is gone | `ESC [0K` (no change) |
  | 0x4B2 | `E6` | `E7` | `ESC [`, then VTPCUR moves with 4 x `ESC [B` and 9 x `ESC [C` (down and right one step at a time) instead of one absolute move | `ESC [0K` |
  | 0x4B3 | `48` (H) | `49` (I) | `ESC [1;1I`, `ESC [5;10I` | `ESC [0K` |

  So the word at 0x4B0 (`00 01`) chooses the cursor move's lead-in (with 0 there is none; that `1`
  names which lead-in is NOT proven - a guess is a number into a list of strings), the bit 0 of
  byte 0x4B2 switches between one absolute cursor move and step-by-step moves, and byte 0x4B3 is
  the absolute move's final letter. Bytes 0x4A9-0x4B0 and 0x4B4-0x4B6 changed nothing that this
  probe calls;
- **The lead-in word is an offset from the output base (proved 2026-12-07):** byte 0x4B1 of record
  103 (normally `01`) was set in turn to 02-08, probe VTPRB run each time, the file put back (equal
  to the backup). 02 sent nothing at all; 03 sent `ESC N !1;1H` and `ESC N !5;10H`, 04 `ESC N "`,
  05 `ESC N #`, up to 08 `ESC N &`. The entries at the output base (part 5 + byte 0x24 + 5 words,
  word 0x2BB) of record 103 are `00 00`, `02 1B 5B` (length 2, `ESC [`), `5B 00`, `83 21`, `83 22`,
  ... `83 27`: value 1 is the plain `ESC [`, 2 lands on `5B 00` (no entry, no output), 3-8 are
  template 3 (`ESC N`) with the characters `!` .. `&`. Record 6's word 6 is 5, and its base + 5
  is `02 1B 5B`, the same `ESC [`. So word 6 is read exactly like the routine words 8 onward;
- **The other bits of byte 0x4B2 (`E6`) choose the move's format (2026-12-07):** each bit flipped in
  turn on record 103, probe VTPRB, file put back. Shown: VTINIT's home, then VTPCUR(5,10).

  | value | output |
  |---|---|
  | `E6` (normal) | `ESC [1;1H`, `ESC [5;10H` |
  | `E4` (bit 1 off) | `ESC [HH`, `ESC [LQ` - row and column each one character, number + 47h; no `;`, no final letter |
  | `E2`, `EE`, `F6`, `C6`, `A6` (bit 2, 3, 4, 5, 6) | only `ESC [` - no numbers |
  | `66` (bit 7 off) | `ESC [1;1` then ESC (1Bh) in place of the final `H` |

  Record 6 holds no `;` byte at all and sends `ESC [1;1H` with the same `E6`. So the decimal form
  with `;` is chosen by the value `E6` and made by VTM's code, not read from the table. What each
  bit means alone is NOT known; the library copies the measured `E6` form and refuses other values;
- **Clears in another order (probe VTPRX, 2026-12-07, types 6 and 103, the same on both):** VTINIT,
  VTPCUR(5,10), VTCLIN, VTCEOL, VTPCUR(7,3), VTCSCR(1,1,-1,-1), VTCBOL, VTCEOL, VTCEOL. The real VTM
  sent (type 103) `ESC [2K` `ESC [5;1H`, then for VTCEOL at 5;1 again `ESC [2K` `ESC [5;1H`, then
  `ESC [7;3H`, `ESC [2J` `ESC [1;1H`, VTCBOL `ESC [1;1H` `ESC [1K` `ESC [1;1H`, and each VTCEOL at 1;1
  `ESC [2K` `ESC [1;1H`. So VTCEOL with the cursor in column 1 sends VTCLIN's clear (at column 10 it
  sends its own, probe VTPRB; columns 2-9 not measured); VTCBOL re-sends the move even in column 1;
  VTCLIN and VTCSCR never send a move before the clear. `src/planc/runtime/screen-planc/VTLIB.PLNC` sends the
  same bytes in the same writes for this probe and for VTPRP (VTINIT, VTPCUR) on both types;
- **VTWRIT moves VTM's cursor on (probe VTPRV, 2026-12-07, types 6 and 103):** VTPCUR(5,10), VTWRIT
  'XY' (n 2), VTCEOL, VTWRIT 'Q' (n 1), VTCBOL. The real VTM sent `XY`, then VTCEOL's move to
  `5;12`, then `Q`, then VTCBOL's move to `5;13`. So after VTWRIT the cursor VTM keeps is n
  columns on. `src/planc/runtime/screen-planc/VTLIB.PLNC` equals the real VTM on probes VTPRP, VTPRV, VTPRW
  and VTPRX on both types;
- **The same sweep over bytes 0x4B7-0x4D5 (2026-12-06):** one byte changed the output. Byte 0x4BD
  (`A8`, the low byte of the word `00 A8` at 0x4BC, in the run of words `00 A5` .. `00 AA`,
  `00 A1` .. `00 A4` at 0x4B6-0x4C9) changed to `A9`: VTCEOL sent `ESC [1K` instead of `ESC [0K`;
  the cursor moves were unchanged. So VTCEOL's parameter digit comes from that word. Whether the
  other words of that run are the same kind of value for other routines (VTCEOS, the line and
  character deletes) is NOT proven - this probe calls none of them. The 12 head bytes of part 5
  (0x4CA-0x4D5) changed nothing this probe calls;
- **Probe 2 (VTPRC: VTINIT, then VTCBOL, VTCLIN, VTCSCR(1,1,-1,-1), each followed by VTPCUR(5,10)),
  2026-12-06, type 103.** Unchanged table: VTCBOL sends `ESC [1K` then `ESC [5;1H`; VTCLIN sends
  `ESC [2K` then `ESC [5;1H`; VTCSCR sends `ESC [2J` then `ESC [1;1H` (VTM puts the cursor back
  itself after each). A sweep of bytes 0x4B6-0x4C9 with probe 2 (lowest bit flipped, file put
  back, equal at the end) changed exactly one routine per word:

  | word at | value | changed to | routine | sent instead |
  |---|---|---|---|---|
  | 0x4BA | `00 A7` | `00 A6` | VTCSCR | `ESC [1J` (was `ESC [2J`) |
  | 0x4BC | `00 A8` | `00 A9` | VTCEOL (probe 1) | `ESC [1K` (was `ESC [0K`) |
  | 0x4BE | `00 A9` | `00 A8` | VTCBOL | `ESC [0K` (was `ESC [1K`) |
  | 0x4C0 | `00 AA` | `00 AB` | VTCLIN | `ESC [5i` (was `ESC [2K`) |

  So each of these words belongs to one routine, and its value picks the whole sequence: A6 gives
  `ESC [1J`, A7 `ESC [2J`, A8 `ESC [0K`, A9 `ESC [1K`, AA `ESC [2K`, AB `ESC [5i`. GUESS, NOT
  VALIDATED: the value is a number into a list of (template, parameter) entries elsewhere in the
  record (`ESC [5i` is template 8, `ESC [ 03 i`, with 5); where that list is has to be found next.
  The other words of the run (0x4B6, 0x4B8, 0x4C2-0x4C8) changed nothing probes 1 and 2 call;
- the clear sequences are templates of byte pairs: `C8 | 00 1B | 00 5B | 03 00 | 4B` around byte
  0x517 (the `03` pair is where VTCEOL's parameter `0` went in: it sent `ESC [0K`).

## Key decoding: every list proved so far (summary, 2026-12-06)

Every list is made of 16-bit words in the terminal's record of `DDBTABLES-E`. A word `80 xx` gives ONE
code, xx. A word `00 xx` (seen only on type 103, keys 68-81) gives TWO codes, 159 then (xx + 1) / 2.
"Proved" means a one-byte edit of the word changed VTINBT's answer as predicted, with the file put
back afterwards. Offsets are bytes from the start of the record.

| terminal | what the terminal sends | word for it | proved by edit |
|---|---|---|---|
| TDV 2200 (type 103, record at word 0x1B62) | `ESC [ nn _`, nn = 00-87, two digits | 0x9A + 2n | yes (keys 46, 50, 70) |
| VT100 (type 6, record at word 0x32B) | one control byte c = 0-31 | 0x44 + 2c | yes (Control-E) |
| VT100 | `ESC [A` .. `ESC [D` (cursor) | 0x86 .. 0x8C | yes (cursor up) |
| VT100 | `ESC [ n ~`, n = 1-6 (FIND .. NEXT SCREEN) | 0xD6 + 2(n - 1) | yes (PREV SCREEN) |
| VT100 | `ESC [ n ~`, n = 17-23 | 0x8E + 2n | no (fits the measurements only) |
| VT100 | `ESC O L` (keypad) | 0xEA + 2(L - 'l') | yes (keypad minus); only l, m, p, x, y checked |

Ordinary printable keys come back as themselves, parity stripped. On type 103 backspace stays 8; on
type 6 backspace and Control-X give 127 (their words hold 7F).

What is NOT known, and is needed before the library can read ANY terminal's record rather than these
two: where in a record VTM finds the START of each list (the offsets above are measured per record,
not read from a header), and how it tells the list for `ESC [n~` n = 1-6 from the one for n = 17-23.

First look at the list starts (2026-12-06). The record header's first word is part 0 (in words): VT100
0x1C (byte 0x38), TDV 0x26 (byte 0x4C). Each part 0 starts with 12 bytes ending `FE 00 00` (VT100
`A0 A0 01 A0 A0 02 A0 BF D3 FE 00 00`, TDV `A1 A8 AB AB B0 B8 BB CF E0 FE 00 00`). On the VT100 the
control-key list starts right after those 12 bytes (0x44), and the cursor and TDV key lists both sit
at index 33 of a list starting there (VT100 0x44 + 66 = 0x86; TDV 0x58 + 66 = 0x9A). But on the TDV
the words after the head are `80 00 00 1D 00 1F ...` and Control-A, B and E still return 1, 2 and 5
(measured), so the TDV does NOT read its control keys from that place, and the VT100 rule does not carry
over as it is. How VTM picks its list is to be read in VTM's code, not guessed from the bytes.

**The list starts come from the record header - proved by edit (2026-12-06).** Moving a header word
one word later moved what VTINBT reads by one entry:

| edit | type | result |
|---|---|---|
| header word 0 (part 0) `1C` -> `1D` | 6 | Control-E gave 6 (the next entry); `ESC [A` and `ESC Ox` unchanged |
| header word 1 (part 1) `3C` -> `3D` | 6 | `ESC [A` gave 11, `ESC [5~` 197, `ESC Ox` 163 (each the next entry); Control-E unchanged |
| header word 1 (part 1) `27` -> `28` | 103 | `ESC [46_` gave 165, the code of `ESC [47_`; Control-E unchanged |

So control keys are read from part 0 + 12 bytes + 2c, and every escape-sequence key from part 1 plus an
index: on type 6 `ESC [A` is part 1 + 0x0E, `ESC [n~` (n = 1-6) part 1 + 0x5E + 2(n - 1), `ESC O L`
part 1 + 0x72 + 2(L - 'l'); on type 103 `ESC [nn _` is part 1 + 0x4C + 2n. How VTM turns a sequence
into its index (the 12 bytes at the start of part 0, and the first bytes of part 1, are the candidates)
is NOT known yet. The file was restored and compared after every edit.

Not the part 0 head: setting each of type 6's head bytes 0x38-0x41 (`A0 A0 01 A0 A0 02 A0 BF D3 FE`)
to 00, one at a time, changed none of `ESC [A` (28), `ESC [5~` (201), `ESC Ox` (191) or Control-E (5)
(measured 2026-12-07, ND-500 VTM). On type 6 part 1 (byte 0x78) lies inside the control list (its entry
26), so part 1 is a base for counting, not a separate block with a head of its own. The index of each
sequence (`ESC [A` 7, `ESC [n~` 46 + n, `ESC O L` 57 + (L - 'l'), TDV `ESC [nn _` 38 + nn, all in
words from part 1) must then come from VTM's code or from a part not yet edited.

Each terminal type decodes only its own forms (measured 2026-12-07): on type 103 `ESC [A`, `ESC Ox` and
`ESC [5~` come back as raw bytes, and on type 6 `ESC [46_` comes back raw. So the indexes are not one
map in VTM's code for every terminal; something per record decides which forms exist. Not the fixed
area before part 0 either: flipping bit 0 of each type 6 byte 0x0E-0x37, one at a time, changed none
of `ESC [A`, `ESC [5~`, `ESC Ox`, Control-E (only bit 0 was tried). Parts 2-5 are the next place to
edit.

**Part 5 recognizes the sequences (proved by edit 2026-12-07).** On type 6, moving header word 3
(part 3, `AA` -> `AB`) or word 4 (part 4, `210` -> `211`) one word later changed none of the four keys;
moving word 5 (part 5, `223` -> `224`) broke them: the same four keys gave `332 101 332 65 176 33`
(octal; `ESC [A` came back as 218 then a raw `A`, the rest no longer decoded). Type 6 has no part 2
(header word 2 is 0); type 103 has one (`A3`). How part 5 is laid out is the next thing to read.

**Part 5 is a list of sequence patterns (read 2026-12-07 from type 6, proved by edit).** After a
12-byte head (`00 05 EE 6D 00 49 00 43 01 00 01 00`, meaning NOT known) come entries; each starts with
`80` + its length in bytes (that byte included), then elements:

- `00 c` - the byte c (`00 1B` is ESC, `00 5B` is `[`, `00 7E` is `~`);
- `01 lo hi` - one character from lo to hi;
- `02 lo hi` - a decimal number from lo to hi (proved on types 6 and 103, see below).

Each entry gives consecutive places in the key list, in order, one per character or number in its
range; counting the first entry's first place as 6 (words from part 1) gives every place measured:

| entry (type 6) | form | places |
|---|---|---|
| `88 00 1B 00 5B 01 40 44` | `ESC [` `@`..`D` | 6-10 (`ESC [A` = 7) |
| `88 00 1B 00 5B 01 48 4D` | `ESC [` `H`..`M` | 11-16 |
| `8A 00 1B 00 5B 01 30 35 00 69` | `ESC [` `0`..`5` `i` | 17-22 |
| `8C 00 1B 00 5B 00 3F 01 31 35 00 69` | `ESC [ ?` `1`..`5` `i` | 23-27 |
| `8A 00 1B 00 5B 02 11 23 00 7E` | `ESC [` 17..35 `~` | 28-46 (`ESC [17~` = 28) |
| `8A 00 1B 00 5B 01 31 36 00 7E` | `ESC [` `1`..`6` `~` | 47-52 (`ESC [n~` = 46 + n) |
| `88 00 1B 00 4F 01 50 53` | `ESC O` `P`..`S` | 53-56 |
| `88 00 1B 00 4F 01 6C 79` | `ESC O` `l`..`y` | 57-70 (`ESC O l` = 57) |

(more entries follow: the same forms with a second ESC in front, `ESC [` 64..79 `~`, and others not yet
listed). Proved by edit: the start of the `1`..`6` range (byte 0x488, `31` -> `32`) made `ESC [1~` no
longer decode, `ESC [2~` give 130 (FIND, the first entry of that list) and `ESC [3~` 133; changing that
entry's final `~` (byte 0x48B) stopped `ESC [1~` decoding. File restored after each edit. Why the first
place is 6, and the meaning of the head, are NOT known.

**The TDV's part 5 (type 103, byte 0x4CA) fits the same rule.** Head `00 01 EE 6D 00 ED 00 F8 F9 00 01
00`, then:

| entry | form | places |
|---|---|---|
| `8C 04 02 00 1B 00 5B 02 32 51 00 5F` | (element `04 02`, meaning NOT known) `ESC [` 50..81 `_` | 6-37 |
| `8A 00 1B 00 5B 02 00 58 00 5F` | `ESC [` 0..88 `_` | 38-126 (`ESC [nn _` = 38 + nn, as measured) |
| `8A 00 1B 00 5B 02 0D 0F 00 55` | `ESC [` 13..15 `U` | 127-129 |

followed by entries of another kind, starting `C6` or `C8` (`C6 00 1B 00 4E 03` = ESC N, `C8 00 1B 00 5B
03 00 4A` = `ESC [ ... J`, ...), whose element `03` and purpose are NOT known; type 6 has the same kind
after its key entries (`C6 00 1B 00 5B 03`, ...). Keys 50-81 decode through the second entry (their codes
are the words at 38 + nn), so what the first entry with `04 02` does is NOT known. Not yet proved by an
edit on type 103.

**The number element is a plain range on both types (proved by edit 2026-12-07).** On type 103, lo of
the `ESC [` 0..88 `_` entry (byte 0x4E8, `00` -> `01`) made `ESC [00_` no longer decode and `ESC [01_`
give 154 (key 00's code, the first place). An earlier note here said a type 103 edit "did not fit": that
edit was at 0x4EA, the `00` tag of the closing `_`, not the range - my own offset error, now removed.
On type 6 the `ESC [` 17..35 `~` entry gave the same: lo `11` -> `12` made `ESC [17~` fail and
`ESC [18~` give the first place's code; hi `23` -> `22` made `ESC [35~` fail while `ESC [34~` still
decoded. Changing the closing `_` on type 103 (0x4EB) stops `ESC [85_` from decoding, as expected.
Zeroing the `04` of the first type 103 entry (0x4D7) left `ESC [50_` at 132 (unchanged); what `04 02`
does stays NOT known.

**Part 1 is the base of the escape-key places (proved by edit 2026-12-07).** Type 6 header word 1
(`003C`, byte 3) set to `003D` made `ESC [A`, `ESC [B`, `ESC [C` give 11, 24, 8 - the codes that
`ESC [B`, `ESC [C`, `ESC [D` gave before (28, 11, 24, 8 unedited). So place n is word n from part 1's
start, read freshly from the header. Why the first pattern place is 6: GUESS, NOT VALIDATED - the
control list also starts 6 words after part 0 (part0*2 + 12) and part 5 has a 12-byte head, so each
part may begin with 6 words of its own; not tested.

**The whole VT100 keypad (measured 2026-12-07, type 6).** `ESC O P`..`S` (places 53-56) and `ESC O l`..`y`
(places 57-70) all give the low byte of their word from part 1 (all words are `80 xx`), octal:

| key | code | key | code | key | code |
|---|---|---|---|---|---|
| `ESC O P` | 35 | `ESC O m` | 234 | `ESC O t` | 304 |
| `ESC O Q` | none came back (word 37) | `ESC O n` | 5 | `ESC O u` | 303 |
| `ESC O R` | 204 | `ESC O o` | 377 | `ESC O v` | 315 |
| `ESC O S` | 214 | `ESC O p` | 330 | `ESC O w` | 241 |
| `ESC O l` | 213 | `ESC O q` | 232 | `ESC O x` | 277 |
| | | `ESC O r` | 306 | `ESC O y` | 243 |
| | | `ESC O s` | 320 | | |

17 of 18 keys equal the table word. `ESC O Q` (word 37 octal = 31) returned no code within the probe's
reads; why is NOT known (the probe reads at most 6 codes per run and stops on a timeout). Sent alone (2026-12-07) `ESC O Q` gives nothing, and with `ESC O R` after it only 204 comes back;
a plain Control-_ (byte 31) followed by `ESC O R` also gives only 204. So code 31 never reaches the
program, whichever way it arrives; whether VTM drops it or the layer under it (sintranx's console) does
is NOT known.

**Code 159 is the SHIFT-FUNK key's own code (measured 2026-12-07, type 103, each key followed by HJELP
as an anchor).** `ESC [43_` (SHIFT-FUNK, named in NDInsight `VTM-KEY-CODES.md`) gives 159; `ESC [68_`
gives 159 then 1; `ESC [42_` (FUNK) gives nothing, and the HJELP after it still gives 191. So a
`00 xx` word hands back the SHIFT-FUNK code followed by (xx+1)/2: keys 68-81 come to the program as
"SHIFT-FUNK, n". Why FUNK alone gives nothing is NOT known.

**Code 31 is the key word `80 1F`, and the byte after it keeps its parity bit (measured 2026-12-07).**
FUNK on type 103 (place 80), `ESC O Q` on type 6 (place 54) and Control-_ on type 6 (part 0 + 6 + 31,
type 6's control bound byte 0x13 being 31) all have the word `80 1F`; none gives a code, VTINBT reads
on. The first byte read after it comes back with its parity bit: on type 6, Control-_ then `a` gave
341 (octal), Control-_ then CR 215, `ESC O Q` then `a` 341, while `ESC O Q` then `ESC O R` gave 204
and later keys were normal; on type 103 FUNK then `a` gave 341 and FUNK then CR 215. Why is NOT known.
This also settles the control-key bound on type 6: a plain byte 31 is looked up (it gives nothing),
so the rule is "code <= byte 0x13".

**VTINBT in `src/planc/runtime/screen-planc/VTLIB.PLNC` gives the same codes and statuses as the real VTM** for
these keys typed into probe VTPRK (printed bytes compared from the MON 2B log): type 6 `ESC [A`,
`ESC [17~`, `ESC [1~`, `ESC [6~`, `ESC [35~`, `ESC O P`, `ESC O l`, `ESC O y`, `ESC O Q`, `ESC O R`,
Control-H, Control-_, DEL, CR, `a`-`d`; type 103 `ESC [00_`, `ESC [42_`, `ESC [43_`, `ESC [50_`,
`ESC [67_`, `ESC [68_`, `ESC [81_`, `ESC [85_`, `ESC [87_`, `ESC [13U`, `ESC [15U`, Control-A,
Control-H, Control-X, DEL, CR, `a`, `b`, `z`.

**Monitor calls the real VTM makes that the library does not (read from the MON log, 2026-12-07):**
VTINIT also calls 262B GetSystemInfo, 143B ExecutionInfo, 13B ClearInBuffer, 263B GetDeviceType,
144B DeviceFunction (twice, while reading the table) and 17B SetTerminalType; VTINBT reads with
503B InputString where the library uses 1B InByte. No difference in output or key codes was seen
from these in the probes, but keys typed before VTINIT are thrown away by the real one
(ClearInBuffer, GUESS, NOT VALIDATED) and kept by ours. Open.

## The first routines the library needs: what the chat calls (counted 2026-12-06)

The chat programs in ndchat call five VTM routines (counted from the calls in `CHAT`, `CHATUI` and
`KEYPROB`; `CHATVT` calls none). This is the first set the PLANC library must provide, with what the
table work above already tells us about each:

| routine | what it does | what is known for the table-driven version |
|---|---|---|
| `VTINBT` | read one key, decoded | record 103 part 1: `ESC [n _` gives the code in the low byte of the word at 0x9A+2n (n = 00-67, two digits as the TDV sends them); ordinary keys come back as themselves without parity (measured: `a` 97, CR 13, DEL 127). n = 00-87 all follow the word rule (high byte 80 one code, 00 two codes: 159 then (low+1)/2; proved by edit). VT100 `ESC [n~`: words at 0x8E+2n for n = 17-23, at 0xD6+2(n-1) for n = 1-6 |
| `VTPCUR` | move the cursor | record 103: final letter at 0x4B3 (`H`), lead-in word at 0x4B0, bit 0 of 0x4B2 picks absolute or step-by-step moves |
| `VTCREC` | clear a rectangle | measured (below): on type 103 it writes spaces row by row, no clear sequence |
| `VTDSCR` | set the viewport (origin and clip rectangle) | measured (below): sends nothing itself; later cursor moves and clears are shifted by its origin |
| `VTWBUF` | send what is buffered | no table use expected; GUESS, NOT VALIDATED until VTMR's code for it is read |

### VTCREC and VTDSCR on type 103 (measured 2026-12-06)

Probe `VTPRD` (ND-500, COBOL-85-LIB, sintranx, `SET-TERMINAL-TYPE ,103`), each call followed by
VTWBUF, output read from the MON 504B log (ESC written as `~`):

| call | bytes sent |
|---|---|
| `VTPCUR(5,10)` | `~[5;10H` |
| `VTCREC(3,4,6,20)` | per row r = 3..6: `~[r;4H` `~[r;4H` 17 spaces `~[r;4H`, then `~[3;4H` at the end |
| `VTDSCR(2,3,10,40)` | nothing |
| `VTPCUR(1,1)` inside that viewport | `~[2;3H` |
| `VTCREC(1,1,2,5)` inside it | rows 2..3, columns 3..7: same pattern with 5 spaces, ending `~[2;3H` |
| `VTDSCR(1,1,-1,-1)`, `VTPCUR(5,10)` | `~[5;10H` |

So on the TDV 2200 VTCREC clears with spaces, the width is col2-col1+1, and the cursor goes back to the
rectangle's top left. VTDSCR is pure bookkeeping in the library: an origin added to every later
position. The same probe on the VT100 (type 6) sends the same bytes after its own start-up string
(`~<~[?3l~=~(B~)0`): spaces row by row there too, although the VT100 has an erase-in-line code. So
VTCREC does not look for a clear sequence on either terminal. Still open: whether the doubled `~[r;4H` comes from the record or the code (each piece is its own MON 504B write
although the probe calls VTWBUF only after the whole VTCREC, so VTCREC itself sends each move; the
library copies these bytes as measured until VTCREC's code is read). Clipping is
already measured in NDInsight `Developer/Languages/Application/VTM-API-REFERENCE.md` (2026-08-25):
VTWRIT text past the viewport's right edge is cut, status 4113, and the length argument comes back as
the count that fitted; VTPCUR outside the viewport gives 4121.

**The doubled move belongs to the clear routines only (2026-12-07).** VTPRD gives, per row of
VTCREC(3,4,6,20): `~[r;4H`, `~[r;4H`, 17 spaces, `~[r;4H`; after the last row `~[3;4H`. Probe 1 gave for
VTPCUR(5,10) then VTCEOL: `~[5;10H`, `~[5;10H`, `~[0K`, `~[5;10H`. A rule "every output action moves to
the cursor, acts, moves back" was tried and is WRONG for text: probe VTPRW (type 103) sent for
VTPCUR(5,10), VTWRIT(1,4,'XY',2,1), VTWBUF: `~[5;10H` `XY` - no extra moves; and for VTPCUR(7,3),
VTWRIT 'ABC', VTWRIT 'DE' with length 1, VTWBUF: `~[7;3H`, `ABC`, `D` (each VTWRIT is its own MON 504B
write, and the length argument cuts the text). So the clear routines (VTCEOL, VTCREC's rows) move before
and after themselves, while VTWRIT does not. Not read in VTM's code. (An earlier version of this note
said the `D` was never sent: my log reader missed one-byte writes, which the MON log prints as a single
value. VTPRD re-read with a fixed reader gives the same blocks as above, nothing hidden.)

**Part 4 of type 103 (byte 0x4A4..0x4C9): which words feed which output (sweep 2026-12-07).** Probe VTPRB
(VTINIT, VTPCUR(5,10), VTCEOL, VTWBUF), every MON 504B block read; the low byte of each word from 0x4B4
to 0x4C8 raised by one, one at a time, table restored after each:

| word at | value | changed to | effect |
|---|---|---|---|
| 0x4B4 | `00 FC` | `00 FD` | VTINIT's string starts one word later (the leading `ESC Q` is gone) and runs on into other bytes (`8D 55 8E 22 8E 23 ...`): the word says where VTINIT's string starts; where its end comes from is NOT known |
| 0x4BC | `00 A8` | `00 A9` | VTCEOL sends `ESC [1K` instead of `ESC [0K` (the clear-to-start-of-line form) |
| 0x4B6-0x4BA, 0x4BE-0x4C8 | `00 A5`..`00 A7`, `00 A9`..`00 AA`, `00 A1`..`00 A4` | +1 each | no change in this probe (it calls only VTINIT, VTPCUR, VTCEOL) |

The same sweep with probe VTPRC (VTINIT, VTCBOL, VTCLIN, VTCSCR(1,1,-1,-1), each followed by
VTPCUR(5,10)) proves these words are per-routine sequence numbers in one numbered list:

| word at | value | routine | +1 gives |
|---|---|---|---|
| 0x4BA | `00 A7` | VTCSCR: `ESC [2J` | `ESC [0K` |
| 0x4BC | `00 A8` | VTCEOL: `ESC [0K` | `ESC [1K` |
| 0x4BE | `00 A9` | VTCBOL: `ESC [1K` | `ESC [2K` |
| 0x4C0 | `00 AA` | VTCLIN: `ESC [2K` | `ESC [5i` |

So sequence A7 = `ESC [2J`, A8 = `ESC [0K`, A9 = `ESC [1K`, AA = `ESC [2K`, AB = `ESC [5i`. The words at
0x4B6, 0x4B8 and 0x4C2-0x4C8 changed nothing in either probe; which routines read them is NOT known.
Where the numbered list itself is stored (part 2 or part 3) is NOT known.

**VTINIT's string: a length byte, then the bytes (read 2026-12-07, fits both runs).** After part 5's
last entry (type 103, `C6 00 1B 00 4C 03` at 0x570) an area starts at byte 0x576 (`00 00 02 1B 5B 00 83 21
...`). At 0x576 + 2 x 0xFC = 0x76E stands `35` (53) followed by the 53 bytes VTINIT sends
(`ESC Q ESC [30;7;80l ... ESC [78l`). With the word at 0x4B4 raised to `FD` (one word later, 0x770) the
byte there is `51` (`Q`, 81): VTM then sent 81 bytes from 0x771, which is exactly the "starts at
`ESC [30;...`, runs on into `8D 55 8E 22 ...`" output measured above. So the part 4 word is a word offset
from 0x576 to a length-prefixed string. What fixes the base 0x576 (it is not a header word) and what the
`8n xx` words in that area are, are NOT known; the A7..AA sequence numbers do not point at the text of
their sequences there (`ESC [2J` etc. do not occur as plain bytes anywhere in the record).

**The sequence numbers are word offsets from 0x576 too, and each word there is "template + character"
(proved by edit 2026-12-07, type 103, probe VTPRC).** Word A7 from 0x576 (byte 0x6C4) is `86 32`, then
`87 30`, `87 31`, `87 32`, `88 35` for A8..AB. Read as: the low 7 bits of the first byte pick an output
template from part 5's `C6`/`C8` entries, counting the first of them (`C6 00 1B 00 4E 03`, ESC N) as 3;
the second byte is the character put where the template has its `03` element. So 6 = `ESC [ . J`,
7 = `ESC [ . K`, 8 = `ESC [ . i`, giving `ESC [2J`, `ESC [0K`, `ESC [1K`, `ESC [2K`, `ESC [5i` - the
measured sequences. Edits, table restored after each: byte 0x6C5 `32` -> `33` made VTCSCR send
`ESC [3J`; byte 0x6C4 `86` -> `87` made VTCSCR send `ESC [2K`; nothing else changed. The template
numbering (first `C` entry = 3) fits these three templates; what templates 0-2 are, and the other
first-byte values in that area (`83`, `84`, `85`, `89`, `8A`-`8E`, `92`, `93`), are NOT checked yet.

**The VT100 record (type 6) uses the same numbers, with plain strings (proved by edit 2026-12-07).**
Its part 4 (byte 0x420) has, after the cursor words `00 05 E6 48`, the words `00 4C 00 07 00 09 00 0C 00 0F
00 11 00 14` - the same places as type 103's `FC A5 A6 A7 A8 A9 AA`. Counted as words from byte 0x4F8
they land on length-prefixed plain strings: `4C` -> 0x590, `0F` then the 15 VTINIT bytes
(`ESC < ESC [?3l ESC = ESC ( B ESC ) 0`); `0C` -> `04 ESC [ 2 J`; `0F` -> `03 ESC [ K`; `11` -> `04 ESC [ 1
K`; `14` -> `04 ESC [ 2 K` - exactly what VTINIT, VTCSCR, VTCEOL, VTCBOL and VTCLIN send on type 6. Edit:
byte 0x519 (`K` of `03 ESC [ K`) -> `L` made VTCEOL send `ESC [L`; table restored. So an entry in this
area is either a length byte and plain bytes (type 6, and type 103's VTINIT string) or a word with the
top bit set naming a part 5 template and its character (type 103's clear sequences). What fixes the base
(0x4F8 on type 6, 0x576 on type 103) is NOT known.

**The base is counted from part 5 (edits 2026-12-07, type 6, probe VTPRB, table restored after each).**
Header word 5 (part 5) moved one word later (`0223` -> `0224`) made VTINIT's string start one word later
(`ESC [?3l ESC = ...`, the leading `ESC <` gone, then running on into other bytes) - the base moved with
part 5. Raising the low byte of each of part 5's six head words (0x447, 0x449, 0x44B, 0x44D, 0x44F,
0x451) by one changed nothing. The base is 0x59 words after part 5 on type 6 and 0x56 words after it on
type 103; what sets that distance is NOT known (the high bytes of the head words and the key entries'
own lengths are not tested).

**Byte 0x13 turns the control-key list on (proved by edit on both types 2026-12-07).** Unedited, type 103
returns control keys raw (Control-A 1, backspace 8, Control-X 24, DEL 127) and editing its word at part 0
+ 6 + 1 changes nothing; type 6 maps backspace to 127. Byte 0x13 of the record is `1F` on type 6 and `00`
on type 103. Type 6 with byte 0x13 = `00`: backspace came back as 8 (raw). Type 103 with byte 0x13 = `1F`:
Control-A gave 159, 15 and backspace 159, 22 - exactly the `00 xx` rule applied to type 103's own words
at part 0 + 6 + code (`00 1D`, `00 2B`). So control codes up to byte 0x13 are looked up in part 0's list
and the rest pass raw (GUESS for the exact bound: "code <= byte 0x13"; only 0 and 0x1F were tried).
Tables restored after each edit.
Both bases start with a zero word (`00 00`), but VTM does not find the base by looking for it: setting
type 6's zero word at 0x4F8 to `00 01` changed nothing (VTINIT, VTPCUR, VTCEOL as before). On type 6
the bytes between the last part 5 entry (0x4D8) and the base are more length-prefixed strings
(`01 ESC`, `03 ESC O M`, `04 ESC ESC O M`, `03 ESC [ U`, `03 ESC [ Z`, `02 ESC TAB`, `02 ESC H`,
`03 ESC [ g`); what reads them is NOT known.

**Byte 0x24 of the record sets the base (proved by edit on both types 2026-12-07).** A sweep flipping
bit 0 of each type 6 byte 0x0E-0x37 with the output probe VTPRB (table restored after each) changed the
output for three bytes only:

| byte | change | effect |
|---|---|---|
| 0x0E | `00` -> `01` | every cursor move one row lower (`ESC [2;1H`, `ESC [6;10H`) |
| 0x0F | `00` -> `01` | every cursor move one column further right, and VTCEOL sends 71 spaces instead of `ESC [K` |
| 0x24 | `54` -> `55` | VTINIT's string starts one word later - the base moved one word |

Byte 0x24 is `54` on type 6 and `51` on type 103; the base is 0x59 and 0x56 words after part 5, so on
both: base = part 5 + byte 0x24 + 5 words. On type 103, byte 0x24 `51` -> `52` also made VTINIT's string
lose its leading `ESC Q` (one word later), as predicted. Where the 5 comes from is NOT known (it fits both
records). Bytes 0x0E and 0x0F look like a row and a column added to every cursor position (GUESS for
their full meaning; why a column offset turns VTCEOL into spaces is NOT known).

How each program reads where VTINBT puts the key differs per machine (ND-500: the top byte of the
32-bit word, measured; ND-100: the whole word, measured 2026-08-25 by ndchat's KEYPROB). ndchat keeps
that in one include file per machine (`src/include/<target>/VTKEY.DEFS`); the PLANC library has to
return the code in a form that is the same on every target.

## What has to be found next

1. **The key echo** (BUGS P35): fixed 2026-12-09. The byte read after a key word 80 1F is read with
   break 0 and echo -1, as the real VTINBT; the echo now equals the real VTM's (`z` on type 103, none
   on type 6) and `screen_gate` compares it.
2. **Record fields still not tied to code:** mostly closed 2026-12-09, see "The record read through
   VTINTER's word 6" below: the `04 x` element, the "+ 5" and the first place 6, part 3, and the bytes
   0x1F, 0x22 and 0x24; part 4's functions 13-18 (VTWRIT, VTWRIT, VTEXIT, VTAINF, VTLAMPS, VTFUNC only),
   part 2 (the input value list) and header word 0 (VTITTCM) closed 2026-12-09, same section. Still
   open: when VTWRIT sends steps 13 and 14; what VTAINF's 6 bytes mean; how a program sets the output character set
   (VTAOCSN) on the ND-500; and what a part 3 word with a first byte other than 00, 04 or 80-FF sends
   (measured, no single rule yet: see "VTWRIT, every byte" below). The `&` is the cell VTSUBST (closed).
3. **What the shorter TDV records of the D file leave out:** closed 2026-12-09, see the same section.
   Our library reads both files through the offsets; on type 103 the D record gave the same output as
   the real VTM (measured earlier).
4. **The echo and break calls of the unknown-type question on the ND-100**: closed 2026-12-09, see "The
   ND-100 VTM's monitor calls on SINTRAN K" below. Equal to the real VTMR except the D register of
   SetEcho and the table address (not known to matter, NOT VALIDATED). Since 2026-12-09 every key of the
   question is copied (`?`, `H`, `h`, ESC, Control-A, DEL, other keys, asking again), equal console text
   and calls on the real VTMR (BUGS P38). LF cannot be typed through the oracle: nd100x turns a LF from
   the console keyboard into CR (measured 2026-12-09, BUGS P38). A file with no record 999: `?` gives
   ERRETURN 10066B on both (measured, copied 2026-12-09).
5. **The ND-100 VTM's In8AndFlag read and its OutString / OutUpTo8Bytes choice**: both closed
   2026-12-09 (same section). Ours reads with In8AndFlag through `MONITOR_CALL('In8AndFlag', 1, n, buf)`,
   buf a BYTES: n gets T, buf(0) the byte (measured with the real PLANC-100; an INTEGER ARRAY element as
   buf gets nothing). Keys typed ahead come one per call on the real one too (SetBreak count 1). Left
   open in BUGS P38: registers SINTRAN does not read, and the InByte case of VTBREAD. MON1, MON3, MON4
   and MN310 are routines of PLANC-1BANK-F00:BRF (found 2026-12-09; their code in BUGS P38).

## The ND-100 VTM's monitor calls on SINTRAN K (read in VTMR:BRF and measured, 2026-12-09)

Measured with nd100x's `ND100X_GUEST_MON_TRACE=1` (one line per monitor call a level-1 program gives,
with the registers, and one with the registers it got back), set in the environment of
`tools/oracle/planc100-oracle.sh` (the trace goes to the run's `emulator.err`, kept with `ND100_KEEP=1`).
Probes: SCROUT and the four-key loop of SCRKEY, each built once with the real VTMR (VTMR, VTMDATA,
VTMARR, MON-CALL-1B-A00) and once with this library; types 103 and 7, console.

**Output (VTOPSTR, VTMR:BRF unit 77, words 114B-371B; VTWBUF unit 72 calls it with VTDEVNO).**
VTMN162 is the A register CheckMonCall (312B) gives back for call 162B (unit 68, words 1210B-1215B).
VTDEVNO is the device ExecutionInfo (143B) gives (unit 68, word 1232B): 1 on the SINTRAN K console
(measured). VTOPSTR picks:
- OutString (162B) only when the write is longer than 600B (384) bytes AND the device is not 1 AND
  VTMN162 is not 0 AND the device type (VTOUTYP, from GetDeviceType 263B; 7 for another device) is at
  most 3;
- else OutByte (2B) for a write of one byte, or for every byte when the type is above 3;
- else OutUpTo8Bytes (22B), 8 bytes per call. A 0 byte ends the group early (22B stops at a 0 byte)
  and is then sent alone by OutByte.
Measured: on the console the real VTMR made only 22B calls for SCROUT (65 calls, type 103). Ours now
does the same (`OUT162=2` in `src/planc/runtime/screen-planc/100/VTFILE.DEFS`): the same 65 calls in the same
order, every one with the same bytes up to its 0 byte (the bytes after a 0 are left-over memory and are
not sent). Our writes are at most 256 bytes on device 1, so the OutString case never comes up. The
unknown-type run (type 7, answer 103) gives the same: the question as six 22B calls, each digit echoed
by one OutByte, on both, and equal program output.

**Key reads (VTBREAD, unit 42).** Before each read: SetBreak (4B) with T=1, A=5 (strategy), D=1
(the character count, the routine's fourth parameter, word 52B) and SetEcho (3B) with T=1, A=5, D=177B.
Then In8AndFlag (310B) with T=1; each answer here held one byte in the top byte of A and T=100001B
(`a` came as 160400B, CR as 106400B, typed 0.5 s apart). Read in the code and run (2026-12-09, fourth round): the read is VTBREAD's inner routine at word 0B; it uses InByte (1B) in place of 310B when the input device type is above 3 (VTINTYP when the device is VTDEVNO, else 7) or VTEXECM is 2 or 1 (words 67B-101B). VTINBT's mode does NOT choose the read (an earlier note here said mode 1 did): mode 1 only sets SetBreak's strategy to 7 and SetEcho's to -1 (measured on the real VTMR: 4B A=7, 3B A=-1, then 310B). The InByte loop (words 153B-345B) is not read through (BUGS P38). Ours: SetBreak now passes the count 1 (D=1, measured equal); before,
D held whatever was left there. Still different: SetEcho's D (ours left-over), one table for both calls
where the real passes two (strategy 5 uses no user table by the SetBreak call's YAML in ndmonlib - the
manual's word, not measured here).

Read in VTMR:BRF unit 42 with BRF-LINKER's code listing (2026-12-09): VTBREAD does not give MON
instructions itself, it calls the PLANC runtime routines (PLANC-1BANK-F00:BRF, not MON-CALL-1B-A00) MON4 (table VTBBRKV), MON3 (table VTBECHV)
and MN310. MON3 gets the table as an array with top index 177B (words 40B-53B: `SAA 177` before the
table address), which is the D=177B seen in the trace. MN310 gets the device and a BYTES piece of
VT1INBU, 1 byte long (word 372B sets the length 1). Measured: typed "abcdefg" and RETURN in one write,
the real VTMR makes one 310B call per key, each giving one byte, T=100001B. Since 2026-12-09 ours reads
with `MONITOR_CALL('In8AndFlag', 1, n, buf)`, buf a BYTES (measured with the real PLANC-100: n gets T,
buf(0) the byte with parity; an INTEGER ARRAY element as buf gets nothing): SCRKEY on type 103 gives
the same 4B, 3B, 310B calls in the same order with the same answers and the same output as the real
VTMR. Registers left different: X (table and buffer addresses), SetEcho's D, A and D on entry to 310B.

**The unknown-type question (VTINIT, unit 68, words 1610B-2030B).** After the 48-byte question:
SetEcho T=1, A=-1, D=177B; SetBreak T=1, A=0, D=1; then InByte on device 1 for each character (AND 177B).
Read in the code (the unit's words put through nd100-dis, words 1637B-2030B, 2026-12-09): CR or LF ends
the number; a digit: number * 10 + digit, echoed by a one-byte write; `?`, `H` or `h` set the number to
999, look it up as a type (the routine at word 201B) and write the whole record (in DDBTABLES-D and -E the
record of type 999 is the list of types ending "What is your terminal type?  "), then set the number to 0
and give SetEcho and SetBreak again; ESC: ERRETURN 10041B (`LDA` of word 2014B, then 5ERET); Control-A or
DEL: BEL when the number is 0, else `^` and number / 10; any other key: BEL. At CR: a number below 0 or
from 400B (256) up writes the 48-byte question again without a look-up (word 2017B holds 400B; "600B"
written here before was wrong); a smaller number is looked up, and one not found asks again too.
Run on the real VTMR and ours (type 7, 2026-12-09, equal console text and calls for every input):
`1x03`, `15<DEL>03`, `999`, `?|103`, `H|103`, `h|103`, `5|103`, `255|103`, `256|103`, `300|103`,
`383|103`, `384|103`, `^A103`, `<DEL>103` (BEL), `0<DEL>103` (BEL: the test is on the number),
`10<DEL>03` (`^`), ESC (ERRETURN 10041B with MON 71B given first; without it SINTRAN takes ESC as the
break key on both). LF is not run: nd100x turns every LF from its console keyboard into CR before the
guest reads it (src/frontend/nd100x/nd100x.c; the input trace shows K 012, Q 015), so InByte gives CR.
A file whose index has no type 999 (measured 2026-12-09 with an edited SYSTEM DDBTABLES-D:VTM): `?` ends
VTINIT in ERRETURN 10066B on the real VTMR and ours (unit 68 words 241B-346B and 721B; the type 999
entry also ends every look-up, words 255B-266B).

**VTINIT's first calls on the console (read and measured 2026-12-09).** The real VTINIT makes 312B
(A=162B), 143B, 13B (device 1), 16B, 50B: no 262B and no 263B when VTDEVNO is 1 (unit 68 words
1277B-1303B). VTEXECM, VTINPNO and VTDEVNO are 143B's A, T and D (MN143 in PLANC-1BANK-F00, unit 101).
Read with nd100-dis (unit 68; "AFR a,b" adds a to word b-1): execution mode 3 keeps the old VTINPNO and
VTDEVNO; mode 1 or 2 sets VTINPNO to 1, any other mode gives ClearInBuffer on VTINPNO (1247B-1264B);
VTDEVNO 100B-177B sets VTOUTYP to 7, VTDEVNO 1 goes on at 1434B, any other to the 262B/263B code
(1265B-1433B); VTINTYP = VTOUTYP when VTINPNO = VTDEVNO, else 7 (1434B-1444B); VTOUTYP 1-3 gives 16B on
VTDEVNO (1447B-1472B), else VTOUTYP = 7 and mode 3 gives ERRETURN 10070B. The console reaches 16B because
VTOUTYP keeps VTMDATA's start value 1 (VTMDATA:BRF: VTDEVNO 1, VTINPNO 177777B, VTOUTYP 1, VTINTYP 1,
VTEXECM 0). Ours now makes the same calls in the same order (type 103, measured: 312B back A=77532B, 143B
back A=0 T=1 D=1, 13B T=1, 16B T=1, 50B; equal console text). The 262B/263B code and the code at word
2105B are refused (status 9), the InByte loop too (BUGS P38).
6. **The higher-level screen routines** (BYTDIS, FRAME, BLANKSCREEN, ...): not now (owner, 2026-12-07:
   VTM first).

## The record read through VTINTER's word 6 (read in VTMR:BRF and measured, 2026-12-09)

Code read in `(SYSTEM)VTMR:BRF` (the ND-100 VTM; unit numbers from `brfdump`, word addresses octal,
words written low byte first for `nd100-dis` as in "The reader" below). Measured with the real ND-500
VTM (COBOL-85-LIB) in a sintranx of its own (type 103, E file), probes built with nd-lang's planc and
ndlink as in `tests/screen`.

**What VTINIT copies out of the record (unit 68, words 2111B-2267B).** The six header words go into
cells: word 1 (part 1) to VTITTSM, word 2 to VTITTVM, word 3 (part 3) to VTOTTCM, word 4 (part 4) to
VTOTTFM, word 5 (part 5) to VTOTTVM, and word 0 (part 0) to VTITTCM (read 2026-12-09: words
2105B-2133B load VTDDB + 0 .. VTDDB + 5 and store them in VTITTCM, VTITTSM, VTITTVM, VTOTTCM, VTOTTFM,
VTOTTVM in that order). Then single bytes, counted from record word 6 (byte 0x0C):

| record byte | cell | type 103 | type 6 | what is known |
|---|---|---|---|---|
| 0x0C | VTPHYLI | 25 | 24 | lines |
| 0x0D | VTPHYCO | 80 | 80 | columns |
| 0x0E, 0x0F | VTPHYYO, VTPHYXO | 0, 0 | 0, 0 | row and column added to every cursor move (measured 2026-12-07) |
| 0x12, 0x13 | VTLOTRI, VTHITRI | 0, 0 | 0, 31 | the control codes looked up in part 0 (0x13 measured 2026-12-07) |
| 0x16, 0x17 | VTLOLGO, VTHILGO | 0, 255 | 0, 255 | not tested |
| 0x18, 0x19 | VTLOTRO, VTHITRO | 0, 31 | 0, 31 | control codes on output (see part 3) |
| 0x1F | VTEXTRI | 0 | 0 | where the input range list is; 0 = none (VTBREAD tests it for 0, unit 42 word 2047B) |
| 0x22 | VTEXTRO | 15 | 15 | where the output range list is (see part 3) |
| 0x24 | VTOTTVO | 0x51 | 0x54 | added to part 5 to give the output base (measured 2026-12-07) |

VTINIT also sets VTAIFSN, VTAICSN and VTAOCSN to 1 (unit 68, words 2356B-2363B).

**Every function number is read at record word 6 + n.** VTINTER (unit 76) loads T with the address of
VTDDB plus 6 (words 15B-17B) and reads byte 2n there: a function number n names record word 6 + n.
VTEXRAN (unit 78) and VTINFO read their bytes the same way. The callers add a part offset to a step:
VTCLLIN gives VTOTTFM + 10B (part 4 + 8, word 6 + part 4 + 8 = byte 0x4C0 on type 103, VTCLIN's word, as
measured), VTSPBK gives VTOTTCM + 10B, and VTBREAD gives VTITTSM + the key's place (unit 42, words
2005B-2013B and 2110B, then the VTINTER call at 2144B). So:

- **The first key place 6** is this 6: place 0 would be record word 6 + part 1, so the measured places
  ("ESC [nn_ at part 1 + 0x4C + 2n") count from part 1 + 6 words. The same holds for the control list
  (part 0 + 12 bytes) and for part 5's entries, which start 12 bytes after part 5.
- **The "+ 5" of the output base:** VTINTER words 107B-117B take the second byte b of a function word and
  read at (b + VTOTTVM + VTOTTVO - 1) words from record word 6, that is record word part 5 + byte 0x24 +
  5 + b. The 5 is the 6 of the reading base, less 1 because b counts from 1. This fits the measured
  VTINIT string (type 103: 0x4CA + 2 x (0x51 + 5) = 0x576, plus 2 x 0xFC).
- **So the 6 "head" words of a part are the last 6 functions of the part before it.** The 12 bytes in
  front of part 5's key entries (type 103 `00 01 ee 6d 00 ed 00 f8 f9 00 01 00`) are part 4's functions
  13-18 (they are read at record word 6 + part 4 + 13 .. 18; SCROUT calls none of their routines, which is
  why its sweep of 2026-12-08 saw no change). The first 6 words of part 4 are part 3's last 6 places (see
  part 3 below), which is why D and E differ in exactly those 6 words of part 4.

**Part 4's functions 13-18: who reads them (read in VTMR:BRF and measured, 2026-12-09).** Every routine
that calls VTINTER with VTOTTFM + a fixed step was listed (units 38, 47, 51, 61, 62, 63, 68, 70, 74). The
steps are 0-1 VTPCUR, 2 VTINIT, 3-5 VTCLARE, 6-8 VTCLLIN, and for the last six:

| step | type 103 word (E) | routine (unit, words) | real ND-500 VTM, measured |
|---|---|---|---|
| 13 | `00 01` | VTWRIT (unit 47, 1227B-1245B), into VTPOSBU | VTFUNC(14) sends `ESC [`; with the byte made `03` it sends `ESC N !` |
| 14 | `ee 6d` | VTWRIT (unit 47, 1264B-1310B), after one byte stored behind step 13's | VTFUNC(15) sends `m`; with `6e` it sends `n` |
| 15 | `00 ed` | VTEXIT (unit 70, 20B-36B, only when VTOUTYP is 2 or 3; then VTWBUF) | VTEXIT and VTFUNC(16) send `ESC [1;2;3;4R ESC [66;62;80l` (value 237); with `ee` VTFUNC(16) sent what starts one word later (inside that string, read as a new count) |
| 16 | `00 f8` | VTAINF (unit 38, 40B-61B): the sequence goes into the caller's bytes, not to the terminal | VTAINF(buf) returned 6 and wrote `332 1 0 156 1 1` (octal) into buf; VTFUNC(17) sends those 6 bytes. What the 6 bytes mean is NOT known |
| 17 | `f9 00` | VTLAMPS (unit 74, 16B-37B): the first byte picks how lamps are sent (the code compares it with 167B-172B and jumps through a table) | VTLAMPS(2, 1) sent `ESC P L31 ESC \`. First byte `f8`: `025` (one byte 15h); `fa`: `ESC [3q`; `fb`, `e9`, `01`: nothing. VTFUNC(18) sends the second byte (`00`, with `41` it sent `A`) |
| 18 | `01 00` | no fixed step; only VTFUNC(19) | VTFUNC(19) sends nothing; with the second byte `05` it sent `ESC N #` |

VTFUNC (unit 61) is VTFUNC(n, k, f): it refuses n below 1 or above 20 and runs step n - 1, so any step
0-19 can be sent by number. The measurements used probe PA2F (VTINIT, then VTFUNC(14..19, k, 1), VTLAMPS(2,
1), VTAINF, VTEXIT, each behind a VTPCUR), type 103, E file, one table byte edited per run and the file put
back (compared equal) after each. When in VTWRIT steps 13 and 14 are sent (the flag tested at word 1224B)
was not read and not measured. Steps 13/14 look like the frame of an attribute sequence (`ESC [` .. `m`):
GUESS, NOT VALIDATED.

`src/planc/runtime/screen-planc/VTLIB.PLNC` has no VTFUNC, VTEXIT, VTAINF or VTLAMPS (and none of the ND-500 probes
calls them). They are not built.

**Part 2 is the input side's value list (read and measured, 2026-12-09).** VTBREAD (unit 42) is the only
reader of VTITTVM. For a byte from VTLOTRI to VTHITRI it calls VTINTER with function VTITTCM + byte (part
0); for a byte inside the input range list it uses VTITTCM + VTHITRI - VTLOTRI + the place from VTEXRAN;
for a key sequence VTITTSM + the place (part 1). Each call passes VTITTVM as the value base and the second
input buffer VT2INBU (words 2077B-2144B). So a key word `00 b` (second byte b, first byte below 80) sends
value b of part 2 into the input buffer, as part 5 does on output - without VTOTTVO. On type 103 part 2 is
32 entries `02 9f n 00`: a count of 2, then the codes 159 and n. Measured with SCRKEY on the real ND-500
VTM (type 103, E file, unedited key `ESC [68_` = 237 1, `ESC [81_` = 237 16 octal):

| edit (record byte) | `ESC [68_` gave | `ESC [81_` gave |
|---|---|---|
| none | 237, 1 | 237, 16 |
| 0x154 `01` -> `33` (entry 1, second code) | 237, 63 | 237, 16 |
| 0x153 `9f` -> `9e` (entry 1, first code) | 236, 1 | 237, 16 |
| 0x152 `02` -> `01` (entry 1, count) | 237 only (one code) | 237, 16 |
| 0x188 `0e` -> `40` (entry 14, second code) | 237, 1 | 237, 100 |

So the earlier rule "a word `00 xx` gives 159, then (xx + 1) / 2" is this table read through, not a rule of
the code: b counts words from 1 and each entry is 2 words. In the D and E files part 2 has that exact form
(`02 9f n 00`, entry n holding n) on types 53, 80, 83, 90, 93, 100, 103, 106; **types 110 and 113 do not**
(their entries start `02 9f 0e 00`, `02 9f 0c 00`, `02 9f 0d 00`, `02 9f 0b 00`), so there the second code
is not (b + 1) / 2 (read from the bytes; not run on a terminal of those types). Types 2, 3, 6, 121, 134,
135 have no part 2; 131 and 132 have one word `00 00`.

**How VTBREAD hands part 2's codes back (read in VTMR:BRF, measured 2026-12-09; built, BUGS P39).**
VTBREAD calls VTINTER with the function number, VTITTVM, the buffer VT2INBU (start 0, last 49) and
VT2INLE (unit 42 words 2133B-2145B). VTINTER (unit 76 words 103B-125B) reads value b at record word 6 +
VTITTVM + b - 1 (b counts from 1; value base 0 gives error 10053B); its first byte is the count and is
returned as the length. Count with bit 7 clear (words 400B-445B): the count bytes after it are copied into
the buffer, error 10056B if more than 50; count with bit 7 set: another path (words 127B-375B, uses
VTOTTVM, not read through). Back in VTBREAD the length goes to VT2INLE; 0 or less goes back to the read
(words 2154B-2156B, then 2477B to 734B: the next key is read); else byte VT2INX = 0 is the code and VT2INX
moves on. On each later call words 742B-754B hand back VT2INBU(VT2INX) while VT2INX < VT2INLE, before
any read. Every such code then goes through the echo check (words 2251B-2440B, table VTBECHT): measured,
a queued code 63B made the VTM send `3` itself in a one-byte OutputString; 0 and 237B sent nothing. VTIECH5
(unit 68 words 60B-77B, bit 15 of word c/16 is code c) leaves 40B-175B to echo; that VTBECHT holds that
table here is NOT VALIDATED beyond these three codes.

Measured with SCRKEY on the real ND-500 VTM (type 103, E file, the keys of golden/SCRKEY.103):

| value 1 (record bytes 152h-155h) | `ESC [68_` gave |
|---|---|
| `03 9f 33 00` | 237, 63 (and `3` sent by the VTM), 0 |
| `00 9f 01 00` | nothing; the call returned the next key (`a` after `ESC [42_`) |

Both are in `tests/screen/gate.sh` (SCRKEY p2 and p2z).

**The `04 x` element of a key entry is a condition on VTAIFSN (read and measured).** VTBREAD's entry
loop (unit 42, words 1307B-1437B): an entry byte with bit 7 clear ends the list; bit 6 set (the `C6`/`C8`
output templates) skips the entry without counting places; else the low 6 bits are the length. For an
element `04 x` the code compares x with the cell VTAIFSN (word 1366B-1400B); not equal marks the entry
as failed. A failed entry still adds its places to the count (words 1645B-1651B), so the next entry's
places do not move. VTAIFSN is set to 1 by VTINIT and changed only by VTAIFC (unit 46): VTAIFC(a, b)
stores a in VTAIFSN and b in VTAICSN, each only if it is not 0, and returns 0.

So type 103's first entry `8C 04 02 ...` (`ESC [` 50..81 `_` at places 6-37) is used only after
VTAIFC(2, ...). With the file as it is, it fails, its 32 places are still counted, and `ESC [n_` decodes
through the second entry at place 38 + n. The earlier reading "with 02 the entry takes its places after
82 others" was wrong: 88 = 6 + 82 is the same word as 38 + 50, by chance. Measured 2026-12-09, real
VTM, unedited table, probe calling VTINIT, VTAIFC(2, 0) (status 0), then VTINBT: `ESC [50_` gives
237 17, `ESC [68_` 260, `ESC [81_` 256, `ESC [00_` 232, `ESC [13U` 0 (octal) - the same codes as the
edit of the `02` to `01` gave on 2026-12-08 (`ESC [50_` 204 -> 237 17, `ESC [68_` 237 1 -> 260, `ESC
[81_` 237 16 -> 256). The `04` itself set to 01 or 03 made every key give code 0 and status 10055
(2026-12-08): another tag value is not a condition; what VTBREAD does with tags other than 0-4 is not
read. On type 103 the `04 02` entry is the TDV keys 50-81 as a second function set, one code each
(words 6-37 of part 1) instead of SHIFT-FUNK + n.

**Part 3 is VTWRIT's output table for control codes and 8-bit characters (read and measured).** VTWRIT
(unit 47, words 1477B-1636B) calls VTEXRAN(c, VTEXTRO, VTAOCSN). VTEXRAN reads, from record word 6 +
VTEXTRO, a list of groups: a count byte, then that many (low, high) byte pairs; 0 ends the list. It
returns the place of c within group number VTAOCSN, counted from 1 (places of earlier groups included:
read in the ND-500 VTEXRANGE and measured with probe SCRGRP, see "Output character groups" below;
0 for group 0 and past the last group). VTWRIT adds VTHITRO - VTLOTRO + 1 (32,
the control codes) and sends function VTOTTCM + k - 1 through VTINTER: record word 6 + part 3 + k - 1.
Type 103, E file, list at byte 0x2A, group 1: `9D-C9 CB-D5 D7-E9 EB-F5 F7-FE`.

Measured 2026-12-09 (probe: VTINIT, VTPCUR(5,10), then for each character VTWRIT of `|` and VTWRIT of
the one character, VTWBUF): 1, 7, 37B and 177B came out as `&`; `A` as `A`; 200B, 234B and 312B as
nothing; 235B as `FF FF 80`, 236B as `ESC [80h`, 240B as `ESC N 8`, 311B as `I`, 313B as `K`, 376B as
`ESC A )`. Every part 3 word set to `80 xx` with xx = 21 + its word number: 235B gave the code of word
38 of part 3, 236B word 39, 240B word 41, 311B word 82, 313B word 83, 376B word 131 - exactly
6 + 32 + place in group 1. The control codes and `A` did not change, and an edit of the words for
codes 1 and 7 (bytes 0x1D5, 0x1E1) changed nothing: on the ND-500 VTWRIT sends a control code as `&`
and does not use part 3 for it. Where the `&` comes from is NOT known (VTMDATA has a cell VTSUBST, not
read). The probe's VTAIFC(0, 2) changed nothing in the output, as the code says (VTAIFC sets the input
cells, not VTAOCSN). VTWRIT sets VTAOCSN from the byte of the text that follows the byte held in
VTACI (unit 47, words 1105B-1116B; read in the ND-500 code and measured, see "Output character groups"
below).

**VTWRIT, every byte (read in unit 47 and unit 76, measured 2026-12-09).** Probe `tests/screen/SCRCHR.PLNC`
(every byte 0-377B, each one VTWRIT call after a `|` of its own), real ND-500 VTM, types 103 and 6. The
code, unit 47 words 1416B-1636B, for a byte c:

- words 1416B-1435B: if VTHILGO (record byte 17h) is below 177B, c := c AND 177B; c below VTLOLGO (16h)
  or above VTHILGO ends the call with status 10032B (all records of DDBTABLES-E have 0 and 255);
- words 1443B-1454B and 1543B-1556B: c from VTLOTRO to VTHITRO (bytes 18h-19h, 0-37B), or c = 177B,
  with the frame word B-171 equal to 4 or 5: the cell VTSUBST goes into the output. VTINIT sets
  VTSUBST to 46B `&` (unit 68 word 2332B). Measured: all 33 bytes give `&` on both types. B-171 is
  the mode, VTWRIT's second argument: read in the ND-500 VTWRIT, where the same test (code address
  80017F1h in probe SCRGRP) compares frame word b.18 with 4 and 5, b.14 being the device (compared
  with 1 at 80014BDh) and b.1C the text (read at 8001550h). The probe passes mode 4. With B-171 not 4 or 5 the code takes part
  3 word c (c + 1 - 1) for a control code, and sends 177B itself; not measured;
- words 1455B-1510B: c at or above VTEXRGL is looked up with VTEXRAN(c, VTEXTRO, group); the group is
  1 for 200B-237B and VTAOCSN for the others. VTEXRGL is the lowest low byte of all groups, at most
  177B (unit 68 words 547B-614B; the 177B start only when VTOUTYP is 1-3, words 2367B-2377B);
- words 1511B-1535B: not found and c below 177B: c itself; 200B-237B: nothing; 240B-377B: VTSUBST.
  Measured: 200B-234B nothing on both types; 312B, 326B, 352B, 366B, 377B (not in type 103's group 1)
  `&`; type 6's group 1 is `9D-FE`, so only 377B gives `&` there;
- found at place k: VTINTER(VTOTTCM + 32 + k - 1, VTOTTVM + VTOTTVO, ...). VTINTER (unit 76 words
  0-102B): first byte with bit 7 set sends the second byte; else a second byte b other than 0 sends
  output entry b (record word part 5 + byte 24h + 5 + b); a second byte 0 sends nothing, except
  first byte 7 (a special case) and bit 6 (error 10033B). The first byte, AND 177B, is returned to
  VTWRIT, which stores it as VTPREVE (words 1640B-1764B); on the ND-500 it moves the cursor (see "Several bytes in one call" below).

Measured against the words: every `81 xx` sent xx; every `00 b` and `04 b` sent entry b (type 103: 92
words, e.g. `04 1a` -> entry `83 38` -> `ESC N 8`, `00 b3` -> `ESC [80h`; type 6: `00 47` -> `0E 10
80`). The first bytes the ND-100 code does not explain, measured on the ND-500 with edited words:

| type | first byte | sends |
|---|---|---|
| 103 | 05 (`05 5c`, 235B, as in the file) | entry b + 256: `03 FF FF 80` at entry 15Ch |
| 103 | 05 (`05 1a`, edited) | entry 11Ah (`8E 24` -> `ESC D $`) |
| 103 | 01, 02 (edited) | nothing |
| 103 | 00, 0C (edited) | entry b |
| 6 | 01 (in the file: 240B, 244B, ... 360B) | entry b (e.g. `01 22` -> `8E 7E` -> `0E 7E 0F`) |
| 6 | 05 (edited) | entry b |

**The ND-500 code (read 2026-12-09).** A probe linked by ndlink against COBOL-85-LIB:NRF (`ndlink -v`
names where each module lands) was disassembled with `nd500-dis -a -S 1 -s START -l END`. Module
VTINTERPRE (byte offsets from its start):

- 19h-29h: the first byte goes to a word cell F and, with the second, into a halfword H (first byte high);
- 2Ah-EAh: if the cell VTINIT sets to 1 when record byte 25h is 1 (VTINIT: `by comp2 record(0x0C+0x19), 1`)
  is 1, F bit 7 is clear, and the function number lies strictly between part 3 and part 4 (cells loaded
  from record words 3 and 4): the entry is H AND 3FFh, and F keeps bits 7-6 with the others moved
  (bit 6 set: bit 4 := bit 5, bit 1 := bit 3; else bit 5 := 5, bit 2 := 3, bit 3 := 4, bit 0 := 2);
- else (ECh-F8h): the entry is the second byte alone;
- F bit 7 set: the second byte is sent; entry 0: F = 7 sends BEL by VTOPSTRING, bit 6 is error 10033B,
  else nothing; else the entry at output base + entry - 1: first byte bit 7 clear = that many bytes, set =
  template (byte AND 177B), walked from record word 6 + part 5, entry 0 first, each length (AND 77B)
  rounded up to even; elements 00 c, 03 (ch), 01 x y (ch), 02 x y (two digits of ch), 04 x (nothing),
  others error 10055B;
- at the end F AND 177B is handed back.

Record byte 25h in DDBTABLES-E: 1 on types 90, 93, 100, 103, 110, 113; 0 on the others (6 included).
Module VTWRIT, bytes 890h-89Eh after the call: if the first byte made is 377B and the answer is 0, the
count is set to 0 (nothing sent for that character). Measured with edited copies of the table, byte 235B
on type 103: `01 1a` sends entry 11Ah (`ESC D $`), `01 5c` nothing, `02 1a` nothing (entry 21Ah lies past
the record). With the file as it is, SCRCHR now writes every byte (golden from the real VTM). What is
still open: BUGS P37.

**Element 02 and entry 0, measured 2026-12-09.** VTINTERPRE bytes 22Fh-277h for element 02 x y: the byte ch
is divided by 10 twice (`w2 udiv`), the first result plus 30h is stored at the output count, the second
plus 30h after it, then the element is 3 bytes long (`add2 ...,3`). Measured with SCRCHR on type 103 and
edited copies of DDBTABLES-E (gate cases in `tests/screen/gate.sh`):

| edit (file bytes) | the real VTM sent |
|---|---|
| t02: template 3 `c6 00 1b 00 4e 03` -> `c6 00 1b 02 4e 03` (3BBDh) | `ESC 5 6` for entry `83 38` (ch 56); `ESC 6 9` for ch 45h |
| t02c: t02 and entry 1Ah `83 38` -> `83 c8` (3C6Fh) | `ESC D 0` (ch 200: '0' + 20, '0' + 0) |
| e07: byte 235B's word `05 5c` -> `07 00` (38D6h) | nothing, and no BEL (no other monitor call either); NOT entry 0 - the 10-bit entry is 300h, past the record (corrected below) |
| e40: the same word -> `40 00` | nothing for that call |

So the digits are tens then units, with no limit on the first. On type 103 the word is on the 10-bit path:
`07` becomes F = 1 after the bit moves (bit 0 := bit 2), so the BEL test, which reads F, does not fire;
`40` stays F = 40h, bit 6, error 10033B (the status is not in the MON log, so not seen). F = 7 on the
second-byte path (type 6) is not measured. Correction (2026-12-09, later): on the 10-bit path the entry
is the word AND 3FFh, so `07 00` names entry 300h, past the record, and `40 00` entry 0; the e07 run
says nothing about entry 0.

**Several bytes in one call; the cursor move (VTPREVE), read and measured 2026-12-09.** Module VTWRIT
(byte offsets from its start; code address = offset + 8000D99h in the SCRMUL probe linked by ndlink):
the frame word B+5Ch is the byte's answer F: 1 before every byte (756h), 0 for 200B-237B (7E3h),
VTINTERPRET's answer for a part 3 word (88Ch). After the bytes are buffered it is kept in cell 1D78h,
VTPREVE (93Dh). The local routine at FBh-465h turns F into a column move (F AND 7 or F AND 3 with a
sign, the line move from bits 5-3; which form goes with which bit-6 value is not settled), checks the
edge (width + 1, one less on the last line, 10Dh-139h), and adds the move to the cursor (3EDh-3F8h).
A byte that made no output does not move (8A0h-8A2h). An answer that differs from a non-zero VTPREVE
makes VTWRIT flush its buffer first, which only splits the monitor calls.

Probe `tests/screen/SCRMUL.PLNC` on the real VTM (status shown as a 'Z'/'N' mark):

| case | type 103 | type 6 |
|---|---|---|
| `A 235B B` col 1 | `A FF FF 80 B`, Z | `A 0E 10 80 B`, Z |
| twenty 236B col 70 (answer 0) | twenty `ESC [80h`, Z | twenty `ESC =`, Z |
| `ABCDEFGHIJ` col 75 | `ABCDEF`, N | `ABCDEF`, N |
| four 235B col 78 (103: answer 1) | three `FF FF 80`, N | four, Z |

So a byte that would leave the cursor past column width + 1 is not sent and ends the call, the bytes
before it are sent. VTWRIT in VTLIB.PLNC copies this for answers 0 and 1 (BUGS P37 for the rest).

**Output character groups (VTAOCSN) and the legal output range, read and measured 2026-12-09.** Code
addresses in probe `tests/screen/SCRGRP.PLNC` linked by `ndlink -v` against COBOL-85-LIB:NRF (VTINIT at
80002EDh, VTWRIT module at 8000FE6h, VTEXRANGE at 80026EEh), disassembled with nd500-dis:

- VTINIT stores 91h (221B) in VTACI (8000DA3h), 90h in the cell at 8001B94h, and 1 in VTAOCSN
  (8000DDBh). Nothing else in the probe writes VTACI;
- VTWRIT, for each byte, first: if the frame mark b.7C is set, the byte becomes VTAOCSN and the mark is
  cleared; else a byte equal to VTACI sets the mark (8001555h-800156Eh). Neither byte is sent or moves
  the cursor. The mark is cleared at the start of each call (8001533h);
- then modes 3 and 5 take another path (8001571h), and a byte after 220B (mark b.78) another path again
  (80015CEh); neither is read;
- the legal output range (8001712h-8001739h): VTHILGO 177B or less takes the byte AND 177B; a byte below
  VTLOLGO or above VTHILGO returns 101Ah (10032B) at once, with no flush;
- the look-up (800175Ah-800179Ah): no look-up when c is below VTEXRGL, VTEXTRO is 0 or VTAOCSN is 0;
  else the group is 1 for 200B-237B and VTAOCSN for the others;
- VTEXRANGE(c, list, g): walks the groups, adding the size of every pair of the groups before g
  (800275Fh), and in group g the pairs before c's pair and c - low + 1 (800276Eh); 0 when c is not in
  group g or the list ends first.

The groups of DDBTABLES-E (places counted from 1):

| type | group 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| 103 | 9D-C9 CB-D5 D7-E9 EB-F5 F7-FE (1) | A0-C5 D5-EB FA-FE (95) | A0-EA (161) | A9-BC C3-C4 CA-CE D8-D9 (236) | A0 (265) | A1-A8 AB B0-B8 BB-CF E0-FE (266) |
| 6 | 9D-FE (1) | A0-CC D3-EB FA-FE (99) | A0-EA (174) | A0 (249) | A0 (250) | A0-BF D3-FE (251) |

Probe SCRGRP on the real VTM (one VTWRIT call per case, the group stays from call to call):

| case | type 103 | type 6 |
|---|---|---|
| `A 221B 2 B 240B 312B C` | `A B ESC N 8 & C` | `A B 0E 7E 0F ^ C` |
| `235B D` (group 2) | `FF FF 80 D` (group 1 for 235B) | `0E 10 80 D` |
| `221B 0 240B 235B E` | `& E` | `& E` |
| `221B 9 240B F` | `& F` | `& F` |
| `221B 221B 240B G` | `& G` | `& G` |
| `221B 1 H 221B` | `H` | `H` |
| `2 240B I` (next call) | `& ESC N 8 I` | `& 0E 7E 0F I` |
| `221B 3 240B 250B 221B 1` | `ESC N 8 ESC B 2` | `0E 7E 0F O` |

All with status 0. Probe `tests/screen/SCRLGO.PLNC` on type 103 with the record's bytes 16h-17h edited
(file bytes 36DAh-36DBh): range 00-7E: `A 301B B` sent `A A B`, status 0; `C 377B D` sent nothing,
status 10032B; `E 7 F` sent `E & F`. Range 20-FF: `E 7 F` and `G 37B` sent nothing, status 10032B.
VTWRIT in VTLIB.PLNC copies both (BUGS P37 for what is still open).

**VTWRIT's mode and the byte 36B, read and measured 2026-12-09.** Code addresses in probe
`tests/screen/SCRMOD.PLNC` linked by `ndlink -v` against COBOL-85-LIB:NRF (VTWRIT module at 8000FE6h,
VTEMBD at 8001E34h), disassembled with nd500-dis; data read from the DOM's data area:

- 80014E6h: the low byte of the mode (b.18) is compared with the byte 01 at data 8001250h; above it,
  or through the table at data 8001254h (8001529h for 0, 80014F4h for 1), every mode but 1 goes to
  the path of mode 4. Mode 1 (80014F4h): VTOPSTRING(device, text, n), then the return; the cursor
  cells are set to FFh (8001514h) only when the cell 8001E20h (from GetDeviceType in VTINIT) is 3 or
  less;
- 8001571h: modes 3 and 5 only: a byte equal to the cell 8001B8Ch (VTINIT: 1Eh, 8000D8Ch) sets the
  frame mark b.74; the next byte clears it, flushes (800158Dh) and calls VTEMBD, which returns 102Fh
  (8001E3Ch); the loop end returns that status (800192Eh);
- 80017F1h: a control code or 177B sends VTSUBST in modes 4 and 5 only; otherwise 177B is sent as it
  is with answer 0 (8001811h), and a control code c takes part 3 word c (8001829h).

Probe SCRMOD on the real VTM (cursor from the move VTCEOL sends after the call):

| case | type 103 | type 6 |
|---|---|---|
| `A 7 B 177B C 235B D` mode 0, 2, 3, 6 at col 10 | `A 07 B 7F C FF FF 80 D`, col 15, 0 | `A 07 B 7F C 0E 10 80 D`, col 14, 0 |
| the same, mode 5 | `A & B & C FF FF 80 D`, col 17, 0 | `A & B & C 0E 10 80 D`, col 16, 0 |
| the same, mode 1 | sent as it is, status 0, VTCEOL sent nothing | the same |
| `A 36B B C` mode 3 and 5 | `A`, col 11, 10057B | the same |
| `A B 36B` mode 5 | `A B`, 0 | the same |
| `A 1 B 37B` mode 0 | `A B`, col 12, 0 | the same |
| `A 220B B C` mode 4 | `A ESC [2;7m C ESC [2;7m`, col 12, 0 | the same |
| `A 220B 235B C` mode 4 | `A ESC [1;3;4;5;8m C ESC [1;3;4;5;8m`, col 12, 0 | the same |

With table edit lgA (range 00-7E) on type 103: mode 0 `A 7 B 177B` sent `A`, col 11, 10032B; `235B 236B
377B C` and `A B 377B C` sent nothing, cursor not moved, 10032B (with range 00-7E the bytes are taken
AND 177B, so 235B and 236B are control codes, `&` with answer 1 both: not a change of answer). VTWRIT in
VTLIB.PLNC copies modes 0 and 2-255 and the 36B mark; mode 1 stays refused (BUGS P37).

**The byte after 220B, and the flush rule, read and measured 2026-12-09.** Code addresses in probe
`tests/screen/SCRATR.PLNC` linked by `ndlink -v` against COBOL-85-LIB:NRF (VTWRIT module at 80012FBh,
so module byte = address - 80012FBh; VTPCUR at 8001D47h, VTINTERPRE at 800261Ch, VTOPSTRING at
80028EDh, MN104 at 8002BEFh), disassembled with nd500-dis; data read from the DOM's data area:

- the cell 8001D74h is record header word 4 (VTINIT 8000ED4h), part 4; 8001D70h is word 3, part 3. So
  the 220B path calls part 4's steps 13 and 14 (the table under "Part 4's functions 13-18" above);
- 80018E3h-8001A0Ch: the byte after 220B (frame mark b.78) clears the mark; VTINTERPRET of step 13
  writes into the common buffer 8001D30h (descriptor at data 800121Ch: address, length 0, room 31h),
  its length goes to 8001DE0h; length 0: on to the next byte (8001937h). Else the byte is stored at
  place L, VTINTERPRET of step 14 writes from place L + 1 (descriptor built at 8001962h-8001971h); its
  answer (byte cell 8001EBEh) must be 6Eh or 6Fh, else return 101Dh. `callg` through data 8001024h + 4 x
  answer: 6Eh -> 8001C65h, 6Fh -> 8001CDDh (6Dh holds FFFFFFFFh);
- 8001C65h: byte 0 -> '0' and the byte at place L + 1, length L + 2; else for each bit i set (bit 0
  first) '1' + i and ';', the last ';' replaced by the byte at place L + 1;
- 8001CDDh: byte 0 -> the byte at place L + 1; else the OR of the bytes at places L + 2 + i for each bit
  i set; length L + 1;
- then flush (8001761h), the frame words b.60, b.58, b.5C cleared, VTOPSTRING of the buffer with length
  8001DE0h (80019E5h), and when step 13's answer is above 0, MN104 (Hold) with that answer and 1;
- VTPCUR, after its range tests, sends the buffer when 8001DE0h is not 0 (8001E39h-8001E5Ah), builds its
  move from place 0 and clears 8001DE0h (8001F59h). So the 220B sequence is sent again by the next
  VTPCUR - in the probe, by the VTCEOL after the call;
- the flush rule: the edge routine (80013F6h) returns 100Fh when the byte's answer differs from VTPREVE
  (8001DD4h) and VTPREVE is not 0 (800148Eh-80014BDh); VTWRIT then flushes the bytes before the byte,
  moves the byte's bytes to the front and calls the routine again (8001BC9h-8001C14h); VTPREVE takes the
  answer of each byte buffered (8001C38h), and is cleared at the start of the call (80017C3h) and by
  the flush routine (800178Ch).

Probe SCRATR on the real VTM, the same on types 103 and 6 (each its own write, then VTCEOL):

| case | sent | status |
|---|---|---|
| `A 220B B C` | `A`, `ESC [2;7m`, `C`, then VTCEOL: `ESC [2;7m`, its move and clear | 0 |
| `A 220B 235B C` | `A`, `ESC [1;3;4;5;8m`, `C`, then `ESC [1;3;4;5;8m` | 0 |
| `A 220B 0 C` | `A`, `ESC [0m`, `C`, then `ESC [0m` | 0 |
| `A B 220B` | `AB` | 0 |
| `220B 377B` | `ESC [1;2;3;4;5;6;7;8m`, then the same | 0 |

The cursor moved by 'A' and 'C' only. VTWRIT in VTLIB.PLNC copies both (attrSeq, and VTPCUR's resend);
what else is open is in BUGS P37.

**VTWRIT at the edge, on the last line and in mode 1, read and measured 2026-12-09.** Code addresses in
probe `tests/screen/SCREDG.PLNC` linked by `ndlink -v` against COBOL-85-LIB:NRF (VTWRIT module at
800118Dh, VTCEOL at 80001FAh, VTCLLINE at 800022Eh, VTPCUR at 8001BD9h, VTOPSTRING at 800277Fh),
disassembled with nd500-dis; data read from the DOM's data area (file offset 602000h in that DOM):

- VTWRIT's arguments in its frame: b.14 device, b.18 mode, b.1C the text (12 bytes), b.28 the count,
  b.2C the flag; the flag's low byte is copied to b.71 (800165Bh-800165Dh);
- the edge routine (8001288h, module byte FBh), for a byte that made output: E (frame b.44) is 1 when
  line + 8001B4Ch = 8001D7Ch and width 8001B48h + 8001B50h = 8001D80h (80012AEh-80012C6h); VTINIT sets
  8001D7Ch and 8001D80h from record bytes 0Ch and 0Dh (8000D8Eh, 8000DA1h) and copies them to the
  viewport cells 8001B44h, 8001B48h (8000E94h-8000EB5h). Then (by the flag, table at data 8001200h:
  every flag but 3 goes on at 800138Ch; 3 goes elsewhere, not read) a column cell 8001B60h above width - E returns 1010h at once
  (800138Ch-80013A3h); a column cell FFh returns 101Eh, a line cell FFh 101Fh (80013B4h, 8001419h);
  a column past width + 1 - E returns 100Fh while nothing is flushed (80013E7h), else calls 800118Dh;
- 800118Dh by the flag (table at data 80011E8h): 0 and above 4 give 1029h, 1 gives 1011h (80011ACh),
  2 and 4 go on to another line (80011B4h-8001233h, not read in full; 2 gives 1010h on the last
  line), 3 sets no status;
- VTWRIT on a status from the edge routine other than 100Fh returns it with no flush (8001A5Bh,
  8001AAAh-8001AAEh); on 100Fh it flushes (80015F3h) and calls the routine again;
- mode 1 (80016A8h-80016C4h): VTOPSTRING of the text, then the cursor cells 8001B60h and 8001B5Ch set
  to FFh when 8001E10h is 3 or less. 8001E10h starts as 1 in the data; VTINIT sets it to 7 for a device
  40h-7Fh (8000924h), skips it for device 1 (800092Eh), and else takes it from MN263 (8000968h-8000978h);
- VTCEOL calls VTCLLINE(column cell, width) (800020Dh-800021Fh); VTCLLINE returns 0 when column +
  origin - 1 is not below width + origin (8000253h-8000259h).

Probe SCREDG on the real VTM (`ESC [r;cH` written as r;c):

| case | type 103 | type 6 |
|---|---|---|
| 1;78, `A A A A` | `AAA`, 10021B | `AAA`, 10021B |
| 2;78, four 235B | three `FF FF 80`, 10021B | four `0E 10 80`, 0 |
| 3;10, `A B` mode 1, VTCEOL, `C D` mode 4, VTPCUR 3;20 | `AB`, 0; nothing, 0; nothing, 10020B; the move, 0 | the same |
| 4;1, `220B B`, VTCEOL | `ESC [2;7m`, 0; `ESC [2K`, `ESC [2;7m`, `ESC [4;1H`, 0 | the same |
| 5;10, `A 220B B`, VTCREC 5;30-5;32 | `A`, `ESC [2;7m`, 0; `ESC [2;7m`, moves and spaces, 0 | the same |
| 24;78, `A A A A` | `AAA`, 10021B | `AA`, 10021B (last line) |
| 25;78, `A A A A` | `AA`, 10021B (last line) | VTPCUR refused, nothing sent; the four `A` at the cursor, 0 |

VTWRIT and VTCEOL in VTLIB.PLNC copy this; the gate compares SCREDG (BUGS P37).

**VTWRIT's flag and the viewport's last line, read and measured 2026-12-09 (evening).** Code addresses in
probe `tests/screen/SCREDG.PLNC` relinked by `ndlink -v` with that day's planc (VTWRIT module at 8001841h,
VTPCUR at 800228Dh; each cell named in the SCREDG section above sits 6Ch higher here: line 8001BC8h,
column 8001BCCh, viewport height 8001BB0h, width 8001BB4h, first line 8001BB8h, first column 8001BBCh),
disassembled with nd500-dis; data at DOM file offset 602000h:

- the move of a byte (8001981h-80019CEh): F bit 6 clear: column move F AND 3, negated when bit 2 is set,
  line move (F AND 18h) >> 3, negated when bit 5 is set; bit 6 set: column F AND 7, line (F AND 38h) >> 3.
  Kept in 8001E30h (column) and 8001E34h (line). Which bit-6 value takes which form is read from
  `getbi` + `if ><`, not run;
- the edge routine's flag table (data 8001268h holds 3, entries from 800126Ch): flags 0, 1, 2 to
  8001A40h (the edge tests), 3 to 8001BDCh (the return, no test); above 3 also to 8001A40h;
- the flag routine (module start; data 8001250h holds 4, entries from 8001254h): 0 to 1029h, 1 to 1011h,
  2 and 4 to 8001868h, 3 to 800185Dh. At 8001868h with a column move above 0: line cell not below the
  height cell gives 1010h for flag 2 and line 1, column 1 for flag 4; else line + 1, column 1. Then
  VTPCUR(line, column) (8001922h), its status returned when not 0. The paths for a column move of 0 or
  below (8001890h-80018E7h) are not copied.

Probe `tests/screen/SCRFLG.PLNC` (each case: VTPCUR, letters from 'A' in one call with the flag, VTCEOL,
statuses):

| case | type 103 | type 6 |
|---|---|---|
| 1;78 flag 2, 3;78 flag 4 | `ABC`, move to next line col 1, `D`, 0 | the same |
| 5;78 flag 0, 9;78 flag 5 | `ABC`, 10051B; VTCEOL nothing | the same |
| 7;78 flag 3 | `ABCD`, 0; VTCEOL nothing | the same |
| 11;70 30 letters flag 2 (and 14;70 flag 4) | 11 letters, move, 19 letters, 0 | the same |
| 21;78 flag 401B | `ABC`, 10021B (as flag 1) | the same |
| 24;78 flag 2 / flag 4 | wraps to 25;1 | last line: `AB`, 10020B / `AB`, 1;1, `CD` |
| 25;78 flag 2 / flag 4 | `AB`, 10020B / `AB`, 1;1, `CD` | VTPCUR refused, letters at the cursor |

Probe `tests/screen/SCRVPT.PLNC` (VTDSCR, VTPCUR inside, `ABCD` flag 1; screen positions):

| viewport; row, col | type 103 | type 6 |
|---|---|---|
| 2,1-24,80; 23,78 | 24;78 `ABC` (E 0) | 24;78 `AB` (E 1) |
| 2,1-25,80; 24,78 | 25;78 `AB` (E 1) | VTDSCR 10031B; whole screen 24;78 `AB` |
| 1,2-24,80; 24,77 | 24;78 `ABC` (E 0) | 24;78 `AB` (E 1) |
| 1,1-24,79; 24,77 | `ABC` (E 0) | `ABC` (E 0) |
| 1,2-25,80; 25,77 | 25;78 `AB` (E 1) | VTDSCR 10031B, VTPCUR 10031B, letters at the cursor |
| 3,5-10,40; 8,34 | 10;38 `ABC` | the same |
| 1,1-23,80; 23,78 | `ABC` | the same |

So the viewport's first line and column cells hold r1 - 1 and c1 - 1. VTWRIT, VTPCUR and VTDSCR in
VTLIB.PLNC copy this; the gate compares SCRFLG and SCRVPT (BUGS P37).

This is why no probe saw part 3: SCROUT and SCRKEY send only 7-bit printable text, and VTSPBK (unit 48,
function VTOTTCM + 10B = part 3 word 14, type 103 `0C BC`, the place of code 8) is not in them.
VTWRIT in `src/planc/runtime/screen-planc/VTLIB.PLNC` now follows the code above for every byte whose word has a
first byte 00, 04 or 80-FF; `screen_gate` compares it with the real VTM's output (SCRCHR).

**What the D file leaves out (point 3, counted 2026-12-09).** In every TDV record part 3 has exactly
32 + (sum of all groups' places) words (E type 103: 32 + 94 + 66 + 75 + 29 + 1 + 70 = 367). The groups:

| type | D groups (places) | E groups (places) |
|---|---|---|
| 90, 100 | 93, 66, 75, 52 | 90: 97, 66, 75, 78, 1, 70; 100: 93, 66, 75, 78 |
| 93, 103 | 93, 66, 75 | 93: 93, 66, 75, 29, 1, 70; 103: 94, 66, 75, 29, 1, 70 |
| 106 | 97, 66, 49 | 97, 66, 57 |
| 110 | 97, 68, 31 | 97, 68, 61, 70 |
| 113 | 97, 68, 49 | 97, 68, 67, 70 |

So D's part 3 is shorter because D has fewer character sets (groups) and smaller ones; on type 103 E adds
code 235B to group 1 (`9D-C9` against D's `9E-C9`) and groups 4-6 (`A9-BC C3-C4 CA-CE D8-D9`, `A0`,
`A1-A8 AB B0-B8 BB-CF E0-FE`) - the 24 bytes E has more in front of part 0 are these group lists. 101
places more = 101 words more in part 3. Part 5 being 50-100 words shorter in D is not explained yet. On type
103 (byte compare 2026-12-09) D's part 5 (736 bytes) and E's (872) differ only in bytes 5 and 7 of the
12 bytes in front (part 4's functions: D `00 ee 00 f9`, E `00 ed 00 f8`) and from byte 0x286 on; the key
entries, the `C6`/`C8` templates and the start of the string area are equal.

**Why D's part 5 is shorter (type 103, walked 2026-12-09).** Part 5's value list was walked from value 1
(record word part 5 + byte 0x24 + 6, VTOTTVO 0x51 in both files) as VTINTER reads it: a word with bit 7
set is one value, else a count byte and its bytes, padded to whole words. Values 1-236 are the same in D
and E, word for word. After that:

| D | E |
|---|---|
| 237 `92 3d` | - |
| 238 exit string, 21 bytes `ESC [1;2;3;4R ESC [66;62;80l` | 237 the same string |
| 249 VTAINF's 6 bytes `da 01 00 6e 01 01` | 248 the same |
| 253 `8d 5e`, 254 `8d 4e` | - |
| 255 start-up string, 53 bytes | 252 the same |
| (end of record) | 279-347: 69 one-word values (`8d 55`, `8e 22` .. `8e 34`, `92 43` .. `8d 5e`), 348: `03 ff ff 80` |

So E drops 3 one-word values of D (which moves the exit, VTAINF and start-up values: that is the
`ee`/`ed` and `f9`/`f8` of steps 15 and 16, and D's start-up value 255 against E's 252), and adds 71 words
at the end of the record. 71 - 3 = 68 words = the 136 bytes measured. The last added value is the bytes
the real VTM sent for code 235B on type 103 (`FF FF 80`, measured, see part 3 above), and 235B is one of
the codes E has and D has not. That the other 69 added values are the output of E's added character sets
(groups 4-6 of part 3, 29 + 1 + 70 places) is GUESS, NOT VALIDATED: a function word's second byte reaches
only values 1-255, so how part 3 reaches values 279-348 is not known (the part 3 words with a first byte
below 80, not decoded). What D's three dropped values were for is NOT known.

(Also read 2026-12-08: the value VTM gives SetTerminalType is record word 14, bytes 34B-35B: `EC 67` on
type 103, `EC 06` on type 6; the library copies it.)

## The reader: where to look (found 2026-12-05, not yet read)

- The ND-100 VTM routine library is `(SYSTEM)VTMR:BRF` (28052 bytes, 1998-08-24) on the
  BIGDISK0-K-100 pack of the nd100x repository. It is the vendor file VTM-R-D:BRF.
- The file name the library opens is in it as text: `DDBTABLES-D     :VTM` at byte 0x609A, next to
  the message " FILE DOES NO[T ...]". So the opening code is in this library, near the end.
- The library has 78 units. nd-lang's `brfdump` (src/ndtools/brf) lists them with their byte positions.
  Byte 0x609A lies in **unit 68** (bytes 0x5095-0x60D6). That unit defines VTINIT (at word 710B)
  and the echo/break records (VTIECHN .. VT4BRKN, words 0-200B). Its references, by word position:
  - **347B-354B:** VTDDBSE, **MON50**, VTXDDB, VTTERMI. MON 50 is OPEN; this is the open of the
    table file.
  - **467B-503B:** VTDDBSE, **MON74**, VTIDDB, **MN144**, VTI4DDB, VTIA4DD, 5MOVE, 5ERET,
    VTSETUI. MON 74 is SetStartByte and MN144 (monitor call 144B, DeviceFunction) is the read; measured on the ND-500, see below.
  - **702B-706B:** VTBBRKB, **VTDDB**, VTEXTRO, VTEXRGL.

  So the reader is unit 68, words about 347B-710B. VTDDB is the most likely name of the area that
  holds the terminal's record. NOT VALIDATED: that needs the code read. Unit 73 (VTI4DDB) is only
  a 2-word entry, a data cell.
- **How to disassemble it (measured):** take unit 68's words from the `brfdump` listing (LNF
  groups at their word positions, a zero at each REF), and write them **low byte first**:
  `nd100-dis` reads a raw file little-endian. Written high byte first, the output is nonsense
  (all floating-point instructions). Written low byte first, it is real code, for example the
  routine at words 300B-346B and the read sequence at 361B-464B. The MON 50 and MON 74 call
  blocks are at 347B and 467B.
- **Words 504B-701B of unit 68, first reading (2026-12-06, one pass, not yet checked against a
  run):** a routine that fills a bit table, VTBBRKB, with one bit per character code: a loop sets
  the bits from 40B (space) up to a limit, and then a byte list is walked. The list is read with
  LBYT from T = the address held at 702B-704B (VTBBRKB, VTDDB) plus 6. Its first byte is a count,
  then pairs of bytes (from, to), each pair clamped to 40B..176B. So VTDDB + 6 words looks like a
  list of break-character ranges, which matches the "echo/break" name of this unit's records. Which
  of the two references T really points at is still to be checked (the order of the words at
  702B-707B against the LDT/LDX displacements). The open (300B-346B) and read (361B-464B) parts
  are not read yet.
- **Words 241B-346B: the index search (read 2026-12-06).** A loop over i = 0, 1, 2, ...: it loads
  the double word at index base + 8*i (i SHA 2, SHA 1) and compares its low word with the terminal
  type (the cell VTTERMI, through the pointer at 354B). Equal: the double words at 8*i + 2 and
  8*i + 4 are taken as the record's word offset and length (words 321B-344B). Not equal: it compares
  with the constant at 355B, 001747 octal = **999**, the end marker; at 999 the search stops. This
  is the index format measured from the file above - 16 bytes per entry, type / offset / length as
  32-bit words, ended by type 999 - now confirmed by the code that reads it. Before the read
  (361B-404B) the length is compared with the constant at 465B (002120 octal = 1104 words), the
  largest record this VTM takes.
- **The output interpreter: unit 76, VTINTER (read 2026-12-06, first pass).** Every screen routine
  ends up here; 11 units call VTINTER or VTEXRAN (unit 78), and only units 37, 42, 68, 76 and 78
  refer to VTDDB. VTCEOL (unit 58), for example, only calls VTCLLIN. VTINTER takes a function
  number n and reads byte 2n of the byte area that starts at VTDDB + 6 words (X := 2n, T := VTDDB
  + 6, LBYT):
  - first byte with bit 7 set: the next byte is one character, sent as it is;
  - else, a second byte other than 0: the function has a sequence, worked through at 103B-173B
    (a count and bytes, with parameters);
  - the value 7 is a special case (74B-73B), not yet understood.

  So the record holds a **two-byte table, one entry per function number**, near its start. NOT
  VALIDATED: whether "VTDDB" is the record itself or a cell holding its address (then the + 6 counts
  from somewhere else). Word 6 of the VT100 record is 0x1850, which looks like 24 lines / 80
  columns, not like a code table, so the plain reading does not fit the file yet.
- **VTDDB is the record itself (read 2026-12-06 from `VTMDATA:BRF` with brfdump):** VTDDB is
  defined at data word 0 and the next symbol, VTBDDB, at word 2120B. So VTDDB is a buffer of 2120B
  = **1104 words**, the same limit the reader checks before it reads. The whole record is read into
  it, and record word k is VTDDB + k. The file offsets are absolute word positions: type 2's record
  starts at word 0xBE = byte 0x17C, exactly where the 19-entry index ends (0x4C + 19 * 16).
  VTMDATA also names the other state VTM keeps (VTVLIN, VTVCOL, the viewport VTVYORG .. VTVXMAX, the
  cursor VTVYNOW/VTVXNOW, the buffers VT1INBU, VTOUTBU, ...).
  So VTINTER's table is record byte 12 + 2n. For n = 0 that is word 6, 0x1850 in the VT100 record,
  which does not look like a table entry; the lowest function number, or a header in front of the
  table, is still to be found.
- **The function number is a base plus a step (read 2026-12-06, unit 63 VTCLLIN, the worker under
  VTCEOL/VTCLIN/VTCBOL):** VTCLLIN calls VTINTER with the value of the cell VTOTTFM plus 10B (word
  35B) and, on another path, plus 6 (word 71B). So VTINTER's table is indexed by VTOTTFM + a fixed
  step per function. VTOTTFM is used by VTAINF, VTWRIT, VTPCUR, VTFUNC, VTCLARE, VTCLLIN, VTINIT,
  VTEXIT and VTLAMPS. Where VTINIT sets VTOTTFM was not found by a scan of its P-relative
  references; it is reached some other way. Its value decides which bytes of the record a function
  uses, so it is the next thing to measure.
- **First ND-500 probe run (2026-12-06, sintranx, user GUEST, terminal 48).** A probe calling
  VTPCUR(5, 10), VTCEOL, VTWBUF, then XMPFCLS (to stop and get a dump), was built with nd-lang's planc
  and ndlink against the real ND-500 libraries (INTERF, COBOL-85-LIB, XMP-500-B02, MON-CALL-LIB-A00,
  PLANC-LIB). The monitor-call log has ONE call, the XMPFCLS: **the three VTM calls made no monitor
  call at all** - no open of DDBTABLES, no terminal output. The dump's data at the VTM data module
  (byte 10074B of the data segment) starts `000F 0000 0000 002F 004F 0000 1850 0000 007F 001F 617D ...`
  and matches no record of any DDBTABLES file (best match 15 percent), so it is the library's
  starting data, not a loaded record. Why VTM did nothing is not known yet: no VTINIT call, the
  terminal type sintranx reports, or a status VTPCUR returned are the first things to check (the
  probe threw the status away). The dump's terminal block (CONS) was empty.
- **Second ND-500 probe run, with VTINIT (2026-12-06, sintranx, user GUEST, terminal 50B; MON-LOG
  of the run).** The probe: VTINIT, VTPCUR(5, 10), VTCEOL, VTWBUF, each status printed (all four 0),
  then XMPFCLS. **Without VTINIT, VTM does nothing; with it, all of the following happens.** The
  monitor calls, in order:
  1. 262B GetSystemInfo, 143B ExecutionInfo, 13B ClearInBuffer, 263B GetDeviceType.
  2. **16B GetTerminalType of device 62B: 147B = type 103** (Tandberg TDV 2200/9S 25 lines,
     ND-NOTIS) - the type sintranx gives its console.
  3. **50B OpenFile `DDBTABLES-E:VTM`** (the ND-500 library opens version E; the ND-100 VTMR names
     version D).
  4. 74B SetStartByte 0, then 144B DeviceFunction: **reads 2208 bytes (1104 words) from byte 0** -
     the header and the index.
  5. 74B SetStartByte **33304B = byte 0x36C4 = word 0x1B62**, then 144B: **reads 2098 bytes = 1049
     words**. In the index of DDBTABLES-E11 (the same index in -E), type 103 is offset 0x1B62,
     length 1049: VTM read exactly type 103's record, as the index search read from the ND-100
     code says. The record goes into the data area at 11314B.
  6. 43B CloseFile, then **17B SetTerminalType 166147B** (type 103 plus the derived bits in the high
     byte - the CTYTP bits the System Supervisor manual says VTM derives).
  7. The terminal output, all by 504B OutputString to device 62B:
     - VTINIT: 53 bytes, `ESC Q ESC [30;7;80l ESC [62;62h ESC P L10 ESC \ ESC P L20 ESC \ ESC P L30
       ESC \ ESC P L40 ESC \ ESC [78l`, then `ESC [1;1H`;
     - VTPCUR(5, 10): `ESC [5;10H` (sent twice);
     - VTCEOL: `ESC [0K`, then `ESC [5;10H` again;
     - then the probe's own OUTPUT text, by 2B OutByte one byte at a time.

  **The same probe as a VT100** (2026-12-06; `@SET-TERMINAL-TYPE ,6` first, then the probe, device
  63B): VTM read the record at byte 3126B = 0x656 = word 0x32B, 1440 bytes = 720 words - type 6's
  record by the index. It sent:
  - VTINIT: 15 bytes `ESC < ESC [?3l ESC = ESC ( B ESC ) 0`, then `ESC [1;1H`;
  - VTPCUR(5, 10): `ESC [5;10H` (twice);
  - VTCEOL: **`ESC [K`** (no `0`, unlike type 103's `ESC [0K`), then `ESC [5;10H`.

  The VT100 start-up string sent is shorter than the bytes read by eye from the record earlier
  (`ESC > ESC [ q` in front); which part of the record VTINIT sends is still to be tied to the code.

  These byte strings are the first **goldens** for the PLANC library, measured on the real ND-500
  VTM: a type 103 terminal, cursor (5, 10), clear to end of line. Correction to the ND-100 reading
  above: monitor call 74B is SetStartByte, not a read; the read is 144B (the MN144 reference).
- **Next, by measurement instead of more reading:** link a small program with the real VTMR on the
  ND-100 (real BRF-LINKER through nd-lang's oracle), set the terminal type to 6, call VTINIT, and
  dump the memory around VTDDB. Then compare it word by word with the VT100 record in the file.
  That settles where the record lands, and every offset read from the code can then be checked.
- Next: read unit 68's code words (the LNF groups in the brfdump listing) with
  relocations applied. Then follow every routine that refers to VTDDB, and write down which word
  of the record each one uses.

## The ND-100 VTM: output and key reading (read in VTMR:BRF and measured, 2026-12-08)

- **Output.** The VTWBUF unit of `VTMR:BRF` refers to `MN162` (OutString, MON 162B) and `MON2` (OutByte);
  no unit refers to OutputString (504B). Measured on nd100x (SINTRAN K, console): OutputString to device 1
  ends in ERRETURN -2; OutString with four parameters (device, text, count, status) sends the text. Our
  ND-100 build now sends with OutString, and SCROUT built with the real VTMR and with our library gives
  equal raw console bytes: 372 bytes on type 103, 332 on type 6 (BUGS P36).
- **Table file.** OpenFile access 3 makes every InByte on the file end in ERRETURN 124B on the ND-100;
  access 1 reads right and SetStartByte moves forward and back (probe on nd100x).
- **Key reading.** VTINBT refers only to `VTBREAD` (and the break and echo tables). VTBREAD refers to
  `MON3` (SetEcho), `MON4` (SetBreak), `MON1` (InByte) and `MN310` (In8AndFlag). So the ND-100 VTM sets
  the echo and break modes with their own calls around the read. The order and the arguments are not read
  yet. The ND-500 VTM's MON log (2026-12-07) has no SetEcho: it reads with InputString (503B), echo
  strategy 5.
- **Measured: the real ND-100 VTM's monitor calls** (probe OKEY = tests/screen/SCRKEY.PLNC linked with
  VTMR, VTMDATA, VTMARR, MON-CALL-1B-A00 by the real BRF-LINKER, run as a :PROG in sintranx with its MON log,
  type 103, 2026-12-08):
  - VTINIT: 312B CheckMonCall, 143B ExecutionInfo (device 44B), 13B ClearInBuffer, 262B, 263B, 16B
    (type 147B), **50B OpenFile `DDBTABLES-D:VTM` with access 3**, then 74B SetStartByte and **144B
    DeviceFunction** reads (no InByte), 43B, 17B SetTerminalType 166147B; the start-up string by **22B
    OutUpTo8Bytes**, eight calls; 71B DisableEscape (the probe's own).
  - each VTINBT: **4B SetBreak** (device 44B, strategy 5, table -1 -1 0 0 0 0 0 3), **3B SetEcho** (device
    44B, strategy 5, the same table), then **310B In8AndFlag** on device 44B until it returns bytes (the
    first key gave A=160433B: `a` with its parity bit and the ESC behind it).
  So on the ND-100 the echo is turned off by SetEcho before each read; no InputString. The output call seen
  here is 22B, not 162B; on SINTRAN K our 162B gave the same raw bytes as the real VTMR (above), and which
  of the two the real VTMR picks there (its VTMN162 word) is not read.
- **Keys on SINTRAN K (nd100x, 2026-12-08).** The key probe (SCRKEY's loop, four reads) built once with the
  real VTMR and once with this library, run through `tools/oracle/planc100-oracle.sh` with
  `ORACLE_TERMTYPE=103` and the typed input `a|b`: both print `KEY 141 0`, `KEY 15 0`, `KEY 142 0`,
  `KEY 15 0`, the same console text. In sintranx the real VTMR gave `KEY 0 44` for `a` instead: there
  In8AndFlag (310B) returned the `a` and the ESC typed after it in one call. A fault on the sintranx side
  (ndmonlib's 310B) is likely but not proved; it is not this repository's code, and the sintranx
  session owns it.

## The .snx build (measured 2026-12-08)

The library builds as a .snx module with the ND-500 settings (`-I src/planc/runtime/screen-planc/500`; `SNX_WITH=
src/planc/runtime/screen-planc/VTLIB.PLNC tools/snx/build-snx.sh ...`). It follows the ND-500 because the .snx format
follows it (owner decision), and the owner's answer for the key form was to do as the library does: the
ND-500 library gives the key in the top byte. Run as `:SNX` programs in sintranx (type 103): SCROUT's
output and SCRKEY's output and input, cut from the MON log by `tests/screen/golden-from-log.py`, equal the
real ND-500 VTM's goldens byte for byte. The repository's own stand-in host serves only monitor calls 0B
and 2B (BUGS W1), so this is not in a gate.

Since 2026-12-09 `tools/snx/build-snx.sh` adds VTLIB by itself when a program calls one of its routines,
built with `src/planc/runtime/screen-planc/snx/*.DEFS` (the ND-500 values). The PLANC-SCREEN-H routines are still
missing for .snx (BUGS P41).

## PLANC-SCREEN-H on the ND-500: what the code calls (read 2026-12-09)

How it was read: ndchat's KEYPROB, compiled by our planc for the ND-500 and assembled with nd500-as, linked
by ndlink with the real `INTERF.NRF`, `COBOL-85-LIB.NRF`, `MON-CALL-LIB-A00.NRF` and `PLANC-LIB.NRF`
(`ndlink -v` names the module loaded at each address), then disassembled with `nd500-dis -o`. Addresses
are octal program addresses in that domain and stand only for that link. Arguments are put in the
callee's frame from word 24B (the ND-500 PLANC call form).

| address | name | what it does, in order |
|---|---|---|
| 5525B | `#GETTERMINA` | if its cell at data 14144B is not 0, returns at once. Else sets that cell to 1 and the words of its record at data 13150B (word 0 := 1, words 2 and 3 := 56B, word 6 := 0, word at 674B := 0), the cells 14064B := 0, 14054B := 1, 14060B := 1; calls `VTINIT(0)`; `VTINFO(address of a local, 0, 16B, 17B)`; copies three words from the local to data 14154B and two to 14150B, and 14B bytes from data 13134B into the callee's frame; calls `VTDBUF` with word 40B := 1; calls `MON71` (DisableEscape) with word 0 of its record (1). Each call returns at once on an error. |
| 1407B | `BLANKSCREEN` | `#GETTERMINA`; `VTCREC(1, 1, 77B, 77B)`; `VTWBUF`; cells 14054B := 1 and 14060B := 1. An error from VTCREC or VTWBUF goes to its error return. |
| 1330B | `RESETSCREEN` | `#GETTERMINA`; `VTEXIT`; cell 14144B := 0, so the next routine runs `#GETTERMINA`'s first-call part again. |
| 1530B | `BYTDIS` | about 1000B bytes; calls `#GETDISATTR`, `#FANCY`, `#WTEXT`, `#MERK`, `#XCHAR`, `#BELL`. Not read yet. |

VTCREC in COBOL-85-LIB (5765B) loads W1 with 14B and calls VTCLAREA with its four arguments. `VTINFO`,
`VTDBUF` and `VTEXIT` are not in VTLIB; their code in COBOL-85-LIB is not read yet (BUGS P41). Not read
yet either: what each data cell above means, and the error return's form.

## VTDBUF, VTEXIT, VTINFO on the ND-500 (read and measured 2026-12-09)

Read in KEYPROB linked by ndlink -v with `INTERF.NRF`, `COBOL-85-LIB.NRF`, `MON-CALL-LIB-A00.NRF`,
`PLANC-LIB.NRF`, disassembled with `nd500-dis -o -a`; addresses stand only for that link. Measured on
the real ND-500 VTM in sintranx (--mon-log), types 103 and 6, probes SCRDBF, SCRINF, SCRBLK.

| what | where | what it does |
|---|---|---|
| `VTDBUF(b, on)` | 20764B | data 40360B := on; when b's address is not 0 and not the one kept, b's descriptor (address, low, high) goes to 40334B and 40350B, 40354B := low. Status 0. |
| `VTOPSTRING` | 42723B | the write path of every routine. Another device: VTWBUF first. Buffer off: mark 40364B := 0, MON 504B per 4000B bytes. On: start at 40354B when the mark is set, else 40350B; a byte with the buffer full first sends the whole buffer (buffer and mark off for that send); at the end the mark is cleared and 40350B set, or (no mark) 40350B and 40354B set. |
| `VTPCUR` | 36022B | sets the mark before its move's write, so a move right after a move overwrites it in the buffer. |
| `VTWBUF` | 21054B | bytes waiting: sent with the buffer off, 40350B and 40354B back to the start. |
| `VTEXIT` | 20536B | cell 40044B in 1-3: VTINTERPRET of part 4 word 21, written through VTOPSTRING; then VTWBUF. |
| `VTINFO(a, n)` | 11573B | 17 words built, n copied to a from its lowest index; the words are listed at VTINFO in VTLIB.PLNC. |

Measured: with a 20-byte buffer, `VTPCUR(2,3) VTPCUR(4,5)` left only `ESC [4;5H`; the 21st byte sent the
20 before it; VTEXIT sent `ESC [1;2;3;4R ESC [66;62;80l` (type 103) and `ESC > ESC [q` (type 6), the
entries of part 4 word 21. VTINFO after VTINIT (type 103): 147B 31B 31B 120B 31B 120B 0 0 1 1 1 1 0 1 1;
after VTDSCR(3,4,10,20) and VTPCUR(5,7) words 4-9 were 10B 21B 2 3 5 7. Record byte 34B of type 103 is
ECh, so words 10-14 are its bits 6 to 2.

VTINFO right after VTDSCR (probe SCRIDS, 2026-12-09; SCRINF link: VTINFO 80001A5h reads cursor cells
8001B84h/8001B88h, the ones VTDSCR moves and sets to FFh when outside, 800238Eh-8002437h): VTPCUR(5, 7),
VTDSCR(3, 4, 10, 20) gave cursor 3, 4; then VTDSCR(10, 10, -1, -1) gave 0, 0 (FFh). Status 0.

## BYTDIS, its inner routines and INTERF's data (read 2026-12-09, P41)

Read in ndchat's KEYPROB built by our planc for the ND-500, linked by `ndlink -v` with the real
`INTERF.NRF`, `COBOL-85-LIB.NRF`, `MON-CALL-LIB-A00.NRF`, `PLANC-LIB.NRF`, disassembled with
`nd500-dis -o -a`; data read from the linked domain file. Addresses stand only for that link.
KEYPROB loads from INTERF only RESETSCREEN, BLANKSCREEN, BYTDIS and the inner routines below; FRAME,
FULLBAR and INTDIS are not in this link (CHATUI's link is still to be read).

The declaration (ndchat `src/include/SCREEN.SYMB`): `bytdis(INTEGER, INTEGER, INTEGER, BYTES, BYTES)`.
In BYTDIS's frame: b.24 and b.30 the first two, b.34 the third, the text's descriptor (address, low,
high) at b.40/b.44/b.50, the second BYTES's descriptor from b.54 (12 bytes, passed on to #GETDISATTR).

INTERF's data, as read:

| data | what it holds |
|---|---|
| 13134B | INTERF's own output buffer, descriptor (address 2FE1h, low 0, high 307B): **200 bytes**. `#GETTERMINA` hands this descriptor to VTDBUF with on = 1. |
| 14150B, 14154B | words 2 and 3 of `#GETTERMINA`'s VTINFO(a, 17B) (`w move b.24+` with index 2 and 3). After VTINIT on type 103 these are 31B and 120B (VTINFO measured in the section above), so 14150B is the number of lines and 14154B the number of columns. |
| 14054B, 14060B | a line and a column, set to 1 and 1 by `#GETTERMINA` and BLANKSCREEN; BYTDIS stores its first argument in 14054B when it is in 1..(14150B), its second in 14060B when in 1..(14154B). |
| 14064B | the attribute bits, set by `#GETDISATTR` (table below), cleared by BYTDIS at its end (or set to 20000B, 5735B-5745B: when the bits in 56000B were set). |
| 14160B | BYTDIS's copy of the text it sends, from index 0 (not at the place on the screen: corrected in "BYTDIS read to the end" below), padded with blanks. |
| 12340B-12614B | the attribute words, each a descriptor (word 0 the length, word 1 the address) of its text. |
| 12314B | a descriptor of length 0, the empty text (BYTDIS 2160B compares with it). |
| 12630B | a one-byte text, 07 (BEL), used by `#BELL`. |
| 13104B, 13120B | two 80-byte texts (high 117B), used by `#MERK` for a blank and for any other byte. Content not read. |

`#GETDISATTR` (3546B, called by BYTDIS with the second BYTES): walks the text, turns `a`-`z` into
`A`-`Z` (3632B-3650B), splits it at `,` (54B), and for each word compares it with the list below
(`by scopa`); a word that matches sets its bit in 14064B (`putbi 14064B, n`) and some clear bit 15:

| word | bit set | bit 15 cleared |
|---|---|---|
| AUTO-ERASE | 17B | no |
| BEEP | 11B | no |
| BLINK | 13B | yes |
| BLANK-WHEN-ZERO | 37B | no |
| INVERSE-VIDEO | 12B | yes |
| LOW-INTENSITY | 16B | yes |
| NORMAL | 15B | - (sets it) |
| PROMPT | 10B | no |
| SPACE-FILL | 1 | no |
| UNDERLINE | 14B | yes |

A word not in the list ends the walk (4622B-4626B set the end past the text; corrected in "BYTDIS read to
the end" below). Bit numbering is the GETBI/PUTBI operand as the disassembler prints it.

BYTDIS (1530B), in order, as far as read:

1. `#GETTERMINA`.
2. The length: the third argument when > 0, else high - low + 1 of the text (1562B-1613B). A text with
   high < low: return, nothing sent.
3. Line and column checked against 14150B/14154B and kept in 14054B/14060B only when inside (1616B-1661B).
4. When (line-1)*columns + length + column > lines*columns: return, nothing sent (1670B-1736B).
5. The text is copied into the work copy at 14160B from index 0, filled with blanks (by sfill 40B) when
   the length is longer than the text (1737B-2137B).
6. The compared piece (2141B-2171B) against the empty text; then `#GETDISATTR` with the second BYTES.
7. Record 13150B word 1 := 40B (blank); when bit 10B (PROMPT) is set, word 1 := word 2 (56B, `.`, set by
   `#GETTERMINA`) (2235B-2255B). When bit 11B (BEEP): `#BELL` (2257B-2271B).
8. When any of bits 12B-16B: `#FANCY(line, column + length, 0)` and `#FANCY(line, column - 1, 1)`, then
   VTWBUF (2307B-2523B). `#FANCY` (4732B) calls VTPCUR, then `#XCHAR` with 20B (bit 15, NORMAL), 21B (13B,
   BLINK), 22B (16B, LOW-INTENSITY), 23B (14B, UNDERLINE) or 24B (12B, INVERSE-VIDEO); the third argument 0
   and bit 15 also give 20B.
9. Bit 17B (AUTO-ERASE) ... (2531B-3213B): writes the attribute byte per place into tables in the record at
   13150B (offsets 344B, 510B, 200B, 654B); then `#MERK` or VTPCUR + `#WTEXT` + VTWBUF. Not read in full.
10. At the end 14064B := 20000B when bits 56000B were set, else 0.

`#XCHAR` (5435B): writes one byte (the code in W1) through 32174B (an entry inside COBOL-85-LIB's VTWRIT
module, not named in the link) with the arguments (record word 0, 2, address of the byte, 0, 0, 1, 3).
`#BELL` (4641B): the BEL text (12630B) through 32174B, then VTWBUF. `#WTEXT` (5133B) and `#MERK` (5247B):
a text through 32174B, then (WTEXT) VTWBUF. What 32174B does with these arguments is not read.

VTCLAREA (COBOL-85-LIB, 6047B in this link; VTCREC loads W1 with 14B and calls it): read again and
measured on 2026-12-09, see "VTCREC's area rule" below. The test written `77B` above is the short
literal 3Fh, which is -1: an argument 77B is an ordinary line or column number (measured, SCRREC case
19), so the `VTCREC(1, 1, 77B, 77B)` read here for BLANKSCREEN is really (1, 1, -1, -1).

### VTCREC's area rule (read and measured 2026-12-09)

Code addresses in probe `tests/screen/SCRREC.PLNC` linked by `ndlink -v` against COBOL-85-LIB:NRF
(VTCREC 8000349h, VTCLAREA 800037Bh, VTCLLINE 800070Ch, VTIMPLFUNC 8000918h, VTSSYM 8000972h, VTPCUR
8002214h, VTDSCR 8002AE9h, VTINTERPRE 8002C71h), disassembled with nd500-dis. Cells (VTINIT 80014CFh-8001520h,
VTDSCR 8002BF8h-8002C32h): 8001B6Ch/8001B70h viewport height/width, 8001B74h/8001B78h viewport corner
counted from 0, 8001B80h its last column less 1, 8001B84h/8001B88h cursor line/column (FFh unknown),
8001DA4h/8001DA8h screen lines/width (record bytes 0Ch, 0Dh), 8001DACh/8001DB0h record bytes 0Eh, 0Fh,
8001D9Ch record word 4. VTINTERPRE's function D9C + n is part 4 word n + 6 in VTLIB's terms.

VTCLAREA(r1, c1, r2, c2):

1. -1 (the literal 3Fh) becomes the viewport height (lines) or width (columns) (800038Fh-80003BEh);
2. 0 becomes the cursor's line or column; a cursor cell FFh returns 101Eh (10036B, column) or 101Fh
   (10037B, line), tested c1, r1, c2, r2 (80003BFh-8000432h);
3. c1 or c2 outside 1..width: 1018h (10030B); then r1 or r2 outside 1..height, or r1 > r2: 1019h (10031B);
4. whole screen: the clear of word 11, then VTPCUR(r1, c1). End of screen (from screen column 1 to the
   last line and column, viewport in screen column 1): VTPCUR(r1, c1), word 9, VTPCUR(r1, c1). Start of
   screen (from line 1 column 1, viewport to the last screen column, to the last column): VTPCUR(r2, c2),
   word 10, VTPCUR(r1, c1). Each only when VTINTERPRE's answer (the entry's first byte) is not 0;
   after it the line cell is FFh and, when VTSSYM's symbol length 8001E04h is above 0, VTSSYM is called;
5. else c2 < c1: 1018h; per row VTPCUR(r, c1) then VTCLLINE(c1, c2); at the end VTPCUR(r1, c1).

VTCLLINE: whole line: word 14, VTPCUR(line, c1). To the last column: VTPCUR(line, c1), word 12, VTPCUR.
From column 1: VTPCUR(line, c2), word 13, VTPCUR(line, c1). Else c2 - c1 + 1 spaces (one less on the
screen's last line when to the last column), VTPCUR(line, c1).

Measured on the real ND-500 VTM in sintranx, types 103 and 6 (SCRREC, 19 cases, goldens cut by
golden-from-log.py): every case as read. Type 103 (1, 1, 24, 80): `ESC [24;80H ESC [1J ESC [1;1H`;
type 6 the same rectangle is the whole screen: `ESC [2J ESC [1;1H`. End of screen: `ESC [0J` (103),
`ESC [J` (6). The `ESC [1;1H` before BLANKSCREEN's `ESC [2J` in golden/SCRBLK is VTINIT's home.

### The screen's corner, VTDSCR and VTSSYM (read and measured 2026-12-09)

Same SCRREC link as above. Cells: 8001B7Ch/8001B80h the viewport's last line/column less 1, 8001B94h/8001B98h
the kept cursor, 8001B9Ch the symbol line, 8001BACh the attribute byte 90h (220B), 8001CCCh the symbol buffer
(descriptor at data 8000FF4h: index 0 to 8Bh, 140 bytes), 8001E04h the symbol's length.

- VTINIT (8001589h-80015CBh): viewport = the screen, corner = record bytes 0Eh/0Fh, last line/column = lines
  and columns less 1; cursor and kept cursor FFh; symbol line = lines, or 1 when its argument is 1 (8001607h).
- VTPCUR adds only the corner (8002603h and the other format routines). (254, 254): column 8001DB0h -
  corner + 1, line 8001B9Ch - corner, no range test.
- VTCLAREA/VTCLLINE compare with 8001DACh/8001DB0h (record bytes 0Eh/0Fh), not 0; start of screen needs
  8001B80h + 1 = width.
- VTDSCR (8002BA3h): -1 = screen lines/columns; 0 = corner + 1 or last + 1; 10031B/10030B/10031B/10030B
  for r1, c1, r2, c2; cursor + old corner - new first + 1, FFh when outside; 8001B94h/8001B98h FFh.
- VTSSYM(BYTES): see VTLIB.PLNC. VTCLAREA calls it with the whole buffer after a clear when 8001E04h > 0.

Measured with probes SCRCOR (also type 103 with record bytes 0Eh/0Fh `01 02`: VTINIT home `ESC [2;3H`,
VTCREC(1, 1, -1, -1) per row `ESC [1K`) and SCRSYM (`ESC [25;1H AB ESC [1;2;7m D 7 E` + 75 spaces; after
`ESC [2J` the symbol again with 58 zero bytes).

## #GETTERMINA, RESETSCREEN, BLANKSCREEN read in full (2026-12-09, P41)

Read again in the same KEYPROB link (same addresses as above), every instruction:

| code | what it does |
|---|---|
| 5533B-5541B | record 13150B word 3 := 56B, on every call, before the test. |
| 5545B-5555B | cell 14144B not 0: return (status unchanged, no K). |
| 5556B-5622B | word 0 := 1; 14144B := 1 (before VTINIT, so a set-up that fails is not tried again); word 2 := 56B; word 3 := 56B; word 6 := 0; the word at byte 674B := 0; 14064B := 0; 14054B := 1; 14060B := 1. |
| 5630B-5642B | VTINIT (entry 13623B) with frame word 24B := 0; `ifkret`. VTINIT's code from 13623B does not read b.24. |
| 5643B-5670B | VTINFO with frame words 24B := address of the local array, 30B := 0, 34B := 16B (its descriptor: address, low 0, high 16B), 40B := 17B (the count); `ifkret`. |
| 5671B-5705B | word 3 of the array (`w2 := 3`) to 14154B, word 2 (`w3 := 2`) to 14150B. |
| 5715B-5740B | VTDBUF: 14B bytes from 13134B (INTERF's buffer descriptor) to frame words 24B-34B, word 40B := 1; `ifkret`. |
| 5741B-5763B | MON71 (DescF, DisableEscape; PLANC-LIB's MON71 at 47516B is `MON 71B` with one argument) with record word 0; `ifkret`; return. |

The error form: after each call `ifkret` returns at once with K set and W1 as the callee left it. The
real VT routines give an error that way (VTINIT's exit 13633B-13643B: `w1 := b.14`, `retk`).

RESETSCREEN (1330B-1406B): `#GETTERMINA`, `ifkret`; VTEXIT; on K a nested routine (1347B: `entd`,
`l =: b.24`, `w1 =: b.14`, `ret` - the `ret` leaves RESETSCREEN itself, K and W1 kept); else 14144B := 0.
So an error from VTEXIT leaves 14144B at 1. BLANKSCREEN (1407B-1527B) has the same nested routine
(1426B) after VTCREC(1, 1, 77B, 77B) and after VTWBUF, then 14054B := 1, 14060B := 1.

Measured with the real INTERF and COBOL-85-LIB in sintranx (--mon-log), types 103 and 6: probe SCRRS1
(RESETSCREEN once) gives MON 262B, 143B, 13B, 16B, 50B, 74B, 144B, 74B, 144B, 43B, 17B (VTINIT), two
504B writes (the start-up string, then `ESC [1;1H`), MON 71B with argument 1, then one 504B write
(VTEXIT's entry). Probe SCRRST (RESETSCREEN twice): the second call sets the terminal up again, and
VTINIT does not open the table file the second time (MON 262B, 143B, 13B, 16B, 17B, then the same two
writes, MON 71B, VTEXIT's write). The SCRBLK goldens (2026-12-09) came out the same again.

## BYTDIS read to the end (2026-12-09, P41)

Read again in the same KEYPROB link (rebuilt: planc for the ND-500, `ndlink -v` with `INTERF.NRF`,
`COBOL-85-LIB.NRF`, `MON-CALL-LIB-A00.NRF`, `PLANC-LIB.NRF`; the same addresses), every instruction
from 1530B to 4640B and the inner routines 4641B-5524B; data from the domain file (data part at file
byte 602000h). The index register of a post-indexed operand (`+` in nd500-dis) is bits 0-1 of the
operand byte (I1-I4; nd500x `cpu_instr.c`, post-indexed modes), not shown by the disassembler.

Corrections to the sections above:

- 14160B is not a copy of the screen. BYTDIS copies the text to it from index 0 (`bi3 clr` /
  `bi1 clr` before `laddr 14160B+`, 2000B and 2052B), b.100 bytes, padded with blanks. 1670B-1734B is
  only the "past the screen's end" test.
- A word of the attribute text that is not in the list ends the walk (4622B-4626B: end := high + 1).
  An empty word (two commas, a leading comma) ends it too (3673B-3706B). The walk only goes on while the
  word's start is below the text's high index (3566B-3571B), so a last word of one byte is not looked
  at. The words are put in capitals in the caller's text itself (3622B-3650B).
- Bit n of 14064B is taken as 2**n: the end of BYTDIS masks the word with 56000B, which so numbered is
  bits 12B, 13B, 14B and 16B (INVERSE-VIDEO, BLINK, UNDERLINE, LOW-INTENSITY), and sets 20000B (bit 15B,
  NORMAL).

The entry 32174B that `#XCHAR`, `#BELL`, `#WTEXT` and `#MERK` call is VTWRIT: linked in probe SCRMUL
(COBOL-85-LIB's VTWRIT module at 7746B there, 27741B in KEYPROB), the probe's own VTWRIT calls go to
7746B + 2233B, the same offset in the module (`ents $304`). Its frame: b.24 device, b.30 mode, b.34-b.44
the text's descriptor, b.50 the count (read back after the call), b.54 the flag.

INTERF's data (domain file): 12630B is a descriptor (address, low 0, high 0) of one byte 7 (BEL);
13104B (address, low 0, high 117B) of 80 blanks; 13120B of 80 `.`; 13134B of the 200-byte buffer at
2FE1h. 12314B is a descriptor of length 0.

BYTDIS, the parts not in the list above:

| code | what it does |
|---|---|
| 1547B-1555B | the error routine: `entd`, `w1 =: b.14`, `ret` - leaves BYTDIS with K set and W1 kept. Each call (`if -k go`, else `call 1547B`) goes there on an error. |
| 2142B-2212B | the attribute text (b.54 address, b.60 low, b.64 high) compared by `by scopa` with pad 0 against the empty text: equal (empty, or only 0 bytes): `#GETDISATTR` is not called. |
| 2220B-2231B | record word 4 := b.100 (the length); the word at byte 674B := 0. |
| 2371B-2411B | b.110 := column + length - 1 (only when one of bits 12B-16B is set). |
| 2531B-3002B | bit 17B (AUTO-ERASE) set and record word 6 not above 143B: at index word 6, the line (byte, record byte 34B), the column (344B), column + length - 1 (510B), 0 (200B), and a bit at 654B: 1 when any of bits 12B, 13B, 14B, 16B. Word 6 + 1. |
| 3004B-3071B | the first byte of the copy (index 0 to length - 1) that is not 40B: b.114 := 0, and b.120 := 1 when that byte is above 177B (unsigned). |
| 3073B-3213B | no such byte: `#MERK`(line, column, column + length - 1, the low byte of record word 1), then VTWBUF; on to 3332B. |
| 3215B-3324B | else VTPCUR(line, column), then `#WTEXT` with the descriptor (14160B, 0, length - 1) and b.120. |
| 3332B-3340B | 14060B := 14060B + length (`w add2`: the first operand is the destination). |
| 3347B-3500B | one of bits 12B-16B set: `#FANCY`(line, b.110 + 1, 0), then VTWBUF. |
| 3506B-3545B | 14064B := 20000B when bits 56000B were set, else 0; `ret`. |

The inner routines (each `ifkret` after each call):

| routine | what it does |
|---|---|
| `#XCHAR` 5435B | VTWRIT(record word 0, mode 2, one byte (the code in W1), count 1, flag 3). |
| `#BELL` 4641B | VTWRIT(record word 0, mode 1, the BEL text at 12630B, count 1, flag 3); VTWBUF. |
| `#FANCY` 4732B | VTPCUR(b.24, b.30); bit 15B set or b.34 = 0: `#XCHAR` 20B; else the first of bit 13B (21B), 16B (22B), 14B (23B), 12B (24B); none: nothing. |
| `#WTEXT` 5133B | record word at byte 674B not 0: only VTWBUF. Else VTWRIT(record word 0, mode 2 when b.40 is not 0 else 1, the text, count high - low + 1, flag 3); VTWBUF. |
| `#MERK` 5247B | VTPCUR(b.24, b.30); count b.34 - b.30 + 1; byte b.40 = 40B: VTWRIT(record word 0, mode 1, the 80 blanks at 13104B, count, flag 3); else the same with the 80 `.` at 13120B. No VTWBUF. |

Measured on the real ND-500 VTM in sintranx (--mon-log), types 103 and 6, probe SCRBYT (goldens cut by
golden-from-log.py): every case as read - the BEL before the move (`#BELL` comes before the marks), no
BEL for `XX,BEEP`, `...` for a blank text with PROMPT, `ESC [0m` marks on the call after an attribute
call, a text past the screen's end sends nothing (type 6, line 24 column 79), line and column out of
range keep the old ones. Probe SCRBY0: an attribute call at column 1 gives `#FANCY` column 0, and the
real VTPCUR(5, 0) moves to the cursor's column (`ESC [5;3H` after `ESC [5;3H ESC [0m`).

## FRAME and FULLBAR read in full (2026-12-09, P41)

Read in ndchat's CHATUI built by our planc for the ND-500, linked by `ndlink -v` with the real
`INTERF.NRF`, `COBOL-85-LIB.NRF`, `MON-CALL-LIB-A00.NRF`, `PLANC-LIB.NRF`, disassembled with
`nd500-dis -o -a`; data read from the domain file (data part at file byte 602000h, checked on KEYPROB's
BEL text first). Addresses stand only for that link: FRAME 7476B, FULLBAR 12030B, INTDIS 12531B,
`#GETTERMINA` 20600B, `#XCHAR` 20510B, VTPCUR 50661B, VTWBUF 34660B, VTWRIT's entry 46000B (module
43545B + 2233B, as in KEYPROB). INTERF's common block `#CB00` is at data 73244B here and 13150B in
KEYPROB, so CHATUI 74150B/74154B/74244B/74250B are KEYPROB's 14054B/14060B/14150B/14154B (line, column,
lines, columns). Two cells new here: 74170B (KEYPROB 14074B) the width, 74174B (14100B) the height.

BLANKSCREEN (KEYPROB 1447B, 1452B) passes `w move $77`: the short constant 3Fh, which the real compilers
write for -1 (docs/be-nd500/code-patterns.md); so the call is VTCREC(1, 1, -1, -1), the whole viewport.

FULLBAR(line, col, height, width), a vertical bar standing on `line`, the height in quarter lines:

| code | what it does |
|---|---|
| 12036B-12060B | `#GETTERMINA`, `ifkret`; the error routine at 12047B as FRAME's. |
| 12062B-12156B | plain return (nothing sent) when line < 1 or > lines, col < 1 or > columns, height < 1, line * 4 - height < 0, width < 1, or width - 1 + col > columns. |
| 12160B-12213B | line, col, height, width into 74150B, 74154B, 74174B, 74170B. |
| 12217B-12247B | b.64 := 244B; b.54 := height / 4; `W2 DIV4 height, 4, R3`: the remainder (ND-05.009.4 11.14: quotient to the third operand, remainder to the register) into b.60. |
| 12251B-12371B | for i = 1 .. b.54: VTPCUR(line - i + 1, col), then width times `#XCHAR` 244B. |
| 12372B-12432B | VTPCUR(line - b.54, col), also when no part is left. |
| 12433B-12511B | b.60 > 0: width times `#XCHAR` (240B + b.60). |
| 12512B-12530B | VTWBUF; return. |

FRAME(line, col, height, width, attr):

| code | what it does |
|---|---|
| 7504B-7526B | `#GETTERMINA`, `ifkret`; the error routine at 7515B (`entd`, `l =: b.134`, `w1 =: b.14`, `ret`). |
| 7530B-7704B | plain return when line < 1 or > lines - 1, col < 1 or > columns - 1, height < 2 or height + line > lines + 1, width < 2 or width + col > columns + 1. Then the four into 74150B, 74154B, 74174B, 74170B. |
| 7705B-7745B | b.60, b.64, b.70, b.74 := 0; the attribute text (b.44 address, b.50 low, b.54 high) against the empty text at 72164B (`by scopa`, pad 0): equal, no walk. |
| 7750B-10357B | the same walk as `#GETDISATTR`: words split at `,`, a-z put in capitals in the text itself, an empty word or a word not in the list ends it, the walk goes on only while the start is below the high index. The words (descriptors length + address in the data): `HEADING` (72204B) sets b.60 and `REMARKS` (72224B) b.64, each only when the height is 4 or more (10144B, 10221B; else the word falls to the next compares, finds nothing and ends the walk); `AUTO-ERASE` (72250B) b.70; `SPACE-FILL` (72274B) b.74. |
| 10362B-10530B | b.70 and record word 6 not above 143B: at index word 6, record bytes 34B := line, 344B := col, 510B := col + width - 1, 200B := line + height - 1 (BYTDIS writes 0 there); word 6 + 1. Byte 654B is not written. |
| 10532B-11122B | b.100 := width - 2. VTPCUR(line, col), `#XCHAR` 267B, VTWRIT(record word 0, mode 2, the text at 72304B, count b.100, flag 3) with b.100 read back, `#XCHAR` 271B. VTPCUR(line + height - 1, col), 261B, the text at 72320B, 263B. |
| 11123B-11416B | for i = 1 .. height - 2: VTPCUR(line + i, col), 256B; with SPACE-FILL VTWRIT(record word 0, mode 1, the text at 72334B, b.100, flag 3), else VTPCUR(line + i, col + width - 1); then 256B. (nd500-dis decodes the `loopi` at 11412B wrong: its displacement is the two bytes 377B 133B, back to 11145B; the next instruction is `w test b.60` at 11417B.) |
| 11417B-11610B | HEADING: VTPCUR(line + 2, col), 264B, the text at 72350B, 266B. |
| 11611B-12010B | REMARKS: VTPCUR(line + height - 3, col), 264B, the text at 72364B, 266B. |
| 12011B-12027B | VTWBUF; return. |

Data: 72304B, 72320B, 72350B, 72364B name 80 bytes of 260B (data 71724B, low 0, high 117B); 72334B
names 80 bytes at 72044B: 79 blanks and a 0 byte at index 117B (FRAME sends at most 116B bytes).

Measured on the real ND-500 VTM with the real INTERF in sintranx (--mon-log), types 103 and 6, probes
`tests/screen/SCRBL1.PLNC`, `SCRFUL.PLNC`, `SCRFRM.PLNC` (goldens cut by golden-from-log.py): our
SCREEN.PLNC with VTLIB gives the same bytes on both types.

INTDIS (12531B-14602B) is not read: it calls `#GETDISATTR`, `#BELL`, `#FANCY`, `#MERK`, `#WTEXT`, VTPCUR,
VTWBUF and `#SINTASC` (21040B, INTERF's number-to-text routine, not read either).

## INTDIS and #SINTASC read in full (2026-12-09, P41)

Read in the same CHATUI link (made again: our planc for the ND-500, nd500-as, `ndlink -v` with the
real `INTERF.NRF`, `COBOL-85-LIB.NRF`, `MON-CALL-LIB-A00.NRF`, `PLANC-LIB.NRF`; the same load
addresses as above), disassembled with `nd500-dis -o -a`. INTDIS 12531B-14602B, `#SINTASC`
21040B-21570B; `#GETDISATTR` 16621B, `#BELL` 17714B, `#FANCY` 20005B, `#WTEXT` 20206B, `#MERK` 20322B.
Arguments from b.24: line, col, len, the number (one word: SCREEN:SYMB says INTEGER4), the attribute
text (b.44 address, b.50 low, b.54 high). Short constants are 6-bit signed (as `$77` = -1).

INTDIS(line, col, len, val, attr):

| code | what it does |
|---|---|
| 12537B-12561B | `#GETTERMINA`, `ifkret`; the error routine at 12550B (`entd`, `l =: b.104`, `w1 =: b.14`, `ret`). |
| 12563B-12567B | len not above 0: plain return. |
| 12570B-12633B | line into 74150B when 1..lines, col into 74154B when 1..columns (else the kept ones stay). |
| 12642B-12710B | plain return when (line - 1) * columns + len + col > lines * columns. |
| 12711B-12761B | `#GETDISATTR` unless attr equals the empty text at 72400B (`by scopa`, pad 0). |
| 12767B-13017B | the field: len blanks at 74254B (KEYPROB 14160B, BYTDIS's copy), `by sfill`. |
| 13022B-13051B | val 0 and bit 10B (PROMPT) or bit 37B (BLANK-WHEN-ZERO) of 74160B: no number (the field stays blank). |
| 13054B-13131B | b.70 := 0; `#SINTASC` with W1 = val, the field's descriptor (74254B, low 0, high len - 1), r.40 := 0 (start), r.44 := 12B (base 10). |
| 13133B-13211B | b.70 := #SINTASC's next index (r.40); `by smove` from #SINTASC's text descriptor (its frame r.50 address, r.54 low, r.60 high) to len - b.70 (index register W2) with b.70 bytes. |
| 13213B-13252B | b.70 < len: len - b.70 blanks from index 0. |
| 13255B-13312B | #CB00 word 4 := len, byte 674B := 0, word 1 := 40B; PROMPT: word 1 := word 2. |
| 13314B-13336B | bit 11B (BEEP): `#BELL`. |
| 13344B-13560B | any of bits 12B-16B: b.64 := col + len - 1; `#FANCY(line, b.64 + 1, 0)`, `#FANCY(line, col - 1, 1)`, VTWBUF. |
| 13566B-14037B | bit 17B (AUTO-ERASE) and word 6 not above 143B: the four bytes and the bit at 654B, word 6 + 1 (as BYTDIS step 9). |
| 14041B-14126B | the first byte of the field that is not a blank (b.74 1 when none, b.100 1 when above 177B). |
| 14130B-14250B | all blanks: `#MERK(line, col, col + len - 1, word 1)`, VTWBUF. |
| 14252B-14361B | else VTPCUR(line, col), `#WTEXT` (descriptor 74254B, 0, len - 1; flag b.100). |
| 14367B-14375B | `w add2 74154B,r.20`: col := col + len (add2 a,b stores in a: `w add2 b.150,$2` at 27411B can only store in b.150). |
| 14404B-14535B | any of bits 12B-16B: `#FANCY(line, b.64 + 1, 0)`, VTWBUF. |
| 14543B-14602B | 74160B := 20000B when any of bits 12B, 13B, 14B, 16B, else 0 (bit 37B cleared too). |

`#SINTASC` (W1 the number; b.24-b.34 the text descriptor, b.40 the start, b.44 the base):

| code | what it does |
|---|---|
| 21046B-21110B | b.50 := the number, b.64 := start, b.70 := high, b.100 := 1, b.114 := base. high < start, base < 2 or base > 44B: `w bmove $0,b.50,$3` (an empty descriptor), return. |
| 21111B-21127B | number 0: '0' (60B) at start, start + 1, to the end. |
| 21132B-21154B | number < 0 and base 10: `w1 neg`; else the word as it is. b.104 and b.110 := it. |
| 21156B-21264B | the first quotient, unsigned, in two halves: `w shl r1,$60` (-16, right) gives hi, `and 177777B` lo; `udiv` (ND-05.009.4 11.16: quotient to the third operand, rest to the register) of each by the base; quotient = (hi / b) * 65536 + lo / b + ((hi mod b) * 65536 + lo mod b) / b, into b.120 and b.110. |
| 21266B-21307B | digits: b.100 + 1 for each `udiv` of b.110 by the base until 0. |
| 21311B-21400B | start + digits - 1 > high, or = high for a negative number in base 10: '*' (52B) from start to high, next index high + 1. |
| 21402B-21431B | next index b.40 := start + digits; negative in base 10: '-' (55B) at start, b.40 + 1. |
| 21433B-21543B | from b.70 := b.40 - 1 backwards while b.104 is not 0: rest = b.104 - b.120 * base, below 10 + 60B, else - 10 + 101B; b.104 := b.120, b.120 := `udiv` base. |
| 21545B-21570B | the descriptor (address b.24, low the start, high b.40 - 1) into b.50-b.60 of its own frame, where INTDIS reads it after the return. |

Measured on the emulated ND-500 (nd500x, in sintranx --mon-log) with the real INTERF, types 103 and 6
(probe `tests/screen/SCRINT.PLNC`, goldens cut by golden-from-log.py): our SCREEN.PLNC with VTLIB gives
the same bytes on both types. Two results of nd500x differ from the code above and are left out of the
probe (BUGS P41):
- field 4, number 123: nd500x sends ` 111`. The `by smove` moves the 3 digits from index 0 to index 1;
  ND-05.009.4 (and the microcode's MOVE_BYTES, nd500x docs/instruction-reference/STRING.md) says SMOVE
  takes care of overlap, which gives ` 123`; nd500x's Smove.c copies forward. SCREEN.PLNC takes the
  bytes from the end (as the manual).
- 2147483647 in a field of 12: nd500x sends `2121212121`; the steps above give `2147483647`
  (worked through by hand). 30000, -30000, 100000 and -100000 are equal. Not found why.

## VTWRIT's cursor move for any answer (2026-12-09, P37 thirteenth round)

Read in probe `tests/screen/SCRMOV.PLNC` linked by `ndlink -v` against COBOL-85-LIB:NRF (VTWRIT module at
800104Ah, VTPCUR at 8001A96h; cells: line 8001BD8h, column 8001BDCh, viewport height 8001BC0h, width
8001BC4h, first line 8001BC8h, first column 8001BCCh, the screen's corner 8001E00h/8001E04h set by VTINIT
at 8000C71h-8000C84h, column move 8001E40h, line move 8001E44h, VTPREVE 8001E50h), `nd500-dis`:

- 800118Ah-80011D7h: F bit 6 clear: column F AND 3 (negated by bit 2), line (F AND 18h) >> 3 (negated by
  bit 5); bit 6 set: column F AND 7, line (F AND 38h) >> 3;
- 80011DDh-80011F2h: an F other than a VTPREVE that is not 0, or bit 6 set, returns 100Fh (flush first);
- 8001284h-80012A2h: column + move below 1 or past width + 1 - E goes to the flag routine (800104Ah);
- 80012CDh-8001311h: line + move below 1 or past the height returns 1010h, flag 4 wraps instead;
- 800135Eh-80013E3h (bit 6): corner + move past the width or the height returns 1010h; a viewport not at
  the corner moves through VTPCUR;
- 8001431h-800147Dh: bit 6 clear adds the moves, bit 6 set puts corner + move (each when not 0);
- 8001483h-800149Ch: after that, a column past the width less E calls the flag routine.

Measured on the real ND-500 VTM in sintranx, type 103 with part 3 words 32-34 edited (gate cases mov,
mv2), cursor read with VTINFO:

| F | from 5;10 fl 1 | 6;80 fl 2 | 7;1 fl 1 | 25;10 fl 2 |
|---|---|---|---|---|
| 1 (unedited) | 5;11 | sent, `ESC [7;1H`, 7;1 | 7;2 | 25;11 |
| 9 | 6;11 | sent, `ESC [8;1H`, 8;1 | 8;2 | nothing, 10020B |
| 5 | 5;9 | 6;79 | nothing, 10021B | 25;9 |
| 42h | 5;2 | 6;2 | 7;2 | 25;2 |
| 52h | 2;2 | 2;2 | 2;2 | 2;2 |
| 8 | 6;10 | 7;80 | 8;1 | nothing, 10020B |
| 28h | 4;10 | 5;80 | 6;1 | 24;10 |

VTWRIT in VTLIB.PLNC copies this; what is not measured is refused with 8 (BUGS.md P37).

## Bytes that start no key: the ND-500 VTBREAD (read and measured 2026-12-09, BUGS.md P42)

Read in probe `tests/screen/SCRESC.PLNC` linked by `ndlink -v` against COBOL-85-LIB:NRF (VTINBT module at
354B, VTBREAD module at 6723B-15405B, program addresses of that link), `nd500-dis -o -a -S 1`. The bytes of a
key go into a buffer (16220B, a use index and a count); the read-more routine at 10562B reads one byte only
when the index has reached the count (at most 50, then error 10071B). Every first byte is matched against
part 5 (12567B-13660B); when nothing matches (14174B) the byte at the index is used alone, through part 0 when
it lies in the range VTINIT took from record bytes 22B-23B, else as itself; the rest stay for the next call.
Rules of the entries, other than the ND-100 notes above: element 02 is two characters (the first a digit, the
second taken as code - 60B), the count of places is the last range element's, lengths round up to even, and a
head byte n with bit 7 clear (type 6: `01 1B`) starts a list of strings matched after the entries
(13663B-14164B). Measured on the real VTM in sintranx (goldens `tests/screen/golden/SCRESC.*`):

| type | typed | real VTM gave (octal) |
|---|---|---|
| 6 | ESC `/` | 33, `/` (the VTM wrote the `/` itself) |
| 6 | ESC `[` `Z` | 31 (second list, fourth string) |
| 6 | ESC ESC `c` | 33, 33, `c` |
| 6 | ESC `[` `2` `/` `~` | 335 (the code of ESC [19~) |
| 103 | ESC `[` `A` | 33, `[`, `A` |
| 103 | ESC `[` `1` `Z` `_` | 214 (the code of ESC [52_) |

Copied into `src/planc/runtime/screen-planc/VTLIB.PLNC` (escPlace and VTINBT, ND-500 only; the ND-100 VTBREAD is
not read for this).

The VTM's echo of such a later byte (14746B-15073B, same link): written through VTOPSTRING when the byte's
bit is set in the echo table (17522B), clear in the break table (17602B), and the strategy cell 17350B is
at least 3. VTINBT passes 17350B to VTBREAD; only VTINIT (5) and VTBREAD set it, so a program's own MON 3B
does not change it (measured with MON 3B -1). With a VTDBUF buffer on, VTOPSTRING puts the echo into the
buffer; before every read the read routine (6727B-7174B) sends the buffer: as the output part of MON 511B
when the buffer is on for the same device (and type cell 1, record byte 17521B at least 111B), else by
VTWBUF followed by MON 503B. Measured (probe `tests/screen/SCRESB.PLNC`, ndchat CHAT): the `/` after ESC
went out in MON 511B with the buffered cursor moves. VTLIB calls VTWBUF before each read (MON 504B, same
bytes and order).

## Where things are

- Index decode and record dump: done by hand with `ndtool -x` and `xxd`. No tool is in the repo yet.
- Terminal type numbers: NDInsight `Developer/Languages/Application/PLANC-VTM-PROGRAMMING-GUIDE.md`
  lines 242-248.
