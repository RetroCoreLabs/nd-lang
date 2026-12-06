# Screen library from ND's terminal tables: analysis

The owner's request (2026-12-05): a screen library written in PLANC. It reads ND's own terminal
table file `DDBTABLES-n:VTM` the way the real VTM does. One chat client source then builds for
.snx, ND-100 and ND-500 with our planc, and keeps the VTM and PLANC-SCREEN routine names and
parameters that the chat calls. Only TDV 2200 and VT100 matter. The C# chat client does not use it.

This file holds what has been measured so far, and what is still to be found before any code.

## The versions of the table file (C, D, E, G) and who picks one

Measured 2026-12-06 on the files of the lane-2 SYSTEM user (md5 of each file, the index of each
read with the same reader as below):

| file | bytes | same as | what it holds |
|---|---|---|---|
| `DDBTABLES-C11:VTM` | 28562 | D, D11 (byte for byte) | 19 terminal types |
| `DDBTABLES-D:VTM`, `DDBTABLES-D11:VTM` | 28562 | C11 | the same 19 types |
| `DDBTABLES-E:VTM`, `DDBTABLES-E11:VTM` | 30610 | each other | the same 19 types; 7 entries are longer |
| `DDBTABLES-G06:VTM` | 72186 | - | a different layout; the reader below does not fit it |

- **The letter is the version of the file, as in ND's other product names** (`XMP-500-B02`,
  `LINKER-B01`, `NPL-1896D`). What the digits after it (`11`, `06`) mean is NOT known. C11 is the
  same file as D, so not every new letter changed the contents.
- **D to E:** both list the same 19 types (2, 3, 6, 53, 80, 83, 90, 93, 100, 103, 106, 110, 113,
  121, 131, 132, 134, 135, and 999 as the end). E has longer entries for seven of them, all in the
  TDV range: 90 (946 words in D, 1100 in E), 93 (820, 1044), 100 (948, 1023), 103 (868, 1049),
  106 (870, 878), 110 (880, 1083), 113 (918, 1097). The other 11 entries have the same length in
  both. What the extra words in E do has not been compared yet.
- **G:** its head words are `0 1 0 19 3338 21608`, not `0 0 0 0 0 19` as in C, D and E, so it is a
  newer format. It is not decoded here.

**Who chooses the version: the program's own library, not SINTRAN.** The file name is written
into the VTM library the program was linked with, and the library opens that one name:

- the ND-100 library `(SYSTEM)VTMR:BRF` holds the text `DDBTABLES-D     :VTM` (see "The reader"
  below);
- the ND-500 library `COBOL-85-LIB:NRF` holds the text `DDBTABLES-E     :VTM`, and the probe's
  MON log shows VTINIT opening exactly `DDBTABLES-E:VTM` (MON 50B);
- the ND Linker `LINKER-B01:DOM` holds the text `DDBTABLES-G:VTM`, and its install floppy ends with
  the message "File: DDBTABLES-G:VTM or a newer version on user SYSTEM." (seen in the nd100x
  repository's install-dialogue test).

So several versions sit side by side on user SYSTEM because programs built with different library
versions are installed together, and each needs the file its library names. SINTRAN's part is the
terminal TYPE: VTINIT asks for it with MON 16B (GetTerminalType, 103 on the TDV 2200 test
terminal) and looks that number up in the file's index. SINTRAN does not choose or redirect the
file. A program cannot ask for a version at run time; it gets the one its library was built with.
Whether a library tries another version when its own is missing is NOT known - not measured.

For our library: the chat on the ND-500 is linked with `COBOL-85-LIB:NRF`, so the E file is the
one measured here and the one to decode first. D is the file the ND-100 build will meet.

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

## What has to be found next

1. **The reader in the real VTM.** Find the routine that opens `DDBTABLES:VTM`, picks the
   record and indexes into it. The routines are in the ND-500 link:
   - INTERF.NRF (the screen routines);
   - COBOL-85-LIB.NRF (the VT* routines);
   - on the ND-100, VTMR:BRF.

   Each record field is named by the routine that uses it: cursor position, clear, frame
   characters, attributes, key decoding. NDInsight `Developer/Languages/Application/VTM-API-REFERENCE.md`
   already names the units and the echo/break table at offsets 0..160B and 710B.
2. **The exact routine list the chat calls**, with their parameters. These are the VTM routines
   and the PLANC-SCREEN routines (BYTDIS, INTDIS, FRAME, FULLBAR, BLANKSCREEN, RESETSCREEN, ...)
   in ndchat `src/planc` (CHAT, CHATUI, KEYPROB). Each one gets what the real routine sends on
   a VT100 and a TDV 2200, measured on lane 2 with the real library. Those byte strings are the
   goldens for our unit tests.
3. **Design, then code.** The library is one PLANC source in nd-lang, built by our planc for all
   three targets. It reads the record once per program, and keeps the routine names and
   parameters of the real routines.

## The reader: where to look (found 2026-12-05, not yet read)

- The ND-100 VTM routine library is `(SYSTEM)VTMR:BRF` (28052 bytes, 1998-08-24) on the
  BIGDISK0-K-100 pack of the nd100x repository. It is the vendor file VTM-R-D:BRF.
- The file name the library opens is in it as text: `DDBTABLES-D     :VTM` at byte 0x609A, next to
  the message " FILE DOES NO[T ...]". So the opening code is in this library, near the end.
- The library has 78 units. nd-lang's `brfdump` (src/brf) lists them with their byte positions.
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

## Where things are

- Index decode and record dump: done by hand with `ndtool -x` and `xxd`. No tool is in the repo yet.
- Terminal type numbers: NDInsight `Developer/Languages/Application/PLANC-VTM-PROGRAMMING-GUIDE.md`
  lines 242-248.
