# Pilot 2: a larger unit whose lengths differ from L07 (2026-12-26)

Follows `../nd-source-pilot-2026-12-26/README.md` (pilot 1: `XC-P2-N500`, 112/127 words). Same question on a
harder unit: does ND's own NPL source (NDInsight `SINTRAN/NPL-SOURCE/NPL`), comments removed, compile to the L07
words, and what is every difference?

Unit: **`XC-P2-1.NPL`** (398 lines, 15 SUBR blocks, 32 entry labels). In L07 it is in `060-S3SECOM` (also
`061-S3IECOM`), 026000-027162. It was picked because its lengths differ from L07. Listing address against L07
symbol value, label by label:

| Labels | Listing | L07 | Difference |
|---|---|---|---|
| GETBIT .. ERR22, CATEST (12 labels) | 026001-026474 | the same | 0 |
| CARTTE | 026474 | 026515 | +21B |
| PHLOG .. DDRIVER (14 labels) | 026504-027047 | 026571-027134 | +65B each |

So the whole difference sits inside `CATEST`/`CARTTE` (the CAMAC driver, inside a `*"CAMA` library-mark block).
That is also the 65B by which pilot 1's `XC-P2-N500` sat lower than L07.

## Answer

**Yes, for every routine whose code is in the source.** 565 of 565 words compared are equal to L07, in 14 of the
15 SUBR blocks. The one block that differs, `CATEST`/`CARTTE`, is an **option difference with no source**: L07 has
66 words there, the source has 1 (`EXIT`). The real NPL-1896D wrote the **same MAC text, byte for byte**, as our
NPL from the same input.

The outside-name declarations did **not** have to be written by hand this time: the prelude that
`tools/npl/kernel-match.py` already makes for this unit (`npl-kernel-match-2026-12-19/prelude-L07.json`, unit
`U43`) was used, with **7 of its 91 names changed** after reading the image words.

## Which tools ran

| Step | Tool |
|---|---|
| address column, `@DEV` | `tools/npl/clean-unit.py` |
| comments | `../nd-source-pilot-2026-12-26/strip.py` |
| stand-in names | `tools/npl/add-prelude.py` (97 `INTEGER` stand-in lines) |
| outside-name declarations | the 97 lines of `prelude-L07.json` unit `U43` (kernel-match's automatic choice), then the 7 changes in `xc-p2-1-edits.txt` |
| our compiler | `src/npl` at commit 65752e596, Debug build in a new build folder |
| INTEGER stand-ins get their list value, library marks | `kernel-match.py`'s `rewrite_mac`, `parse_marks`, `mark_args` (imported, not copied); all 731 L07 marks set with `-m` |
| assembler | our `src/mac` (same build), placed with `26000/` and, for the part after the CAMAC block, `26065/` (the 65B the CAMAC code takes in L07) |
| compare | `../nd-source-pilot-2026-12-26/cmp.py` against `L-VSX-500/segments/060-S3SECOM.bin` (base 026000) |
| real compiler | NPL-1896D through `tools/oracle/npl-oracle.sh --batch` (nd100x, copy of the oracle pack), `ORACLE_MAC=1`, name `XC1PILOT`: status 0, `0 ERRORS DETECTED`; its MAC text = `xc-p2-1.real-npl.mac`, equal to ours `xc-p2-1.mac` |
| real MAC | FMAC on the same pack (`ORACLE_MAC=1`), used only for item (b) |

`place.py` (this folder) strings these steps together; it adds nothing of its own except reading the edits file:

    python3 -I place.py --unit <NDInsight>/SINTRAN/NPL-SOURCE/NPL/XC-P2-1.NPL --key U43 \
        --prelude ../npl-kernel-match-2026-12-19/prelude-L07.json --symdir <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07 \
        --npl <build>/npl --mac <build>/src/mac/mac --origin 26000 (or 26065) \
        --bin <NDInsight>/tools/sintran-segment-carver/versions/L-VSX-500/segments/060-S3SECOM.bin --base 26000 \
        --work <dir> --edits xc-p2-1-edits.txt

## Result per routine

Words equal / words compared (code, local variables and literal pool of the block). Blocks before the CAMAC block
from the run at origin 26000 (`cmp-origin-26000.txt`), blocks after it from the run at 26065
(`cmp-origin-26065.txt`).

| Block | L07 from | Equal / compared |
|---|---|---|
| GETBIT, SSCGETBIT, VSXGETBIT | 026000 | 23 / 23 |
| TECHO | 026027 | 45 / 45 |
| TBREAK | 026104 | 91 / 91 |
| TTPUT, TRTPUT, DMOUTPUT, TTOMR, DIOUT, TTWPUT | 026237 | 134 / 134 |
| ERR22 | 026451 | 19 / 19 |
| **CATEST, CARTTE** | 026474 | **ours 1 word, L07 66 words (026474-026561): not comparable** |
| PHLOG | 026562 | 60 / 60 |
| GETOUT, PUTIN | 026656 | 17 / 17 |
| PTFREE | 026677 | 17 / 17 |
| TO10Q, TO11Q, TO12Q | 026720 | 29 / 29 |
| ST10L / ST11L / ST12L | 026755 / 027002 / 027027 | 21 / 21 each |
| DRTRANS, DL11T, DL12T (holds a `*"8DIMI` block, mark set in L07) | 027054 | 45 / 45 |
| DDRIVER | 027134 | 22 / 22 |
| **Total outside the CAMAC block** | | **565 / 565** |

## What each difference is

| Difference | Kind |
|---|---|
| CATEST/CARTTE: 66 words in L07, 1 in the source | **option difference, source not available.** The source block is `CATEST: *"CAMA / CARTTE: *"CAMA / EXIT / *"`: no code of its own. `CAMA` is in L07's `LIBRARY-MARKS`. The 66 L07 words hold 113042 and 113022, which are L07's `DVTAB` and `RTTAB` (`SYMBOL-2-LIST`); in the s3vs-4 listing both are `=*` inside a `"-CAMA` block (lines 10704-10707). `CATEST`/`CARTTE` appear nowhere else in `s3vs-4.symb`. Where the build took the 66 words from: GUESS, NOT VALIDATED (a CAMAC library loaded through the mark). |
| none else | the other 14 blocks have every word equal |

Seen on the way, not counted as a result: with no marks set our mac leaves `EXIT` out of the CATEST block
(both `"CAMA` regions false). The s3vs-4 listing has `EXIT` at 026474 and `RBUS` at 026475, so its MAC assembled
the word. Whether CAMA was set in the s3vs-4 build is not known, so this is not shown to be a mac fault.

## The outside names: how much work, and can it be automatic

| | Count |
|---|---|
| stand-in lines (`add-prelude.py`) | 97: 91 names and 6 MAC words (`IRW`, `DB`, `IOF`, `TRA`, `PID`, `STS`, caught after a `LABEL: *` line) |
| extra declarations kernel-match adds (quoted pointers from the other units) | 27 |
| names kernel-match's automatic kind gave right, judged by the words | 84 of 91 |
| names changed by hand (`xc-p2-1-edits.txt`) | **7**, each read from one image word |
| names given their value by mac `-d` after (WT10..WT13, once they were entries) | 4 |

The 7 changes, all of the kinds kernel-match leaves open ("store", "read", "conflict", "none"):

| Name | Automatic | Image word | Changed to |
|---|---|---|---|
| NCBRK (177760) | global `INTEGER` (stored) | 026127 `000760` = STZ -20,B | DISP field |
| CURMA (4241) | `SYMBOL` (read only) | 026330 `045112` = LDA I through a pool cell | global `INTEGER` |
| WT10, WT11, WT12, WT13 | `SYMBOL` / conflict | 026463.. `125005` = JMP I *+5 (GOSW list) | entries `SUBR WTnn; RBUS` |
| DODMA (13) | MAC value only (`CALL` target) | 027111 `135413` = JPL I 13,B | DISP `INTEGER POINTER` |

So the prelude **can be produced automatically from the L07 lists plus the words**: kernel-match already does the
first part from the lists; the 7 cases left are each decided by one image word (B-relative or not, indirect or not).
Making that second step automatic was not done here (stop rule). Two rules it would need, both measured on this
unit only: a name in a `GOSW` list is an entry like a `GO` target, and a `CALL` target whose list value is small
(13) is a B-relative pointer.

Also measured: the first, crude prelude rules (value 177xxx or below 200 = field) gave the same kinds as kernel-match
for most names. That script was removed in favour of kernel-match, so nothing is duplicated.

## (a) `*CNVBYADR` / `*CNVWADR`: where the three-word form is defined

- The definition is **not in `s3vs-4.symb`**. The listing shows six times `File : (SAMSON)KILL-MACROS:DUMY`, and once
  that file's text, `)KILL CNVBYADR CNVWADR` (line 43564). The file that defines them is not echoed in the listing.
  No `)MCDEF CNV...` line exists in it.
- In the listing every use is 3 words already (for example `*NNC01, CNVBYADR` at 022577, next line 022602;
  pilot 1's `*CNVBYADR` at 030417, next line 030422), so the s3vs-4 build had the same form as L07.
- Most uses carry a label `NNCnn` (`*NNC01,   CNVBYADR`). The tables `MNCTAB`, `RNCTAB` and `5NCTAB` (listing lines
  658-669) list `NNC01..NNC27, NNC50..NNC55`, `NNC30..NNC39`, `NNC40`: a table of the places of the conversion.
  What uses the table: GUESS, NOT VALIDATED (start-up code that patches each place for the memory type).
- The three L07 words, decoded with our mac's encodings (`SAD 5` = 154605, `SAD ZIN SHR 6` = 156772,
  `ADD I *+20` = 061020, `SUB I *+7` = 065007, assembled here):
  `CNVBYADR` = `SAD 5; ADD I (cell; SAD ZIN SHR 6`; `CNVWADR` = `SAD 6; SUB I (cell; SAD ZIN SHR 5`
  (156773 by the same field: low six bits 73 = -5). In pilot 1 both point at the same pool cell, 052047.
  A `)MCDEF` with these bodies in front of the MAC text would give pilot 1's three words; not tried.

## (b) LDATX, LDXTX, LDDTX, STATX, STDTX, IOXT

| | Result |
|---|---|
| real MAC | **does not know them** (measured 2026-12-26). `txprobe.mac` has no location line, so MAC took the names as undefined symbols, which is not a diagnostic: that is why it printed `**** 000000 DIAGNOSTICS ****`. Control probe `txctl.mac` (`SAA 1`, `LDATX 10`, `ZZQQ 10`, `STATX 60`, `IOX 10`, `MOVEW`, `SEX`) through `ORACLE_MAC=2 tools/oracle/npl-oracle.sh` (BRF out): MAC lists `LDATX:U`, `ZZQQ:U`, `STATX:U`, `MOVEW:U`, `SEX:U` (`txctl-real-mac.log`), the same as the made-up name `ZZQQ`; `IOX` is not in the list. The BRF words for `LDATX 10` and `STATX 60` are 000010 and 000060, the operand only (`txctl-real-mac.brf.txt`). A first run with `26000/` and all eight names (probe not kept) listed all eight as `:U`, IOXT too. So the build that made L07 must have defined these names itself (the L07 symbol list carries them); where is not known. Both runs end with `I/O-ERROR NO SUCH PAGE` after the symbol list; not looked into. |
| our mac | knows none of them (`mac --grammar`), and also not LDBTX and STZTX. In this run their values came in through kernel-match's prelude as `*LDATX=143300` etc. |
| ND-100 Reference Manual (NDInsight `Reference-Manuals/ND-06.014.2A EN ND-100 Reference Manual.md`, lines 8456-8468) | LDATX 143300, LDXTX 143301, LDDTX 143302, LDBTX 143303, STATX 143304, STZTX 143305, STDTX 143306, IOXT 150415 |

Pilot 1's README named the six values in the wrong order. Its listing (`unit.mac-listing.txt`) shows the values the `-d` options gave: LDATX 143300, LDXTX 143301, LDDTX 143302, STATX 143304, STDTX 143306, IOXT 150415; they agree with the manual, and pilot 1's README is corrected. Our mac is not changed: the real MAC does not know these names either, so giving them values in mac would make it differ from the real MAC.

## Files

| File | What |
|---|---|
| `place.py` | the pipeline above |
| `txctl.mac`, `txctl-real-mac.log`, `txctl-real-mac.brf.txt` | control probe for (b), the real MAC's console text, its BRF in octal words |
| `xc-p2-1-edits.txt` | the 7 changes to kernel-match's prelude, with the image word for each |
| `xc-p2-1-prelude.npl` | the prelude as compiled |
| `xc-p2-1.mac`, `xc-p2-1.real-npl.mac` | our NPL's and NPL-1896D's MAC text (equal) |
| `cmp-origin-26000.txt`, `cmp-origin-26065.txt` | word-by-word compare, both placements |
| `txprobe.mac`, `txprobe-real-mac.log` | the item (b) probe and what the real MAC said |
