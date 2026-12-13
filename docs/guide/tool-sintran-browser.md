# sintran-browser - data for the SINTRAN kernel browser

`sintran-browser` writes one JSON file per SINTRAN III version (K05, L07, M06) for the kernel browser page
of the NDInsight documentation site. The page itself is kept in NDInsight; this tool only makes its data.
It reads an NDInsight checkout and changes nothing in it.

```text
sintran-browser --ndinsight <NDInsight folder> --version K05|L07|M06 -o <out.json>
```

Exit status 0 written, 1 an input could not be read, 2 wrong arguments. A one-line count is printed.
Run 2026-12-12 on all three versions: a few seconds each, 7.5 to 9.5 MB of JSON each.

Source: `src/sintran-browser/`. Target `sintran-browser`; unit tests `sintran_browser_tests` (ctest
`sintran_browser_unit`) on fixtures in `tests/sintran-browser/`, cut with `od` from the real carved images.
Disassembly: `nd100_disasm` from `toolchain/nd100/nd100-tools/nd100-dis/decode.c` (MIT), ND-100 mode, built as the
library `nd100dis`.

## What it reads (paths inside the NDInsight checkout)

| Input | Path |
|---|---|
| GOTAB (256 words at symbol `MGOTA`) | `tools/sintran-segment-carver/versions/<K\|L\|M>-VSX-500/segments/026-S3IMPIT.bin` |
| TYPET, TMCTA, MCTAB, MPPTA | the same folder, `044-S3IDPIT.bin` |
| page-table images | `006-S3FS.bin` (4), `050-S3I5PIT.bin` (5), `025-S3IRPIT.bin` (10), `026-S3IMPIT.bin` (12), `066-S3IIPIT.bin` (15, L07 and M06 only) |
| load addresses, segment symbol files | the `.meta.json` beside each `.bin` |
| resident common code (base 0) | `.../resident/*DATA_commoncode.bin` |
| symbols | `SINTRAN/NPL-SOURCE/SYMBOLS/<version>/<file>.SYMB.TXT` |
| manual text and parameters | `Developer/MON/calls/<n>B_<name>.yaml` |

Table addresses are fixed in `kb_build.c`, from `SINTRAN/OS/31-MON-CALL-HANDLER-TABLE.md`,
`34-MON-CALL-DISPATCH-K05-L07-M06.md` and `35-MON-CALL-LEVEL-AND-PAGE-TABLE.md` (section 3), and match the
symbols of the same names: GOTAB K05 045754, L07 071233, M06 072047; MCTAB 005545 / 005620 / 005604; TYPET
005245 / 005310 / 005274; TMCTA 005345 / 005420 / 005404; MPPTA 006145 / 006220 / 006204 (MCTAB + 400);
MFELL 046632 / 072114 / 072730 (M06: not a symbol, doc 34's reading of GOTAB slots 0 and 3).

## How a call is routed

For MON 0 to 377 the GOTAB word decides, and each shape is checked against the bytes:

- equal to MFELL (words `146165 153427 . 153422`): to level 2, handler = MCTAB[n] (0 = not known);
- a stub `LDA` + `JMP` (or the `LDA` alone) to a routine whose first word is `153442` (IOB14): a fast call,
  level 4, page table 10, handler = the word the `LDA` loads;
- anything else: run straight from level 14 (for example MON 200B -> XMSGY); page table not known.

For an MFELL call: class = TMCTA byte n (even n the left byte), RT routine = TYPET[2 class], background
routine = TYPET[2 class + 1] (which of the pair is RT is inferred in doc 35), ILMER = illegal. Then:

- a class routine equal to the handler (MON 0, 134, 135) or DIREX: level 2, page table 12;
- class 33 and 36 (MON 333, 344): doc 35 section 6 reads the class routine as entered on level 2 in page
  table 12; how it reaches the handler is not followed. This is that document's reading, not derived here;
- all others: level 1, page table MPPTA byte n.

Numbers 400 and up come from the YAMLs only; they have no route (doc 31 note D).

## Which image the code is read from

Page table 4 `006-S3FS`, 5 `050-S3I5PIT`, 10 `025-S3IRPIT`, 12 `026-S3IMPIT`; an address below that image's
load address, and page table 7, the resident common code (doc 35 section 4). Where the page table is not
known (the level-14 code), the code is read from `026-S3IMPIT` inside its range, else from the common code,
and `warning` names the segment. Routines are keyed by segment + start: the same address is different code in
different images (MON 1 INBT at L07 032471 is code in 025-S3IRPIT; 026-S3IMPIT holds other words there).

## How a routine is followed

Entries: every handler, every class routine (level 2, page table 12), every non-MFELL GOTAB target, MFELL,
and CALLP. Then every `JPL` target and every `JMP I` target becomes a routine of its own, with the caller's
page table, until nothing changes. Bare symbols are not used as entries.

The flow follows `JMP` (P-relative), conditional jumps (both ways), `SKP`, `BSKP` and `MIN` (the next word
and the one after), `JPL` (goes on at the next word, and at the one after when the called routine has a
return to L + 1, `146542`). It ends at `EXIT` (`146142`), `146542`, `LEAVE`, a `JMP I` through a literal (a
far jump: the target is its own routine, in `jumps_to`), or the entry of another known routine. Words used
P-relative as operands or literals are marked data. Not followed, and noted: a jump or call with `,X` or
`,B`, a literal of 0, a register op that writes P, a word `nd100_disasm` does not know, a word that is
000000, an address no image of the page table holds. A call that never returns is not detected.

## Device interrupts

From `SINTRAN/OS/36-DEVICE-INTERRUPTS-AND-BREAKPOINTS.md`, checked against the bytes of all three versions
(2026-12-13):

- Level 10 + k reads the ident code; `ITB1k[code - 1]` is the device block (0: no device). The tables are at
  the symbols `ITB10`..`ITB13` (K05 145344 / 145513 / 145535 / 146044, L07 153414 / 077637 / 153563 / 154075,
  M06 155732 / 077425 / 156101 / 156334), sizes 147 / 22 / 156 / 156 (L07 levels 12 and 13: 205).
- Levels 10, 12, 13 and K05 level 11 run in page table 12 (`026-S3IMPIT`); level 11 on L07 and M06 runs in
  page table 15 (`066-S3IIPIT`), and its table is in that image.
- Codes above the table are in the level's own list of (code, block) pairs, at the symbols `ITE10`..`ITE13`
  (K05 145713 / 145727 / 145763 / 146035, L07 153770 / 077661 / 154012 / 154066, M06 156257 / 077447 /
  156275 / 156325). Each level's code loads that address with an LDX (checked in the bytes, for example L07
  level 10: LDX at 033610 reads 153770 from 033731). The list ends at the first code 177777; a pair with
  code 0 is skipped. The list after `ITB12` is level 10's, not level 12's. `ITE13` is empty in all three.
- Three L07 driver addresses were read on a running L07 (the block - 1 words are empty on disk). One is added
  only when the word before it is a `JPL I` that reaches the level's ID routine (doc 36 section 3; `ID10`
  and `ID11` are not in the symbol lists): straight, or through a stub of at most 8 words that do not jump,
  skip or change L and end in `JMP I` through a pointer to it. Disk 056125 and floppy 1 047535
  (066-S3IIPIT) call ID11 straight; terminal 1 output 056726 calls the stub 055720 (ION, COPY, LDX ,B 0,
  STA ,X -1, JMP I 43 reading 055767 = 033537 = `ID10`). All three are added. They are
  in `interrupts_running_machine[]`, with the source "read on a running L07 (carving session)".
- `--running tests/sintran-browser/running-interrupts.json`: every ident table and pair list entry read on running
  K05, L07 and M06 systems after start (level, code, block, found_in, continue_at = the word at block - 1;
  null when it was 0 or 1). Each `interrupts[]` entry gets `running` {block, continue_at}, or null when the
  code was not on the running system. Every distinct (level, continue_at) is decoded from the address itself
  in the level's image, with entry_of "level N interrupt, read on a running <version>"; the word before is
  reported (`running_system.entries[].word_before`), not required to be a call. An address outside the
  level's image is listed in `running_system.refused[]`.
- The word at block - 1 (`044-S3IDPIT`) is where the driver goes on. It is followed as a routine only when
  it lies inside the level's own image. On disk most of these words are 0 or 1 (set at run time), and
  codes 150-155 on levels 12 and 13 hold placeholder HDLC blocks that SINTRAN fills in at start: those are
  listed with a note and not followed.
- HDLC (doc 36 section 5): the 8-word request table (K05 062056, L07 103626, M06 104604). Entries 1 and 2
  are `JMP I ,B 73` (125473) and `JPL I ,B 72` (135472), so they go through B+73 and B+72 of the block; the
  other entries are followed. The HDLC 1 blocks (K05 045124 / 045266, L07 075306 / 075450, M06 103054 /
  103216) are used when B-3 is `IOX 1640` (165640); their B-1, B+72 and B+73 are followed. The routines
  named in doc 36 (`HDSTA`, `SMCLE`, `HDSIN`, `SPSTA`, `XSSND`, `XSHDR`, `XSSDA`, `HDREC`, `HOINT`,
  `HIINT`, `TRASE`, `RECSE`, `TYENT`) are seeded from the symbol lists.

## The JSON

```text
{ version, generator, sources{gotab_address, mctab_address, typet_address, tmcta_address,
  mppta_address, mfell, mfell_source, mpit_load, callp, code_image_rule, level_and_page_table, ...},
  notes[], counts{calls, symbols, routines, routines_decoded, routines_page_table_known,
  routines_end_found, not_followed, interrupts, interrupts_followed},
  calls[]:    { mon, manual, route{gotab, mctab, kind (MFELL | fast stub | direct), stub, iob14, mppta,
                level_source, handler_from}, class, rt_routine{addr, names, illegal, is_handler},
                background_routine{...}, class_routine_entered, handler, handler_symbols[{name,file}],
                code_segment, page_table, page_table_number, page_table_source, warning, level, yaml{...} }
  symbols[]:  { addr, names[{name,file}], segments_in_range[], page_table }
  routines[]: { start, names[], entry_of[], level, decoded, segment, why_not_decoded, page_table,
                page_table_number, page_table_source, warning, first, end, end_found, open_paths, capped,
                returns_to_l_plus_1, code_words, data_words, data[], calls[], call_targets[{start,segment}],
                called_by[], called_by_targets[{start,segment}], jumps_to[], jumps_to_targets[{start,segment}],
                notes[{at, what, target}], lines_every_word,
                lines[{addr, word, label, kind, text, target, segment}], npl }
  interrupt_tables[]: { level, table, size, segment, pair_list, pair_list_end, pair_list_note }
  interrupts_running_machine[]: { level, continue_at, what, source, segment, page_table_number,
                  check_passed, note }
  running_system: { image, read, source, entries[{level, continue_at, segment, word_before,
                  word_before_text}], refused[{level, continue_at, segment, why}] }
  interrupts[]: { level, code, block, block_names[], found_in (ident table | pair list), continue_at,
                  segment, note, page_table_number, running }
  hdlc: { request_table, requests[{request, what, address, goes_through}],
          blocks[{device, block, block_names, level, B-1, B+72, B+73, note}] } }
```

Addresses and words are 6-digit octal strings; `class` is an octal string. `page_table` is a text such as
`"10 RPIT"`, `page_table_number` the number as an octal string (`"10"`). `null` means
not known. A line has `segment` only when it is read from another image than the routine's start (the common
code below the load address). `npl` is always null; it is to be filled later.

## Counts, 2026-12-13

| | K05 | L07 | M06 |
|---|---|---|---|
| routines found | 1125 | 1035 | 1089 |
| decoded | 1123 | 1033 | 1087 |
| page table known | 1100 | 1012 | 1067 |
| end found (every path ends in a return or a known exit) | 901 | 781 | 824 |
| "not followed" notes | 249 | 278 | 291 |
| interrupt entries (table and pair list) | 183 | 190 | 156 |
| of these from the pair lists, levels 10 / 11 / 12 / 13 | 2 / 11 / 6 / 0 | 3 / 11 / 7 / 0 | 1 / 6 / 4 / 0 |
| followed (block - 1 a code address on disk) | 49 | 64 | 41 |
| entries with a running value / distinct running addresses decoded | 130 / 15 | 123 / 17 | 119 / 16 |

## Not built

- Interrupt entries whose block - 1 is set only at run time, and the real HDLC blocks of the tables (they need
  the running machine).
- The page table of the level-14 code (GOTAB direct slots, MFELL, IOB14 stubs).
- MON 333 and 344: the path from the class routine to the handler.
- The `npl` field.

## The system file

```text
sintran-browser ... -o sintran-<v>.json --disk-segments tests/sintran-browser/disk-segments-<v>.txt \
                    --system-out sintran-<v>-system.json
```

A second, small file per version (0.5 to 0.6 MB). Source `src/sintran-browser/kb_system.c`. All numbers octal;
`null` = not read from the bytes. Table places (found by the carving session, read again here):

| List | Where | Shape | End |
|---|---|---|---|
| `rt_programs[]` | `044-S3IDPIT`: word 004020 = first record, 004323 = end | 26-word records; `names` = SYMBOL-2-LIST at the record address | end word |
| `devices[]`, `device_tables[]` | 32 table addresses at 004327 (`044-S3IDPIT`); tables in the resident common code | count 100, then (input block, output block) per device; device = group * 100 + entry | a table whose count is not 100 is skipped and listed; address 0 = no table |
| `commands[]` | `3COMT` (SYMBOL-1-LIST) in segment 003 | name address, word 1, routine, word 3 | the first record whose word 0 is 177777, as the walk COMAB does (K05 003 076040-076044, L07 035365-035371, M06 035414-035420: `LDA ,X 0; SAT -1; SKP IF DA UEQ ST; JMP` out). L07: 256 records, end 054077; the records after it are never reached |
| `error_texts[]` | `014-S3ERRP` (K05 034264, L07/M06 034253) | one text pointer per index | the first text, or a pointer word 0 |
| `field_names[]` | K05 segment 003 at 133126, L07 071 at 055270, M06 071 at 055466 | name, signed offset, type, class | 177777 |
| `kernel_variables[]` | K05 003 at 131203, L07 071 at 053324, M06 071 at 053513 | name, address, two words given raw | 177777 |
| `service_commands[]` | K05 003 at 117735, L07 071 at 042006, M06 071 at 042161 | name and four raw words | name word not a text; a name word 177777 followed by an entry is an entry without a name (the walk of this table is not read) |
| `segments[]` | carved `.meta.json` files and the saved `ndtool --segments` listing | see below | - |

Texts are bytes high first, ending at `'`. Not proven, so null: command parameter list and class. RT words 2
(`priority`), 11 and 12 (`segment_1`, `segment_2`) and 16 (`page_table` bits 14-11, `alternative_page_table`
bits 10-7, `ring` bits 1-0) were proven by the carving session against `LIST-RT-DESCRIPTION` on running systems;
a background program (bit 0 of word 1, `background`) with word 12 = 0 gets `segment_2` "set at start". An error
text with index 21-377 has `code` = the index (230 texts per version equal the code list of ND-860228-2).

### Routines of the system tables

Before the flow runs, `kb_system_seeds` decides from the bytes where each RT start, command routine and service
command routine runs; only those become entries of the big file (`entry_of` "RT program n ...", "command NAME",
"service command NAME"). Each link that stays null gets a `*_why_null` text, and `counts` adds them up.

- RT start (word 10): in the image of the page table in word 16 - 4 `006-S3FS`, 10 `025-S3IRPIT`, 12
  `026-S3IMPIT` (with the common code below the load address, doc 35 section 4), 11 the program's own segment 1
  (word 11), used only when its carve agrees with the pack, with nothing below it. A start word 0 and other page
  tables stay null.
- Commands: the dispatcher after the 3COMT lookup is checked word by word (`kb_cmd_dispatch_check`; K05 003
  045532 / 045575 / 045606, L07 051641 / 051704 / 051715, M06 057500 / 057543 / 057554). The record is read
  with `BSET ZRO SSPTM; AAX 1; LDF ,X 0; BSET ONE SSPTM; STF ,B -200`. Then word 2 = 0 is "COMMAND NOT
  IMPLEMENTED"; word 2 AND 177400 (the literal of the `AND`, 177400 in all three) = 0 is a MON number run by
  `EXR` (`mon`); word 1 = 0 calls word 2 by `JPL I ,B -177`; word 1 = 177777 goes through FILSYS to
  `006-S3FS`: word 2 is the routine and is decoded there (measured live by the carving session: page table 4, PCR 021606, level 1; K05 LIST-DIRECTORIES-ENTERED stopped at 131322 holding 174020 as the 006 image); anything else runs nothing. A `JPL`
  routine runs in the page table the dispatcher's own code runs in, which holds 003 from 030000 up (52 pages);
  it is decoded in 003 with nothing below it. Page table, measured live by the carving session on K05, L07 and M06 (15 of 15; a check with a wrong page table stayed silent): word-1-0 command routines and service command routines run on level 1 in page table 11 (PCR 045606; call sites K05 045610 / L07 051717 / M06 057556 and 122426 / 044500 / 044702), word-1-177777 routines on level 1 in page table 4 (PCR 021606). The big file gets `page_table` and `level`; the system file entries get `page_table_number`, `level`, `page_table_source` (null with `page_table_why_null` when no routine is used).
- Service commands: word 2 is called by `BSET ZRO SSPTM; LDX ,X 2; BSET ONE SSPTM; JPL ,X 0` (K05 003
  122426, L07 071 044500, M06 071 044702) in the segment that holds the table, so it is decoded there. The
  condition before the call (word 3 compared with 2 and a flag word) is not decoded.

Links are matched by start and segment. Counts, run of 2026-12-13:

| | K05 | L07 | M06 |
|---|---|---|---|
| RT starts linked / null (start 0, other page table) | 187 / 111 (109, 2) | 191 / 157 (153, 4) | 273 / 187 (182, 5) |
| commands (3COMT records) | 252 | 256 (was 262) | 256 (was 262) |
| command routines linked / null | 233 / 19 | 235 / 21 | 235 / 21 |
| null: MON number, below 030000 | 16, 3 | 16, 5 | 16, 5 |
| word 1 177777 routines decoded in 006-S3FS | 109 | 113 | 113 |
| service command routines linked | 82 of 82 | 83 of 83 | 85 of 85 |
| big file routines (was 1735 / 1646 / 1718) | 1915 | 1824 | 1896 | RT `fields` take their offsets from SYMBOL-1-LIST names (`STADR`
10, `SEGM1` 11, `SEGM2` 12, `INIPR` 16, ...); `start` is the `STADR` word, and `counts` says how many starts
are a symbol address. Links: `start_routine` and `routine_targets` = the routines of the big file that start
there (`{start, segment}`, or null); `input_interrupts` / `output_interrupts` = the big file's `interrupts[]`
with that block (`{level, code}`). Routines not in the big file are counted, not decoded.

Segment protection: each `segments[]` entry has `disk_sgsta`, word 6 of the 8-word segment table record as it
is on the pack (raw, always), and `disk_sgsta_fields`. Proof of the meaning (NDInsight, read only): `SGSTA` = 6
in SYMBOL-1-LIST of K05, L07 and M06 (ndtool reads byte 12 of the record); SINTRAN copies the word into the core
map as the protect word of the segment's pages (`IP-P2-SEGADM.NPL` 041144, `RP-P2-MONCALLS.NPL` 102015) and
masks the low 9 bits as status bits (`IP-P2-SEGADM.NPL` 036620). Bits 15-11 carry the SYMBOL-1-LIST names
`5WPM 5RPM 5FPM 5WIP 5PGU` (bit numbers 17-13 octal, the same in all three), the page table entry bits of the
ND-100 Reference Manual ND-06.014.2A (write, read, fetch permitted, written in page, page used); bits 10-9 are
the protection ring (`RP-P2-SEGADM.NPL` 067027 "ILLEGAL RING", 071146 "RING ><0"). Status bits named:
0 `5NCLSEG` (not cleared out), 1 `5FIX`, 3 `5SPTFIXED` (fixed in the page table); other set status bits are given
raw in `status_bits_unnamed` with a why text. The NPL source is version L; the bit values come from each
version's own list. The running system changes the word (5WIP, 5PGU, 5FIX at run time): this is the pack's copy.

Segment names: `tests/sintran-browser/disk-segments-<v>.txt` is `ndtool -v --segments` run once on the packs
(BIGDISK0-K-100.IMG, SMD0-L.IMG, WD0-SINTRAN-M.IMG; image, date and sha1 in the header). A disk name is joined
to a carved file only when the carved load address and page count equal the disk base and pages (`agree`);
otherwise `disk_name` is null and `note` says why. With these options the big file also gets `segments[]`
and, in each routine, `segment_disk_name` (the carved file name stays the key).
