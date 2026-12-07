# PLANC screen library - design

The screen library is the VTM decoding library for PLANC. It reads ND's terminal tables
(`DDBTABLES-n:VTM`) the way VTM does, and gives programs VTM's routine names, so one PLANC program
drives any terminal type without knowing its bytes. The measurements behind every rule here are in
`screen-library-analysis.md`. This page says what the library is, and what is still missing before
it can be written.

## Where it runs

| target | what provides VTM today | what this library does there |
|---|---|---|
| .snx | nothing: the .snx runtime has no VTM routines, so CHAT and CHATSV do not link | provides the VTM routines |
| ND-500 | the real VTM in `COBOL-85-LIB:NRF` | the same source builds and is compared byte for byte with the real VTM |
| ND-100 | the real VTM in `VTMR:BRF` | as on the ND-500 |

On the ND-100 and ND-500 the real library stays the reference. Our library is checked against what
it sends; it does not replace it on those machines unless the owner decides so.

## Rule: copy the real VTM

Every byte the library sends and every key code it returns must equal what the real VTM does for the
same call on the same terminal type, measured in sintranx (the method in the analysis: a probe
program, the MON 504B log, one-byte edits of the table to prove which word is read). Where the real
VTM's behaviour is not known, the routine refuses by name rather than guessing.

## The routines, in the order they are needed

The chat programs call five (`screen-library-analysis.md`, "The first routines the library needs"):

1. `VTINBT` - read one key, decoded. Proved for TDV 2200 (type 103, keys `ESC [nn _`, nn = 00-87) and
   for VT100 (type 6: control keys, cursor keys, `ESC [n~` n = 1-6, keypad `ESC O l/m/p/x/y`).
2. `VTPCUR` - move the cursor. Template words known for type 103.
3. `VTCREC` - clear a rectangle: spaces row by row, the same on types 103 and 6.
4. `VTDSCR` - set the viewport: no output, an origin and a clip rectangle. Clip status codes 4113 and
   4121 are measured (NDInsight `VTM-API-REFERENCE.md`).
5. `VTWBUF` - send what is buffered.

Then `VTINIT`, and the clear routines measured already (`VTCSCR`, `VTCEOL`, `VTCBOL`, `VTCLIN`).

## One key code on every target

VTINBT's third argument comes back differently today: the ND-500 VTM writes the code as one byte in
the top byte of a 32-bit INTEGER, the ND-100 VTM writes the whole 16-bit word (ndchat keeps that in
`src/include/<target>/VTKEY.DEFS`). Decided by the owner (2026-12-07): the library behaves like the original on each
target - the same key form as the real VTM there, and no extra routine with one form everywhere.

## What is missing before the library can be written

1. **How a received sequence finds its key code - mostly solved.** The record header gives the list
   starts (part 0 for control keys, part 1 for escape keys), and part 5 holds the sequence patterns
   (fixed byte, character range, number range) that number the places in the list (proved by edit,
   see the analysis). Still open: why the first place is 6, part 5's 12-byte head, the `04 02`
   element. Output: part 4 holds per-routine sequence numbers, counted in words from part 5 + byte 0x24 + 5
   (proved on both types); the `C6`/`C8` entries are output templates.
2. **The `00 xx` key words** (TDV keys 68-81): output rule proved, and the first code, 159, is the
   SHIFT-FUNK key's own code (measured). Why FUNK alone gives nothing is not known.
3. **What parts 3 and 5 of a record hold** (the output templates are in there; only the cursor and
   clear words of type 103 are mapped).
4. **The G format's pair table and slot choice** (7S/7B/8S/8B), if G is to be read at all; C, D and
   E are the formats the ND-100 and ND-500 libraries open.

## Decoding recipe (from the proved facts)

Every step below is proved by an edit or a measurement in `screen-library-analysis.md` on types 6
(VT100) and 103 (TDV 2200); the library refuses by name anything outside it.

1. **File** `DDBTABLES-E:VTM` on the ND-500, falling back to `DDBTABLES-D:VTM` when there is no E file;
   `DDBTABLES-D:VTM` only on the ND-100 (each as its real VTM does). All offsets and lengths count 16-bit
   words, big-endian. Word 5 (bytes 10-11) holds
   the number of index entries (19); from byte 0x4C the index, 16 bytes per entry: type, record offset,
   record length, 0. Not found: send the file's own "This terminal type is unknown" text.
2. **Record header**, words 0-6: part 0..part 5 (word offsets in the record), then lines << 8 | columns.
3. **Control keys**: if the code is at most byte 0x13 of the record (`1F` on type 6, `00` on type 103),
   the word at part 0 + 6 + code; otherwise the byte comes back raw (proved by edit both ways; the
   exact bound is not tested).
4. **Escape sequences**: walk part 5's entries after its 6-word head. An entry is `80 | length` (bytes,
   itself included) then elements: `00 c` a fixed byte, `01 lo hi` one character in a range, `02 lo hi`
   a decimal number in a range. Each value an entry accepts takes the next place, the first place being
   6; the key word is part 1 + place. Entries with bit 6 set (`C6`, `C8`) are output templates, not keys.
5. **Key word**: `80 xx` gives the code xx; `00 xx` gives code 159 (SHIFT-FUNK) then (xx + 1) / 2.
6. **Output**: the base is part 5 + byte 0x24 of the record + 5 words. Part 4 words 8.. hold, per
   routine, a word offset from the base: VTINIT's string (part 4 word 8), VTCSCR, VTCEOL, VTCBOL,
   VTCLIN (words 11-14). At that offset is either a length byte and the plain bytes, or (top bit set) a
   template number (low 7 bits; the first part 5 template counts as 3) and the character for the
   template's `03` element.
7. **Cursor move**: part 4 word 6 is the lead-in, a word offset from the output base read as in step 6
   (proved by a sweep on type 103, matches type 6); in word 7 bit 0 of the high byte picks absolute or
   step moves and the low byte is the final letter (proved on type 103 only); rows and columns are 1-based; the record's bytes 0x0E and 0x0F
   are added to them (measured once; their full meaning is not known).
8. **Behaviour around output**: VTPCUR sends one move; VTCEOL and each VTCREC row move to the cursor,
   act, and move back; VTCREC clears with spaces row by row and ends at its top-left; VTWRIT sends its
   text with no moves, cut to its length; VTDSCR sends nothing and adds its origin to later positions.

Not yet known and refused until it is: what fixes the "+ 5" in step 6 and the first place 6 in step 4
(both fit every record measured), the `04 02` element, part 4 words 9-10 and 15-18, part 3, and the
G-format file (VTM opens the E file on both machines, so G is not needed to copy it).

## Tests

Unit tests in `tests/unit` run the library against each measured probe: the same call sequence must
give the same bytes as the real VTM's MON 504B log, and every proved key sequence must give the
measured code. A record that the library cannot read gives a named refusal, and a test checks that.
