# Reverse NPL from the disk words, first batch (L07), 2026-12-20

Step 3 of "Reverse NPL" in `docs/plan-npl-mac-editor.md`. Input is no longer our own compile of a source unit but the
WORDS of a routine in the carved L07 image; output is NPL that our `npl` + `mac` compile back to exactly those words.

## How it is done

Tool: `tools/npl/disk-reverse.py` (drives our C tools; unit test `tools/npl/test_disk_reverse.py`, ctest
`npl_disk_reverse_unit`). Per routine:

1. **Words to MAC text.** Existing disassemblers looked at: nd100-tools `nd100-dis` (the NDInsight `.dis` files and the
   sintran-browser's `kb_disasm` come from it) and `tools/npl-decomp/dis2mac.py` (a prototype that rewrites `.dis`
   lines). None was used: their text is nd100-dis's, not the form our `mac` reads (`JMP I 21`, `STF ,B 100`). The
   decoder in `disk-reverse.py` takes every name and value from our own `mac`'s permanent symbol table (`mac --grammar`,
   the table byte-checked against MAC.BPUN in `src/mac/src/mac_permsym.c`). It is proved over the whole word space: all
   65536 words written as text and assembled by our `mac` come back the same (in the unit test, and again with
   `--check-table` before this run). A word no text form covers is written as its octal number.
   - **Routine bounds** come from the browser's own decoding (`sintran-browser --version L07`, NOT the symbol-list
     entries): from the lowest to the highest word it marked as code or data for the routine. Every word between is
     written, also words it did not reach (other entries of the same SUBR).
   - The browser's data words at the end of the span that the code reads P-relative are the **literal pool**, written
     `(X` for the compiler's `)FILL`; when our `mac` does not give them back in that order, the run is repeated with
     them as labelled data words (2 of the 50).
   - **Names**: a jump or read target inside the span gets the browser's symbol label there, else an anonymous label.
     An indirect literal whose value has exactly one name in all the version's symbol lists gets that name, written
     `NAME=value` outside the SUBR (an absolute symbol, so no address word). A routine with no name in the symbol lists
     is called `RV1` (made up; marked `name_made_up` in the JSON).
   - Before going on, the MAC text is assembled at the span's start and must give every word of the span.
2. **MAC text to NPL**: `npl-rev --words` (new mode, `nplrev.h` `ctx.words`). Rules, each in `tests/npl/test_nplrev.c`
   `test_words`, each refused by the old reading (seen failing first that way):
   - an anonymous label named by one test only and lying ahead inside the enclosing part ends an IF (`IF .. THEN .. FI`);
     the same for the ELSE jump;
   - DO / WHILE / OD: a label named only by a jump back, the label after that jump named by at most one WHILE test;
   - any other anonymous label is a user label `Lnnnn` (octal), its jumps `GO Lnnnn` / `IF cond GO Lnnnn`, and a `*`
     line names it the same way;
   - `NAME=octal` outside lines come back as `*NAME=octal` before the SUBR;
   - a jump to the SUBR's own name stays a `*` line (GO to an entry compiles to `JMP I (NAME`, measured: routine 000000);
   - in this mode the text round trip is not the proof (the compiler writes its own labels and `)KILL` lines): the NPL
     must compile without errors, and step 3 compares the words.
   In the decoder: an argument byte is written signed (`SAT -1`, not `SAT 377`): `T:=377` compiles to a literal load,
   which the first run showed in 13 refusals.
3. **The proof**: the NPL text compiled with our `npl`, assembled at the span's start (and 10000B higher), every word
   compared with the image by `kernel-match.py` `compare_range` (address words only as its rule allows), and our words
   must end where the span ends. Only routines that pass carry NPL text.

## The batch

How the 50 were picked (`pick_unlinked`): from the 997 L07 routines that are not linked to source in
`npl-kernel-match-2026-12-19/match-L07.json` and whose span the browser gives, 30 at even steps over the resident
common code in address order, and 5 each from the four segments with the most such routines (025-S3IRPIT, 006-S3FS,
026-S3IMPIT, 066-S3IIPIT), also at even steps.

| | 50 routines with no source link | 20 routines linked to source |
|---|---|---|
| proved, all NPL | 0 | 1 |
| proved, with `*` lines | 50 | 19 |
| refused | 0 | 0 |
| words | 2567 | 610 |
| `*` lines of all statement lines | 1647 of 2709 (61 %) | 388 of 656 (59 %) |
| `*` line share per routine, lowest / middle / highest | 27 % / 60 % / 88 % | 0 % / 51 % / 88 % |
| IF, ELSE, DO, WHILE, FOR lines read from the code | 149 (both columns together) | |

The first run (before the signed byte, the made-up name, the stricter DO end and the pool fallback) refused 23 of the 50
and 4 of the 20. Over the 70: 14 at the proof (13 an `SAx`/`AAx` byte over 177, 1 a DO end label a `*` line also named),
8 with no name, 3 with compile errors in the NPL text, 2 at words to MAC (pool order). The compile errors were not
analysed one by one; they went away with the changes above.

**Closeness on the 20 linked routines** (the units page's measure: statements without comments, longest common
subsequence, here against the source lines the matcher links to the compared words): **18 of 365 original statements
come back unchanged (4.9 %)**. The disk-made NPL is mostly `*` lines: the names of locals and the global variables read
through literals (`LDA I (ACTMP`) are not read back as NPL yet, nor are expressions and the `"NAME"` forms of DISP fields.

## Second round (same day): code before the entry, register fields, closeness

Found by a word-by-word hand check of five routines (WDATA, DOSRB, PANEL passed). Each change has a unit case
(`tools/npl/test_disk_reverse.py` or `tests/npl/test_nplrev.c` `test_words`) that failed before it was made; the
pair-form case was written together with its rule (the case it replaced, "a label ends the chain", failed first).

- **Words before the entry that a jump reaches are code.** PACK (006-S3FS 057374) ends `JMP 057350` and UDDRV
  (066-S3IIPIT 050437) ends `JMP 050427`, back before their entries; those words came out as octal numbers. Now the
  span's code is followed from the browser's code words (a jump's target, the next word after anything that can go
  on, both next words after SKP and BSKP), and a pool word is data only when nothing jumps or flows into it.
- **Level fields (SRB/LRB/IRW/IRR):** no change. The sources write the field's octal value (`SRB 10` 2, `*SRB 10` 2,
  `*LRB 10` 2) or a symbol holding it (`*SRB BLEVB`, `*IRW ALEVB DP` with `ALEVB=000010`, `LV10B=000120`): 152412 as
  `SRB 10` is the source form (unit check).
- **TRA/TRR/MST/MCL registers** by the name the sources write with that instruction, value from our `mac`'s table
  (counted: TRR PCR 80, IIE 43, PIE 16, PID 14; TRA IIC 92, STS 21, PGS 19, PEA 14, PVL 12; MST PID 139, PIE 121;
  MCL PIE 61, PID 10). A register without such a name is its number: 150100 is `TRR 0` (our `mac`'s table has no name
  for register 0; the sources also write `TRR 10`).
- Closeness, in order of the measured gain on the 20 linked routines (unchanged statements of 365):

| Change | Closeness |
|---|---|
| first round | 18 (19 after the code-before-entry change) |
| chains: a statement on the register just used joins it (`A:=L=:V`, `B=:X=:D`); a copy written `x=:y`, and `COPY Dy` as `y:=0` | 33 |
| `JPL I *1; NAME` on one `*` line when the next word holds an address only that JPL reads (`*JPL I *1; XENDX`, 8 times in MSAMP) | 42 |
| measured together: a register copy in the form the sources write more often for that register pair (counted per pair, e.g. `A:=L` 51:4, `X:=D` 126:87), a zero displacement as `,X` / `,B` (`*LDA ,X`), an indirect literal named by the browser's routine that starts there | 49 |
| globals read or written through a literal as outside variables (`A:=ACTMP`; the literal is then an address word, allowed by the matcher's rule 3b) | 49 |
| the routine name only when that routine has exactly one name (4076 has TABLE and ALTON, so which one a source wrote is not known: this took CALL ALTON / ALTOF back out) | 44 |

Now: **all 70 proved word-equal** (50 + 20), 1 all NPL; `*` lines 1610 of 2699 statement lines (59.7 %) in the 50 and
353 of 638 (55.3 %) in the 20; per routine lowest / middle / highest `*` share 25 % / 57 % / 88 % (50) and
0 % / 50 % / 87 % (20); 150 IF/ELSE/DO/WHILE/FOR lines; 33 address words in 16 routines, every one by the matcher's
rule. **Closeness 44 of 365 (12.1 %).** What keeps it low, measured on the 365 original statements: 168 hold a name
longer than five characters (the image keeps five), and of the other 197 the largest groups missed are local names
(`GO RETU` 15, `GO LREG` 9, `GO HOME` 5, `MIN "LREG"` 4: locals and labels have no name in any symbol list), constants
by name (`A:=7RFI` 6: a value with many names), and data fields (`IF BUFFID=0`: which DISP is in B is not read yet).

## Third round (same day): every label, addresses per line, the whole L07 browser file

- **Every label the browser has inside a span is printed**, also one nothing in the span jumps to: WDATA (commoncode
  003527) now has `QFIX:` before `*STA 4,B` (a second entry point, its own breakpoint). A label line adds no word; WDATA
  is still proved word-equal.
- **Each NPL line carries the addresses of its words**, in the form of `match-*.json`: `"lines": [{"line", "text",
  "addresses"}]` (6-digit octal), from our mac's listing and npl's MAC-line-to-NPL-line map. A label line gets the
  address its label stands for (`QFIX:` 003533). Every proved routine has them.
- **A DO ends only at a label whose one reference lies inside the loop.** Printing more labels showed the case: 5XACT
  (026-S3IMPIT 132426) reads the label after its jump back with `LDT I` before the loop; OD writes no label, so the NPL
  named a label it lacked and the proof failed. With this rule the proof refusals of the whole batch
  fell from 54 to 32 and the proved routines rose from 879 to 901; SETW (006-S3FS 103602, `STD I` before its loop) was
  read by hand and has this fault.
- **Data-field names (DISP): not done, measured why.** The symbol lists hold only `NAME=value`, with no layout; the 121
  `DISP` lines in the 142 NPL sources are stack frames (`DISP 0; ... PSID`), not SINTRAN data-field layouts. With no
  layout to choose from, "exactly one DISP layout fits" cannot be decided; the field stays `n,B`.
- **Constants with a shared value: not done, measured why.** Nothing in the words names a constant, so a routine's own
  uses never settle one name out of many (the value 4 has 222 names, 2 has 249); the number stays.

The whole browser file (`--all`, every routine not linked to source):

| | routines | proved word-equal | all NPL | `*` lines | refused |
|---|---|---|---|---|---|
| not linked to source | 997 | 901 | 7 | 52.3 % of 63846 statement lines | 96 |
| linked to source | 20 | 20 | 1 | 48.7 % | 0 |

Refused, by kind: the browser did not list every word of the span 59; the proof found a different word 32 (a `JMP`
whose label is not written, ours 124000; bit-field instructions written with a different field, e.g. 171100 for
170500); npl-rev refused a loop shape 3; the routine's image is not loaded (no segment) 2. No refused routine carries
NPL text. Address words: 392 in 242 routines (not linked) and 14 in 3 (linked), every one by the matcher's rule.
**Closeness on the 20 linked: 47 of 365 (12.9 %, from 12.1 %).** The `*` share counts label lines as statements, so
printing every label lowered it a little against round 2.

## Fourth round (same day): TX words, pool cells on their readers, the 59 spans not listed in full

- **The physical-memory words 1433t0 + 10*d (LDATX .. STDTX) are written by name.** ND-06.014.2A section 3.3.10.1:
  type t in bits 0-2 (0 LDATX, 1 LDXTX, 2 LDDTX, 3 LDBTX, 4 STATX, 5 STZTX, 6 STDTX), displacement in bits 3-5; the
  same values in its code list (page 244). The ND-110 list (ND-06.026.1) is OCR-damaged there ("LDTX", "LODTX",
  "SOTX", LDXTX at 143300) and was not used. Measured on the real MAC (oracle, MAC only): with no definition it
  assembles `LDATX`, `STZTX 10` ... with 0 diagnostics but as undefined symbols (its BRF holds only the operand,
  0, 10, 20), so **the real MAC has none of these names built in; our mac is left as it is**. With `STZTX=143305` and
  `LDATX=143300` lines in front, the real MAC's BRF equals ours byte for byte (143305, 143315, 143370). The SINTRAN
  symbol lists define them (most values with two names, e.g. STZTX and XZSTZ); the 142 sources write only the TX
  names (LDATX 658, STATX 536, LDDTX 259, STDTX 232, STZTX 162, LDXTX 126, every XZ name 0) with the field as its
  octal value (`*STZTX 10`, `*STDTX 20`). disk-reverse writes them so, with an outside line `*STZTX=143305`. P2RPI
  (025-S3IRPIT 066341) now reads `*STZTX 10` .. `*STZTX 70` instead of `*MIX3 105` ..; in the whole batch 1116 lines name them (the
  `NAME=value` lines included), no MIX3 line left.
- **A line that writes no word gets no address.** The literal pool comes from the `)FILL` MAC line, which npl's map
  gives to the line before it (RBUS). A pool cell now goes to the lines whose own words read it: 7OUTB (commoncode
  031441) has 031450 on `*STA (0` and `*LDA (0`, none on RBUS, none on the label `7OUTB:` at the same address. A cell
  nothing reads would get an entry with `"line": null` (none in L07). The only lines with an address and no word of
  their own are label lines, with the address their label stands for (QFIX). No RBUS, FI or SUBR line has an address.
- Counts unchanged against round 3: 901 of 997 proved, 7 all NPL; the 20 linked all proved.

**The 59 spans the browser did not list in full.** The browser file has `decoded` set and `lines_every_word` not set:
it lists the words its paths reached, which can lie far apart, and leaves the words between out (they belong to other
code). Three examples:

- COMSB (006-S3FS 050673): lines for 050673, then 050771 050772 051000 051001 (code) and 051024 (data); 050674..050770
  and 050773..050777 are not listed: the routine jumps from its first word to 050771.
- MOFI2 (026-S3IMPIT 032330): 032330..032340 code, then data 032456 032457 (PFINA); 032341..032455 are not listed.
- PRLS (025-S3IRPIT 037147): 23 lines over 037056..037225; the words between its listed lines are not listed. The
  browser notes a call whose return to P + 1 it does not follow (targets 000370, 037056, 010610).

16 of the 59 have no lines at all, e.g. MNTH1 (commoncode 027310): "path stopped: the word is 000000 in this image,
not taken as code".

With lines, not every word (43):

| segment | start | name |
|---|---|---|
| 006-S3FS | 050635 | RLPAG |
| 006-S3FS | 050673 | COMSB |
| 006-S3FS | 051644 | no name |
| 006-S3FS | 052306 | no name |
| 006-S3FS | 052663 | LPL3A |
| 006-S3FS | 054527 | GMUSI |
| 006-S3FS | 057173 | GFILI |
| 006-S3FS | 104410 | DWOBJ |
| 006-S3FS | 106377 | SUSCN |
| 006-S3FS | 110050 | COPAG |
| 006-S3FS | 111563 | MFFSC |
| 006-S3FS | 131256 | SRESD |
| 006-S3FS | 131260 | SRELD |
| 025-S3IRPIT | 032072 | MRFI |
| 025-S3IRPIT | 032074 | MRFO |
| 025-S3IRPIT | 032206 | FINBT |
| 025-S3IRPIT | 037056 | no name |
| 025-S3IRPIT | 037147 | PRLS |
| 025-S3IRPIT | 041722 | MOUTS |
| 025-S3IRPIT | 066355 | MCALL |
| 025-S3IRPIT | 066410 | MEXIT |
| 025-S3IRPIT | 066463 | SGMTY |
| 025-S3IRPIT | 070665 | no name |
| 025-S3IRPIT | 110543 | IBRSI |
| 025-S3IRPIT | 122245 | BDTCH |
| 026-S3IMPIT | 032324 | MOFIA |
| 026-S3IMPIT | 032326 | MOFIB |
| 026-S3IMPIT | 032330 | MOFI2 |
| 026-S3IMPIT | 032341 | RRSIO |
| 026-S3IMPIT | 033666 | ID13 |
| 026-S3IMPIT | 036342 | SOCTW |
| 026-S3IMPIT | 055010 | no name |
| 026-S3IMPIT | 055011 | TYENT |
| 026-S3IMPIT | 055034 | no name |
| 026-S3IMPIT | 056671 | no name |
| 026-S3IMPIT | 056721 | no name |
| 026-S3IMPIT | 056726 | no name |
| 026-S3IMPIT | 064636 | MTSTA |
| 026-S3IMPIT | 116417 | MOPER |
| 050-S3I5PIT | 026502 | CHMEM |
| resident SINTRAN-DATA_commoncode | 003101 | no name |
| resident SINTRAN-DATA_commoncode | 012673 | CHPCR |
| resident SINTRAN-DATA_commoncode | 023364 | PNW5S |

No lines at all (16):

| segment | start | name |
|---|---|---|
| 025-S3IRPIT | 144163 | IBMRE |
| 026-S3IMPIT | 137666 | no name |
| resident SINTRAN-DATA_commoncode | 026031 | TECHO |
| resident SINTRAN-DATA_commoncode | 026106 | WLOCQ |
| resident SINTRAN-DATA_commoncode | 026451 | ERR22 |
| resident SINTRAN-DATA_commoncode | 026474 | CATES |
| resident SINTRAN-DATA_commoncode | 026515 | CARTT |
| resident SINTRAN-DATA_commoncode | 027170 | SET10 |
| resident SINTRAN-DATA_commoncode | 027212 | SET12 |
| resident SINTRAN-DATA_commoncode | 027234 | RES10 |
| resident SINTRAN-DATA_commoncode | 027245 | CWRIT |
| resident SINTRAN-DATA_commoncode | 027265 | SETBF |
| resident SINTRAN-DATA_commoncode | 027310 | MNTH1 |
| resident SINTRAN-DATA_commoncode | 027335 | BAK94 |
| resident SINTRAN-DATA_commoncode | 072172 | RET14 |
| resident SINTRAN-DATA_commoncode | 144163 | IBMRE |

## Fifth round (same day): the words the browser's walk jumps over

The 59 spans of round 4 are by design: the browser lists only the words its code walk reaches. Now the words between
its lines are read from the carve (the segment's `.bin` at the load address in its `.meta.json`, the resident code
at base 0, through `kernel-match.py` `load_images`, read only), with the kind "not listed": code when a jump or the
flow of the span reaches them (the round 2 rule), else data. The proof covers every word of the span, the gap words
too.

Of the 59: **41 now proved word-equal**; 18 still refused: 16 because the browser lists no word at all (e.g. MNTH1,
commoncode 027310, "the word is 000000 in this image"), 2 (MRFI 025-S3IRPIT 032072, MRFO 032074) because their span
reaches word 031720, which lies below the segment's carved words.

| | routines | proved word-equal | all NPL | `*` lines | refused |
|---|---|---|---|---|---|
| not linked to source | 996 | 941 | 7 | 54.8 % | 55 |
| linked to source | 21 | 21 | 1 | 50.2 % | 0 |

Refused, by kind: proof 32, span 18, npl-rev 3, image not loaded 2; no refused routine carries NPL text. Address words
400 in 247 routines (not linked), 14 in 3 (linked). One routine more is linked than in round 4 (commoncode 021216):
`match-L07.json` gained that link in a commit of its own; closeness on the 21 linked is 51 of 390 statements.

## Sixth round (same day): other routines in the gaps, far data operands

- **A gap word of another routine is not this routine's.** A word the browser does not list for this routine, that
  another routine of the same image starts at or lists as code (or that has a symbol-list name in the segment's range),
  is left out. A data word another routine lists does not count, since two routines can read the same data word. A
  word this routine lists stays its own even when another routine starts there too (MRFI 025-S3IRPIT 032072 falls
  through into MRFO at 032074). The words left out cut the span into pieces; a piece without a code word of this
  routine is left out too. Each later piece follows an origin line relative to the location, the form the SINTRAN
  sources use (`* *+40/`, `*+5/`), so the second assembly at origin + 010000 moves it as well. The proof compares
  every piece with the disk words at the same addresses, and checks that our assembly puts words at this routine's
  words and nowhere else. COMSB (006-S3FS 050673) now:

      SUBR COMSB
      COMSB:
      GO L2
      **+75/
      L1:
      *SAA -12
      *JMP I *+32
      **+5/
      L2:
      *STA 2,B
      GO L1
      RBUS

  050673, 050771-050772, 051000-051001 proved. UECOM (050701) and UELOG (050726) are out, and so is UELOG's code
  050773-050777.
- **A far data operand is outside the span.** The span runs from the lowest to the highest code word the browser
  lists, widened over listed words that touch it (literal pool, words before the entry); a listed data word cut off
  by words not listed is only the address of an operand (MRFI: 031720 is the address of `STA -174` at 032114). MRFI
  and MRFO now prove.
- **mac -L writes six words a row.** The seventh word of a `)FILL` goes on a row of its own without `file:line`,
  which kernel-match.py's `parse_listing` skips; disk-reverse reads those rows too.

Of the 41 routines proved in round 5 out of the 59, all 41 changed: 12 are now in pieces (cut by other routines'
words), 29 have a shorter span and no pieces (MOFI2 026-S3IMPIT 032330 now ends at 032340, without PFINA 032456-032457; the
cause was not split further for each one). No other routine's
NPL changed against round 5 except MRFI and MRFO (newly proved). One routine (GMUSI 006-S3FS 054527) has one word cut
by a symbol-list name alone. 13 routines are written in pieces. Of the 59: 43 proved.

| | routines | proved word-equal | all NPL | `*` lines | refused |
|---|---|---|---|---|---|
| not linked to source | 996 | 943 | 7 | 52.7 % | 53 |
| linked to source | 21 | 21 | 1 | 50.2 % | 0 |

Refused, by kind: proof 32, span 16 (the browser lists no word), npl-rev 3, image not loaded 2; no refused routine
carries NPL text. Address words 393 in 243 routines (not linked), 14 in 3 (linked). Closeness 51 of 390.

## Seventh round (same day): words outside the span, by value or name in a comment

Since round 6 a pool or pointer word outside the span was a bare offset (COMSB: `*JMP I *+32`, where 051024 holds
003776 = SPOP; round 5 wrote `*JMP I (SPOP`). A literal `(SPOP` would make our mac put a new pool word inside the span,
and a named address (`NAME=51024`, `JMP I NAME`) does not move in the assembly at origin + 010000, so its displacement
would count as an address word. The sources reach a far word by name or literal, not by offset (34 offset operands in
the 142 sources, all short jumps such as `JMP *+1`); 13 of those 34 lines carry a `%` comment after the `*` line. So
the operand stays `*+d` and the word's value, or its one name when the word is used as an address (indirect), follows
as a comment in the literal form a source writes:

    *JMP I *+32 % (SPOP          COMSB 006-S3FS 050673
    *LDA *+123 % (32031          MOFIA 026-S3IMPIT 032324
    *JMP I *+117 % (32000

npl drops the comment; our mac gives the same words (checked: 125032 with and without it). A direct jump reads no word
and gets no comment; a value with more than one name stays a number. In the whole batch 2824 such comments, 721 by
name; 517 routines' NPL changed, none changed status. Totals and closeness are as in round 6: 943 of 996 and 21 of 21
proved, `*` lines 52.7 % and 50.2 %, closeness 51 of 390.

## Eighth round (same day): the refused routines, by cause

All 32 proof refusals and the 3 npl-rev refusals now prove. Five causes, each from our npl's own output (the npl that
is checked against the real compiler), each with a unit test that failed first; all five are npl-rev rules for words
mode only (the probe counts of the other mode are the same with and without them):

- **A DO's end label named by a JMP that is no WHILE** (a `JMP` written as 124000, read by hand on RDISK 006-S3FS
  102054: `BSKP ZRO 120 DA`, `JMP ,0007` inside the loop). OD writes no label, so only a WHILE test may name it: the
  one line that names it must be read by the IF/WHILE condition reader with that label.
- **A number folded into a test it is not part of** (the "bit-field" words: 171100 for 170500 is `SAT 100` for
  `SAA 100`, not a bit field; SPCLO 006-S3FS 067633). Measured with npl: a number on the right of a test is always
  `SAT k`, `SKP ST Dr` (also for r = T); a number on the left goes into the right side's register (`IF 100=A` is
  `SAA 100`, `SKP SA DA`). So `SAA 100`, `SKP SA DT GRE` is `A:=100` and a test of A and T, not `IF T>=100`; the fold
  is taken only in the form npl writes.
- **A copy and +1 chained** (GETFU commoncode 020672: `COPY ST DX`, `AAX 1` became `X:=T+1`). Measured: npl compiles
  y:=x+1 to one word, `COPY Sx Dy AD1` (A:=L+1, X:=T+1, B:=X+1, T:=A+1 ...), +2 and -1 to two. A copy followed by +1
  stays two statements. The round 2 unit case `A:=L+1` was wrong and is now `A:=L+2`.
- **An OR chain whose body label is named outside the chain** (RMAGT 006-S3FS 123226: `IF A=42 GO L3` before
  `IF A=36 OR A=63 THEN`): the IF writes that label itself, so only the chain's own tests may name it.
- **A jump back behind a skip taken as OD** (3OUTS 025-S3IRPIT 112671: `SKP SA DT MGRE`, `JMP ,0001`): a test, not
  the OD. Which rule fixed each of the 35 was not recorded routine by routine; each rule was read by hand on the routine named with it.

| | routines | proved word-equal | all NPL | `*` lines | refused |
|---|---|---|---|---|---|
| not linked to source | 996 | 978 (was 943) | 7 | 52.4 % | 18 |
| linked to source | 21 | 21 | 1 | 50.2 % | 0 |

No routine newly refused; 6 that proved before have other NPL now (the same rules) and still prove. Address words 416
in 259 routines (not linked), 14 in 3 (linked). Closeness 51 of 390. No refused routine carries NPL text.

**The 18 left, and why.**

- 16 with no browser lines: the browser's note on each is "path stopped: the word is 000000 in this image, not
  taken as code" at the entry. Measured: the image it read (the resident common code for 14 of them, 025-S3IRPIT and
  026-S3IMPIT for the others) holds 000000 at the entry and the next three words. Other carved segments hold non-zero
  words at the same addresses (006-S3FS, 012-S3SFS, 013-S3SCP, 022-S3RFAC ...). Which of them the routine's page
  table maps there is not in the browser file or the carve's meta files, so nothing on our side picks one: the right
  segment per page table has to come from the carving (the page-table contents), then the browser can decode them.
- 2 not decoded, no segment (9ERR 012210, ER126 000215): the browser says "page table not known; not decoded"; their
  callers are at 072163 and 072742. The resident image has code-like words there (150401 ...), but that these
  addresses are the resident common code under the callers' page table is not proved from our data; it would have to
  be confirmed by the carving before they are decoded from the resident image.

## Proof context re-check (2026-12-21)

Two routines (FCSTA, WBFBL) passed their own proof and gave other words in the whole 006-S3FS text. The
per-routine comparison was right; the context was different (the cause and fixes are in
`npl-segment-006-S3FS-2026-12-21/README.md` section 3). One fix also changes every routine here: `words_to_mac` now
writes one literal text per pool word (before, two readers of one pool word could get `(TSTWP` and `(47365`, which
are one cell only while TSTWP is an absolute outside line).

Re-measured with the whole L07 browser file made again today (`--all`, same command as above), old code against new
code, same build. The browser file is newer than the one behind the 978 of 996 above, so the totals differ from that
row. Those numbers were measured with the old code; they are kept as they were.

| | routines | proved word-equal, old code | proved word-equal, now | refused, old -> now |
|---|---|---|---|---|
| not linked to source | 945 | 913 (28 all NPL) | 914 (28 all NPL) | 32 -> 31 (npl-rev 3 -> 2) |
| linked to source | 72 | 72 (9 all NPL) | 72 (9 all NPL) | 0 -> 0 |

No routine that was proved before is lost; one more is proved.

## What is not done

- Globals through a literal: loads and stores come back (`A:=ACTMP`, `A:=MPERF=:M13FR`); `MIN I (G` and the other
  operations without an NPL operator in the MEM_MN table stay `*` lines.
- Names: locals and labels without a symbol get `Ln`; a literal is named only when its value has exactly one name in all
  lists of the version (the lists hold names of every segment, so a name can belong to another segment: it is a name by
  value, nothing more).
- Span: the browser's reach, not the SUBR. The matcher's compared range for a linked routine can be longer.

## Files

- `npl-reverse-disk-2026-12-20/generated-disk-L07.json`: `routines` (round 3: all 997 not linked) and `linked_routines` (the 20, with
  `source` and `closeness`); per routine kind `generated-disk`, segment, start, span, words, status, the NPL text,
  `star_share`, `lines` (addresses per NPL line), the reason when refused.

Command (the sintran-browser file made with `sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`):

    python3 -I tools/npl/disk-reverse.py --check-table --npl <build>/npl --mac <build>/src/mac/mac \
      --npl-rev <build>/npl-rev --kb kb-L07.json \
      --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500 \
      --match docs/measurements/npl-kernel-match-2026-12-19/match-L07.json --work <work> \
      --all -o docs/measurements/npl-reverse-disk-2026-12-20/generated-disk-L07.json
