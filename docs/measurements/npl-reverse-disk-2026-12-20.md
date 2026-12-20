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

## What is not done

- Globals through a literal are `*` lines: npl-rev reads `LDA I (G` as `A:=G` only for names declared outside the SUBR,
  and the disk mode declares the names as `*NAME=value` symbols, not variables.
- Names: locals and labels without a symbol get `Ln`; a literal is named only when its value has exactly one name in all
  lists of the version (the lists hold names of every segment, so a name can belong to another segment: it is a name by
  value, nothing more).
- Span: the browser's reach, not the SUBR. The matcher's compared range for a linked routine can be longer.

## Files

- `npl-reverse-disk-2026-12-20/generated-disk-L07.json`: `routines` (the 50) and `linked_routines` (the 20, with
  `source` and `closeness`); per routine kind `generated-disk`, segment, start, span, words, status, the NPL text,
  `star_share`, the reason when refused.

Command (the sintran-browser file made with `sintran-browser --ndinsight <NDInsight> --version L07 -o kb-L07.json`):

    python3 -I tools/npl/disk-reverse.py --check-table --npl <build>/npl --mac <build>/src/mac/mac \
      --npl-rev <build>/npl-rev --kb kb-L07.json \
      --carve <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500 \
      --match docs/measurements/npl-kernel-match-2026-12-19/match-L07.json --work <work> \
      -o docs/measurements/npl-reverse-disk-2026-12-20/generated-disk-L07.json
