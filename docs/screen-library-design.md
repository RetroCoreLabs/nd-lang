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

## Tests

Unit tests in `tests/unit` run the library against each measured probe: the same call sequence must
give the same bytes as the real VTM's MON 504B log, and every proved key sequence must give the
measured code. A record that the library cannot read gives a named refusal, and a test checks that.
