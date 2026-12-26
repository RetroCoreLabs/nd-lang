# Pilot: ND's own NPL source, comments removed, compiled to the L07 words (2026-12-26)

Question: can ND's own source (NDInsight `SINTRAN/NPL-SOURCE/NPL`, version L, close to L07), with the comments and
the listing address column taken off, be compiled straight to the words of the L07 carve?

Unit used: `XC-P2-N500.NPL` (95 lines, the smallest unit; 3 routine groups: 5MONICO/5EMONICO, CLE5STATUS, ITOFIFOQ).

## Answer

**Almost.** 112 of the 127 words our assembly gives are equal to L07 in place. Two of the three routine groups are
equal word for word. The third has one cause for all of its differences: two inline MAC lines (`*CNVBYADR`,
`*CNVWADR`) that are three words each in the real build and one zero word in ours. Their definition is not in this
source. No difference is a fault of our NPL compiler: the real NPL-1896D wrote **the same MAC text, byte for byte**,
from the same input.

But the source does **not** compile on its own. It needs a prelude: the declarations of every name from other units
(pass 1 of the real build, not in the listing), with their kinds and values. Here those 15 names and their values
were written by hand, from the L07 symbol lists and the L07 words.

## Which tools ran

| Step | Tool |
|---|---|
| address column, `@DEV` | `tools/npl/clean-unit.py` (the existing helper) |
| comments | `strip.py` (this folder): takes `%` to end of line off, but not inside `"..."` or `'...'` strings; a comment-only line becomes an empty line |
| our compiler | `src/npl` at commit 65752e596, Debug build in a new build folder |
| real compiler | NPL-1896D through `tools/oracle/npl-oracle.sh` (nd100x, booted from a copy of the oracle pack). Name `XCNPILOT`. Status 0, `0 ERRORS DETECTED` |
| assembler | our `src/mac` (same build), with the MAC text placed at `30322/`. The real MAC did not run |
| compare | `cmp.py` (this folder): every word of our `mac -L` listing against `segments/060-S3SECOM.bin` (L07 carve, load address 026000) |

The L07 words: the routines are **not** in the resident image (`resident/SINTRAN-DATA_commoncode.bin` holds text at
030325). Searched for our first five words in every carved .bin: found in L07 `060-S3SECOM` and `061-S3IECOM`
(same words, base 026000) at 030325, and in K05 `017-S3SMPIT`/`026-S3IMPIT`, M06 `060/061`. L07 symbols
(`SYMBOL-2-LIST`): 5EMON=030325, 5MONI=030332, CLE5S=030404, ITOFI=030455. Listing addresses: 030240, 030245,
030317, 030370, all 65B lower: the same lengths in the listing and in L07.

## The input

`unit.npl` = `prelude.npl` + the cleaned unit. The prelude (written by Claude, values from
`SYMBOLS/L07/SYMBOL-1-LIST` and `SYMBOL-2-LIST`):

| Name | Declared as | Why this kind |
|---|---|---|
| 3MONCO=24, MSGN500=1, 5CLRUNSTATUS=177770, 5ACTIVE=1, RSTA5=2, LCON5=5, LSTA5=3, 5POWOF=10, 5PFAIL=7, BHPFAIL=0 | `SYMBOL` | the L07 words have them as immediates (`SAA 24`, `AAT 2`, bit numbers) |
| PSTAT | `DISP 4 INTEGER PSTAT PSID` | `X.PSTAT`; L07 has two values, 000004 and 000025. The image word `LDA ,X 4` (046004) decides 4 |
| HDEV (177775), C5STAT (15), X500DF (177745) | one `DISP` each | B- or X-relative in the image (`LDT ,B -3`, `LDA ,B 15`, `LDX ,X -33`) |
| 5MBBANK | `INTEGER`, the MAC stand-in line `5MBBA=*;0` taken out of the MAC text and `-d 5MBBA=4654` given | loaded through a pool cell (`LDT I (5MBBA`) |

`mac -d` names, from the L07 lists: FUNCV=13, KFLIP=11, NUMPA=12, XMICF=60, H500A=7, WN5ST=23670, XADPR=144,
TER50=22507, N500D=51767, X5MXF=5, X5FYL=4, X5FIF=6.

## Result per routine (final run)

| Routine group | L07 address | Words equal / compared | Differences |
|---|---|---|---|
| 5EMONICO, 5MONICO (+3 local words, pool) | 030322-030402 | **49 / 49** | none |
| CLE5STATUS (+LREG) | 030403-030454 | **42 / 42** | none |
| ITOFIFOQ (+2 local words, pool) | 030455-030525 | 21 / 36 (ours 36 words, L07 41) | `*CNVBYADR` and `*CNVWADR`: L07 `154605 061020 156772` and `154606 065007 156773`, ours one word 000000 each; L07 has a third pool cell 052047 that the 3-word forms point at (`061020` at 030505, `065007` at 030516, both reach 030525). Every other different word is the same instruction with its distance moved by those 4 + 1 words: `LDT I (5MBBA` 051035/051041, `LDX (N500D` 054035/054041, `LDA XREG` 044343/044341, `LDA I (5MBBA` 045005/045007, `LDX XREG` 054336/054332, `JMP I LREG` 125336/125332 |

Word-by-word table: `cmp-final.txt`. Our MAC text: `unit.mac`; the real compiler's: `real-npl.mac` (equal);
our assembly: `unit.mac-listing.txt`.

## What each difference is

| Difference | Kind |
|---|---|
| `*CNVBYADR`, `*CNVWADR` (3 words + a pool cell in L07, 1 word in ours) | **a missing definition**, neither a compiler nor a version difference. The listing has them as 3 words too (030417-030422, 030430-030433), so the source's own build had the same form. The N500 symbol lists hold `CNVBYADR=055034`, `CNVWADR=055160`. How the real build turns the name into three words is not known. GUESS, NOT VALIDATED: a definition made in pass 1 or the MAC text before the unit. |
| the 9 moved words in ITOFIFOQ | a result of the line above |
| first run: `LDATX`, `LDXTX`, `LDDTX`, `STATX`, `STDTX` and `IOXT` were zero words (`ERROR: undefined instruction: STATX`) | **names the source does not define**: the real MAC (FMAC-1408D) does not know them either; it lists them as undefined symbols (`../nd-source-pilot2-2026-12-26/txctl-real-mac.log`). Given by `-d` in the final run with the words the L07 image has there, as the listing shows: LDATX=143300, LDXTX=143301, LDDTX=143302, STATX=143304, STDTX=143306, IOXT=150415 (`STATX XMICF` = 143304 + 60 = 143364, as in L07). All six agree with the ND-100 Reference Manual (ND-06.014.2A, pages 178 and 244). Where the real build got the definitions is not known. |
| constants and DISP offsets in the prelude | **version values**: they come from the L07 lists, not from the source. With the s3vs-4 build's own values the words could differ; not measured |

Not found here: any option or library-mark difference (the unit has no `"` mark blocks), any address difference
other than the 65B placement, any difference between our NPL and NPL-1896D.

## What this means

- ND's source with the comments removed compiles to the L07 words when the outside names are declared right, and
  our NPL equals the real NPL on it.
- The work that stays is the prelude: kind (SYMBOL, DISP, INTEGER, outside label) and value of every outside name.
  The kind is not in the unit; here it was read from the L07 words, one name at a time.
- Two open items block a full match of this unit: the three-word `CNVBYADR`/`CNVWADR` form, and the six ND-100
  instructions our mac does not know.

## Scripts in this folder

`strip.py` (comments) and `cmp.py` (word compare) are the small new pieces; the address column is taken off by the
existing `tools/npl/clean-unit.py`.
