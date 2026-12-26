# ND's own NPL source, all 45 units, against the L07 words (2026-12-26)

Follows `nd-source-pilot-2026-12-26/README.md` (1 unit, 112/127 words) and `nd-source-pilot2-2026-12-26/README.md`
(1 unit, 565/565 outside the CAMAC block, 7 declarations decided by hand). Question: with the 7 hand decisions made
into general rules, how much of each of the 45 units of NDInsight `SINTRAN/NPL-SOURCE/NPL` (version L, comments
removed, kernel-match's prelude) compiles to the L07 words, and why does the rest differ?

## Answer

- **38,149 of 56,059 words compared are equal (68 %).** Five units are equal word for word (U15, U22) or within one
  word (U02, U18, U34). U43 is 565/573: the 8 left are the CAMAC option block, as in pilot 2, now with **no hand
  edits**: the rules made all 7 of pilot 2's decisions by themselves.
- The real NPL-1896D wrote **the same MAC text, byte for byte**, as our npl for the 3 sampled units (U15, U18, U34).
  No difference found here is a difference between our npl and the real one.
- Most different words (14,565) sit in runs: the code before them has another length than in L07, so the words
  compared are not the same statements any more. The biggest single cause is that **our npl reports errors on 23 of
  the 45 units** with this prelude (table), which drops or changes code. The other causes are listed below.

## The rules (tools/npl/kernel-match.py)

`image_kind` decides one outside name's declaration from one image word. It applies only when our MAC line and the
image word are the same ND-100 memory reference operation with a different address mode (X, I, B), and the image
itself confirms the list value:

| Image word | Check in the image | Declaration | Pilot 2 case |
|---|---|---|---|
| `,B` direct | displacement = the value's low 8 bits | `DISP v; INTEGER NAME; PSID` (DOUBLE/REAL for LDD/STD, LDF/STF) | NCBRK |
| `I ,B` | the same | `DISP v; INTEGER POINTER NAME; PSID` | DODMA |
| `I` P-relative, JMP or JPL | the cell it goes through holds the value | `SUBR NAME; RBUS` | WT10..WT13 |
| `I` P-relative, other operation | the same | `INTEGER NAME` (global; its MAC word gets the value) | CURMA |
| X-relative, or same mode | none | nothing | |

`mac_instruction` reads our operation and mode from the MAC text, not from our word (`JMP WT10` with WT10 a SYMBOL
33542 is the word 157542, the value added over the operation bits). `image_kinds` runs the rule over a listing: the
operand must name exactly one outside name, or be a literal `(v` whose NPL line holds exactly one outside name of
value v (a SYMBOL is written as its value: `LDA (4241` for CURMA). A name whose words give two kinds is left out and
reported. `apply_decls` puts the declarations into the prelude lines (place.py's old edit code moved there, place.py
now calls it). No rule looks at a name or an address of its own.

Unit tests: 18 new cases in `tools/npl/test_kernel_match.py` (ctest `npl_kernel_match_unit`), seen failing
first (`AttributeError: ... no attribute 'image_kind'`, then a 3-value unpack error for the text and literal cases),
then 110 of 110 passing; ctest `npl_kernel_match_unit` passed.

## How it ran

`nd-source-all-units-2026-12-26/all_units.py` (uses pilot 2's `place.py`, made into functions, and kernel-match):

1. the 45 files in name order are U01..U45 (40 checked by their first eight SUBR names; the 5 with no SUBR, U01, U05,
   U22, U28, U32, sit between them);
2. clean, comments off, kernel-match's prelude (`npl-kernel-match-2026-12-19/prelude-L07.json`) for that key;
3. our npl, then our mac at origin 0 with all 731 L07 library marks;
4. **where in L07:** every label (`NAME=*` MAC line) with an L07 value gives a distance (value - our address);
   neighbouring labels with one distance form a group; each group is assembled again at its distance and compared
   with every carved image (`L-VSX-500` segments and resident); the image with the most words over the unit is used;
5. the rules on every group's words; new declarations go in and the unit is compiled again (2-4 rounds, at most 6).

`classify.py` sorts every different word: **undefined** (the MAC line names a name our mac still has undefined,
library marks left out), **moved** (inside a run of 4 or more different words, or within 3 after one), **lone**
(the rest). Our compiler: `src/npl` and `src/mac` at commit 64dae1a67 plus the working tree, Debug build in a new
build folder.

## Table per unit

Where = the carved image(s), words compared in each. Errors = error records of our npl on the source + prelude.

| Unit | File | Where in L07 | Equal / compared | Undefined | Moved | Lone | Rule decls | npl errors | Names undefined in our build |
|---|---|---|---|---|---|---|---|---|---|
| U01 | 0.SIN-GEN | not placed (no label with a value) | 0/0 | | | | 0 | 380 | |
| U02 | 5P-P2-MON60 | 046-S3S5PIT | 168/169 | 0 | 0 | 1 | 0 | 0 | |
| U03 | CC-P2-COMMON | resident | 14/350 | 0 | 330 | 6 | 0 | 0 | |
| U04 | CC-P2-N500 | resident | 872/988 | 0 | 79 | 37 | 9 | 0 | |
| U05 | DP-P2-VARIABLES | 044-S3IDPIT | 198/212 | 0 | 9 | 5 | 0 | 0 | |
| U06 | IP-P2-1 | 065-S3SIPIT | 661/2354 | 450 | 1153 | 90 | 19 | 5 | NPL words in the MAC text (ARRAY, ELSE, DISP ...) after errors |
| U07 | IP-P2-DISK-LOGG | 065-S3SIPIT | 228/421 | 0 | 182 | 11 | 2 | 1 | |
| U08 | IP-P2-DISK-START | 065-S3SIPIT | 783/1079 | 0 | 226 | 70 | 21 | 2 | |
| U09 | IP-P2-SCSI-DISK | 065-S3SIPIT | 2023/2846 | 0 | 704 | 119 | 15 | 4 | |
| U10 | IP-P2-SCSI-DRIV | 065-S3SIPIT | 1130/1433 | 0 | 231 | 72 | 19 | 13 | |
| U11 | IP-P2-SCSI-MAGTP | 065-S3SIPIT | 303/919 | 0 | 587 | 29 | 0 | 0 | |
| U12 | IP-P2-SCSI-OPDI | 065-S3SIPIT | 435/634 | 0 | 163 | 36 | 0 | 2 | |
| U13 | IP-P2-SEGADM | 065-S3SIPIT, 010-S3RTFIL, 043-S3PATCH | 915/2175 | 54 | 1098 | 108 | 11 | 8 | ILDAC ILDAS ILDXC ILDXS LDACM LDXCM LDXSG REMPG STACM STASG STZCM |
| U14 | MP-P2-1 | 017-S3SMPIT | 1406/1676 | 11 | 178 | 81 | 15 | 0 | CCBBP OK PRVTA SRVTA SVCLA |
| U15 | MP-P2-2 | 017-S3SMPIT | **44/44** | 0 | 0 | 0 | 0 | 1 | |
| U16 | MP-P2-DIMIR | 017-S3SMPIT | 1537/1798 | 0 | 144 | 117 | 6 | 0 | |
| U17 | MP-P2-DISK-START | 017-S3SMPIT | 541/589 | 0 | 24 | 24 | 3 | 0 | |
| U18 | MP-P2-HASP-ETC | 017-S3SMPIT | 1208/1209 | 0 | 0 | 1 | 0 | 0 | |
| U19 | MP-P2-HDLC-DRIV | 017-S3SMPIT | 742/903 | 0 | 109 | 52 | 13 | 3 | |
| U20 | MP-P2-N500 | 017-S3SMPIT, 011-S3ERRL, 010-S3RTFIL | 2640/5133 | 27 | 2209 | 257 | 7 | 6 | ALOP CCAP DBUA IPAR1 N5ME N5SE UERR UFU UNI UPIO |
| U21 | MP-P2-PERF-CODE | 017-S3SMPIT | 2778/3743 | 2 | 888 | 75 | 2 | 1 | S13AR SMLAR |
| U22 | MP-P2-PERF-DATA | 017-S3SMPIT | **932/932** | 0 | 0 | 0 | 0 | 0 | |
| U23 | MP-P2-PERF-SAMP | 017-S3SMPIT, 010-S3RTFIL | 2010/2420 | 0 | 320 | 90 | 2 | 5 | |
| U24 | MP-P2-PIOC-DRIV | not placed | 0/0 | | | | 0 | 1 | |
| U25 | MP-P2-TAD | 017-S3SMPIT | 1524/1668 | 0 | 62 | 82 | 4 | 0 | |
| U26 | MP-P2-TERM-DRIV | 017-S3SMPIT, 011-S3ERRL | 1211/2128 | 34 | 774 | 109 | 5 | 2 | BCOUT BMOUT ... XRETU (20 names) |
| U27 | MP-P2-X21-DRIV | 017-S3SMPIT | 1653/1758 | 0 | 15 | 90 | 26 | 0 | |
| U28 | PH-P2-CONFG-TAB | resident | 60/144 | 3 | 81 | 0 | 0 | 1 | 8DLP3 8DVE3 8NLP3 DISP PSID |
| U29 | PH-P2-MEMTOF | resident | 371/489 | 3 | 82 | 33 | 0 | 1 | OD PNT SUBR |
| U30 | PH-P2-OPPSTART | resident | 1874/4780 | 44 | 2349 | 513 | 114 | 131 | CRDIS CRWDI ... ZWDIS (16 names) |
| U31 | PH-P2-RESTART | resident | 878/1213 | 0 | 317 | 18 | 5 | 15 | |
| U32 | PH-P2-START-BASE | resident | 375/419 | 1 | 21 | 22 | 0 | 0 | NSWPA |
| U33 | RP-P2-1 | 016-S3SRPIT | 39/44 | 0 | 4 | 1 | 1 | 1 | |
| U34 | RP-P2-ACCRT | 016-S3SRPIT | 317/318 | 0 | 0 | 1 | 2 | 0 | |
| U35 | RP-P2-CONFG | 003-S3CP | 23/110 | 0 | 72 | 15 | 0 | 0 | |
| U36 | RP-P2-MON-ADP | 016-S3SRPIT | 61/237 | 9 | 148 | 19 | 0 | 0 | CONPD CREPL ... PLPRT (9 names) |
| U37 | RP-P2-MONCALLS | 016-S3SRPIT, 074-S3SXMK, 010-S3RTFIL, 003-S3CP | 1872/2588 | 132 | 538 | 46 | 19 | 1 | B |
| U38 | RP-P2-MSYSU | 016-S3SRPIT | 141/210 | 17 | 27 | 25 | 1 | 16 | D9FLE DDREL ... X (17 names) |
| U39 | RP-P2-N500 | 016-S3SRPIT | 1176/1985 | 0 | 729 | 80 | 5 | 0 | |
| U40 | RP-P2-PIOC | 016-S3SRPIT | 750/898 | 0 | 88 | 60 | 12 | 3 | |
| U41 | RP-P2-SEGADM | 016-S3SRPIT, 010-S3RTFIL | 809/1102 | 13 | 238 | 42 | 2 | 0 | 2INSP 2REMP ERRD ERRF ERRNL LDACM LDXSG RETU STACM STASG |
| U42 | RP-P2-TAD | 016-S3SRPIT | 2337/2636 | 0 | 219 | 80 | 2 | 0 | |
| U43 | XC-P2-1 | 060-S3SECOM | 565/573 | 0 | 8 | 0 | 7 | 0 | |
| U44 | XC-P2-2 | 060-S3SECOM | 433/605 | 0 | 146 | 26 | 4 | 0 | |
| U45 | XC-P2-N500 | 060-S3SECOM | 112/127 | 0 | 13 | 2 | 0 | 0 | |
| **All** | | | **38149/56059** | 800 | 14565 | 2545 | 603 | | |

Full name lists, every lone word and every group: `nd-source-all-units-2026-12-26/classify.txt`,
`result-L07.json`. A group in a second or third image (010-S3RTFIL, 011-S3ERRL, 003-S3CP) is mostly a short
group (a label whose name has a value in another segment); not checked one by one.

## Cause classes

| Class | Evidence | Words |
|---|---|---|
| **our npl reports errors on the source + prelude** | 23 units have error records (U01 380, U30 131, U38 16, U31 15, U10 13 ...). Errors drop or change code, so everything after moves. Most are `ILL. OPERATION -NAME-` / `ERROR IN EXPR -NAME-` on an outside name; that the prelude gives those names the wrong kind is GUESS, NOT VALIDATED (not checked name by name). For U15 the real NPL-1896D gives the same 1 error (`1121 ERROR, ILL. STATEMENT`) and the same MAC text, so that one is in the source + prelude, not in our npl | most of the "moved" words in those units |
| **names no build file we have defines** | MAC names still undefined after the L07 list values: the TX instructions (pilots 1, 2) and here `LDACM STACM STASG LDXSG STZCM ILDAC ...` (U13, U41), U20's `N5ME N5SE UERR ...`, U26's 20 names. GUESS, NOT VALIDATED: macro or instruction names of the build, like CNVBYADR | 800 |
| **option code absent from the source** | a group's distance changes against the one before it, as with CATEST/CARTTE in U43 (66 words in L07, 1 in the source) | part of "moved"; not counted apart |
| **3-word forms** (`*CNVBYADR`, `*CNVWADR`) | U04 and U45: `LDT I (5MBBA` displacement 2, 6, 8 words off after each use, as in pilot 1 | in "lone" |
| **one more rule seen, not made** | 198 words: ours `SAA/SAT v` (a SYMBOL), L07 a `,B` load with the same displacement (U27 `SAT 177775` / `LDT -3,B`, U04 `SAA 177763` / `LDA -15,B`). The same kind of evidence as the DISP rule, but ours is not a memory reference word, so `image_kind` does not take it. Left for the next round (stop rule) | 198 |
| other lone words | 1192 the same instruction and mode with another displacement (a pool or code length difference nearby), 425 literal pool cells (addresses), 26 ours zero, 703 not sorted | 2347 |
| version difference | not shown for any word: no word was found that differs only because L source is not L07. Not ruled out either; the units with errors hide it | ? |
| compiler difference | **none found**: the 3 sampled units give the real compiler's MAC text byte for byte | 0 |

## Real NPL sample

NPL-1896D through `tools/oracle/npl-oracle.sh --batch` (nd100x, a copy of the oracle pack, own work folder), on the
exact `unit.npl` our npl compiled (prelude + cleaned unit, after the rules): U15 (MP-P2-2), U18 (MP-P2-HASP-ETC),
U34 (RP-P2-ACCRT). All three: the real MAC text is **equal byte for byte** to ours (`cmp`). U18 and U34
`0 ERRORS DETECTED`; U15 1 error, the same as ours. Files: `nd-source-all-units-2026-12-26/real-npl-U15.mac`,
`-U18.mac`, `-U34.mac` and their `.log` console text.

## Next, from this measurement

1. The prelude kinds behind our npl's errors (23 units): each `ILL. OPERATION -NAME-` names the name to look at.
2. The immediate-against-`,B` rule (198 words), with a test seen failing first.
3. Where the undefined build names come from (TX, CNV*, LDACM ...).
