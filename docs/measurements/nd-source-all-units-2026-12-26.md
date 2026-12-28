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

## Again with the six refused-statement rules and the DISP range (2026-12-26, later)

Changed since the table above: our npl refuses `DISP v` outside -128..127 and accepts `A+"P"` (uncommitted
`src/npl`, both measured on the real NPL-1896D in `nd-source-errors-2026-12-26/README.md`), and kernel-match has the
six general rules of that README. `all_units.py` run again on all 45 units (Debug build in a new build folder).

What the code does now (`tools/npl/kernel-match.py`):

- `refused_decls`: for every error record of our npl (`npl --messages=json`) whose element has an L07 value, the
  form of the name in the refused statement (`refused_form`: `X."P"`, `=:"P"`, `X.N`, `=:N`, `CALL/GO N`,
  `BONE/NBIT/BZERO N`, `R+N`) and the 3 image words where that statement's code sits (errs.py `words_at_error`)
  give a kind (`refused_kind`), only when an image word confirms the value: displacement = the value's low 8 bits in
  the right address mode, the bit number (bits 6-3 of a bit instruction, `BSKP ZRO DA 170` = 175175 for bit 17,
  assembled), or the 8-bit argument of AAA/AAB/AAT/AAX. For an ILL. OPERATION the other names of the statement are
  changed only when their image width differs from their declaration (rule 3, `X.SUSDP=:SCCDP`). A MAC-only
  `*N=v` is replaced by the NPL declaration (rule 5). No rule looks at a name or an address.
- `image_decl` gives no DISP declaration for a value outside -128..127 (`disp_fits`), for both the old image rules
  and the new ones.
- `apply_decls` splits a line the replacement makes longer than 120 characters at a `;` (`_split_line`; a DISP
  block over several lines is accepted by the real compiler, probe EA04).
- Unit tests: 7 new checks in `tools/npl/test_kernel_match.py`, seen failing first (`AttributeError: ... no
  attribute 'refused_form'`), then 117 of 117 passing; ctest `npl_kernel_match_unit` passed.

### Per unit, before (table above) and after

Errors = error records of our npl on the last compile (before: the column of the table above).

| Unit | File | Equal/compared before | After | Change | Errors before | After | Rule decls before | After |
|---|---|---|---|---|---|---|---|---|
| U01 | 0.SIN-GEN | 0/0 | 0/0 | +0 | 380 | 380 | 0 | 0 |
| U02 | 5P-P2-MON60 | 168/169 | 168/169 | +0 | 0 | 1 | 0 | 0 |
| U03 | CC-P2-COMMON | 14/350 | 14/350 | +0 | 0 | 0 | 0 | 0 |
| U04 | CC-P2-N500 | 872/988 | 872/988 | +0 | 0 | 0 | 9 | 9 |
| U05 | DP-P2-VARIABLES | 198/212 | 198/212 | +0 | 0 | 0 | 0 | 0 |
| U06 | IP-P2-1 | 661/2354 | 661/2354 | +0 | 5 | 6 | 19 | 19 |
| U07 | IP-P2-DISK-LOGG | 228/421 | 400/422 | +172 | 1 | 0 | 2 | 7 |
| U08 | IP-P2-DISK-START | 783/1079 | 783/1079 | +0 | 2 | 2 | 21 | 21 |
| U09 | IP-P2-SCSI-DISK | 2023/2846 | 2078/2849 | +55 | 4 | 1 | 15 | 16 |
| U10 | IP-P2-SCSI-DRIV | 1130/1433 | 1278/1444 | +148 | 13 | 0 | 19 | 24 |
| U11 | IP-P2-SCSI-MAGTP | 303/919 | 303/919 | +0 | 0 | 0 | 0 | 0 |
| U12 | IP-P2-SCSI-OPDI | 435/634 | 338/635 | -97 | 2 | 1 | 0 | 1 |
| U13 | IP-P2-SEGADM | 915/2175 | 915/2194 | +0 | 8 | 2 | 11 | 14 |
| U14 | MP-P2-1 | 1406/1676 | 1343/1675 | -63 | 0 | 11 | 15 | 15 |
| U15 | MP-P2-2 | 44/44 | 44/44 | +0 | 1 | 2 | 0 | 0 |
| U16 | MP-P2-DIMIR | 1537/1798 | 1537/1798 | +0 | 0 | 0 | 6 | 6 |
| U17 | MP-P2-DISK-START | 541/589 | 541/589 | +0 | 0 | 0 | 3 | 3 |
| U18 | MP-P2-HASP-ETC | 1208/1209 | 1208/1209 | +0 | 0 | 0 | 0 | 0 |
| U19 | MP-P2-HDLC-DRIV | 742/903 | 742/903 | +0 | 3 | 3 | 13 | 13 |
| U20 | MP-P2-N500 | 2640/5133 | 2640/5133 | +0 | 6 | 6 | 7 | 7 |
| U21 | MP-P2-PERF-CODE | 2778/3743 | 2708/3738 | -70 | 1 | 4 | 2 | 3 |
| U22 | MP-P2-PERF-DATA | 932/932 | 932/932 | +0 | 0 | 0 | 0 | 0 |
| U23 | MP-P2-PERF-SAMP | 2010/2420 | 2101/2424 | +91 | 5 | 2 | 2 | 3 |
| U24 | MP-P2-PIOC-DRIV | 0/0 | 0/0 | +0 | 1 | 2 | 0 | 0 |
| U25 | MP-P2-TAD | 1524/1668 | 1524/1668 | +0 | 0 | 0 | 4 | 4 |
| U26 | MP-P2-TERM-DRIV | 1211/2128 | 1211/2128 | +0 | 2 | 2 | 5 | 5 |
| U27 | MP-P2-X21-DRIV | 1653/1758 | 1653/1758 | +0 | 0 | 0 | 26 | 26 |
| U28 | PH-P2-CONFG-TAB | 60/144 | 60/144 | +0 | 1 | 2 | 0 | 0 |
| U29 | PH-P2-MEMTOF | 371/489 | 371/489 | +0 | 1 | 2 | 0 | 0 |
| U30 | PH-P2-OPPSTART | 1874/4780 | 1503/5148 | -371 | 131 | 54 | 114 | 33 |
| U31 | PH-P2-RESTART | 878/1213 | 741/1214 | -137 | 15 | 15 | 5 | 4 |
| U32 | PH-P2-START-BASE | 375/419 | 375/419 | +0 | 0 | 0 | 0 | 0 |
| U33 | RP-P2-1 | 39/44 | 39/45 | +0 | 1 | 3 | 1 | 1 |
| U34 | RP-P2-ACCRT | 317/318 | 317/318 | +0 | 0 | 0 | 2 | 2 |
| U35 | RP-P2-CONFG | 23/110 | 24/111 | +1 | 0 | 3 | 0 | 0 |
| U36 | RP-P2-MON-ADP | 61/237 | 17/216 | -44 | 0 | 5 | 0 | 0 |
| U37 | RP-P2-MONCALLS | 1872/2588 | 1872/2588 | +0 | 1 | 2 | 19 | 19 |
| U38 | RP-P2-MSYSU | 141/210 | 132/209 | -9 | 16 | 20 | 1 | 1 |
| U39 | RP-P2-N500 | 1176/1985 | 1176/1985 | +0 | 0 | 0 | 5 | 5 |
| U40 | RP-P2-PIOC | 750/898 | 814/904 | +64 | 3 | 0 | 12 | 12 |
| U41 | RP-P2-SEGADM | 809/1102 | 668/1097 | -141 | 0 | 4 | 2 | 1 |
| U42 | RP-P2-TAD | 2337/2636 | 2337/2636 | +0 | 0 | 0 | 2 | 2 |
| U43 | XC-P2-1 | 565/573 | 565/573 | +0 | 0 | 0 | 7 | 7 |
| U44 | XC-P2-2 | 433/605 | 431/607 | -2 | 0 | 2 | 4 | 4 |
| U45 | XC-P2-N500 | 112/127 | 112/127 | +0 | 0 | 0 | 0 | 0 |
| **All** | | **38149/56059** | **37746/56444** | **-403** | 603 | 537 | 353 | 287 |

(The rule-decl counts are those of `result-L07.json`, before and after; their sum, 353, is not the 603 written in
the All row of the first table: not checked why.)

### Why the totals went down

- **Up where the new rules decided names**: U07 +172, U10 +148 (13 errors to 0),
  U23 +91, U40 +64 (the `A+"NDPRO"` fix in our npl; its rule decls are unchanged), U09 +55.
- **Down where the generated prelude (`npl-kernel-match-2026-12-19/prelude-L07.json`) holds DISP values outside
  -128..127**, now refused like the real compiler does (`ERROR, ILL. DISP`, then `ERROR IN EXPR` at each use):
  U14 -63 (0 to 11 errors, `DISP 4655; INTEGER PERR` ...), U41 -141 (`DISP 144157; INTEGER BPIUS`), U36 -44, U35, U31
  -137, U38 -9. These units' rule decls are unchanged or fewer, so the loss is the refused DISP lines, not a
  new rule. The prelude generator has to give those names another form (next item, measured for U30).
- **U21 -70**: 1 to 4 errors and one rule decl more; not looked at name by name.
- **U30 -371**: its 114 image-rule declarations held 106 DISP values in 170200..170564; `image_decl` now refuses them,
  33 decls are left, errors 131 to 54 records.
- **U12 -97 with one error fewer**: the rule made CHADD `DISP 6; DOUBLE CHADD; PSID` (image `STD 6,B` at 066433,
  ours now the same word there). Before, the refused statement wrote no words and so made up for 2 words too many
  earlier: our NEWOP is at 066420, the image's `STX ,B SLINK` at 066416. With the statement compiled the 2-word
  shift shows; its cause is before NEWOP, not found here.
- One name got two declarations and was left out (U06, reported in `conflicts`).

### U30: what form the image needs for the 106 DISP names in the 170000 area (measured)

Measurement (scratch script, not kept): U30's before-prelude with each such `DISP v` replaced by `DISP` of the
value's low 8 bits, sign-extended; compiled, placed as above; for every listing row whose MAC line names exactly one
of the 106 names, the image word at that address read.

| Image word at the use | Uses |
|---|---|
| `,B` direct, displacement = the value's low 8 bits, **equal to our word** | 387 |
| `,B` direct, displacement = low 8 bits, not equal to ours (another operation) | 9 |
| other modes or displacements (code shifted there) / not a memory reference word | 96 / 53 |

All 106 names have uses. For every one of the 396 `,B` uses with that displacement, value - signed displacement is
**170400**: the image addresses these names off a B of 170400, so the form the image needs is
`DISP d; INTEGER NAME; PSID` with d = value - 170400 (in -128..127 for 170200..170577), e.g. CINDA 170343 as
`DISP 177743`. The list value 170343 itself cannot be written in NPL as a DISP. Not made into a rule here (stop
rule); the B value 170400 is measured for U30 only.

## Again with the BASE rule (2026-12-26, evening)

Changed since the section above:

- our npl accepts a variable of a BASE block after a period (`X.K1` with `K1` in `BASE SBF ... ESAB`) and writes it
  `,X K1-SBF` (`field_after_period` in `src/npl/compiler/npl.c`). Measured on the real NPL-1896D: probes
  `tests/npl/probes/BS01..BS10`, all ten goldens rerun through `tools/oracle/run-probes-npl.sh` and equal byte for
  byte. Three more forms run on the real compiler and on ours: `B.K2` / `=:B.K1` with a BASE variable (MAC text
  equal; the real compiler names `-SBF-` in its `ILL. OPERATION` for `B:="SBF"`, ours names `-B-`, an error-text
  difference not looked into), `X.K2` with a plain INTEGER `K2` and `X.K9` with an INTEGER after the ESAB (both
  `ERROR IN EXPR` on both compilers, equal).
- kernel-match has `base_decls`: every use of a name whose list value does not fit a DISP gives a base (value minus
  the image displacement, `,B` or `,X` word). A base counts when at least 2 names give it and some other list symbol
  has that value. Each name then gets `DISP value-base` from the base most of its uses give; uses that disagree on
  the kind or width are a conflict. 9 unit checks in `tools/npl/test_kernel_match.py`.

`all_units.py` run again on all 45 units with a Release build of the working tree: the result is the same as
`result-L07.json` (equal/compared, errors and declaration counts of every unit).

| Unit | File | Equal/compared before | After | Change | Errors before | After | Rule decls before | After |
|---|---|---|---|---|---|---|---|---|
| U30 | PH-P2-OPPSTART | 1503/5148 | 2611/4924 | +1108 | 54 | 45 | 33 | 143 |
| U41 | RP-P2-SEGADM | 668/1097 | 811/1102 | +143 | 4 | 0 | 1 | 4 |
| other 43 | | unchanged | unchanged | +0 | | unchanged | | unchanged |
| **All** | | **37746/56444** | **38997/56225** | **+1251** | 537 | 524 | 287 | 400 |

What the BASE rule decided (bases over all rounds):

| Unit | Base | Names | List symbol with that value |
|---|---|---|---|
| U30 | 170400 | 106 (0CINX, 1CLTI, 2CLTI, 5PIDP, ...) | SBFIE (the SBFIELD block, see `nd-source-disp-base-2026-12-26/README.md`) |
| U30 | 170377 | 3: 0CINX, CBUF, EDFPH | not checked which |
| U30 | 170407 | 2: CBUF, GPART | not checked which |
| U41 | 144200 | 2: BPIUS, TTIFI | BFIEL |

The bases 170377 and 170407 are given by 2-3 names whose other uses sit on 170400; GUESS, NOT VALIDATED: they come
from the shifted code there, not from a real second base. Each name takes the base most of its uses give, so these two
decide no name unless that name has more uses on them. U14's B14 base (005055) is not among the bases found; why: not
looked into.

## Base from the image's own load (2026-12-26, late evening)

Question: the BASE rule above took a base when 2 names gave it and *some* L07 list symbol had its value. With thousands
of symbols that second check is weak: it let 170377 and 170407 through in U30 and did not find U14's B14 (005055).
ND's source loads a base into the register before it uses it (`"SBFIELD"=:B`, `X := "B14"`). Does the image show that
load, and can it be the evidence?

### What the image does (measured)

On the L07 resident image over U30's addresses (041000-056400) every P-relative direct word whose cell holds 170400:

| Form | Where | Count |
|---|---|---|
| `LDA (170400` and the next word `COPY SA DB` (146153) | 042671, 044503, 044507, 044570, 044574, 044771, 056251 | 7 |
| `LDX (170400` | 044553, 044745 | 2 |
| `JMP` through a cell holding 170400 | 052775, 053007 | 2 (not a load) |

U14: `LDX (5055` at 054527, 4 words before `STA ,X 200` (PERR) at 054533. No `LDX I` through a cell and no
`COPY SA DX` was seen, so neither is taken. Of U30's 406 uses on 170400 (one round), 189 have the load before them with
no EXIT (146142) between, 156 only with EXITs between, 61 none found (B set elsewhere; not looked into).

### The rule now (tools/npl/kernel-match.py)

- `literal_load(getw, addr)`: (operation, value) of a P-relative direct word and the word in its cell.
- `base_loaded(getw, addr, base, word)`: going back from the use to the start of its routine (an EXIT word, or the end
  of the image), the image loads BASE into the use's register: `,B` = `LDA (base` with `COPY SA DB` as the next word,
  `,X` = `LDX (base`.
- `base_decls`: a base counts when **(1)** at least one of its uses has `base_loaded`, and **(2)** a list symbol that
  is none of its names has its value. Both checks of every candidate base (2 or more names, or loaded) are returned
  and written into `result-L07.json` (`base_checks` per round). The 2-name minimum no longer decides: a loaded base
  of one name counts (U14's PERR).
- The uses carry their address and image reader (`listing_base_uses`, `refused_base_uses`).
- Unit tests: 9 new checks and 5 changed ones in `tools/npl/test_kernel_match.py`, seen failing first
  (`AttributeError: module 'kernel_match' has no attribute 'base_loaded'`), then 135 of 135 passing; ctest
  `npl_kernel_match_unit` passed.

### All 45 units, before and after

Both runs with the same Release build of the working tree (fresh build folder), the "before" run with kernel-match of
commit 2b564dc1f; it gives the totals of the section above exactly. Only the units that changed are listed.

| Unit | File | Equal/compared before | After | Change | Errors before | After | Rule decls before | After |
|---|---|---|---|---|---|---|---|---|
| U14 | MP-P2-1 | 1343/1675 | 1349/1676 | +6 | 11 | 4 | 15 | 18 |
| U21 | MP-P2-PERF-CODE | 2708/3738 | 2841/3744 | +133 | 4 | 0 | 3 | 4 |
| U30 | PH-P2-OPPSTART | 2611/4924 | 2612/4924 | +1 | 45 | 45 | 143 | 143 |
| U38 | RP-P2-MSYSU | 132/209 | 142/210 | +10 | 20 | 17 | 1 | 2 |
| other 41 | | unchanged | unchanged | +0 | | unchanged | | unchanged |
| **All** | | **38997/56225** | **39147/56233** | **+150** | 524 | 510 | | |

### What happened to the three bases

| Base | Before | Load in the image | List symbols with that value | Now |
|---|---|---|---|---|
| 170400 (U30) | base, 105 names | yes (table above) | SBFIE, XSBFI, CFPHY | base, 106 names |
| 170377 (U30) | base, 3 names | **none** | GPART | **not a base**. EDFPH moved to 170400 (`DISP 177663`) |
| 170407 (U30) | base, 2 names | **none** | AETAD, CBLST | **not a base**. GPART has no declaration now |
| 005055 (U14) | not found (1 name per round, below the 2-name minimum) | `LDX (5055` | B14 | **base**: PERR, IBITN, PEAER get `DISP 177600/177602/177604` |
| 144200 (U21, U38) | not found (1 name) | yes | BFIEL, GPEXI, YBFIE | base: TTIFI `DISP 177632`, PASST `DISP 177637` |

170377 and 170407 each had a list symbol of that value: the old symbol check alone passed them. Only the load check
stops them. U14's other names (ACTLV, PESER) gave no use on 005055 in our listing; why not: not looked into.

## Three kernel-match defects from segment 060 (2026-12-26)

Found while building segment 060 from one text (`nd-source-segment-060-2026-12-26/README.md`). Each fix has a unit
test in `tools/npl/test_kernel_match.py` that was seen failing first; now 143 of 143 pass, ctest `npl_kernel_match_unit`
passed (fresh Release build of the working tree).

| Defect | Fix | Effect on the all-units run |
|---|---|---|
| `_add_line` (and `apply_decls`) could put an NPL declaration after a `*NAME=v` part of a line, where NPL reads it as MAC text | `_insert_part`: an NPL part goes in before the line's first `*` part; the MAC text after the `*` keeps its parts | **none**: 0 prelude lines in the old and new results (and 0 in `prelude-L07.json`) have a SYMBOL/DISP/INTEGER/DOUBLE/REAL/SUBR/BYTES part after a `*` part |
| `parse_listing` read fixed columns; mac writes the source column `%-16s ` (`src/mac/src/mac_stmt.c`), so a longer `file:line` moves the row right and the row was dropped | the columns are moved by the extra characters of each row's `file:line` | **none**: `unit-g.symb:NNNN` is at most 16 characters; no listing of the run has a 5-digit MAC line |
| An array placed on an outside name whose value does not fit a DISP (`INTEGER ARRAY 9CLOC=9CLO0`) got `DISP 4127`, refused (`ILL. DISP`) | `array_cell_kind`: through the MAC equate `9CLOC=9CLO0` (`mac_equates`), a `,X I` P-relative use whose image cell holds the list value, value outside -128..127 -> global `INTEGER NAME`. Only through an equate: a name's own `INTEGER ARRAY` cell holds its value too (a first try without that limit made U21's XRARR etc. scalars and lost 1,391 words) | U44: 9CLO0, 9CLO1 now `INTEGER`, as the segment-060 hand probe |

Also changed in `all_units.py`: a new declaration was skipped when any `;` part of the prelude equalled it, so
`INTEGER 9CLO0` counted as present inside `DISP 4127; INTEGER 9CLO0; PSID`. It now compares the name's whole present
declaration (`kernel-match.current_decl`).

| | Equal/compared | npl errors |
|---|---|---|
| Before | 39147/56233 | 510 |
| After | **39149/56231** | **508** |
| Only change: U44 XC-P2-2 | 431/607 -> 433/605 | 2 -> 0 |

The 2 fewer compared words are the two `9CLO0=*;0` / `9CLO1=*;0` words our npl no longer writes. Other 44 units:
equal, compared, errors and rounds unchanged. `nd-source-all-units-2026-12-26/result-L07.json` is the new run.

## Four image rules and a placement check from the shift causes (2026-12-26, night)

From `nd-source-shifts-2026-12-26/README.md` ("Causes, grouped"). Each rule reads only our word, the image word and
the list value (no name or address keys), in `tools/npl/kernel-match.py`, called from `image_kinds`:

| Rule | Our word | Image word | Declaration | Function |
|---|---|---|---|---|
| 1 wrong width | `LDA/STA ,X NAME` (or `,B`) | `LDD/STD` (DOUBLE) or `LDF/STF` (REAL), same mode, displacement = value | `DISP v; DOUBLE NAME; PSID` (REAL) | `width_kind` |
| 2 B-relative array | `,X I (NAME` P-relative | same operation `,X ,B`, displacement = value | `DISP v; INTEGER ARRAY NAME; PSID` (form of real NPL probe SH03; wide arrays not run, so none) | `disp_array_kind` |
| 3 SYMBOL added through a cell | `AAA v` | `ADD` P-relative direct, its cell holds v | `DISP v; INTEGER NAME; PSID` (SH07, SH08) | `arg_kind` |
| 4 SYMBOL used B-relative | `SAA/SAT/SAX v` | `LDA/LDT/LDX v,B` | `DISP v; INTEGER NAME; PSID` | `arg_kind` |

Rows for rules 3 and 4 are argument instructions whose NPL line has exactly one outside name of value v (`arg_rows`,
with `line_names_of_value`, now shared with `name_rows`). A first try also took an image word equal to ours
(`SAA 1` in both) as "it is a SYMBOL": that came from constants (`1=:MTOR` on a line naming RTRES, value 1) and made
U16's DISP RTRES and U21's COPTB a SYMBOL, the rounds then flipped between the two until round 6. Removed: an equal
word says nothing.

Placement (`all_units.py` with `kernel-match.place_lone_groups`): a group placed by one label alone takes the
distance of the group before it when the words give strictly more equal words there; two or more labels agreeing keep
their distance. The unit is assembled once per distance (no extra mac runs). U11's local CHSEN (U12's value) and the
ERR groups of U21 and U42 are now compared at their neighbour's distance.

Tests: 6 new checks in `tools/npl/test_kernel_match.py`, seen failing first (4 `FAIL image kinds ...`, then
`AttributeError: ... no attribute 'place_lone_groups'`), now 149 of 149 pass; ctest `npl_kernel_match_unit` passed.

### All 45 units, before and after

Both with one fresh Release build of the working tree; the "before" run (kernel-match and all_units before these
changes) gives 39,149/56,231 and 508 errors, every unit equal to the run of the section above. Only changed units listed.

| Unit | File | Equal/compared before | After | Change | Errors before | After | Rule decls before | After |
|---|---|---|---|---|---|---|---|---|
| U04 | CC-P2-N500 | 872/988 | 912/989 | +40 | 0 | 0 | 9 | 12 |
| U06 | IP-P2-1 | 661/2354 | 813/2327 | +152 | 6 | 6 | 19 | 33 |
| U07 | IP-P2-DISK-LOGG | 400/422 | 408/422 | +8 | 0 | 0 | 7 | 11 |
| U08 | IP-P2-DISK-START | 783/1079 | 834/1071 | +51 | 2 | 2 | 21 | 33 |
| U09 | IP-P2-SCSI-DISK | 2078/2849 | 2832/2844 | +754 | 1 | 0 | 16 | 27 |
| U10 | IP-P2-SCSI-DRIV | 1278/1444 | 1395/1443 | +117 | 0 | 0 | 24 | 30 |
| U11 | IP-P2-SCSI-MAGTP | 303/919 | 911/911 | +608 | 0 | 0 | 0 | 8 |
| U12 | IP-P2-SCSI-OPDI | 338/635 | 558/635 | +220 | 1 | 0 | 1 | 6 |
| U13 | IP-P2-SEGADM | 915/2194 | 916/2194 | +1 | 2 | 2 | 14 | 14 |
| U14 | MP-P2-1 | 1349/1676 | 1432/1676 | +83 | 4 | 4 | 18 | 31 |
| U16 | MP-P2-DIMIR | 1537/1798 | 1630/1797 | +93 | 0 | 0 | 6 | 10 |
| U17 | MP-P2-DISK-START | 541/589 | 544/589 | +3 | 0 | 0 | 3 | 6 |
| U18 | MP-P2-HASP-ETC | 1208/1209 | 1209/1209 | +1 | 0 | 0 | 0 | 1 |
| U19 | MP-P2-HDLC-DRIV | 742/903 | 752/903 | +10 | 3 | 3 | 13 | 16 |
| U20 | MP-P2-N500 | 2640/5133 | 2884/5134 | +244 | 6 | 6 | 7 | 10 |
| U21 | MP-P2-PERF-CODE | 2841/3744 | 3742/3746 | +901 | 0 | 0 | 4 | 9 |
| U23 | MP-P2-PERF-SAMP | 2101/2424 | 2125/2426 | +24 | 2 | 1 | 3 | 4 |
| U25 | MP-P2-TAD | 1524/1668 | 1575/1668 | +51 | 0 | 0 | 4 | 6 |
| U26 | MP-P2-TERM-DRIV | 1211/2128 | 1285/2128 | +74 | 2 | 2 | 5 | 12 |
| U27 | MP-P2-X21-DRIV | 1653/1758 | 1698/1758 | +45 | 0 | 0 | 26 | 28 |
| U30 | PH-P2-OPPSTART | 2612/4924 | 2685/4925 | +73 | 45 | 45 | 143 | 146 |
| U31 | PH-P2-RESTART | 741/1214 | 742/1214 | +1 | 15 | 15 | 4 | 5 |
| U37 | RP-P2-MONCALLS | 1872/2588 | 1945/2588 | +73 | 2 | 2 | 19 | 25 |
| U38 | RP-P2-MSYSU | 142/210 | 144/210 | +2 | 17 | 17 | 2 | 2 |
| U39 | RP-P2-N500 | 1176/1985 | 1299/1986 | +123 | 0 | 0 | 5 | 11 |
| U40 | RP-P2-PIOC | 814/904 | 841/903 | +27 | 0 | 0 | 12 | 15 |
| U42 | RP-P2-TAD | 2337/2636 | 2638/2638 | +301 | 0 | 0 | 2 | 6 |
| other 18 | | unchanged | unchanged | +0 | | unchanged | | unchanged |
| **All** | | **39149/56231** | **43229/56190** | **+4080** | 508 | 505 | | |

No unit has fewer equal words. New declarations by the prelude form they replace: 18 names from DISP INTEGER to
DISP DOUBLE (rule 1), 31 from a global INTEGER ARRAY to a DISP array (rule 2), 74 from SYMBOL to DISP INTEGER (rules
3 and 4 together; the words of each are not counted apart, nor how many of the earlier "198 words" class they are),
8 other (rules that were there before, reached now that the words are in step). `nd-source-all-units-2026-12-26/result-L07.json`
(untracked) is the new run.

## Rules for the names after npl errors, and the LPTBS rule (2026-12-27)

From `nd-source-remaining-2026-12-27/README.md` (commit 9096183f3): class 1 (words after an npl error) and class 6
(LPTBS). Each rule reads only our word or the source form, the image word and the list value (no name or address
keys). In `tools/npl/kernel-match.py`:

| Rule | Evidence | Declaration | Function |
|---|---|---|---|
| A pointer loaded ,B direct | a name the image uses through `I ,B` (or `X."P"`) and also loads/stores `v,B` direct: real NPL writes a DISP INTEGER POINTER's own word `,B` direct (`"LRSA"=:D` is `LDA ,B LRSA`, probe QK04). L07 U06 TRNSF (-12): `JPL I -12,B`, `LDA -12,X`, `LDA -12,B` | `DISP v; INTEGER POINTER NAME; PSID` in place of the conflict with `DISP v; INTEGER NAME; PSID` | `merge_decls` (used by `image_kinds`, `base_decls` and `all_units.py`) |
| B statement shift | the image words of a refused statement are read where our 4 words before it stand in the image (-8..8 words; P-relative words may differ in the displacement only). L07 U30 line 1103 `X.SWHDEV=:HDEV`: our code before it 1 word later than the image's, `LDA 4,X` one word before our end | (the rules there were) | `statement_shift`, called in `all_units.py` |
| C quoted base pointer | a quoted name stored to or after a period (`=:"P"`, `X."P"`) on a base field is a pointer (QK01, QK04) | `DISP d; INTEGER POINTER NAME; PSID` | `refused_base_uses` (QUOTED_FORMS), `base_decls` |
| D SYMBOL in an argument word (class 6) | our `ADD/LDA/LDT/LDX` P-relative (direct or `I`) on a global against the image's `AAA/SAA/SAT/SAX v`, v = the list value (bare SYMBOL as value: probes K28, SH08). L07 U30 043620 `ADD I (LPTBS` / `AAA 20` | `SYMBOL NAME=v` | `symbol_kind` in `image_kinds` |
| E quoted sum | a refused `R+"U-K"` with K a list name and U in no list: the image's AAB/AAA/AAT/AAX argument at the statement gives U (real NPL: `T+"BRRSR-BRRDR"` of two SYMBOLs is `AAT 1`, NQ06; an INTEGER in it is ILL. OPERATION, NQ01). L07 U19 `T+"RDCR-WDCR"`, WDCR 17, image `AAT -1` at all 3 places | `SYMBOL RDCR=16` | `quoted_sum_decls`, called in `all_units.py` |

`split_decls` (new) is the one "one text or a conflict" step of `refused_decls` and `quoted_sum_decls`. The base-rule
test "direct and through I on its base is a conflict" is now "... is a DISP INTEGER POINTER" (rule A, QK04); a new
test keeps an INTEGER against a DOUBLE on one base a conflict.

Tests: 10 new checks and 1 changed in `tools/npl/test_kernel_match.py`, each seen failing first (`FAIL image kinds: our ADD/LDA ...`,
`AttributeError: ... 'merge_decls'`, `FAIL refused base uses: a quoted name ...`, `FAIL base decls: a quoted pointer
use ...`, `AttributeError: ... 'quoted_sum_decls'`); now 160 of 160 pass; ctest `npl_kernel_match_unit` passed.

### The 1,172 words "NPL text left in the MAC text"

Not an npl error. U06 line 903 is `SUBR ND852` then `@MAC`; the MAC block ends with `)9SLPL` (line 1742), and NPL text
follows. The NDInsight text is a listing, and a listing never prints the `@` line that ends an `@MAC` block
(`kernel-match.mac_block_ends` / `add_mac_ends` put it back for kernel-match's own runs; `all_units.py`'s
`place.unit_lines` does not). Our npl copies raw lines up to a line that holds only `@`, so with no `@` it copies the
rest of the unit as MAC text until the end of the file (the `ILL. ELEM -EOF-` / `END OF FILE` records of U06, U28,
U29, U30, U37 ...). U28 and U29 have the same `@MAC .. )9SLPL` blocks with no `@`. Whether the real NPL-1896D does the
same with this input was not run (GUESS, NOT VALIDATED that it does; the input itself is the defect).

Tried and taken out again (not in the "after" run): an `@` after every `)9SLPL` of an open block (run "a2"). Words
44,221/56,211 became 47,157/62,463 (U06 1,135/3,576, U37 4,106/6,312, U28 204/270, U29 709/855), npl errors 505 -> 888
(the NPL text now compiled: U37 170, U24 132, U06 74), and **our npl was killed on U15** (MP-P2-2, `@` after line 54
`)9SLPL`, followed by `*"`): run by hand it grew until the system killed it (`Killed`), and U15 went from 44/44 to 0/0.
That is a defect of our npl, not fixed here (src/npl is not this measurement's); the `@` rule needs it fixed first.

### All 45 units, before and after

Both with one fresh Release build of the working tree (`/tmp` build folder, deleted after). Before = the tree as it
was, 44,221/56,211 and 505 npl errors, the same as the README of 9096183f3. Only changed units listed.

| Unit | File | Equal/compared before | After | Change | Errors before | After |
|---|---|---|---|---|---|---|
| U06 | IP-P2-1 | 813/2327 | 988/2321 | +175 | 6 | 2 |
| U14 | MP-P2-1 | 1432/1676 | 1435/1675 | +3 | 4 | 2 |
| U19 | MP-P2-HDLC-DRIV | 752/903 | 906/906 | +154 | 3 | 0 |
| U30 | PH-P2-OPPSTART | 2685/4925 | 3227/4920 | +542 | 45 | 23 |
| other 41 | | unchanged | unchanged | +0 | | unchanged |
| **All** | | **44221/56211** | **45095/56202** | **+874** | **505** | **474** |

No unit has fewer equal words. Error groups (`nd-source-errors-2026-12-26/errs.py` + `groups.py`, their own word
count, not the README's `account.py` count), before -> after: quoted field or store 29 records / 1,164 words -> 8 /
138; field after a period 23 / 575 -> 19 / 388; quoted expression name in no list 3 / 95 -> 0; name in no list 2 / 8
-> 1 / 7; other 11 / 414 -> 9 / 405; store width 4 / 43 unchanged; source damage unchanged.

New or changed declarations: U06 TRNSF pointer, 5 more in U06 (3 DISP arrays, 2 DISP INTEGER), U14 CHCON pointer and
PESER, U19 RDCR, U30 32 (among them CLINK pointer, LPTBS / TUDMS / TBLX2 SYMBOL, SWHDE, LOGHD, NOHDL, CDF1C, DMVHD
fields). U30 CINDA came out `DISP 177743; INTEGER CINDA; PSID`, not a pointer, and its quoted stores
(`=:"CINDADDR"`) give no npl error now; that this matches the real NPL is GUESS, NOT VALIDATED (QK03 refuses a quoted
DISP INTEGER stored to; not read against this form).

Left (read, no rule made): U14 ACTLV / PESER-type values that do not fit a DISP (`ILL. DISP` in the prelude, the base
rule did not decide ACTLV); U30 HDLCS, SWDLO, CDTBL fields (the image word not in the 3 words read); U26 MNNAP, U30
MNIDF/MNODF (`X."P"` with a SYMBOL: no group holds the address in the last round); U31 DODMA (`A."DODMA"`); store
widths U08 TADRG, U13 SWPCO, U23 5TDAD, U30 DSREB; U35/U36 PASST on BFIELD. The result files are not kept.

## The "@" after an @MAC block in all_units.py (2026-12-27)

**Wired in, with the prelude made from the closed text: all 45 units run, 50,948 of 63,644 words equal, 465 npl
error records.** Nothing is better or worse in the other 37 units.

What changed:

- `tools/npl/kernel-match.py`: `close_mac_blocks(unit_lines, linemap, listing_lines)` (`mac_block_ends` then
  `add_mac_ends`, and the @MAC lines whose end is not printed) is now the one step; kernel-match's own `--listings`
  code calls it. `listing_mac_ends(listing_lines)` is the same for a unit that is the listing itself (line i is
  listing line i), as all_units.py compiles.
- `all_units.py` `run_unit`: the unit file is read, `km.listing_mac_ends` puts the `@` back, the copy
  `WORK/unit.closed.NPL` is cleaned and compiled in place of the unit file; `mac_ends_added` / `mac_open` in the result.
- The place, from the listing IP-P2-1.NPL (U06): line 1644 `050135  )9RCLC` (MAC-text form, two blanks), 1645
  `)9SLPL`, 1646 `050135   RBUS` (NPL form, three blanks). The `@` goes after 1645. The second block ends the same way
  at 2688 (`)9SLPL`), 2690 is NPL text.
- Test (seen failing first, `AttributeError: ... 'listing_mac_ends'`): those real lines give `@` after the `)9SLPL`
  line, and a block with no end printed is named. 161 of 161 checks pass.

The run: one Release build of the working tree (`/tmp/mac-*`, deleted after), every npl call under `ulimit -v 2000000`
and `timeout 60`. Before = the same tree with `listing_mac_ends` replaced by "no change" (a wrapper in the scratch
folder): **45,095 / 56,202 and 474 npl error records**, the same as the section above. After:

That first run took the prelude from the stored `prelude-L07.json` and left 8 units out (U06 U15 U24 U28 U29 U30 U37
U38: the stored prelude has another line count than the closed text's stand-in lines). The prelude is now made in
all_units.py from the text it compiles.

**The prelude from the closed text.** `all_units.py` makes every unit's prelude the way kernel-match made
`prelude-L07.json` (`--prelude uses --corpus --define-undefined`), with kernel-match's own functions, no copy:

- `closed_unit` (`km.listing_mac_ends`), then `standin_text`: clean-unit.py, strip.py, add-prelude.py (the steps of
  `place.unit_lines`; place.py is not changed here, so these three calls are in both files), kept as a kernel-match
  unit file `WORK/_units/Unn.npl`;
- `made_preludes`: the corpus is `km.unit_uses` of the 45 units and of the version J units (`--corpus-units
  UDIR:SDIR:LDIR`, each made ready by `km.listing_unit_source`, as kernel-match does), joined by `km.corpus_of`; each
  unit is then compiled by `km.compile_unit` and kept as `km.prelude_entry`;
- `--open` leaves the blocks open, `--prelude FILE` still takes a stored prelude, `--prelude-out` writes the made one.

New in `tools/npl/kernel-match.py`, and used by its own `main` in place of the code that was there: `corpus_of`,
`prelude_entry`, `listing_unit_source`. Tests (`tools/npl/test_kernel_match.py`, seen failing first with
`AttributeError: ... no attribute 'corpus_of'`): 163 of 163 checks pass.

**Check of the step.** With `--open` and the J units (`~/npl-work/junits`, NPL-SOURCE-2 NPL-CLEAN and NPL) the made
prelude is the same as `prelude-L07.json` for all 45 units, lines and kinds. Without the J units in the corpus it
differed in every unit (FRETU, MCLRG and the order of the POINTER parts), so the J units are needed.

**The run.** One Release build of the working tree (`/tmp/pre-*`, deleted after), every npl call under
`ulimit -v 2000000` and `timeout 60`. Open = `--open` with the made prelude: **45,095 / 56,202, 474 npl error
records**, the same as before. Closed:

| Unit | File | Open: equal/compared, errors | Closed: equal/compared, errors | Prelude lines open / closed |
|---|---|---|---|---|
| U06 | IP-P2-1 | 988/2321, 2 | 2249/3694, 0 | 98 / 135 |
| U15 | MP-P2-2 | 44/44, 2 | 58/68, 6 | 0 / 118 |
| U24 | MP-P2-PIOC-DRIV | 0/0, 2 | 43/786, 0 | 0 / 49 |
| U28 | PH-P2-CONFG-TAB | 60/144, 2 | 214/280, 0 | 0 / 45 |
| U29 | PH-P2-MEMTOF | 487/493, 2 | 852/853, 0 | 11 / 5 |
| U30 | PH-P2-OPPSTART | 3227/4920, 23 | 3442/5267, 21 | 830 / 872 |
| U37 | RP-P2-MONCALLS | 2526/2589, 2 | 6156/6725, 1 | 196 / 413 |
| U38 | RP-P2-MSYSU | 144/210, 17 | 315/490, 15 | 98 / 113 |
| other 37 | | unchanged | unchanged | unchanged |
| **All 45** | | **45095/56202, 474** | **50948/63644, 465** | |

More words are compared because the NPL text after each block is now compiled instead of being read as MAC text.

**Errors that rose: only U15, 2 -> 6** (`errs.py` + `groups.py` on both runs). The two old ones (ILL. STATEMENT and
END OF FILE at line 592, the open block) are gone. New: one END OF FILE at line 711 (group unit-end) and five
`ERROR, ILL. DISP` on prelude lines 63, 88, 89, 109, 111 (group other, 9 words counted after them):
`DISP 4656; INTEGER ACTLV; PSID`, `DISP 4657 IBITN`, `DISP 4655 PERR`, `DISP 4660 PESER`, `DISP 4661 PEAER`.
A rule can decide these: the prelude gives the kind disp with the list value, and the value does not fit a DISP
(`km.disp_fits`, measured on the real NPL-1896D: only -128..127 is taken). The prelude step (`uses_prelude`) does not
apply that check yet; not changed here. The END OF FILE at 711 is NOT looked at.

## One copy of the stand-in and list steps; U15's ILL. DISP and END OF FILE (2026-12-27)

**Shared steps.** `all_units.py` had its own `standin_text` and `symbol_lists`, copies of lines of
`../nd-source-pilot2-2026-12-26/place.py`. `place.py` now has `standin_text(unit, work)` (clean-unit.py, strip.py,
add-prelude.py; `unit_lines` calls it), `symbol_lists(km, symdir)` (base and other values, one base list) and
`merged_values(base, extra)` (`version_values` is the two together). `all_units.py` calls them and has no copy left.
Check: all 45 units run before and after with one Release build (every npl call under `ulimit -v 2000000` and
`timeout 60`): the result JSON is the same byte for byte, **50,948 / 63,644 equal words, 465 npl records** (461
errors, 4 notes), as the section before.

**U15, the five ILL. DISP.** ACTLV, IBITN, PERR, PESER, PEAER have the SYMBOL-1-LIST values 4656, 4657, 4655, 4660,
4661. U15 reads and stores them; the corpus gives them the kind disp (U14 uses X.ACTLV, X.PESERR), so the prelude
writes `DISP 4656; INTEGER ACTLV; PSID`, which the real compiler refuses. What the image does with them, read in the
L07 carve of U15's segment 017-S3SMPIT: the code of this part of MP-P2-2 has `LDA`/`STA` with `,B` and displacements
-128..-124 (044600-044604, 004600-004604, e.g. 072647 `STA -125,B`, 072653 `STA -124,B`), and in U14 the image rules
already give `DISP 177600 PERR`, `177602 IBITN`, `177603 PESER`, `177604 PEAER`. So they are DISP variables, but the
list value is not their displacement (the list value is the absolute address; the displacement is that minus a B
the list does not hold).

A rule was tried and measured: `uses_prelude` writes no DISP whose list value does not fit (`km.disp_fits`) and
keeps the plain stand-in `INTEGER NAME` (the same in the missing-name and quoted-pointer paths), test seen failing
first. All 45 units: **50,874 / 63,603, 456 records**: 9 fewer records, 74 fewer equal words.

| Unit | Before: equal/compared, records | With the rule |
|---|---|---|
| U14 | 1435/1675, 2 | 1435/1674, 1 |
| U15 | 58/68, 6 | 33/35, 1 |
| U33 | 39/45, 3 | 39/44, 2 |
| U35 | 24/111, 3 | 23/110, 2 |
| U36 | 17/216, 5 | 17/213, 2 |
| U44 | 433/605, 0 | 385/603, 2 |

U44 lost 4 image declarations (9CLO0, 9CLO1, RTSTA, RTEND): 9CLO0 was `DISP 4127`, refused, and the image rules
that made it `INTEGER 9CLO0` (`array_cell_kind`, `refused_decls`) start from the refused statement; with no refusal
they do not fire, and the missing names moved to other prelude lines. The rule was taken out again (tools/npl is as
committed): it makes units worse, and in U15 it cannot reach the image anyway (next paragraph). Open: the
displacement must come from the image words (the U14 way) also when the prelude does not write the refused DISP.

**U15, END OF FILE at line 711.** Cause, read in WORK/U15/unit.npl and our MAC text: line 191 is `@LIB OLD` (after
`MPRINT: ... X=:XREG`). OLD is never met before it, so under NPL-1896D's measured rules
(`npl-lib-blocks-2026-12-20.md`, E08: `@LIB XX` with XX never met is false) the text is skipped up to an `@ELIB`, and
the file has no `@ELIB` at all; the compile ends in END OF FILE after line 710 (the `@EOF` line). Our MAC text ends
with `STX XREG`, the last statement before line 191. In ND's listing the addresses go on through the `@LIB OLD`
regions (070624, 070625 ...), so the compile that made L07 took that text (the same as J17's `@LIB` regions,
`npl-j17-listing-build-2026-12-21.md`). This is also why the five names' uses (lines 432-633) write no words here:
they are all after line 191.

## The @LIB names ND's build took (2026-12-27)

**Every @LIB / @ELIB in the 45 units** (20 lines, all read in the listing files). No name below is met anywhere in its
unit's code outside the @LIB lines (only in comments), so under the measured rule (never met = false) our npl
skips all of them.

| Unit | Name | @LIB lines | @ELIB | Listing addresses after it | Decided |
|---|---|---|---|---|---|
| U02 5P-P2-MON60 | FALSE | 437 | none | 026314 on to 037475 (end of file) | true |
| U15 MP-P2-2 | OLD | 73, 81, 89, 106 | none | 070624 -> 070636 -> 070665 -> 070714 -> 072706 | true |
| U33 RP-P2-1 | OLD | 53 | none | 072063 on to 073131 | true |
| U33 RP-P2-1 | JZK | 302 | none | 073131 on to 076223 | true |
| U36 RP-P2-MON-ADP | OLD | 184 | (199 closes the inner CXCPU) | 123770 -> 124010 | true |
| U36 RP-P2-MON-ADP | CXCPU | 16, 101, 177, 197 plain; 22, 106, 180, 200 `-,` | 21, 105, 179, 199 | words after plain (123541: 3, 123756: 5, 124010: 4) and after `-,` (123544 `GO RETXIT`, 123763 ...) | not defined: both |

CXCPU is the J17 case again (`npl-lib-blocks-2026-12-20.md` section 5): the listing has words in both senses, which
no single compile gives. It stays undefined (as before).

**The form, measured on the real NPL-1896D** (nd100x lane, probes kept outside the repo): `@STLIB NAME` before the
first SUBR, after INTEGER lines, writes no word and holds through RBUS and nested @LIB with no @ELIB:
SL01 `INTEGER QQ|@STLIB ZZ|SUBR S|@LIB ZZ|A:=1|@ELIB|T:=4|RBUS` -> `QQ=*;0 SAA 1 SAT 4`; SL02 the @LIB in a second
SUBR after an RBUS -> `SAA 3 SAA 1 SAT 4`; SL03 `@STLIB OLD`, two nested `@LIB OLD` and one in a later SUBR, no @ELIB
-> `SAA 3 SAA 1 SAA 2 SAT 4`, 0 errors; SL04 the same without @STLIB -> END OF FILE. Our npl wrote the same MAC text on
all four.

**The rule** (`tools/npl/kernel-match.py` `listing_lib_names`, used by `all_units.py`): from an `@LIB N` line to the
next @LIB/@ELIB line (or end of file) is a region; its listing address going on means words were written. Words after
a plain `@LIB N` and none after `@LIB N-,` prove N true; words after both prove nothing; a name met in the unit's
code is left to the compiler. Each proved name gets an `@STLIB N` line after the prelude; the result JSON holds every
@LIB name and why (`lib_names`). Test: one case in `tools/npl/test_kernel_match.py`, seen failing first
(`AttributeError: ... no attribute 'listing_lib_names'`); 164 of 164 checks pass.

**The run** (one Release build of the working tree, every npl call under `ulimit -v 2000000` and `timeout 60`;
"before" = the same code with the rule switched off, the four units):

| Unit | Before: equal/compared, records | After |
|---|---|---|
| U02 | 168/169, 1 | 3971/4447, 2 |
| U15 | 58/68, 6 | 917/1096, 0 |
| U33 | 39/45, 3 | 1413/1869, 8 |
| U36 | 17/216, 5 | 17/436, 5 |
| other 41 | unchanged | unchanged (50,666/63,146, 450 records both) |
| **All 45** | **50,948/63,644, 465** | **56,984/70,994, 465** |

**U15's five names now get their DISP from the image.** With the text after line 191 compiled, the base-field rule
(`base_decls`, the U14 way) gives `DISP 177600 PERR`, `177601 ACTLV`, `177602 IBITN`, `177603 PESER`, `177604 PEAER`
(and `177607 14MON`); U15 has 0 npl records. No DISP line was dropped, so U44 is unchanged (433/605).
Not looked at: U02's and U33's new records (1 -> 2, 3 -> 8), and why U36 stays at 17 equal words.

## The whole refused statement, and the MAC library marks the listing proves (2026-12-27)

Follows `nd-source-lib-units-2026-12-27/README.md` ("What follows", points 1 and 2). Two rules, each with a test
seen failing first (`tools/npl/test_kernel_match.py`, 167 of 167 checks pass).

**1. The image words of the whole refused statement.** `errs.words_at_error` read a fixed 3 image words where a
refused statement starts, so U02's DBUST (the STD is the 5th word) and U36's PASST (the use word 7 words in) were
never seen. Now the length is the words ND's build wrote for that line, read from ND's listing:
`kernel-match.listing_line_words` finds every line of the cleaned unit (`WORK/unit.clean.npl`) in the listing it was
cleaned from (code the same at the start; an empty line is a listing line with no code before a `%`) and gives the
address of the next listing line minus its own; none when the listing jumps back (U33). `all_units.run_unit` stores
it as `line_words` (with `front`, the prelude and `@STLIB` lines in front of the cleaned text), `errs.line_words`
picks the line, and `words_at_error` now also applies `statement_shift` itself (all_units had that step on its own).
Tried first and dropped: searching the image for our words of the next lines. It found no length for 414 of 465
records: our npl writes words of its own for a refused line (U13 line 1158 `NSEGA=:TSEGA`, ours 1 word `STA 45,B`,
the image 2 words `LDA`/`STA 135,B`), so our words after it do not stand in the image. Test: `listing line words`
(`AttributeError ... no attribute 'listing_line_words'` before).

**2. MAC library marks the listing proves.** `kernel-match.listing_mark_names`, the same address reading as
`listing_lib_names` (the shared steps `listing_rows`, `region_end`): from a `*"EXPR` line to the next `*"` line is a
region; when the address goes on, EXPR was true. An EXPR of AND terms only then gives each term: NAME was a mark,
`-NAME` was not. A region with no words, an EXPR with `+`, a name given both ways, and a line with a `;`
(`*"8N500; 60  ;"`, a condition closed on its own line, PH-P2-START-BASE) prove nothing. `kernel-match.unit_marks`
puts the marks file right for that unit; `all_units.unit_marks_of` uses it for the prelude, the assembly and
`errs.py` (result field `marks_changed`). Tests: `listing_mark_names`, `unit_marks` (`AttributeError` before; the
`;` case seen failing with the `;` check taken out).

Marks changed (on = made a mark, off = taken out): U02 off 8MTRA; U03 off 8RFAC; U05 on 8CP55; U08 on RVERR, off
8DIMI; U14 on 8FDI1; U17 off 8DIMI; U25 off 8BACS; U28 on 8SMO3; U30 on 8FLMN, off 8DIMI; U31 on 8FLMN; U35 off
8COSP 8BACS 8ADP; U37 off 8BACS; U41 on 8FLMN 8SREE. Why the marks file differs from these builds: not looked at.

**The runs** (one Release build of the working tree in `/tmp`, deleted after; every npl call under
`ulimit -v 2000000` and `timeout 60`; J units in the corpus as before; "fix 1 alone" / "fix 2 alone" are scratch
wrappers around `all_units.main` that turn the other rule off, deleted after). Equal/compared, records:

| Unit | Before | Fix 1 alone | Fix 2 alone | Both |
|---|---|---|---|---|
| U02 | 3971/4447, 2 | same | 4375/4920, 1 | **4505/4921, 0** |
| U03 | 14/350, 0 | same | 14/573, 0 | 14/573, 0 |
| U05 | 198/212, 0 | same | 349/364, 0 | 349/364, 0 |
| U08 | 834/1071, 2 | same | 875/1169, 2 | 875/1169, 2 |
| U14 | 1435/1675, 2 | 1498/1675, 0 | 1554/1795, 2 | 1617/1795, 0 |
| U17 | 544/589, 0 | same | 714/751, 0 | 714/751, 0 |
| U23 | 2168/2427, 1 | 2220/2429, 0 | same | 2220/2429, 0 |
| U25 | 1595/1670, 0 | same | 1716/1716, 0 | 1716/1716, 0 |
| U28 | 214/280, 0 | same | 334/410, 0 | 334/410, 0 |
| U30 | 3442/5267, 21 | 3443/5278, 15 | 4891/7291, 13 | 4892/7303, 6 |
| U31 | 742/1214, 15 | same | 741/1361, 15 | 741/1361, 15 |
| U35 | 24/111, 3 | same | 29/136, 3 | 29/136, 3 |
| U36 | 17/436, 5 | 62/439, 3 | same | 62/439, 3 |
| U37 | 6156/6725, 1 | 6273/6729, 0 | 6235/6735, 1 | 6352/6739, 0 |
| U41 | 822/1103, 0 | same | 1120/1609, 0 | 1120/1609, 0 |
| other 30 | | same | same | same |
| **All 45** | **56,984/70,994, 465** | **57,262/71,014, 453** | **59,940/75,110, 456** | **60,348/75,132, 442** |

No unit has more records. One unit has one equal word fewer: U31, 742 -> 741, all in label group SETPT, 1/318 before
and 0/465 after, placed at 033272 in place of 035231 now that the 8FLMN text is assembled. One equal word of 318 is
not a placement, so the word lost was a chance match (the group's real place: not looked at).

U36 is at 3 records, as the README probe: PASST is decided (`DISP 177637; INTEGER PASST; PSID`); BPIUS and BC1SE
not (why not: not looked at).

## A macro call's printed expansion is not source (2026-12-27)

Follows `nd-source-drift-2026-12-27/README.md` row 1: U06 kept the 3 lines `LDT HDEV ,B` / `AAT RSTAT` / `IOXT`
that ND's listing prints under `UIOX RSTAT`, so our mac wrote UIOX's words twice.

**How ND's listing marks it** (read in all 45 units): under a call of a macro the unit defines with `)MCDEF NAME $P,..`
(body: the lines after it, printed with no address, up to a `]` line) the listing prints one empty line with no
address, then each body line with the call's arguments put in for the `$` parameters, each with an address (the
call's address on), then one empty line with an address where the `]` stood. Macros defined in the 45 units: UIOX
(IP-P2-1, 27 calls, body 6 lines), 11HDX (PH-P2-CONFG-TAB, 6 calls, body 2), 0XXCC (the same file, 2 calls in the
one-line mark form `"8C1X2; 0XXCC`), 11HDF (defined, not called). Call forms seen: `UIOX RSTAT`, a label before it
(`FINWA,  UIOX  RSTAT`, `PIOININT,UIOX DRDAT`), `11HDX 1360,1,150`, `"8C1X2; 0XXCC`. A build-file macro (CNVBYADR,
MP-P2-N500) has no printed expansion. Every empty line with no address in the 45 listings follows an `@MAC` line, a
macro definition line or one of these calls.

**The rule** (`tools/npl/kernel-match.py` `listing_macro_expansions`): a call is an addressed line after the
definition with the macro's name as a word of its code, followed by the empty line with no address; the lines are
taken only when every one reads as the body with the arguments put in (blanks not counted), else the call is named and
nothing is taken. `tools/npl/clean-unit.py` (the cleaning step all_units.py uses through place.py) makes each such
line empty, one line for one line; `tools/npl/npl-wash.py` `read_source_bytes` does the same. In the 45 units: 216
lines in U06, 30 in U28, no call named. Tests: `test_kernel_match.py` (real lines of U06 and U28; seen failing with
`AttributeError` before the helper existed, plus a clean-unit.py output case), `test_npl_wash.py` (seen with the helper
turned off: the body line comes out twice). 169 + 17 cases pass.

**Run** (one Release build of the working tree at 167eaf663 in a new `/tmp` folder, deleted after; every npl call
under `ulimit -v 2000000` and `timeout 60`; J units in the corpus as before). Equal/compared, records:

| Unit | Before | After |
|---|---|---|
| U06 | 2249/3694, 0 | 2481/3613, 0 |
| U28 | 334/410, 0 | 340/350, 0 |
| other 43 | | same |
| **All 45** | **60,348/75,132, 442** | **60,586/74,991, 442** |

U06 compares 81 words fewer (27 calls x 3 words that were written twice), U28 60 fewer (6 calls x 10 words). No unit
is worse.

## A quoted name loaded through a cell; the 8BACS marks of U30 (2026-12-27)

Follows `nd-source-drift-2026-12-27/README.md` rows 7 and 6.

**Row 7, rule added.** U06 line 182 `FELS: "LP5MF"-"MFUNC"+B=:B`: the prelude has `SYMBOL LP5MF=177766`, ours writes
`SAA 177766`, L07 `LDA` through a cell holding 177766. Probes on the real NPL-1896D (`tools/oracle/run-probes-npl.sh`,
nine texts, each `SUBR FELS` and the one statement, 0 errors each; our npl writes the same MAC text for all nine):

| Declarations | Real NPL writes `"LP5MF"-"MFUNC"+B=:B` as |
|---|---|
| `SYMBOL LP5MF=177766, MFUNC=6` | `SAA 177766`, `AAA 177772` |
| `SYMBOL LP5MF=177766`, `INTEGER MFUNC` | `SAA 177766`, `SUB (MFUNC` |
| `INTEGER LP5MF`, `SYMBOL MFUNC=6` | `LDA (LP5MF`, `AAA 177772` |
| `DISP 177766; INTEGER LP5MF; PSID`, `SYMBOL MFUNC=6` | `LDA (LP5MF`, `AAA 177772` |
| both DISP | `LDA (LP5MF`, `SUB (MFUNC` |
| `SYMBOL LP5MF=12, MFUNC=6` | `SAA 12`, `AAA 177772` |

(`"LP5MF"+B=:B` and `A:="LP5MF"` with the SYMBOL: `SAA 177766`; `A:=177766`: `SAA 177766`.) So a quoted SYMBOL is
written as its value, whatever the value; a quoted INTEGER or DISP name goes through a cell. The image's LDA through a
cell holding the value therefore says "not a SYMBOL". Rule: `kernel-match.arg_kind` now takes, for our `SAA v`, the
image's LDA P-relative direct through a cell holding v as `disp` (the form AAA already had); `ARG_OPS` names the
measured forms per operation. The cell form of SAT and SAX was not probed and is not taken. Test:
`test_kernel_match.py` (4b), seen failing before the change; 170 of 170 checks pass.

**Row 6, not fixed: stays open.** Why our build has 8BACS set: U30's listing names it both ways with words after each
(`*"-8BACS` at 047527, 047737, 052140, 057555; `*"8BACS` at 050216), so `listing_mark_names` gives "both: proves
nothing" and the marks file's `^8BACS` stays. The `-NAME` term is already read; that is not the gap. What L07 did:
the listing address and the L07 value of every PL label from PL019 to PL034 differ by the same 066 (PL020 047527 /
047615 ... PL033 052224 / 052312), and the L07 resident image has the `*"8BACS` code at 050304 (`LDA`, `SUB`, `SAT 7`,
`RDIV ST`, ...). So L07 assembled the `8BACS` region and the `-8BACS` regions in one unit. A real-MAC probe (FMAC-1408D,
`ORACLE_MAC=2`, 0 diagnostics) of `JMP 8P1`, `8P3=5`, then regions `-8P1 -8P2 -8P3 8P3 8P2 8P1 -P1`, `JMP P1`, `-P1 P1`
gave SAA 2, 3, 6, 7, 11: `-` is NOT for names starting with a digit too, and a name is not a mark before its first
reference (`-P1` true before `JMP P1`, false after). Our mac's `-m NAME` makes a mark from the start, which differs
from that, but it does not explain U30: no line of U30 names 8BACS other than the five mark lines, so nothing in the
unit text makes it a mark at 050216 and not one at 052140. What changes 8BACS between those regions in ND's build: not
known. No per-region switch was written (it would copy the result, not the mechanism).

**Run** (Release build of the working tree in a new `/tmp` folder, deleted after; every npl call under
`ulimit -v 2000000` and `timeout 60`; J units in the corpus as before). The "before" run of today's tree gives
61,063/75,826, 440 records, not the 60,586/74,991, 442 of the section above; the cause was not looked at (no npl, mac
or tools/npl change was committed in between). Equal/compared, records:

| Unit | Before | After | New declaration from the image |
|---|---|---|---|
| U02 | 4505/4921, 0 | 4529/4923, 0 | `DISP 61; INTEGER AMEMT` |
| U06 | 2481/3613, 0 | 2673/3614, 0 | `DISP 177766; INTEGER LP5MF`, and MWRIN 177742, MWSTA 177743, MLOAD 177744 |
| U14 | 1617/1795, 0 | 1628/1796, 0 | `DISP 177766; INTEGER LP5MF` |
| U16 | 1643/1800, 0 | 1657/1801, 0 | `DISP 7; INTEGER PRHIE` |
| U17 | 714/751, 0 | 748/752, 0 | `DISP 20; INTEGER DSVER` |
| U37 | 6352/6739, 0 | 6394/6740, 0 | `DISP 25; INTEGER A3PLI` |
| U39 | 1299/1986, 0 | 1325/1988, 0 | `DISP 61; INTEGER AMEMT` |
| other 38 | | same | |
| **All 45** | **61,063/75,826, 440** | **61,406/75,835, 440** | |

No unit is worse.

## The build-file macros rebuilt from the L07 words (2026-12-27)

ND's units call macros of ND's build file (`*LDASG FLAG`, `*NNC40,   CNVBYADR`, ...); that file is not in the
sources. Owner decision 2026-12-27: rebuild them from the L07 words as ND MAC text in one file, saying plainly that
it is rebuilt and not ND's original, listing every use each macro was read from; only macros proved the same at
every use (apart from the operand) go in. The file: `nd-source-build-macros-2026-12-27/L07-BUILD-MACROS.MAC`.

**Every use read.** `../nd-source-remaining-2026-12-27/macros.py`, two changes: a label's distance to L07 counts only
when at least two labels of the listing give it (IP-P2-SEGADM `ERR:` at 040755 has the L07 value of another unit's
ERR, 060724, distance 017747; every other label of the file has distance 0, so the uses after it were read at
0610xx); a use whose group image has no word there is read in the unit's main image (the image with most group
words). Before: 110 of the 184 uses were read; now all 184. Every use of every macro has the same words apart from
its ARG field and the place of its literal cell:

| Macro | Uses | ARG values seen | Words |
|---|---|---|---|
| CNVBYADR | 35 | none | 154605, `ADD I` a cell holding 052047, 156772 |
| CNVWADR | 13 | none | 154606, `SUB I` a cell holding 052047, 156773 |
| LDASG | 57 | 7 | 010007, `LDT I` a cell 004320, 144037, 143300 + 8 x ARG, 144037, 050002, 124002, 0 |
| STASG | 10 | 2 | as LDASG, 143304 + 8 x ARG |
| LDXSG | 16 | 3 (0, 1, 7) | 010006, `LDT I` a cell 004320, 146137, 143301 + 8 x ARG, 050002, 124002, 0 |
| LDACM | 16 | 3 | 010005, `LDT I` a cell 004322, 143300 + 8 x ARG, 050002, 124002, 0 |
| ILDAC | 8 | 3 | 140702 + 8 x ARG |
| ILDAS | 9 | 6 | 140700 + 8 x ARG |
| LDXCM, ILDXC, ILDXS, STACM, STZCM | 7, 5, 4, 3, 1 | 1 each | the same at every use; **left out**: with one ARG value, how an ARG enters is not proved |

No other ARG of the five left out is in any NDInsight SINTRAN file (parity off, all files searched). The literal
cells: 004320 is SEGTB and GLOBP in the L07 lists, 004322 CORMB; no NPL unit names them, so which name ND wrote is
not known: numbers. 052047 is in no symbol list (L07, K03, K05, M06, J); the one 052047 in the sources is an address
in IP-P2-1.

**The real MAC** (FMAC-1408D, ND-100 oracle lane, `tests/mac/macro`, 9 probes, BRF kept): it knows no LDATX, STATX,
LDXTX, LACB, LASB, LXCB, LXSB, STZTX (XM01, XM02: `LDATX 5` writes 000005) and `*` is no multiply (XM07), so a field
word is written as its number plus `$FLD` eight times. A parameter followed by the line end takes the line end with
it (XM06: no word; XM08: the next line joins), so every `$FLD` in the file has a blank after it (XM10). XM09 is the
file as it is plus every macro called with two ARG values: 0 diagnostics, every word as L07.

Our mac against the 9 goldens (`mac_brf_tests tests/mac/macro 9`): XM01 XM02 XM04 XM05 XM09 XM10 equal; **XM06, XM07,
XM08 differ** - our mac keeps the line end after a parameter (writes SAA 3 and SAA 5 for XM06, 4 words for XM08)
and reads `5*10` as one undefined name (XM07). Not fixed here (src/mac); no `add_test` line was added for the folder.
`tools/npl/test_build_macros.py MAC` (new): every macro of the file with every ARG value seen, our words against
L07's, the cell by its value: 27 cases, 0 failed. Failing first: with the file's `$FLD ` changed to `$FLD` at the
line end it fails only its check that XM09.mac holds the file, because of the XM06/XM08 difference above.

**Run.** Release build of the working tree in a new `/tmp` folder (deleted after), every npl and mac call under
`ulimit -v 2000000` and `timeout 60`, J units in the corpus as before; `all_units.py --build-macros
../nd-source-build-macros-2026-12-27/L07-BUILD-MACROS.MAC` (new option: the file goes to our mac in front of every
unit, `place.assemble` takes the mac as a list of program and files; the preludes are made as before, without it).
Before = the same tree without the option:

| Unit | Before | After | Change |
|---|---|---|---|
| U02 | 4529/4923, 0 | 4208/4931, 0 | -321 |
| U04 | 912/989, 0 | 985/999, 0 | +73 |
| U13 | 916/2194, 2 | 2062/2727, 2 | +1146 |
| U20 | 2915/5135, 6 | 4272/5193, 6 | +1357 |
| U23 | 2220/2429, 0 | 2419/2440, 0 | +199 |
| U39 | 1325/1988, 0 | 1751/2020, 0 | +426 |
| U41 | 1120/1609, 0 | 1728/1783, 0 | +608 |
| U44 | 433/605, 0 | 608/608, 0 | +175 |
| U45 | 112/127, 0 | 132/132, 0 | +20 |
| other 36 | | same | |
| **All 45** | **61,406/75,835, 440** | **65,089/76,669, 440** | **+3,683** |

**U02 is worse.** Its one use, `*NNC40, CNVBYADR` (5P-P2-MON60 line 1815, L07 034066), now writes L07's 3 words, and
the group it is in gains (PARAN 3,012 to 3,259 equal). The groups after it lose: FUNCS 498/510 to 12/513 (ours starts
at 034535, L07 034534: one word later), NNT41 980/995 to 6/139. So before, the 2 words the macro did not write hid a
place after it where our code is longer than L07's; that place: not
read.

## After the MAC macro fix; U02's one word is a round cap, not a code length (2026-12-27)

**Run.** Release build of the working tree at 02f282e73 (after 9d96af231, the MAC fix: a macro parameter at a line end
takes the line end with it, `*` is no multiply) in a new `/tmp` folder, deleted after; every npl and mac call under
`ulimit -v 2000000` and `timeout 60`; J units in the corpus; `--build-macros
../nd-source-build-macros-2026-12-27/L07-BUILD-MACROS.MAC`. All 45: **65,090/76,669, 440 records**; the section above
had 65,089/76,669, 440.

| Unit | Above (65,089 run) | Now | Change |
|---|---|---|---|
| U02 | 4208/4931, 0 | 4208/4931, 0 | 0 |
| U04 | 985/999 | 985/999 | 0 |
| U13 | 2062/2727 | 2062/2727 | 0 |
| U20 | 4272/5193 | 4272/5193 | 0 |
| U23 | 2419/2440 | 2419/2440 | 0 |
| U39 | 1751/2020 | 1751/2020 | 0 |
| U41 | 1728/1783 | 1728/1783 | 0 |
| U44 | 608/608 | 608/608 | 0 |
| U45 | 132/132 | 132/132 | 0 |
| U06, U14, U16, U17, U37 (values of the section before, unchanged in the 65,089 run) | 2673/3614, 1628/1796, 1657/1801, 748/752, 6394/6740 | the same | 0 |
| the other 31 | not written down per unit | | +1 in total |

So the MAC fix changes one word in all 45 units. Which unit gained it: not known - the 65,089 run's per-unit numbers
for those 31 units were not kept, and no unit-by-unit "before" exists to compare with. Every one of the 14 units with
a written number is unchanged; U02 (the one CNVBYADR use) is unchanged, as expected, because the rebuilt macro file
already ended every `$FLD` with a blank (the form the fix is about).

**U02: where ours is one word longer.** `drift.py`-style reading of our listing (`listing-g.txt`) against L07,
groups of the last round:

| Group | From | Equal |
|---|---|---|
| PARAN (holds NNC40) | 025777 | 3259/3294 |
| IOFEX | 034335 | 77/89 |
| TOSYM | 034466 | 10/39 |
| FUNCS | 034535 (L07 034534) | 12/513 |

The code of IOFEX and TOSYM is the same length in both; every difference there is a literal reference one word too far
(`MPY (2` ours 120140, L07 120137, and so on). The literal pool of the `*)FILL` before FUNCS (source line 1924,
ND's listing 034507) has 22 cells in ours and 21 in L07. Our pool, in order: S500S, RTREF (004007), **000027**, 2, ...;
L07's: S500S, 004007, **2**, .... The extra cell 000027 is read by our word 034342 `STT I (5RSEG` (011142,
displacement 142 to the cell), from source line 1890 `T:=RTREF.RSEGM=:5RSEGM`. L07 has `STT 27,B` (010427) there: a
B-relative variable, no cell. Our prelude declares `INTEGER 5RSEG` (a global at 27), so our npl goes through a cell.

**Cause, in plain words:** the rule that reads the declaration from the image already knows this form (image_kind,
"disp": the image `,B` direct with displacement = the list value) and found `DISP 27; INTEGER 5RSEG; PSID` - but in
round 6, the last round `all_units.py` runs (`range(6)`). The declaration went into the prelude and was never compiled.
The two CNVBYADR words added before pushed every name after them, so the names of U02 came one round later than before
(round list: 23, 6, 2, 1, 1, 3 new declarations; 5D41, 5P4 and 5RSEG in round 6). Not a declaration kind, and not a code
length: a cap on the rounds.

**Measured** with a new option `--rounds N` (default 6, as before) and `--rounds 20 --only U02 --only U30`: U02 stops by
itself after 8 rounds (round 7: 5DD4, 5DD5; round 8: none) at **4924/4926** (PARAN 3292/3294, IOFEX 89/89, TOSYM 38/38,
FUNCS 510/510, NNT41 995/995); +716 on the 4208. A unit that ends with declarations still pending now says so in the
result (`rounds_cap_hit`): at 6 rounds U02 (5D41, 5P4, 5RSEG) and U30 (CINDA).

**U30 does not stop at 20 rounds either** (5151/7681 at 6 and at 20): CINDA's declaration flips every round, `DISP
177743; INTEGER POINTER CINDA; PSID`, then `DISP 177743; INTEGER CINDA; PSID`, then the pointer again. Each form makes
the image ask for the other one. Why: not read (open; a defect of the image rules, `kernel-match.image_kinds` /
`merge_decls`, to be read in U30's listing). The default stays 6 until that is settled: with a higher default U30 only
costs time, U02 gains 716 words - the next all-45 run should use `--rounds 20` and read `rounds_cap_hit`.

No tools/npl file changed; `all_units.py` only (`--rounds`, `rounds_cap_hit`).

## U30's CINDA flip: a quoted use read as a DISP; all 45 end by themselves (2026-12-27)

**Why CINDA flipped.** CINDA (list value 170343) is a field of the base 170400, so its declaration comes from the
base-field rule (`base_decls`), fed by two kinds of use. ND's source uses it only between quotes:
`XIOBUTAB=:"CINDADDR"`, `X:="CINDADDR"`, `"CINDADDR"+2=:"CINDADDR"` (U30 lines 532-550, 1072-1114, 2349-2357).

- With `DISP 177743; INTEGER CINDA; PSID`: our npl refuses the quoted stores, and the refused-statement rule marks a
  quoted store as a pointer (`refused_base_uses`). Our `X:="CINDADDR"` is `LDX (CINDA` (a literal), and L07 has
  `LDX ,B -35` (054743) there. The two together give the POINTER.
- With `DISP 177743; INTEGER POINTER CINDA; PSID`: nothing is refused, ours is `LDX ,B -35` like L07, and
  `image_base` reads a `,B` direct word as "disp". With no pointer use left, the rule asks for the INTEGER.

**What the real NPL-1896D does** (probes QX01-QX03, run on the real compiler today with `tools/oracle/run-probes-npl.sh`;
the sources were scratch files, deleted afterwards. The results are recorded here):

| Probe | Declaration | Source | Real NPL |
|---|---|---|---|
| QX01 | `DISP 177743; INTEGER DV; PSID` | `X:="DV"; A:="DV"+2=:B` | `LDX (DV`, `LDA (DV`, `AAA 2`, 0 errors |
| QX02 | `DISP 177743; INTEGER DV; PSID` | `A=:"DV"` | `ERROR, ILL. OPERATION -DV-` |
| QX03 | `DISP 177743; INTEGER POINTER DV; PSID` | `X:="DV"; "DV"+2=:"DV"; A=:"DV"` | `LDX ,B DV`, `LDA ,B DV`, `AAA 2`, `STA ,B DV`, `STA ,B DV`, 0 errors |

So a quoted name gives a `,B` direct word only when it is a DISP INTEGER POINTER (its own word, as QK04 showed). For a
DISP INTEGER, the quoted name is its value as a literal. A `,B` direct image word on a quoted use therefore means
POINTER, and L07's `LDX ,B -35` proves CINDA is the pointer.

**Fix** (tools/npl/kernel-match.py): `quoted_only(source, name)` tells whether a name stands only between quotes on a
line. It shares `_name_places` with `_name_forms`, the one tokenizer for both. `name_rows` now also says whether a use
is quoted, using a `quoted_lines` map that `all_units.line_names` makes from unit.map. `quoted_use_kind` turns "disp"
into "pointer" for a quoted use whose image word is a one-word `,B` direct word. `image_kinds` and `listing_base_uses`
both use it. Nothing in the fix looks at a name or an address. Four new unit tests in test_kernel_match.py failed first
(no `quoted_only`), and now all 174 pass.

**U30 and U02 alone, `--rounds 20`:** U30 now stops by itself after 6 rounds, with CINDA the POINTER from round 1 on,
at 5151/7681. That is the same number as before: the flip happened after the words had settled, so it cost time, not
words. U02 stops after 8 rounds at 4924/4926.

**All 45, `--rounds 20`** (Release build of the working tree in a new `/tmp` folder, deleted after; every npl and mac
call under `ulimit -v 2000000` and `timeout 60`; J units in the corpus; `--build-macros
../nd-source-build-macros-2026-12-27/L07-BUILD-MACROS.MAC`): **every unit ends by itself**, the most rounds being U02's
8, and no unit has `rounds_cap_hit`. Total **66,208/76,656, 439 records**. The section above had 65,090/76,669, 440.

| Unit | Rounds | Equal/compared | Records | Above (where written) |
|---|---|---|---|---|
| U01 | 1 | 0/0 | 380 | |
| U02 | 8 | 4924/4926 | 0 | 4208/4931 |
| U03 | 1 | 14/573 | 0 | |
| U04 | 2 | 985/999 | 0 | 985/999 |
| U05 | 1 | 349/364 | 0 | |
| U06 | 4 | 2673/3614 | 0 | 2673/3614 |
| U07 | 3 | 424/424 | 0 | |
| U08 | 3 | 1122/1163 | 1 | |
| U09 | 4 | 2832/2844 | 0 | |
| U10 | 4 | 1395/1443 | 0 | |
| U11 | 2 | 911/911 | 0 | |
| U12 | 2 | 637/637 | 0 | |
| U13 | 4 | 2062/2727 | 2 | 2062/2727 |
| U14 | 3 | 1628/1796 | 0 | 1628/1796 |
| U15 | 2 | 917/1096 | 0 | |
| U16 | 2 | 1657/1801 | 0 | 1657/1801 |
| U17 | 2 | 748/752 | 0 | 748/752 |
| U18 | 2 | 1209/1209 | 0 | |
| U19 | 3 | 906/906 | 0 | |
| U20 | 2 | 4272/5193 | 6 | 4272/5193 |
| U21 | 4 | 3742/3746 | 0 | |
| U22 | 1 | 932/932 | 0 | |
| U23 | 2 | 2419/2440 | 0 | 2419/2440 |
| U24 | 1 | 43/786 | 0 | |
| U25 | 3 | 1716/1716 | 0 | |
| U26 | 2 | 1285/2128 | 2 | |
| U27 | 2 | 1734/1759 | 0 | |
| U28 | 1 | 356/366 | 0 | |
| U29 | 1 | 852/853 | 0 | |
| U30 | 6 | 5151/7681 | 6 | 5151/7681 |
| U31 | 3 | 943/1802 | 13 | |
| U32 | 1 | 375/419 | 0 | |
| U33 | 2 | 1413/1869 | 8 | |
| U34 | 2 | 317/318 | 0 | |
| U35 | 1 | 29/136 | 3 | |
| U36 | 2 | 62/439 | 3 | |
| U37 | 3 | 6532/6739 | 0 | 6394/6740 |
| U38 | 2 | 315/490 | 15 | |
| U39 | 2 | 1751/2020 | 0 | 1751/2020 |
| U40 | 2 | 905/905 | 0 | |
| U41 | 3 | 1728/1783 | 0 | 1728/1783 |
| U42 | 2 | 2638/2638 | 0 | |
| U43 | 2 | 565/573 | 0 | |
| U44 | 2 | 608/608 | 0 | 608/608 |
| U45 | 1 | 132/132 | 0 | 132/132 |

That is +1,118 equal words in all. U02 gives +716 (the round cap) and U37 +138. The other +264 are in units with no
written "before" number, so which units they are in is not known (GUESS, NOT VALIDATED: the rounds past 6 and the
quoted-pointer rule). The compared total is 13 words lower and there is one record fewer. Which unit these come from
was not read.

**Default:** since all 45 end by themselves in at most 8 rounds, `all_units.py --rounds` now defaults to 20.
`rounds_cap_hit` still names any unit that reaches the cap. A loop check that names a flip was not added: no unit
flips now.

## Rows 4, 7, 9 of nd-source-remaining2: three declaration kinds from the image (2026-12-27)

The three "declaration kind" runs of `nd-source-remaining2-2026-12-27/README.md` (rows 4, 7, 9). For each: what the
real NPL-1896D writes, measured with kept probes, then the general image rule in `tools/npl/kernel-match.py`. No rule
looks at a name or an address.

**What the real NPL-1896D does** (11 probes `tests/npl/probes/KR01..KR11`, run on the real compiler with
`tools/oracle/run-probes-npl.sh`, goldens kept, MANIFEST lines added; our npl writes the same text for all 11:
`npl_unit` passes):

| Probe | Declarations | Statement | Real NPL writes |
|---|---|---|---|
| KR01 | INTEGER G (global) | `G; A=:X` | `LDA I (G`, 0 errors |
| KR02 | SYMBOL G=73 | `G; A=:X` | `SAA 73`, 0 errors |
| KR03 | INTEGER G,TT | `G+1=:TT` | `LDA I (G`, `AAA 1` |
| KR04 | DISP 22 V1, DISP 2 V2 | `W+"V1-V2"=:TT` | `ADD (V1-V2` (a cell) |
| KR05 | SYMBOL V1=22, DISP 2 V2 | the same | `ADD (22-V2` (a cell) |
| KR06 | DISP 22 V1, SYMBOL V2=2 | the same | `ADD (V1-2` (a cell) |
| KR07 | SYMBOL V1=22, V2=2 | the same | `AAA 20` |
| KR08 | INTEGER V1 (global), SYMBOL V3=2 | `W+"V1-V3"=:TT` | `ADD (V1-2` (a cell) |
| KR09 | DISP 0 HDLCS, INTEGER CSVXX | `IF CSVXX.HDLCS=0 GO S` | `LDX I (CSVXX`, `LDA ,X HDLCS`, 0 errors |
| KR10 | INTEGER HDLCS, INTEGER CSVXX | the same | `ERROR IN EXPR.  -HDLCS-` (as our npl) |
| KR11 | DISP 0 HDLCS | `0=:X.HDLCS; X.HDLCS=:L` | `STZ ,X HDLCS`, `LDA ,X HDLCS` |

(A first run of KR03..KR08 used `T` as a variable name; the real NPL gives `DOUBLE DEF` for it, a register name.
Those six were renamed to `TT` and run again; only the second run is kept.)

**The three rules:**

- Row 4 (U31 `LGCOLDSTART;`, ours `SAA 73`, L07 `LDA I` through a cell holding 73). `ARG_OPS` / `arg_kind` got a
  third form, "global": our argument instruction (AAA, SAA, SAT, SAX with v) where the image has the same operation
  `I` P-relative through a cell holding v is a global INTEGER at address v (`INTEGER NAME`, its MAC word becomes
  `NAME=v`). KR01/KR02 for SAA; the ADD I, LDT I, LDX I forms of a global INTEGER are the earlier probes NK02,
  EQA05, IN24, IN33.
- Row 7 (U39 `X500DF+"X5BACTIVEQ-X5NACTIVEQ"`, ours `AAA 20`, L07 `ADD` through a cell holding 20). New
  `quoted_terms` (the quoted texts that are only outside names joined by + and -) and `quoted_sum_rows`;
  `image_kinds` takes `quoted_sums` (all_units.py's `line_names` now gives them). Our `AAA v` of a quoted sum whose
  list value is v, against the image's ADD through a cell holding v, makes every name of the sum DISP. KR04..KR06
  show one DISP name in the sum is enough for the cell, so which of the two names ND declared DISP is not known
  from this word (GUESS, NOT VALIDATED which); all DISP is one declaration that writes L07's word. Only AAA is
  measured, so only AAA is taken.
- Row 9 (U30 `CSVXX.HDLCSELECTION` refused, prelude `INTEGER HDLCS`). The field rule already gave DISP 0, but a
  second record gave `DISP 0; DOUBLE HDLCS`: the image words where our refused `IF CSVXX.HDLCSELECTION=0` was
  placed (043341) held `STD ,X 0`, another statement's word. New refused form `field_store` (`=:R.N`); a plain
  field use (`R.N`) is a read and is confirmed only by a word that is no store, a `field_store` only by a store
  (KR09, KR11). HDLCS is now `DISP 0; INTEGER HDLCS; PSID` and U30's 6 error records are gone.

Unit tests in `tools/npl/test_kernel_match.py` (4c, 4d, 4e: 5 new checks), seen failing first (the global check
failed, `quoted_terms` did not exist), then 179 ok.

**Run** (Release build of the working tree in a new WSL `/tmp` folder, deleted after; every npl and mac call under
`ulimit -v 2000000` and `timeout 60`; J units in the corpus; `--build-macros
../nd-source-build-macros-2026-12-27/L07-BUILD-MACROS.MAC --rounds 20`). Before = the same tree without these
changes, run the same way: **66,208 / 76,656** (equal to the remaining2 README). After: **66,697 / 76,677**
(+489 equal). Records: 439 before, 433 after (U30 6 -> 0). Result: `nd-source-all-units-2026-12-26/result-L07-rows479.json`.
Only four units changed; the other 41 have the same rounds, equal/compared and records:

| Unit | Before (rounds, equal/compared, records) | After | Change | Decisions that changed |
|---|---|---|---|---|
| U03 | 1, 14/573, 0 | 2, 20/575, 0 | +6 | LGCOL global INTEGER |
| U30 | 6, 5151/7681, 6 | 5, 5105/7698, 0 | **-46** | HDLCS DISP 0 INTEGER; HENTF global INTEGER; TBLHD SYMBOL 12; CDF1C DOUBLE -> INTEGER; SCPMB and PUNDF no longer decided |
| U31 | 3, 943/1802, 13 | 3, 1203/1803, 13 | +260 | LGCOL, 9TIM0, LCACH, PIERE, RTSTA, UCACH, UREST global INTEGER |
| U39 | 2, 1751/2020, 0 | 2, 2020/2021, 0 | +269 | X5BAC DISP 22, X5NAC DISP 2, TYPMT DISP 101 |

**Why U30 is worse (read in the two results):** round 0 now makes HENTF (list value 71) a global INTEGER: every
`LDA I (HENTF` of ours now has the image's `LDA I` in the same form, its cell one word away (the pool shift), so
the decision fits the image. With the unit's words moved, the label groups changed: 55 groups before, 56 after;
the group from PL022 (050304) compared 515/650 before and 94/211 after, and group PL024 is now compared at 050625
with 81/255 equal. The rows that decided SCPMB (`STD I (SCPMB`) and PUNDF (`LDX ,X I (PUNDF`) in round 1 before
sit in that group now, so they no longer decide; CDF1C went from DOUBLE to INTEGER (its `LDD ,X CDF1C` row
in PL034 before is gone from the differing words). Why the groups split at PL022/PL024: not read. This is the
placement question of rows 5 and 10 of the remaining2 README, not a wrong declaration that was proved.

`ctest -R 'npl|mac' </dev/null` on the same build: 22 of 22 passed.

## Labels whose L07 value is another program's symbol; rows 5 and 10 of remaining2, U30's PL022 (2026-12-27)

**How a unit is placed (read in `all_units.py`):** every label of our listing (`NAME=*`) that has an L07 value
gives a distance, value - our address. Neighbouring labels with one distance form a group (`label_groups`); a
group of one label takes the group before's distance only when that gives strictly more equal words
(`kernel-match.place_lone_groups`). The L07 value is taken from any list, so a label that shares its name with
another program's symbol votes with that program's address.

**Why each case was wrong:**

| Case | Label and its L07 value | ND's listing | The labels round it | Cause |
|---|---|---|---|---|
| Row 5, U26 g5 at 105454 | WR500 = 105454, from N500-SYMBOLS | 055756 | DWRIT, TWRIT, DHIST before, 5CMOR, M5TOR after: value - listing address 156 each | the ND-500 monitor's WR500; the lone-group check kept it (11 words equal there, no more at the group before's distance). DELAY (176302, N500-SYMBOLS, listing 056553) the same, group 6 |
| Row 10, U31 g1 at 035231 | CLADV = 035231, from FILSYS-SYMBOLS | 032516 | SETPT, MNINI, IPTMA, SCPWF, LOCOS: offset 0 | the file system's CLADV |
| U30, PL022 515/650 -> 94/211 | PL022 = 050304, PL023 = 050436 (SYMBOL-2-LIST, labels our npl writes too) | not in the listing (no `PL022:` line) | the two agree on one distance (041710 in the last round: 94 equal; 6 at 041706, 1 at 041670) | **not a placement fault**: two labels agree on the place. Measured in the last round: PL020 and PL021 sit at the same address in ours (006135, a group of 0 words) while L07 has PL021 - PL020 = 210 (octal) words. Which code of ND's stands there that ours lacks: not read. Stays open |

**The rule** (`kernel-match.listing_labels`, `listing_fit_values`; used by `all_units.label_groups`): ND's listing
gives every label `NAME:` its listing address. A label's offset is L07 value - listing address. A label whose
offset is the offset of the label before or after it (in listing order) fits. One that fits neither is placed at
listing address + the offset of the nearest fitting labels on both sides, when those two agree; when they disagree
it is left as it is: the listing's offset changes inside some units (U06: 376, 0, 13, 16), so a lone offset there
proves nothing. A first version gave those labels no address at all: U06 fell 43 words (CTR2M, CTRMA, MFIN, XFIN),
so it was changed to leave them. A name the listing defines twice (U26 CDELAY) is left out. No name or address is
keyed on. The labels moved per unit are in the result's `label_fit`.

Unit tests in `tools/npl/test_kernel_match.py` (4 checks, real U26 and U31 lines and values): 183 ok, 0 failing.
They were written after the helper, so not seen failing on their own; the failing real case is the run before
(U26 WR500 compared at 105454, U31 CLADV at 035231).

**Run** (Release build of the working tree in a new WSL `/tmp` folder, deleted after; every npl and mac call under
`ulimit -v 2000000` and `timeout 60`; J units in the corpus; `--build-macros
../nd-source-build-macros-2026-12-27/L07-BUILD-MACROS.MAC --rounds 20`). Before = the same tree without the rule:
**67,022 / 76,678** (not the 66,697 / 76,677 of the section before. Cause, measured: HEAD's kernel-match.py and all_units.py
run the same way give 67,022 / 76,678 too, and only U06 differs from `result-L07-rows479.json` (2673/3614 there,
2998/3615 now). That file was written at 15:21, before commit 192c815d1 (15:42, MAC: a line that holds only labels
writes a word 000000, B51), which is row 3 of the remaining2 README, in U06. The section before measured with the
MAC before B51). After: **67,549 / 76,677** (+527). Records 433 both. Result: `nd-source-all-units-2026-12-26/result-L07-labelfit.json`.
No unit worse. Units with a changed number (rounds and records the same in all):

| Unit | Before equal/compared | After | Change | Labels moved |
|---|---|---|---|---|
| U14 | 1628/1796 | 1631/1796 | +3 | CALLW, ERR |
| U20 | 4272/5193 | 4337/5193 | +65 | GETMA, MTRAC, RESEN, SPROC, SWMES |
| U26 | 1285/2128 | 1301/2128 | +16 | WR500 (now 056134: 28/304 equal), DELAY, ILLPA, ERR |
| U30 | 5105/7698 | 5152/7697 | +47 | SGBUI, XLOGP, SCODF, END, CSUBR, ZEROE, NOTOK; 56 groups -> 51 |
| U31 | 1203/1803 | 1488/1803 | +285 | CLADV (now 032516: 285/358 equal, was 0) |
| U33 | 1413/1869 | 1519/1869 | +106 | CSUBR, FINI |
| U41 | 1728/1783 | 1733/1783 | +5 | NOVER |

Labels moved with no change in the numbers: U03 VDMAC, U04 ERR, U09 CHSEN, U15 MONER, U16 DMREA, U21 LFSEG,
U23 BINIT, U25 MSTOR, U29 OCT1, U37 GBUF GETDS ILLPA REMSG, U39 SETAL (why no change: not read).

Still open: U26 WR500's group is now in the right place but only 28 of 304 words equal (why: not read); U30 the
missing 210 words between PL020 and PL021.

`ctest -R 'npl|mac' </dev/null` on the same build: 23 of 23 passed.

## Rows 1 and 8 of remaining2: U06's 8DTMT words, U30's IFILL macro (2026-12-27)

**Row 1, U06 g1 (424 words).** L07 at `CTRMAGT:` (044440) has 3 words, `045064 142035 125063`: `LDA I (005307`
(DTMTD in SYMBOL-1-LIST), a skip, `JMP I` through a second cell. Those are the 2 extra cells at the front of
the line-324 pool (044524 005307, 044525 046153). The same 3-word form is at 045373 and 045640, after two more
`*"8MT1+8MT2+8MT3+8MT4 8DTMT` lines (measured in 065-S3SIPIT and 066-S3IIPIT). In ND's listing, `CTRMAGT:` and
`CTR2MAGT:` are both at 044440, so the source gives 0 words there. K05 has no 8DTMT mark (NDInsight
NPL-SOURCE/README) and no such words: K05 017-S3SMPIT 052750 goes from the pool straight to CTR2MAGT's
`144037 024415 022015`. **Cause:** the code of L07's direct-task tape option (8DTMT) is not in ND's source. No
npl or mac rule can write it. Not fixed, and the row stays open.

**Row 8, U30 g9 (224 words), two causes.**
- (a) **`*IFILL` is a build-file macro: a jump over a literal pool.** L07 045035 has `124005` (JMP *5), then 4
  cells (000071, the cell of 045016 `LDA I *16` for HENTFLAG, 057655, 000215, 000200), and the code goes on at
  045042. ND's listing: `*IFILL` takes 044747 to 044754, 5 words. U30 has 15 `*IFILL` lines and no other unit
  has any. Ours wrote one word 000000 (an undefined name), so the cells went to the next pool. Rebuilt as
  `IFILL-MACRO.MAC` in this folder: `JMP IFIL9`, `)FILL`, `IFIL9=*`, `)KILL IFIL9`. Proved on the real MAC
  (FMAC-1408D, ND-100 oracle lane, `ORACLE_MAC=2 tools/oracle/run-probes-npl.sh`): tests/mac/macro XM16 (the
  macro called twice) and XM17 (the same lines written out) both give 0 diagnostics and the same words. Our mac
  gives the same words (ctest mac_brf_macro, now 16 pairs). These tests passed the first time they ran, because
  no mac code changed. They were never seen failing.
- (b) **The cells at 045014/045015, from `IF "CTRNSF"="BDISK" OR ="SCSWD"`:** L07 holds 074436 and 102020.
  Ours holds 074613 (BDISK in SYMBOL-2-LIST) and 000000 (SCSWD is in no list). U30's resident code in L07 uses
  074436 and 102020 at every use (BBDIS/SCDIS 041520, 041524, 041525, 042523, 042641, 046116). The segment
  images (044-S3IDPIT, 053-S3SDPIT, 065/066 IPIT, 120/121 PRMA) use 074613. So the build assembled U30 with
  BDISK=074436, which is EN999's list value. Why: not known, not fixed.

**Run** (Release build of the working tree in a new WSL `/tmp` folder, deleted after; every npl and mac call
under `ulimit -v 2000000` and `timeout 60`; J units in the corpus; `--build-macros
../nd-source-build-macros-2026-12-27/L07-BUILD-MACROS.MAC --build-macros
nd-source-all-units-2026-12-26/IFILL-MACRO.MAC --rounds 20`). Before: `result-L07-labelfit.json`, 67,549 / 76,677
(rerun now for U06 and U30, the same numbers). After: `result-L07-ifill.json`, **68,139 / 76,690** (+590). Only
U30 changed: 5152/7697 -> 5742/7710. No unit got worse. Group 8 of U30 (PL009, PL010): 144/370 -> 205/444.
Its first remaining difference after (b) is at 045077, where the literal cells of the next pool are 1 to 3 later
in L07 (why: not read).

IFILL-MACRO.MAC belongs with the other rebuilt macros. It sits here because
../nd-source-build-macros-2026-12-27/L07-BUILD-MACROS.MAC was outside this task's files.

`ctest -R 'npl|mac' </dev/null` on the same build: 23 of 23 passed.

## U30's two points: pool cells of names the build defines later; BDISK's resident value (2026-12-27)

**Point 2, 045077 (fixed).** `LDX (LSMPT` is `054051` in ours and `054054` in L07. The pool behind it (IFILL at L07
045134) holds three cells of 000063 in L07 and one in ours: LSRPT, LSMPT and LSIPT are all 63 (SYMBOL-2-LIST), each is
used only as a literal `(NAME`, and ours wrote all three as `NAME=63` in front of the unit (rewrite_mac), so our mac
gave them one cell. ND's build listing (NDInsight SINTRAN/NPL-SOURCE/s3vs-4.symb) defines them in the generation text
(`MSMPT=SGMAD;LSMPT=63;...`, line 79744), after U30 (its `@DEV` line is 19630). Names defined after their use get a
cell each in the real MAC (fifteenth run, src/mac/tests/test_mac.c [33]). Not every list name is defined later: with
the rule applied to all list names, U40 went 905/905 -> 869/906 (PISEG, PIPPA share one cell in the image; the
listing defines neither) and U03, U21, U31 got worse too. So the rule takes the build listing's order:

- `tools/npl/kernel-match.py`: `literal_value_groups` (the value groups of a text's literals; mac_defines now uses it
  instead of its own copy), `late_stand_ins` (stand-ins used only as literals whose value another literal has),
  `define_after` (the `NAME=octal` line made empty, the definition put after the last line or after a given line),
  `standin_mac_names`, `build_definition_lines` (first line where the build listing defines each name: `NAME=` or a
  label `NAME:`, not `A=:X`, not `X:=`, not in a `%` comment), `build_unit_line` (the unit's `@DEV (S-S-L)STEM:NPL`).
- `all_units.py --build-listing s3vs-4.symb`: a late stand-in the listing defines after the unit's `@DEV` line is
  defined after the unit. U30's last lines are not assembled by our mac (they sit in a mark condition that is false),
  so a definition at the very end stayed undefined and mac -d put it in front again; then it goes after the unit's
  last line that wrote a word.
- The order is ND's s3vs-4 listing, not an L07 listing: that L07 was built in the same order is GUESS, NOT VALIDATED.
- Tests in `tools/npl/test_kernel_match.py`: late_stand_ins, define_after and build_definition_lines were seen failing
  first (`AttributeError`); standin_mac_names and the AFTER form of define_after were written after the code and
  passed the first time. 188 of 188 pass.

**Run** (Release build of the working tree in a new WSL `/tmp` folder, deleted after; every npl and mac call under
`ulimit -v 2000000` and `timeout 60`; J units in the corpus; both `--build-macros` files as before, `--rounds 20`,
`--build-listing`). Before: `result-L07-ifill.json`, 68,139 / 76,690. After: `result-L07-late.json`,
**68,525 / 76,700** (+386). Changed: U27 1734/1759 -> 1760/1760 (2 names), U30 5742/7710 -> 6102/7719 (34 names).
No unit got worse. U30's group from 044613 now runs past 045077; its next differences are 045002/045003 and the
BDISK/SCSWD cells below, then 045142 (`IFILL`, ours 044517, L07 044515; not read).

**Point 1, 045014/045015 (cause found, not fixed).** In the L07 resident image (`SINTRAN-DATA_commoncode.bin`) 074436
holds `124003 043501 076151`: `JMP *3`, the version letters "GA", an address; ND's build listing has the disc driver
there: `BDISK=*` at 074436 (s3vs-4.symb line 25884, after `EN999=*` at 074436, line 25325), then `JMP MORE9`, `#GA`,
`DRIAR`. SCSWD is `SUBR SCSWD` / `SCSWD:` at 102020 in the same listing (line 29901-30046); L07 resident 102020 holds
`030746 014751 ...`. So in the build of the resident code BDISK and SCSWD are the drivers' own labels, defined after
U30 in the same build. SYMBOL-2-LIST's BDISK=074613 is the value the segment images use; no L07 list has the
resident 074436 for BDISK, and none has SCSWD. Only the driver sources assembled with U30 can give these values; they
are not among the 45 units. No list or image rule writes them, so the two cells stay different.

`ctest -R 'npl|mac' </dev/null` on the same build: 23 of 23 passed.

## Rows 3, 5, 7 of nd-source-remaining3: where the groups were compared; lone labels look at the group after (2026-12-27)

Question: rows 3, 5 and 7 of table 2 in `nd-source-remaining3-2026-12-27/README.md` looked like placement faults (a
group compared against other code, or in an image that holds only 000000). For each: which labels placed the group,
which image was picked, and why. Read from that folder's `result-L07.json` (the groups, their image and their diffs as
all_units.py compared them) and from a run of all_units.py that printed every lone group's candidates.

| Row | Group (labels) | Compared at / in | What the result file says | Cause |
|---|---|---|---|---|
| 3 | U13 g7 (SEGIN, LRU) | 036651, 065-S3SIPIT | the first words are equal (405 of 591; ND's listing has SEGIN at 036651). First differences are pool cells; at 037523 ours has one word 000000 for `LDXCM PAGLI`, L07 has 6 words there and every later word is 5 further on | Not placement. `LDXCM` is one of the 5 build-file macros left out of L07-BUILD-MACROS.MAC (class 3). The remaining3 README took "ours has line 837 at 036651" from drift.py, whose words there are not the words all_units compared. Why drift.py assembles other words: not read |
| 5 | U30 g14 (PL024) | 050625, resident | the first 31 words are equal; the first difference is 050664 `STA I (CSGNO`, a pool cell (ours 005101, L07 004404), then more pool cells | Not placement. The group's own label is right; the run is pool cells (cause not read). The same drift.py view as row 3 |
| 7 | U13 g16 (ERR) | 060724, 010-S3RTFIL | ERR is a label of U13 with another program's value (060724); one label alone placed the group. place_lone_groups compared it at the group before's distance too (034136: 6 equal, the same as at its own), and kept its own on the tie. 010-S3RTFIL then won on 6 zero words | **Placement.** The group after (LINKO, 034146) was never tried. The same for U13 g8 (the other ERR: 1 equal at its own and at the group before's, 25 of 27 at the group after's) and U30's PL021 (0 of 140 at its own, 1 at the group before's, 49 at the group after's) |

**The rule (kernel-match.place_lone_groups):** a group placed by one label alone is compared at its own distance,
the distance used for the group before it, and the distance of the group after it; it takes the one with the most
equal words (own wins a tie, then the group before). But a group whose label's own word is equal at its own distance
keeps its own distance: the value fits, and moving the group only hides a length difference before or inside it.
Measured why the second part is needed: with only the first part the total went to 69,003 / 76,691, but U13 fell
2062 -> 1903 and U39 2020 -> 1993. In U39's first round 5SWRT has 25 of 91 equal at its own distance and 65 at the
next group's, because our text is one word short until the image rules declare SWPIN; moved, the SWPIN declaration is
never found (U13 the same with SWPFL and TSEGC). Also with only the first part U06 rose 2998 -> 3431 and U41
1733 -> 1749: CTR2M and NOVER moved by 2 and 3 words. Their labels' own words are equal at their own distance, so the
move only covered the 2 pool cells of row 1 of remaining3 (cause still open), and the second part takes it back.

- `tools/npl/kernel-match.py`: `place_lone_groups(groups, equal_at, holds=None)`.
- `all_units.py`: `holds(i, d)`, our word at the group's first label equal to its image word at that distance.
- Tests in `tools/npl/test_kernel_match.py`, from the real numbers: U13 ERR and U30 PL021 (the group after), seen
  failing first (wrong answer), and U39 5SWRT (own word holds), seen failing first (`TypeError`). 190 of 190 pass.

**Run** (Release build of the working tree in a new WSL `/tmp` folder, deleted after; every npl and mac call under
`ulimit -v 2000000` and `timeout 60`; J units in the corpus; both `--build-macros` files, `--rounds 20`,
`--build-listing`). Before (the same build with the old rule): 68,525 / 76,700, the same as the section above. After:
`result-L07-lone.json`, **68,662 / 76,704** (+137). No unit got worse:

| Unit | Before | After |
|---|---|---|
| U03 | 20/575 | 21/578 |
| U13 | 2062/2727 | 2089/2729 |
| U20 | 4337/5193 | 4344/5193 |
| U26 | 1301/2128 | 1308/2128 |
| U30 | 6102/7719 | 6174/7718 |
| U37 | 6532/6739 | 6547/6739 |
| U38 | 315/490 | 323/490 |

The other 38 units are the same. U13's two ERR groups are now in 065-S3SIPIT (g8 at 037776, 25 of 27; g16 at 040762,
8 of 138). Why g16 still has only 8 of 138 equal: not read.

`ctest -R 'npl|mac' </dev/null` on the same build: 23 of 23 passed.

## Three open points read: U20 g4, U15 from 072207, U41's STACM (2026-12-27)

Question: three places where our words and L07's differ, each from an earlier section: U20 g4 (row 6 of table 2 in
`nd-source-remaining3-2026-12-27/README.md`), U15 from 072207 (`nd-source-pools-2026-12-27/README.md`), and the 6
words U41's `*STACM PROTE` writes since the five macros were added (`nd-source-build-macros-2026-12-27/README.md`).
Read from a new all-units run (below) and from the carved L07 images (017-S3SMPIT for U15 and U20, 016-S3SRPIT for
U41, both loaded at 032000), decoded word by word with `tools/npl/disk-reverse.py`'s `decode`.

| Case | What L07 has that ours does not | Cause | B50? | Fix |
|---|---|---|---|---|
| U20 g4 | The pool after line 1232's area has 2 more cells: L07 gives `LDT (9FSTR` (136371) a cell of its own (136507, 031441), and `LDT (9ESTR` and `LDX (QP100` (136374, 136401) a cell each (136510, 136511, both 033315). Ours puts 9FSTR in 9BBHD's cell (136500, also 031441) and 9ESTR and QP100 in one cell. So every pool reference after 136371 is 2 short (136374 to 136471), and the pool from 136507 on is 2 words early | Ours shares a cell between two names of the same value; the real MAC does that too when both are defined (LP12, LP13). In L07 they are not shared: 9BBHD = 9FSTR = 031441 and 9ESTR = QP100 = 033315 in the L07 lists, and the same split is in L07's second use (143465 9BBHD cell 143617, 143502 9FSTR cell 143623, 143505 9ESTR 143624, 143516 QP100 143627). ND's build listing defines all four long before the unit (s3vs-4.symb lines 3136, 3138, 3269, 3275; the unit starts at 58307), so the late-stand-in rule does not move them. Why the real build kept them apart: not proved. GUESS, NOT VALIDATED: in L07's own build they were not yet defined at the unit (LP01: a name undefined at the `)FILL` gets one cell for all its uses, which also fits QP100's two uses sharing one cell) | no | none: no proved rule. U40 PISEG/PIPPA share one cell in the image, so "every stand-in its own cell" is wrong |
| U15 from 072207 | 16 words after `T=:14MONNO` and before the `"8DIR` block: `COPY SA DD; TRA PVL; AND (170; SHA ZIN SHR 3; SAT 6; SKP ST DA GRE; JMP; SAT 12; SKP ST DA LST; JMP; STA ACTLV,B; SAA 1; STA IBITNO,B; JMP I (072742; COPY SD DA; LDT 14MONNO,B`. In words: if the monitor call came from level 6 to 11, store that level in ACTLV, 1 in IBITNO, and go to TDTLEV (072742 is TDTLEV: `IF ACTLV>=6 AND A<12`, the listing's line 526) | The code is in no source we have. MP-P2-2.NPL (the s3vs-4 build) goes straight from `T=:14MONNO` to `*"8DIR`. The 4-word run `SAT 6; SKP ST DA GRE; JMP *+10; SAT 12` is in L07 017-S3SMPIT and 026-S3IMPIT (a copy) only, in no K05 or M06 segment. The `JMP I *n` table the pools README named is our GOSW table, compared 16 words early | no: the 8DIR block is assembled in both | none: the code is not in the source. The shift also hides one more difference: in the 8DIR block ours writes `LDX (5234` and L07 `LDX I` of a cell holding 005234 (MCLGF; also CMCLG, 005231). Our prelude declares both as SYMBOL, so ours loads the address, L07 the word at it. The image rules cannot see this while the block is compared 16 words off. Not changed |
| U41 STACM | Nothing in the STACM words themselves. Ours (compared at 071412): 010005 051021 143324 050002 124002 000000. L07 at 071450 (where ND's listing prints it): 010005 051023 143324 050002 124002 000000. 5 of 6 equal; the `LDT I` cell is 2 further on in L07 | The use is compared 36 words early: ND's `*2REMP` (071376, 16 words in L07) and `*2INSP` (071416, 22 words) are build-file macros we do not have, and ours writes 1 word (000000) for each. Their bodies have `LDA (034451` (071402) and `LDA (034447` (071426), two cells in the next pool (071470, 071472), before STACM's 004322 cell (071474). So 2 more cells before it, and the displacement is 23 in L07, 21 in ours | no | none here. 2REMP and 2INSP are used once each in all 45 units (one use, so the rebuilt-macro rule of the 2026-12-27 owner decision cannot prove them from more than one use) |

**Run.** A Release build of the working tree at 43ab3776b in a new WSL `/tmp` folder (deleted after). Every npl and
mac call ran under `ulimit -v 2000000` and `timeout 60` (wrapper scripts in that folder). `all_units.py`, J units in
the corpus, both `--build-macros` files, `--rounds 20`, `--build-listing s3vs-4.symb`: **69,030 / 76,749**, and every
one of the 45 units is the same as in `nd-source-build-macros-2026-12-27/result-L07-five-macros.json`. No code was
changed, so there is no before/after. `ctest -R 'npl|mac' </dev/null` on the same build: 23 of 23 passed.

## Equal-value literal names: shared or split in L07, by list (2026-12-27)

Question: the real MAC shares one pool cell between names of one value when both are defined before the use, and
gives one cell per name when they are not (LP01, LP12, LP13). Is it one list rule which names were not defined in
L07's build: "a name only in SYMBOL-2-LIST (or: only in a list other than the one of the unit's own image) was not
defined at the unit"? Measured only; no rule changed.

**How.** `all_units.py --pool-cells` writes, for every group, each literal use `(NAME` that is a P-relative memory
reference in ours and in the image, with the same operation and I bit, and whose image cell holds NAME's value
(`kernel-match.literal_cells`): our cell, the MAC line that wrote it (one `)FILL`, one pool), and the image cell.
`pool_cells.py` takes every pool of ours with uses of two or more names of one value (in ours they may share one
cell) and reads the image cells: shared (all names read one image cell) or split. Each name's lists are read from the
L07 list files one by one; "before/after/nowhere" is where ND's build listing s3vs-4.symb first defines it against the
unit's `@DEV` line; "moved" is the late-stand-in rule's list (`defined_after`).

Run: Release build of the working tree in a new WSL `/tmp` folder (deleted after), every npl and mac call under
`ulimit -v 2000000` and `timeout 60`, J units in the corpus, both `--build-macros` files, `--rounds 20`,
`--build-listing s3vs-4.symb`, `--pool-cells`: **69,030 / 76,749**, the same as the section before (the option writes
more, it changes nothing).

**All 22 candidates over the 45 units:**

| Unit | Image | Value | Names (lists; build listing) | L07 |
|---|---|---|---|---|
| U04 | resident | 166000 | 5AREG (S2; nowhere), 5LREG (N500+S2; nowhere) | split |
| U20 | 017-S3SMPIT | 013552 | RTACT, XRTAC (S1; nowhere) | split |
| U20 | 017-S3SMPIT | 031441 | 9BBHD, 9FSTR (S2; before), twice (two pools) | split, split |
| U20 | 017-S3SMPIT | 033315 | 9ESTR (S2; before), QP100 (S2; nowhere), twice | split, split |
| U20 | 017-S3SMPIT | 141027 | DVIO (S2; after), NOUTS (S2; nowhere) | split |
| U20 | 017-S3SMPIT | 142253 | A5XMS, B5XMS (S2; nowhere) | split |
| U21 | 017-S3SMPIT | 115767 | 5FHPR, D5FHP (S2; nowhere) | **shared** |
| U27 | 017-S3SMPIT | 000205 | MAX12, MAX13 (S2; after, moved) | split |
| U27 | 017-S3SMPIT | 106274 | X2DNE, X2NEW (S2; nowhere) | **shared** |
| U30 | resident | 63, 4, 40 (twice), 64, 136736 | LSRPT/LSMPT/LSIPT, LDDMW/LSMTS, LSUC1/LSUC2, LSBOP/LSEMG/LSPRM, EBPRT/PRVTT (S2; after, moved) | split (6) |
| U31 | resident | 004320 | GLOBP, SEGTB (N500+S1; nowhere) | shared |
| U33 | 016-S3SRPIT | 011056, 011060, 011065 | B5TU1/BD5TU, BCD1T/BCDTI, CCBPT/DCCBP (S2; nowhere) | split (3) |
| U40 | 016-S3SRPIT | 007257 | PIPPA, PISEG (N500+S1; nowhere) | shared |

(S1 = SYMBOL-1-LIST, S2 = SYMBOL-2-LIST, N500 = N500-SYMBOLS.)

| Lists of the names | shared | split |
|---|---|---|
| N500-SYMBOLS+SYMBOL-1-LIST, both | 2 | 0 |
| SYMBOL-1-LIST, both | 0 | 1 |
| SYMBOL-2-LIST, all | 2 | 16 |
| N500-SYMBOLS+SYMBOL-2-LIST / SYMBOL-2-LIST | 0 | 1 |

**Answer: no list rule separates them.** "Only in SYMBOL-2-LIST: split" has two exceptions (U21 5FHPR/D5FHP and
U27 X2DNE/X2NEW share a cell), and "in SYMBOL-1-LIST: shared" has one (U20 XRTAC/RTACT, both SYMBOL-1-LIST only,
split). The image variant fails the same way: U21 and U27 share in 017-S3SMPIT, where U20's pairs split. The build
listing does not separate them either: U20 9BBHD/9FSTR are defined before the unit and split, and the shared pairs
are defined nowhere in it, like most split pairs. Step 2 (a rule in the harness) was not done. What ND's build knew at
each unit: not found. GUESS, NOT VALIDATED: the names' kind in the source (`DOUBLE X=Y` aliases in U33, labels,
INTEGER) or the order of their definitions in the separate files assembled with each segment.

- `tools/npl/kernel-match.py`: `literal_cells`. Test in `tools/npl/test_kernel_match.py` from U20 136371
  (`LDT (9FSTR`), seen failing first (`AttributeError`); 191 of 191 pass.
- `all_units.py --pool-cells`; `pool_cells.py` (this folder) reads the result.

`ctest -R 'npl|mac' </dev/null` on the same build: 23 of 23 passed.

## Equal-value literal names: where each name is defined, against the build listing's @EOF chains (2026-12-28)

Question: is it one rule that "a name defined earlier in the same separately assembled part shares a cell by value; a
name from outside that part gets one cell per name"? Measured only; no rule changed.

**How.** The same run as the section before (Release build of the working tree in a new WSL `/tmp` folder, deleted
after; every npl and mac call under `ulimit -v 2000000` and `timeout 60`; J units in the corpus; both `--build-macros`
files; `--rounds 20`; `--build-listing s3vs-4.symb`; `--pool-cells`): **69,030 / 76,749** again, all 45 units.
`pool_cells.py` now also prints, per name, the number of uses in the pool, and whether ND's build listing defines it
in the unit's own chain (the listing's units come in chains `@DEV (S-S-L)X:NPL ... @DEV 1 ...`, each ended by an
`@EOF` line: `declarations.eof_lines`, `chain_at`). `declarations.py --src NPL --src s3vs-4.symb` gave the declaring
line of each name in the NPL sources (`build_definition_lines` does not see NPL `INTEGER`/`DOUBLE` declarations, so
those names print "nowhere" in pool_cells; the table uses the declarations.py line). Uses and `)FILL` lines inside
the unit were read in our MAC (`work/U20/unit.mac`).

The listing's chains: 0 DP-P2-VARIABLES, then MAC files (9BBHD, 9FSTR, 9ESTR, QP100 at lines 3136-3275);
1 CC-P2-COMMON, CC-P2-N500; ...; 4 PH-P2-MEMTOF, PH-P2-RESTART, PH-P2-CONFG-TAB; 5 PH-P2-OPPSTART;
9 RP-P2-SEGADM ... RP-P2-MSYSU; 10 MP-P2-1 ... MP-P2-X21-DRIV, MP-P2-PERF-DATA, MP-P2-PERF-CODE, MP-P2-PERF-SAMP,
MP-P2-N500, MP-P2-DIMIR (in that order); MAX12/MAX13 (`MAX12=*-ITB12`) sit after chain 10's `@EOF` (line 63419);
16 5P-P2-MON60. (Chain numbers as pool_cells counts them; "chain 1" in its output for 9BBHD is the MAC text after
DP's `@EOF`.)

| Unit (image) | Names | Defined where | Before the use, in the unit's chain? | L07 |
|---|---|---|---|---|
| U04 CC-P2-N500 (resident) | 5AREG, 5LREG | U02 5P-P2-MON60 (`* 5AREG=5LREG`, `INTEGER 5LREG=?`), chain 16 | no (other chain, after) | split |
| U20 MP-P2-N500 (017-S3SMPIT) | RTACT, XRTAC | not in the listing or the NPL sources; SYMBOL-1-LIST only (013552) | no | split |
| U20, twice | 9BBHD, 9FSTR | listing MAC text after DP (`9BBHD=*`, `9FSTR=*`) | no (other chain, before) | split, split |
| U20, twice | 9ESTR, QP100 | same MAC text (`9ESTR=*`, `QP100,0;...`) | no | split, split |
| U20 | DVIO, NOUTS | U20's own labels (`DVIO:` `NOUTSTR:`); ours: uses at MAC lines 3092-3097, `)FILL` 3110, labels 3597 | no (after the use and after the `)FILL`) | split |
| U20 | A5XMS, B5XMS | U20's own labels; uses 3098-3099, `)FILL` 3110, labels 4214 | no (after) | split |
| U21 MP-P2-PERF-CODE (017) | 5FHPR, D5FHP | U22 MP-P2-PERF-DATA (`INTEGER 5FHPR`, `DOUBLE D5FHPR=5FHPR`), chain 10, before U21 | **yes** | shared |
| U27 MP-P2-X21-DRIV (017) | MAX12, MAX13 | MAC text after MP-P2-DIMIR, after chain 10's `@EOF` | no (after) | split |
| U27 | X2DNE, X2NEW | U27 itself (`INTEGER X2NEW:=0`, `DOUBLE X2DNEW=X2NEW`, source lines 140-142, before the uses) | **yes** | shared |
| U30 PH-P2-OPPSTART (resident), 6 pools | LSRPT/LSMPT/LSIPT, LDDMW/LSMTS, LSUC1/LSUC2 (twice), LSBOP/LSEMG/LSPRM | 5P-P2-MON60 MAC lines, chain 16 | no (after) | split (5) |
| U30 | EBPRT, PRVTT | RP-P2-MSYSU's MAC text (`EBPRT=*`, `PRVTT=*`), after U30 | no (after) | split |
| U31 PH-P2-RESTART (resident) | GLOBP, SEGTB | not in the listing or the NPL sources; N500-SYMBOLS + SYMBOL-1-LIST (004320) | no | **shared** |
| U33 RP-P2-1 (016-S3SRPIT), 3 pools | B5TU1/BD5TU, BCD1T/BCDTI, CCBPT/DCCBP | U05 DP-P2-VARIABLES (`INTEGER ...`, `DOUBLE BD5TUSE=B5TU1,...`), chain 0 | no (other chain, before) | split (3) |
| U40 RP-P2-PIOC (016-S3SRPIT) | PIPPA, PISEG | not in the listing or the NPL sources; N500-SYMBOLS + SYMBOL-1-LIST (007257) | no | **shared** |

Every split name has one image cell per name (QP100's two uses in U20's first pool read one cell; PRVTT's two
uses one cell): the form LP01 gives a name still undefined at the `)FILL`.

**Answer: "defined before the use in the unit's own @EOF chain: shared; otherwise one cell per name" holds for 20
of the 22 and fails for two: U31 GLOBP/SEGTB and U40 PIPPA/PISEG share, though no listed chain defines them.** U20's
own labels DVIO/NOUTS and A5XMS/B5XMS do not break it: they are defined after their uses and after the `)FILL`.
U33's names are not an exception either: DP-P2-VARIABLES is a chain of its own. What separates the two exceptions
from U20's RTACT/XRTAC (also defined in no listed chain, also SYMBOL-1-LIST, split) is not proved. Two rules fit all
22 and the 22 cannot tell them apart:
- the names are in N500-SYMBOLS (GLOBP, SEGTB, PIPPA, PISEG are; RTACT, XRTAC are not; 5LREG is, but its partner
  5AREG is not);
- the user unit's image: resident and 016-S3SRPIT units know the SYMBOL-1 names, 017-S3SMPIT units do not.
GUESS, NOT VALIDATED: either one, or the part-1 build files (not in the listing) defining GLOBP/PIPPA as values and
RTACT as an entry. Also not proved: that the listing's chains are L07's assembly parts (its addresses differ from
L07's, e.g. 9BBHD 034165 in the listing, 031441 in L07). So no rule was put into the harness: there is no single
rule with no exception.

- `declarations.py`: `eof_lines`, `chain_at`.
- `pool_cells.py`: each name's chain against the unit's, and its number of uses.

## Stand-ins from another @EOF chain are not defined at the use (2026-12-28)

Rule put into the harness: a stand-in name (literal-only, its value shared with another literal of the unit:
`kernel-match.late_stand_ins`, unchanged) that ND's build listing defines after the unit's @DEV line, **or before it
in another @EOF chain**, is defined after the unit (`define_after`), so our mac gives it a cell of its own as the real
MAC does for a name not defined at the use (LP01). A name the listing defines nowhere keeps its value in front, as
before (U31 GLOBP/SEGTB and U40 PIPPA/PISEG stay shared, right). Open, not patched: **U20 RTACT/XRTAC** (013552,
SYMBOL-1-LIST only, defined nowhere in the listing) still share one cell in ours; L07 has one cell each (132443,
132444). What makes them differ from U31's and U40's names is not known (section before).

- `tools/npl/kernel-match.py`: `late_in_build(names, defs, eofs, at)` (the filter; all_units.py called an inline
  "defined after" test before), `build_eof_lines`, and `build_definition_lines` now also reads NPL type declarations
  (`npl_declared_names`: `INTEGER`/`DOUBLE`/`TRIPLE`/... lists, `=` aliases, `(n)` arrays, `:=` values; the names of
  an initial value are not declarations). Without the last part U33's names (declared `INTEGER B5TU1,...` /
  `DOUBLE BD5TUSE=B5TU1` in DP-P2-VARIABLES) were "defined nowhere".
- `all_units.py`: calls `late_in_build`. `pool_cells.py` uses `build_eof_lines`; the chain helpers first written in
  `declarations.py` were taken out again (one copy only).
- Tests in `tools/npl/test_kernel_match.py` from the listing lines of U33 (DP-P2-VARIABLES 476-479, its @EOF at 675)
  and U20 (9BBHD/9FSTR at 3136/3138, U21's 5FHPR/D5FHP in the same chain before, MAX12 after), seen failing first
  (`AttributeError: build_eof_lines`); **194 of 194** pass. `ctest -R 'npl|mac' </dev/null`: **23 of 23** passed.

Run: Release build in a new WSL `/tmp` folder (deleted after), every npl and mac call under `ulimit -v 2000000` and
`timeout 60`, J units in the corpus, both `--build-macros` files, `--rounds 20`, `--build-listing s3vs-4.symb`,
`--pool-cells`. Before = `nd-source-build-macros-2026-12-27/result-L07-five-macros.json` (69,030 / 76,749).

**After: 69,602 / 76,760.** Units that changed (equal/compared; the other 40 are the same):

| Unit | Before | After | Names newly defined after the unit | Why |
|---|---|---|---|---|
| U02 | 4924/4926 | 4924/4926 | D5FXB | no word changed |
| U04 | 985/999 | 1000/1000 | 5LREG (5P-P2-MON60, later chain) | the 5AREG/5LREG pool now has L07's cells |
| U20 | 4344/5193 | 4804/5197 | 9BBHD, 9FSTR, 9ESTR (MAC text after DP's @EOF), NWAIT, NWFUN | both 9BBHD/9FSTR and 9ESTR/QP100 pools split as in L07 |
| U33 | 1519/1869 | 1660/1873 | B1COU, B5TU1, BD5TU, BCD1T, BCDTI, CCBPT, DCCBP (DP-P2-VARIABLES) | the three pairs split as in L07 |
| U30 | 6174/7718 | **6130/7720** | 0NX21, 2THSS, 9LBPR, 9LTBP, ACCTA, C1DFA, DCCTA, DCDFA, DMTDI, ENDSP, ERTBS, ESARR, ESEAR, LPDMD, MTDIT, ONOBU, S500E, TMMAP, XT, ZHDLC (chains 1, 3, 4: CC/MAC text, PH-P2-START-BASE, PH-P2-RESTART/CONFG-TAB) | **worse by 44, see below** |

**U30, read.** The 44 words are all in group PL034, from 053757 to 054165: ours is one word short from 054113 on.
The cause is not a pool cell: every literal cell of PL034 from 053740 to 054275 is at L07's address. Our MAC line
6137 is empty where the source has `X.DMVDFLOGNO; *2BANK` (L07 054113: 046003, `LDA ,X 3`). Before, round 2 of the
image rules found `DISP 3; INTEGER DMVDF; PSID`. In this run no round finds it, the prelude's `INTEGER DMVDF` stays,
and npl reports `ERROR IN EXPR. -DMVDF-` and writes nothing for the statement. So the moved names changed what the
image rules saw in an earlier round, and DMVDF's field was not found any more. Which of the 20 moved names does that
is not found yet. The moved names' own cells match L07 (ERTBS 043250, ESARR 046570, ESEAR 046572, 9LBPR 050433 and
055662, S500E 050762, LPDMD 053576 and 053741), except ENDSP: its two uses have one cell in both, at 050515 in ours
and 050514 in L07. GUESS, NOT VALIDATED: the ENDSP pool is one cell late because of a name earlier in it.

Not done (open): find which moved name makes U30 lose DMVDF's DISP 3 in the image rounds, and whether the ENDSP pool
is one cell late; U20 RTACT/XRTAC.

## U30 after the chain rule: why DMVDF's field was lost, and 0NX21 shares in L07 (2026-12-28)

**Bisect** (U30 alone, the chain rule limited to a set of names by a wrapper outside the repo; the names defined
after the unit always moved, as before): no new name 6174/7718; all 20 6130/7720; 0NX21 alone **6130/7718**; 2THSS
alone 6174/7718. So 0NX21 alone makes U30 lose the 44 words.

**Why.** Round 2 of the image rules finds `DISP 3; INTEGER DMVDF; PSID` at the refused statement `X.DMVDFLOGNO`
(unit.npl line 3075) from the image words where the statement sits (046003 at 054113, `LDA ,X 3`). With 0NX21
moved, that round's `errs.words_at_error` got no group for line 3075 (`gi None`), so the rule read nothing. The
group came from `errs.group_of_line`, which made the label groups a second time (without the round's label fits)
and looked each up by its exact label tuple among the round's groups; 0NX21's own cell moves a distance, the second
grouping no longer had PL034's labels, and every line of it lost its group. The evidence depended on where a
stand-in is defined only through this second grouping.

**Fix (general).** `kernel-match.lines_in_groups(rows, ranges, nplof)`: the NPL line of each listing row goes to the
group whose origin-0 range holds it, by index. `all_units.py` passes the groups the words were compared in;
`errs.group_of_line` (errs.py's own run) uses the same helper after its label lookup. Test in
`tools/npl/test_kernel_match.py`: 195 of 195 pass. The real case was seen failing first (`gi None` at line 3075 in
rounds 2-5 of the 0NX21 run); with the fix U30 finds DMVDF's field again and has **0 npl errors: 6169/7721**.

**And a measured exception to the chain rule.** With DMVDF right, the image rules declare `SYMBOL TBLX2=2`, and the
pool after `)FILL` line 6182 shows: L07 054136 `LDT (0NX21` and 054141 `MPY (TBLX2` both read the cell 054166
(000002). Ours, with 0NX21 moved, gives 0NX21 054166 and `(2` its own cell 054167, so the pool is one cell long
from there (054141 to 054170 differ). So 0NX21 **was defined at its use** in L07's build. ND's listing defines it at
line 19334 (`0NX21=0XXXX`), in chain 4 (PH-P2-MEMTOF, PH-P2-RESTART, PH-P2-CONFG-TAB); U30 (PH-P2-OPPSTART) is
chain 5. **"Defined before but in another @EOF chain = not defined at the use" is wrong for 0NX21.** The @EOF chains
are not L07's assembly parts; what the parts are is not known. GUESS, NOT VALIDATED: the PH-P2 chains (3, 4, 5) are
one part, the DP chain and its MAC text (U33's, U20's names) another.

Not done: the rerun of all 45 with `lines_in_groups` (the time cap ended); the chain rule is still in the tree with
this exception open; the ENDSP cell was not read.

## The chain rule taken out of the run; lines_in_groups kept (2026-12-28)

The rule "a stand-in the listing defines before the unit but in another @EOF chain is not defined at the use" has a
measured exception (U30's 0NX21, section before), so it is not applied. `all_units.py` again moves only the names
the build listing defines after the unit's @DEV line, as committed. Kept: `kernel-match.lines_in_groups` (used by
`all_units.py` and `errs.group_of_line`), and for the measurements only `build_eof_lines` and
`build_definition_lines(..., npl_declarations=True)` (`npl_declared_names`; `pool_cells.py` passes it, the harness
does not). `late_in_build` and its test are removed; the listing tests stay as tests of those helpers.

Run: fresh Release build in a new WSL `/tmp` folder (deleted after), every npl and mac call under
`ulimit -v 2000000` and `timeout 60`, J units in the corpus, both `--build-macros` files, `--rounds 20`,
`--build-listing s3vs-4.symb`: **69,030 / 76,749**, every one of the 45 units equal and compared the same as
`nd-source-build-macros-2026-12-27/result-L07-five-macros.json`. `tools/npl/test_kernel_match.py`: 194 of 194;
`ctest -R 'npl|mac' </dev/null`: 23 of 23 passed.

Open: what L07's assembly parts are (U20's 9BBHD/9FSTR/9ESTR, U33's three pairs, U04's 5AREG/5LREG split in L07
and stay shared in ours); U20 RTACT/XRTAC; the ENDSP cell in U30.

## The three units class 5 called "not placed": U01, U03, U24 (2026-12-28)

Question: class 5 of `nd-source-remaining3-2026-12-27/README.md` (1,298 words: U03 555, U24 743, U01 0) holds the
units the run "does not place". For each: why. Read from a run of the three (`--only`), the L07 carve, the L07 symbol
lists and ND's listing (the address column of the unit files in NDInsight `SINTRAN/NPL-SOURCE/NPL`).

| Unit | What the run did | What L07 and the listing say | Cause |
|---|---|---|---|
| U01 `0.SIN-GEN` | 0 groups, 0 words compared | The file is MAC text (generation defaults: `175777/8ZSCS`, `NULDN;"NULDN;NULDN=10;"`); real NPL gives the same errors as ours (`nd-source-errors-2026-12-26/README.md`). ND's listing writes its words at 176000-176072 (EOGPA=176073 in the L07 list). The six words at 176060 (NULDN 10, XTIME 6, XID10-13 12, 12, 12, 4, all equal to the L07 list values) are in no carved image, at that address or at any other (every image searched) | **Not in L07's carve.** Nothing to place; its class 5 count was 0 already |
| U03 `CC-P2-COMMON` | 15 groups, all in the resident image, 21 of 578 equal | Every label's L07 value is the listing's address (GETDA 017307, GBPIU 017343, XISWT 017622 ...), and the resident image holds U03's code there: with our words moved by each group's distance, XISWT is 59 of 91 equal, RCTMO 151 of 155, CHLAM 247 of 269, DMCLP 346 of 382 | **Placement fault in the harness.** The unit sets its own location: `*P2CCC/` (our MAC line 193), with `P2CCC=17307` from the lists in the prelude. So the ORIGIN/ line `place.assemble` puts in front moved nothing after it, and every group was compared at 017307 + its own offset whatever distance was asked for. Our text is 230 words short before XISWT, so every later group was compared 230 words off |
| U24 `MP-P2-PIOC-DRIV` | 3 groups, all in 004-S3RTL, 43 of 786 equal | L07 has the unit in 017-S3SMPIT (and its copy 026-S3IMPIT): PILER 101066, PDRIV 101166, DIS12 101263 there, each 200 above ND's s3vs-4 listing (100666, 100766, 101063). 004-S3RTL holds only 000000 from 077704 to 101173 | **Placement fault in the harness.** The first group (unit start to PDRIV, placed by PILER alone) was 43 equal in 004-S3RTL and 13 other images, every one of the 43 our 000000 data cells; 42 in 017-S3SMPIT. Then the "main image" rule (the image with the most voted words) sent PDRIV (42 of 63 in 017-S3SMPIT) and DIS12 (17 of 28) into 004-S3RTL too, 0 equal each |

**Two rules added.**
- `kernel-match.shift_location_sets(text, d)`: when a group is assembled at distance d, every location set `EXPR/`
  (our mac, `src/mac/src/mac_stmt.c`) whose EXPR is a sum of numbers and of names the text does not define at a place
  becomes `EXPR+d/`. Left as they are: an EXPR with `*` (relative, it moves already) and a name the text defines at a
  place (U05's `*MTNKD/0;...`: MTNKD is the unit's own array). A name the text gives another value is left and named
  in the result (`location_sets_not_moved`): U15 `PTABL 20/` (lines 149, 154), and quoted texts with a `/` in U29
  and U31 (these are character strings, not location sets; the list over-reports them). `all_units.py` `at(d)` uses
  it. `kernel-match.text_labels` is its helper.
- `kernel-match.only_zero_words(get, lo, hi)`: an image that holds only 000000 over a group's range holds no program
  there. `all_units.best_image` ranks such an image below every other (it is still taken when every candidate is
  like that, so a group of zero data cells keeps its words).
- Tests in `tools/npl/test_kernel_match.py` from the real cases (U03 P2CCC, U05 MTNKD, U03 `*0/`, U01 `-1/`, U24
  004-S3RTL), seen failing first against HEAD's kernel-match.py (`AttributeError: shift_location_sets`): 199 checks
  pass.

**Run.** Release build of the working tree at 3b81a5b52 in a new WSL `/tmp` folder (deleted after), every npl and mac
call under `ulimit -v 2000000` and `timeout 60`, J units in the corpus, both `--build-macros` files, `--rounds 20`,
`--build-listing s3vs-4.symb`. Before: `nd-source-build-macros-2026-12-27/result-L07-five-macros.json` (69,030 /
76,749, the same as HEAD's run). After: `nd-source-all-units-2026-12-26/result-L07-placement.json`, **70,179 / 77,154**
(+1,149 equal). The units that changed (the other 39 are the same):

| Unit | Before | After | Why |
|---|---|---|---|
| U03 | 21/578 | 907/1003 | location set moved: every group in its own place; 8 image declarations now found (was 1) |
| U13 | 2435/2768 | 2573/2770 | groups that were compared in an image of zeros (only_zero_words) |
| U24 | 43/786 | 163/764 | now in 017-S3SMPIT; after 3 rounds all four labels form one group at one distance |
| U26 | 1308/2128 | 1309/2128 | the same, one group |
| U43 | 565/573 | 572/573 | the same, one group |
| U35 | 29/136 | 26/136 | **worse by 3, with reason:** the 29 were equal 000000 words in 003-S3CP, which holds only 000000 over 124775-125204 (0 words not zero); now compared in 044-S3IDPIT (13 words not zero there). U35's placement itself is still open (one label, MNCFG) |

What is left in U24 (163 of 764): ours is 25 words longer than L07 before PILER, in steps (a 16-word window search
in 017-S3SMPIT: +25 from the unit start to 100200, then +24, +18, +11, +8, +6 near PILER). That is code length inside
the unit, not placement; which lines: not read. In U03 the first difference is the `*"-8BACS` block after
GETDATAFIELD: L07 has its 2 words (`X:=XBCKTAB(A)`), ours not. The open 8BACS point (U30 section above): L07 holds
both the `8BACS` and the `-8BACS` code. That `-8BACS` region in U03 is not closed before RBUS, so ours skips 9GTLOGDV,
CFLOGDV, FIBCK, GBTIN and FPITS (152 words) until the next `"` line (`"BADAD`). Not changed here.

`ctest -R 'npl|mac' </dev/null` on the same build: 23 of 23 passed. `tools/npl/test_kernel_match.py`: 199 of 199.

## U24: the 25 words before PILER are literal cells of names L07 addresses ",B" (2026-12-28)

Question: where does our U24 `MP-P2-PIOC-DRIV` write more words than L07 before PILER (25 words, in steps)? Walked
line by line: our listing (origin of the run, 017-S3SMPIT) against the address column of ND's listing (the unit file
in NDInsight `SINTRAN/NPL-SOURCE/NPL`), and our words against the L07 words at ND's address + 200.

Every step is a `*)FILL` line (the literal pool our MAC writes there). No other statement differs in length.

| ND listing line (address) | Our pool | L07 pool | Extra in ours |
|---|---|---|---|
| 247 `*)FILL` (100043) | 000034 033616 | 033616 | 1: RTBOX (34) |
| 279 (100127) | 50 43 41 42 44 46 101066 | 101066 | 6: PXT, PIXLB, PIPAT, PIPAX, PIXTA, PIXDX |
| 333 (100265) | 43 41 42 44 46 70 50 101144 101066 | 101144 101066 | 7: the same and PXL (70) |
| 376 (100340) | 47 101001 45 43 | 101007 | 3: PIXXR, PIXAR, PIXLB |
| 413 (100454) | 43 100531 47 100763 | 100541 100771 | 2: PIXLB, PIXXR |
| 479 (100654) | 13 words | 7 words | 6: PXT, PIXLB, PIPAT, PIPAX, PIXXR, PIXAR |

Total 25. Each extra cell holds the list value of a name of the prelude that ours declares global (`INTEGER PIXLB`,
`DOUBLE RTBOX`, `INTEGER ARRAY PXT` ...), so ours writes `STA I (PIXLB` and a cell; L07 writes `STA ,B 43` (004443
at 100307), `LDD ,B 34` (024434 at 100175), `LDA ,X ,B 50` (046450 at 100254): in ND's build these are DISP names
(a declaration kind, not a macro and not B50).

**Real NPL.** Probe `tests/npl/probes/DB01-DISP-DBL` (new, in MANIFEST), real NPL-1896D on the ND-100 oracle lane:
`DISP 34; DOUBLE RTBOX; PSID`, `DISP 43; INTEGER PIXLB; PSID`, `DISP 50; INTEGER ARRAY PXT; PSID`, then
`AD:=RTBOX; AD=:RTBOX; A=:PIXLB; A:=PXT(X)` gives `LDD ,B RTBOX`, `STD ,B RTBOX`, `STA ,B PIXLB`, `LDA ,X ,B PXT`
and no pool word, 0 errors. Our npl writes the same text (no compiler change).

**Why the image rules did not find them.** U24 is one group placed by PILER. Our code before PILER is longer, so
`image_kinds` read each use at our address, up to 31 words away from the image's own word (STA I (PIXLB at our
100257 was read against a pool word); no kind was found, the cells stayed, and the code stayed long.

**Rule added.** `kernel-match.local_shifts` / `local_place`: through a group's words from shift 0, each word takes
the shift (within 40 words of the one before) where our 4 words before it, else the 4 after it, stand in the image
(`_same_form`, at least one equal word not 000000). `name_rows`, `image_kinds` and `listing_base_uses` take
`where` and read each name use, and its cell, at the image's address. `all_units.py` passes it per group. No name
or address is keyed. Test in `tools/npl/test_kernel_match.py` from the U24 words (100250-100257 against 100300-100307),
seen failing first against HEAD's kernel-match.py (`AttributeError: local_place`): 201 checks pass.

**Run.** Release build of the working tree in a new WSL `/tmp` folder (deleted after), every npl and mac call under
`ulimit -v 2000000` and `timeout 60`, J units in the corpus, both `--build-macros` files, `--rounds 20`,
`--build-listing s3vs-4.symb`. Before: `result-L07-placement.json` (70,179 / 77,154). After:
`nd-source-all-units-2026-12-26/result-L07-local-place.json`, **70,965 / 77,107** (+786). Changed units, the other
38 the same:

| Unit | Before | After | New declarations |
|---|---|---|---|
| U24 | 163/764 | 738/739 | RTBOX, PXT, PXL, PIXLB, PIPAT, PIPAX, PIXTA, PIXDX, PIXXR, PIXAR, PIXAD DISP (11) |
| U30 | 6174/7718 | 6347/7703 | 16, e.g. PUNDF DISP array, IOBFP, DBFPA, SCPMB DISP |
| U08 | 1122/1163 | 1141/1161 | ERROR, BUSY DISP pointers; CDRG's declaration no longer given |
| U37 | 6569/6738 | 6588/6737 | XWAIT DISP 55 |
| U26 | 1309/2128 | 1309/2124 | FFMAX, DBHOL DISP; 0 more equal |
| U15 | 917/1097 | 917/1097 | CMCLG INTEGER; 0 more equal |
| U33 | 1519/1869 | 1519/1869 | NONTT, TTMWA INTEGER; 0 more equal |

None worse. `ctest -R 'npl|mac' </dev/null`: 23 of 23 passed. Open: U24's last differing word; why U08 lost CDRG.

## Three runs read: U30 CSGNO, U20's names in no list, U38 DHTAG (2026-12-28)

Question: rows 5 and 8 and the next run of Table 2 in `nd-source-remaining4-2026-12-28/README.md`. Read with
`nd-source-remaining4-2026-12-28/first_words.py` (the words all_units compared), ND's listings (NDInsight
`SINTRAN/NPL-SOURCE/NPL`), the L07 lists and the carved images.

| Run | Cause, with the evidence | Done |
|---|---|---|
| U30 g12, CSGNO (STA 4,B in L07) | CSGNO has two values in the L07 lists: 170404 in SYMBOL-2-LIST, 000002 in N500-SYMBOLS, and none in SYMBOL-1-LIST, so `parse_symbol_lists` gives it no value and no image rule reads its uses. In PH-P2-START-BASE (ND listing line 186) CSGNO is `170404 INTEGER CSGNO`, after `BASE SBFIELD` (line 20); the base-field rule already finds base 170400 (SBFIE) for 150 U30 names. Every one of CSGNO's 20 uses in U30 is `,B 4` in the resident image (010404 at 042026, 004404 at 050664, 044404, 040404): 170404 - 170400 = 4 | **Rule** `kernel-match.clash_values`: a name with no value because the lists give it several takes the one candidate the image words at its uses confirm (`image_mode_kind`: `,B`/`,X` displacement = the value's low 8 bits, or an `I` cell holding it); none or two confirmed: no value. `all_units.py` reads the clashes (`kernel-match.read_symbol_lists`), collects per group, compiles again with the value. U30: CSGNO 170404, then the base rule gives `DISP 4; INTEGER CSGNO; PSID` |
| U20 g7, N5ME LREG N5SE DBUA UFU UPIO UNI UERR | MP-P2-N500 lines 1435-1438 declare them forward: `INTEGER POINTER LREG=?`, `INTEGER N5CP=?,N5ME=?,RTPD=?,ALOP=?`, `INTEGER N5SE=?,UFU=?,UPIO=?,UNI=?,CCAP=?`, `DOUBLE DBUA=?,IPAR1=?`; UERR is a jump target. No line of ND's listing (any of the 45 files, s3vs-4.symb) defines any of them. L07 (017-S3SMPIT) addresses them P-relative direct: UERR 140062 (code), then 14 zero cells 140067-140104 in exactly the declaration order (LREG 140067, N5CP, N5ME 140071, RTPD, ALOP, N5SE 140074, UFU 140075, UPIO 140076, UNI 140077, CCAP, DBUA 140101, IPAR1 140103), then the pool at 140110. So L07's source has, after the routine, the UERR code and a second declaration of the 13 names; ND's listing source does not have that part | **No change.** Real NPL-1896D, new probes (tests/npl/probes, in MANIFEST): FQ03-FWD-NODEF (`=?` never defined: `STX V`, `STA W`, the names left to MAC and `)KILL`), FQ04-FWD-DEF (defined later by `INTEGER V,W` after the code: `V=*;0`, `W=*;0` before the pool, the L07 layout), FQ05-FWD-DBL (`DOUBLE DB=?`: `STD ,DB`). Our npl writes all three byte for byte. The missing source cannot be made up, so these words stay different |
| U38 g22, `*DHTAG` lines 844-856 | RP-P2-MSYSU calls `*DHTAG` (7) and `*DCTAG` in MAC blocks; their definitions are only NPL comment lines (708-711, 751-754), and the real NPL does not copy comments into MAC (probe SL07-SUBR-CR-CMT). ND's listing gives each DHTAG 3 words, each DCTAG 2: the body lines of the comments. L07 016-S3SRPIT 134514: 100001 000210 125671 ... (`1,0,00001,DHNCL,10,10`); 134607: 040103 000721 (`0,1,00103,PRFLG,15,01`, PRFLG DISP 1) | **Rebuilt macros** `nd-source-all-units-2026-12-26/TAG-MACROS.MAC` (labelled rebuilt), bodies = ND's comment lines, run with a third `--build-macros`. The `@` shift on the real MAC: not run, GUESS, NOT VALIDATED; the words are L07's at the uses read |

**Seen on our mac, not changed (outside this task's files):** a macro body line whose last parameter has no blank
after it (`$ROF @1+$WIM @16+$TAG` at the line end) makes the whole call write no word and no error. With a blank
after the parameter it is right. The manual (ND-60.096.01 4.2.9.2) says a line end also ends a parameter; whether the
real MAC agrees: not run. GUESS, NOT VALIDATED that this is a defect of our mac.

**Test.** `tools/npl/test_kernel_match.py`: three `clash_values` checks from the U30 words, seen failing first
against HEAD's kernel-match.py (`AttributeError: clash_values`); 204 checks pass.

**Run.** Release build of the working tree in a new WSL `/tmp` folder (deleted after), every npl and mac call under
`ulimit -v 2000000` and `timeout 60`, J units in the corpus, `--build-macros` L07-BUILD-MACROS.MAC, IFILL-MACRO.MAC
and TAG-MACROS.MAC, `--rounds 20`, `--build-listing s3vs-4.symb`. Before: `nd-source-remaining4-2026-12-28/result-L07.json`
(70,965 / 77,107). After: `nd-source-all-units-2026-12-26/result-L07-clash-tags.json`, **71,470 / 77,178** (+505).
Changed units, the other 43 the same:

| Unit | Before | After | Why |
|---|---|---|---|
| U30 | 6347/7703 | 6681/7697 | CSGNO 170404 (clash_values), then DISP 4 off SBFIELD: no pool cells for it |
| U38 | 323/490 | 494/567 | DHTAG / DCTAG write their 3 / 2 words |

None worse. `ctest -R 'npl|mac' </dev/null`: 23 of 23 passed.

## U13, U35 and U08: the B54 shift count, the library-mark regions of U35, CDRG (2026-12-28)

**Start figure at a1e8963c5 (B54).** The same run as the section before (fresh Release build in a new WSL `/tmp`
folder, deleted after, every npl and mac call under `ulimit -v 2000000` and `timeout 60`, three `--build-macros`,
`--rounds 20`, `--build-listing s3vs-4.symb`): **68,912 / 74,431**, against 71,470 / 77,178 in
`result-L07-clash-tags.json`. U09 2832 -> 2836 and U10 1395 -> 1403 (B54), but U13 fell from 2573/2770 to 3/23.

**U13: B54 read no signed shift count.** U13 (IP-P2-SEGADM) has the location set `*-1@-12+1@12/`. Since B54 our mac
reads the count after `@` only from letters and digits, so `@-12` got an empty count, the error "undefined symbol in
location set", and the unit's place went wrong. Real FMAC-1408D on the ND-100 oracle lane (`ORACLE_MAC=2
tools/oracle/run-probes-npl.sh`):

| Probe | Text | Real MAC | Ours at a1e8963c5 |
|---|---|---|---|
| XS01 | `20@-2`, `77@-3`, `100-1@-3+1@3`, `101-1@-3+1@3`, `1@4`, `3@1+1@16` | 000004 000007 000100 000110 000020 140000 | 000016 000074 000750 000760 000020 140000 |
| XS02 | `177777@-1`, `100000@-17`, `123456@0`, `5@+2`, `1@-12+1@12` | 077777 000001 123456 000024 002000, 0 diagnostics | - |

So a count may carry a sign, minus is a logical right shift of the value so far, and counts are octal.
`src/mac/src/mac_expr.c` now does that. Tests in `src/mac/tests/test_mac.c` (the 9 values and U13's location set at
056043 -> 060000), seen failing first (10 failed), then 859 of 859. With the fix (`result-L07-shift-sign.json`):
**69,090 / 77,279**. U13 is **still wrong: 180 / 2871**. Why the correct location set still places U13 badly was not
read (the time cap ended). U13 stays open.

**U35 (remaining4 table 2 row 9): where its code and tables are in L07.** All of U35 is in **016-S3SRPIT, at ND's
listing address + 136**: the first DATA row (`050000 000006 000001 000000 004324`, WMVERS) is at 124443 (listing
124305), MNCFG at 125205 (listing 125047, the L07 list value), WRGEN 125461 (125323), CHIND 126303 (126145). The 40
zero words of `**<*50;)ZERO` / `**50/` are 125011-125060. So the tables are in the image, not filled at run time.

Why ours was compared elsewhere: the L07 marks file has 8F5UD, and line 244 `*"-8F5UD` has no closing `*"` after it,
so our mac leaves out everything from there to the end of the unit, MNCFG's code included. Our unit is 136 words
(all before MNCFG), placed by MNCFG alone. The image holds the text of **both** regions of every pair: `*"8VSX0` and
`*"-8VSX0` (124443 and 124450), `*"8F5UD` and `*"-8F5UD` (124753 `170000 000005 000204 000026 005123`, and 124760
`040100 000004 000000 000000 005230`), `*"8LAMU` and `*"-8LAMU`.

Real MAC, probe XS03: `JMP P1`, `JMP P2`, then `"P1`/SAA 1/`"-P1`/SAA 2/`"`/`"P1`/SAA 3/`"`/`"P2`/SAA 4/`"`/SAA 5/
`"P2`/SAA 6/`"`/`"-P2`/SAA 7/`"`. It writes SAA 1, 3, 4, 5 and 6. So a mark stays a mark after its region is taken,
and `"-NAME` is false while NAME is a mark (as MM04 already shows). In one MAC run as we model it, the two regions of
a pair cannot both be assembled. How ND's build got both is **not known**.

Also checked: ND's listing addresses do not show MAC's choice. Every region with code writes words in the listing
(a first count that said "1 region without words", U33 074770, read the region end wrongly; the listing shows words
from 074771). So `listing_mark_names` proofs are NPL's word counts, not MAC's choice. **GUESS, NOT VALIDATED.**

**Measurement, not a rule yet.** `kernel-match.inert_marks` (test in `tools/npl/test_kernel_match.py`, seen failing
first, `AttributeError`; 207 checks pass) makes every line that is only a `"EXPR` mark empty. `all_units.py
--marks-inert` (off by default) assembles every unit that way. Result `result-L07-marks-inert.json`, **77,409 /
86,540** (+8,319 equal, +9,261 compared), against `result-L07-shift-sign.json`:

| Unit | Marks used | Marks inert |
|---|---|---|
| U03 | 907/1003 | 1146/1426 |
| U04 | 985/999 | 986/1000 |
| U14 | 1631/1796 | 1988/1995 |
| U15 | 917/1097 | 959/1137 |
| U20 | 4344/5193 | 6006/6823 |
| U26 | 1309/2124 | 4468/5890 |
| U28 | 356/366 | **120/120** (236 fewer equal) |
| U30 | 6681/7697 | 8314/9223 |
| U31 | 1488/1803 | 1557/1954 |
| U33 | 1519/1869 | 1676/2026 |
| U35 | 26/136 | 685/1095 |
| U38 | 494/567 | 1071/1222 |

The other 33 units are the same. U28 (PH-P2-CONFG-TAB) has fewer equal words, so "every region in" is not true for
every unit. It is not made the default. Open: why U28 differs, and what ND's build did with the marks.

**U08: CDRG.** `image_decls` lists only a declaration that differs from the present one (`all_units.py`, the
`current_decl(...) != t` test). Both runs end with `DISP 177754; INTEGER CDRG; PSID`. Before local_place, round 0
read `DOUBLE` and round 1 set INTEGER back. After it, round 0 reads INTEGER, the same as the prelude, so nothing is
listed. The image agrees with INTEGER: 065-S3SIPIT has `STA ,B 754` (004754) at 054405 and `LDA ,B 754` (044754) at
054674, both one-word uses. `LDD ,B 754` (024754) at 054677 is the DOUBLE alias DIDXRG (`DOUBLE DIDXRG=CDRG`). So the
new answer is right and the old one ended the same. Why round 0 read DOUBLE before: not read.

`ctest -R 'npl|mac' </dev/null` with the mac fix: 23 of 23 passed. `mac_expr.c` builds with `-O3 -Wall -Wextra -Werror`.

## U13 placed again: a location set with a shift did not move with the distance (2026-12-28)

**What changed in U13 with B54.** Our U13 round-0 MAC text assembled with the mac of a1e8963c5~1 and with today's
mac, same options (listings compared row by row): 33 rows have other words, and every one follows from a single
statement, line 188 `*-1@-12+1@12/`. Before B54 it gave the error "undefined symbol in location set" and the location
177767; now it goes to the next 2000 (002000 at origin 0), as ND's listing shows (032157 -> 034000 before `*SRNG3=*`).
The 33 rows are the JPL displacement to ERRFA and pool cells holding local label addresses. No other expression
changed value.

**Why the right value still placed U13 badly.** `kernel-match.shift_location_sets` leaves a set with `*` as it is
("it moves already"). A sum does, a shift does not: at every distance the set goes to the same 2000, so each group
after SRNG3 was compared 11 to 46 words off (CRSEG's group at distance 032013 had our words at +032000). 180/2871.
Before B54 the wrong 177767 happened to keep the words linear, so the groups placed.

**Fix.** A set `*EXPR/` whose EXPR holds `@` becomes `*-D EXPR +D/`: worked out on the location D back, then moved by
D (MAC goes left to right). Test in `tools/npl/test_kernel_match.py`, seen failing first; 209 checks pass. On the real
MAC (tests/mac/origin MO18): from 032151 `*-1@-12+1@12/` goes to 034000, and from 034001 `*-2001-1@-12+1@12+2001/`
stays at 034001. The XS01/XS02 probes are now tests/mac/macro XM25/XM26 (real BRF pairs).

**Run** (Release build in a new WSL /tmp folder, deleted after; every npl and mac call under `ulimit -v 2000000` and
`timeout 60`; three `--build-macros`, `--rounds 20`, `--build-listing s3vs-4.symb`; `result-L07-shift-set.json`):
**71,662 / 77,376** against 71,470 / 77,178 (`result-L07-clash-tags.json`, before B54). Changed units: U09
2832 -> 2836, U10 1395 -> 1403, U13 2573/2770 -> **2752/2968**, U29 852 -> 853/853. The other 41 are the same; none worse.

## Three pool runs read: U06 g1, U15 g1, U20 g4 (2026-12-28)

Question: rows 1, 4 and 6 of table 2 in `nd-source-remaining4-2026-12-28/README.md`: which extra pool cells L07
holds, and why ours does not make them. Read with `nd-source-remaining4-2026-12-28/first_words.py`, our listing of
each unit aligned word by word against the carved image (017-S3SMPIT, 065-S3SIPIT), the L07 lists and ND's listing.

| Run | Extra cells in L07 (value, name) | Why ours does not make them | Done |
|---|---|---|---|
| U06 g1 (IP-P2-1 line 190 `*)FILL`, L07 044524) | 005307 DTMTD, 046153 RTMAG | L07 has 3 words at CTRMAGT (044440-044442): `LDA I (DTMTD; SKP IF DB UEQ SA; JMP I (RTMAG`, which use the two cells. The same 3 words are at two more `*"8MT1+8MT2+8MT3+8MT4 8DTMT` regions (045373 to TRFIN 046202, 045640 to TAPBY 046166; all three are names in the line 73 SUBR list). In ND's listing (and s3vs-4.symb) these regions hold no line: the next line starts at the same address. **Missing source**: the text is in no source we have (NPL-SOURCE, NPL-SOURCE-2) | none |
| U15 g1 (MP-P2-2, L07 072207) | 000170 (`AND (170`), 072742 (the jump to TDTLEV) | L07 has 16 words after `T=:14MONNO`, before the `*"8DIR` block (the code named in the 2026-12-27 section "Three open points read"); the two cells are theirs. **Missing source.** Seen with it: inside the 8DIR block ours writes `LDX (5234` where L07 has `LDX I` through a cell holding 005234 (MCLGF: our prelude has `SYMBOL MCLGF=5234`, L07 reads it as INTEGER). The image rules do not see it, as the block is compared 16 words off | none |
| U20 g4 (MP-P2-N500, `)FILL` MAC line 2629, L07 136507) | 031441 (9FSTR, own cell; ours shares 9BBHD's at 136500), 033315 (L07: one cell for `LDT (9ESTR`, one for `LDX (QP100` twice; ours one for all three) | Equal-value names: the open point of the 2026-12-27/28 sections (no rule without an exception; U31/U40 share, 0NX21 shares). Not changed | none |
| U20 g4, 135314 (`5HISTART; A=:CAAT`, MP-P2-N500 line 776) | (not a cell) ours `LDA I (5HIST` 045037, L07 `LDD I` 025037 through the cell 135353 = 110062, 5HIST's value | The prelude has `INTEGER 5HIST`; ND's build listing has 5HIST as a two-word MAC cell (`5HIST, 0;0`, s3vs-4.symb line 10510). No image rule read a width change through a P-relative cell (`width_kind` only read `,X`/`,B`) | **Rule** |

**Rule.** `kernel-match.width_kind(ours, image, value, addr, cell)`: also "global" when both words are `I`
P-relative, the image operation is the wide form of ours (LDD/LDF for LDA, STD/STF for STA) and the cell it reads
holds the list value; `image_decl` gives the width from the image word (`DOUBLE 5HIST`). The real NPL writes
`LDD I (CD` for a global DOUBLE CD (tests/npl/probes EDA400B). `image_kinds` passes the address and the cell reader.
Tests in `tools/npl/test_kernel_match.py` (the U20 words), seen failing first (`TypeError: width_kind() takes 3
positional arguments`); 212 checks pass.

**Run** (fresh Release build in a new WSL /tmp folder, deleted after; every npl and mac call under `ulimit -v
2000000` and `timeout 60`; three `--build-macros`, `--rounds 20`, `--build-listing s3vs-4.symb`). Before, the same
run of HEAD db21ab42d: 71,662 / 77,376, every unit the same as `result-L07-shift-set.json`. After:
`result-L07-global-width.json`, **71,663 / 77,376**. Changed: U20 4344/5193 -> 4345/5193. The other 44 the same;
none worse. `ctest -R 'npl|mac' </dev/null`: 23 of 23 passed. No mac change.

## U28 under --marks-inert: every mark region read against L07 (2026-12-28)

Question: `--marks-inert` drops U28 (PH-P2-CONFG-TAB) from 356/366 to 120/120. Which of U28's mark regions does
L07 hold, and is there a rule for the ones it lacks? Read: our MAC text (`unit.mac`), our listings with and without
`--marks-inert`, the resident image (`resident ... DATA_commoncode`, 036160-036640) and the L07 list values.

| Region (our MAC lines) | In the L07 marks file | L07 image / values | Held in L07 |
|---|---|---|---|
| `"8C1HD+8HM01` .. `"8C6HD+8HM06` (164-200), 12 words each | 8C1HD..8C6HD yes | 036177-036272: the 6 entries (`000001 001360 075450 ...`), 0NHDL=14 | yes |
| `"8C1X2; 0XXCC`, `"8C2X2; 0XXCC` (214-222), no words | yes | 0NX21=2: both counted | yes |
| `"8LP1+...`, `"8LP2+...` (246-279), 16 words each | 8LP1, 8LP2 yes | 036370-036427, equal | yes |
| `"8LP3+8DLP3+8NLP3+8DVE3` (280): `0NLPS=*-0LPTA@-4`, `177777` | none of the four | 036430 = 177777, 0NLPS=2, 0SPTA=036431 | **yes** |
| `"SLP1;` .. `"SLP16;` (286-301), 1 word each | yes | 036431-036450, 0SPLE=20 | yes |
| `"SLP17;` .. `"SLP22;` (302-307) | no | 036451 = 177777 (the -1 after the closing `"`), XMINA=036452 | **no** |
| `"8DMVC`, `"8DMV2` (415-431) | yes | 036603-036620 equal, 036621 = 177777 | yes |
| `"8SMO1`, `"8SMO2` (442-455) | yes | 036622-036635 equal | yes |
| `"8SMO3` (456): `177777` | no (the listing proves it, `marks_changed`) | 036636 = 177777, TBUDM=036637 | yes |

ND's listing (s3vs-4.symb) shows 22 SLP words (036335-036362); L07 has 16. So the listing's build took SLP17-SLP22
as marks and L07's did not: one more case of the listing being another build.

**Why U28 fell to 120/120.** Not a fact about L07: a fault in `kernel-match.inert_marks`. It keeps a line with a
`;` (`"SLP22;  SLD22`) but emptied the bare `"` on line 309 that closes that test. SLP22 is not a mark, so our mac
left out everything after line 308: our listing with `--marks-inert` has no word from 036637 on (0SPLE, the -1,
XMINA ... TBUDM all at one address).

**Rule found? No rule for which regions L07 lacks.** In U28 the only regions L07 lacks are SLP17-SLP22: one-name
tests on names not in the marks file. But the 8LP3 region, whose four names are not in the marks file either, is
held (its 177777 at 036430). Whether that 177777 is inside the region in ND's text (the region has no closing `"`
before `"SLP1;` in our MAC text) is GUESS, NOT VALIDATED. U28 has no `"-NAME` region, so it says nothing about U35's
held `-NAME` regions.

**Fix (general, behind `--marks-inert`).** `inert_marks`: after a kept test with an open region, the next quote line
stays a quote: a bare `"` is kept, and a mark line becomes a bare `"` (a `"EXPR` line inside an open region ends it,
probe NK02). A kept line with a second quote before its comment closes itself. No name or address is looked at.
Test in `tools/npl/test_kernel_match.py` (U28's lines), seen failing first; 213 checks pass.

**Run** (fresh Release build in a new WSL /tmp folder, deleted after; every npl and mac call under
`ulimit -v 2000000` and `timeout 60`; three `--build-macros` (L07-BUILD-MACROS, IFILL-MACRO, TAG-MACROS),
`--rounds 20`, `--build-listing s3vs-4.symb`). Without `--marks-inert`: 71,663 / 77,376, the same as HEAD's
`result-L07-global-width.json` (the default is not changed). With `--marks-inert`: **80,219 / 86,884** (the result
file was not kept). Against the stored `result-L07-marks-inert.json` (77,409 / 86,540, made before B54 and the
global-width rule): U28 120/120 -> **357/367** (one more than with marks: the 177777 at 036430), U13 180/2871 ->
2752/2968, U20 6006 -> 6007/6823; the other 42 the same, none worse. The U13 and U20 changes match what B54 and the
global-width rule did to the default run; that they come from those and not from this fix is GUESS, NOT VALIDATED
(the old `inert_marks` was not rerun at this HEAD). `--marks-inert` stays off by default: the open point of B50
(why L07 holds both regions of a pair in U35) is not answered.

## Run at HEAD 159ec7b46 (mac B52: second label, redefined label) (2026-12-28)

**Run** (fresh Release build in a new WSL /tmp folder, deleted after; every npl and mac call under `ulimit -v
2000000` and `timeout 60`; three `--build-macros` (L07-BUILD-MACROS, IFILL-MACRO, TAG-MACROS), `--rounds 20`,
`--build-listing s3vs-4.symb`): **71,663 / 77,376**, every one of the 45 units equal and compared the same as
`result-L07-global-width.json` (the result file was not kept). None better, none worse.

Lines that reach the B52 change, from our mac's diagnostics (`mac-g.out`) in this run: no unit has an
`ILL. EXPRESSION`, so no line of any unit's MAC text holds two labels. `ALREADY DEFINED` (a label defined again,
which now takes the new location): U03 2, U14 22, U19 1, U20 54, U26 117, U30 7, U38 5. That these redefined labels
gave the same words before B52 because no compared word uses them after the redefinition is GUESS, NOT VALIDATED
(the run before B52 was not repeated with its diagnostics kept, and the uses were not traced).

## U36 g0 (the CXCPU block and the two cells before MNADP) and U30's ENDSP cell (2026-12-28)

Question: run 2 of table 2 in `nd-source-remaining4-2026-12-28/README.md` (U36 g0, 341 words) and the ENDSP cell of
U30 (the 2026-12-28 chain-rule section: ours 050515, L07 050514). Read with `nd-source-remaining4-2026-12-28/first_words.py`,
ND's listing (NDInsight `SINTRAN/NPL-SOURCE/NPL/RP-P2-MON-ADP.NPL`, `PH-P2-OPPSTART.NPL`), the L07 lists and the
carved images (016-S3SRPIT, the resident image).

| Point | What L07 and ND's listing hold | Cause | Done |
|---|---|---|---|
| U36, the 3 words from 123677 | ND's listing line 101-106: `@LIB CXCPU` / `*IOF` / `CALL NW9ERR` / `*ION` (123541-123543), then `@LIB CXCPU-,` / `GO RETXIT` (123544). L07 016-S3SRPIT 123677-123702: 150401 (IOF), 135047 (JPL I), 150402 (ION), 125031 (JMP I): **both regions**. The same at 123756 / 123763 and 124010 / 124014. From 123534 every pool use in ours is 3 cells short of L07's, from 123641 4, and so on | CXCPU has words after the plain and after the `-,` lines; no single compile gives both (`npl-lib-blocks-2026-12-20.md` section 5, measured on the real NPL-1896D). The same kind as B50 (L07 holds both regions of a pair), here for an NPL `@LIB` name, not a MAC mark | **none**: no rule, as for B50 |
| U36, 123532 `BPIUS=*;0`, 123533 `BC1SE=*;0` (ours 000000, L07 005263, 123507) | MNADP is 123534 in the L07 lists; ND's listing starts the unit with MNADP. So the two L07 words are the code before the unit, and ND's unit has no word there | The prelude (`uses_prelude`, from the other units' uses) wrote `DISP 144157; INTEGER BPIUS; PSID` and `DISP 144061; INTEGER BC1SE; PSID`, the absolute list values of two BFIELD fields. The real NPL refuses a DISP outside -128..127 (ILL. DISP, probes EDA200/EDA400B) and takes the declaration after it as a global, so each got a cell; our npl said `ILL. DISP` twice and `ERROR IN EXPR. -BPIUS-` at GTSEG | **Rule 1** below |
| U36 GTSEG `A:="FREDS"+"BFIELD".BPIUSIX` | L07 124424: 044015 (LDA (FREDS), 054015 (LDX (144200), 062357 (ADD ,X -21), 004411: BPIUS is a BFIELD field at -21 (144200 - 21 = 144157, its list value) | Ours at 124403, 21 words before the image's place (the CXCPU words). `errs.words_at_error` looks for the refused statement only `SHIFT_REACH` (8) words around our address, found nothing there and read 135030 045030 130013; so the base-field rule never saw the ADD ,X -21 | **Rule 2** below: `DISP 177757; INTEGER BPIUS; PSID` found, 0 npl errors |
| U30 ENDSP | ND's listing line 1371-1382: three `"ENDSP"` uses. In this run (no chain rule) the literal cells (`--pool-cells`, U30 alone) are ours 050514 / image 050514 for the uses at 050446 and 050461, and ours 050614 / image 050614 for 050525 | The one-cell offset was measured in the run with the chain rule, which made ENDSP one of 20 names defined after the unit; that rule was taken out (section "The chain rule taken out of the run"). With ENDSP declared at its use (`INTEGER ENDSP`, MAC value 123034) the cell is L07's | **closed**, nothing to change |

**Rule 1.** `kernel-match.disp_decl(value, typ, name)`: the text `DISP v; TYP NAME; PSID`, or None when the value does
not fit a DISP (`disp_fits`). `image_decl` uses it (no behaviour change there), and `uses_prelude` uses
`disp_or_global`: a stand-in of the DISP form whose list value does not fit is written as the global `TYP NAME` whose
MAC word gets the list value (as every global stand-in), and its `decided` entry says so (`DISP_NOT_FIT`). The first
try left the line empty; that lost U44's 9CLO0 / 9CLO1 (608 -> 560 equal), whose image rule found `INTEGER 9CLO0`
before, so the global form was taken. No name or address is keyed.

**Rule 2.** `kernel-match.LocalImage(getw, shifts)`: the image seen from our addresses through the `local_shifts` of
the group (the U24 rule). `local_place` is now its `place` (same function as before). `all_units.py` keeps a view per
group and gives it to `errs.words_at_error`; `statement_shift` with a view searches the plain image first as before;
only when that finds nothing and the view's shift at the statement is beyond `SHIFT_REACH` does it look through the
view (U36 GTSEG, shift 21). `LocalImage.start_of` gives the image address back. A first version that let the view's
shift win also within reach made U38 lose PASST (line 134, `IF "BFIELD".PASSTYPE=0`: the view had moved 2 there and
gave a false fit at 132606, the image has the statement at 132604): 494 -> 484 equal; with the reach test it is back
to 494. A trap found here: `errs.py` loads its own copy of kernel-match, so the view is known by its methods, not by
its class.

**Tests** in `tools/npl/test_kernel_match.py` from the U36 words (124365-124430) and the U38 words (132567-132611),
`disp_decl` and the prelude case (BC1SE 144061, PASST 177637), and the open_as-disp check changed where it expected
`DISP 200` (a value the real compiler refuses). Seen failing first against HEAD's kernel-match.py (`AttributeError:
LocalImage`, `disp_decl`; `uses_prelude` gave `DISP 144061; INTEGER BC1SE; PSID`). The U38 check holds also for
the first version of rule 2 (the excerpt does not reproduce the false fit); the run shows that case. 218 of 218
checks pass.

**Run** (fresh Release build in a new WSL /tmp folder, deleted after; every npl and mac call under `ulimit -v
2000000` and `timeout 60`; three `--build-macros`, `--rounds 20`, `--build-listing s3vs-4.symb`). Before: HEAD
9dded1ac2, 71,663 / 77,376 (`result-L07-global-width.json`, the same as HEAD's run). After:
`result-L07-disp-fit.json`, **71,663 / 77,373**. Changed units, the other 41 the same:

| Unit | Before | After | Why |
|---|---|---|---|
| U36 | 62/439 | 62/438 | BPIUS and BC1SE cells gone (rule 1); BPIUS DISP 177757 (rule 2), 0 npl errors (were 3). Still 62: the CXCPU words |
| U33 | 1519/1869 | 1520/1868 | the `9CLO0=*;0` cell (prelude DISP 4127) at the group start is gone |
| U35 | 26/136 | **25/135, one fewer with reason** | the `PASST=*;0` cell (prelude DISP 144037) is gone; that word was 000000 against 000000 in 044-S3IDPIT, where U35 is compared by mistake (U35's placement is open, section on U35) |
| U44 | 608/608 | 608/608 | 9CLO0 / 9CLO1 are now globals from the prelude, so the image rule lists nothing new |

`ctest -R 'npl|mac' </dev/null` on the same build: 23 of 23 passed. No npl or mac change.

## U33's lost line rebuilt from L07 (2026-12-28, owner's decision)

ND's RP-P2-1.NPL is damaged at lines 761-780: line 761 is cut after `ZPREG-1=:ZPREG; G`, lines 762-779 are lines
208-225 again, and line 780 is line 226 cut and joined to `O RETSTUPR`. L07 (016-S3SRPIT) holds four words at
075111-075114: `LDA 7,B; AAA -1; STA 7,B; JMP I` through a cell holding RETST, which is `ZPREG-1=:ZPREG; GO
RETSTUPR` (the same statement is at line 556, 074361), and no words for the repeated lines.

`L07-REBUILT-LINES.json` holds the rule: the damaged lines as they stand in ND's file, the rebuilt lines, and the
evidence. `all_units.py --rebuilt-lines L07-REBUILT-LINES.json` applies it to a copy of the unit
(`WORK/Unn/unit.rebuilt.NPL`) and of the build listing; ND's files are not changed. A rule whose damaged lines are
not found exactly once stops the run. The rebuilt text is not ND's text.

Run (three macro files, `--rounds 20`, `--build-listing`, `--rebuilt-lines`): **71,712 / 77,308**
(`result-L07-rebuilt-lines.json`), against 71,663 / 77,373. Only U33 changed: 1520/1868 -> 1569/1803.

## U35 placed by the listing, U15's MCLGF, U24's last word (2026-12-28)

| Point | Cause, with the evidence | Rule |
|---|---|---|
| U35 placed in 044-S3IDPIT | One label, MNCFG, stands after all our 135 words (our mac leaves out the text after the open `*"-8F5UD`, B50). Its own distance puts our first word at 124776. ND's listing has the unit's first line with words at 124305 and MNCFG at 125047, which is 125205 in L07 (k 136). So the first word belongs at 124443 in 016-S3SRPIT | `kernel-match.listing_distance` (the distance where the listing puts a group's first word, moved by its label's k) and `place_lone_groups(..., more)`. `all_units.listing_candidates` gives this distance for every one-label group, and `kernel-match.listing_line_addresses` (with `listing_line_words`, through one shared walk `_listing_line_spans`) gives the listing addresses. The words decide, as for the two neighbours |
| U15 MCLGF (a SYMBOL in our prelude) | `local_shifts` gave the first word after the 16 words of missing source (072207, our `LDX (5234`) the old shift 0, because the 4 words before it still stand there. The image word there is 146151; at shift 16 it is `LDX I` (055042) through the cell 072271 = 005234 | `local_shifts`: when the shift from the words before does not hold the word's own operation (`_same_operation`) and the words after stand at a shift that does, that shift is taken. MCLGF is now `INTEGER MCLGF` (round 1). Still 917/1097: the block is compared 16 words off, and that source is missing |
| U24 the cell at 100110 (ours 000000, L07 021361) | `JPL I (XRTEN` in an @MAC block. XRTEN is 021361 in SYMBOL-2-LIST and 177611 in XMSG-SYMBOL-LIST, so it has no value; our mac leaves it undefined, and `clash_values` saw only stand-in names | `all_units.py`: names our mac left undefined that are list clashes go to `clash_values` too, except names the text defines itself (`text_labels`). A first version without that exception gave U20's own label STAPROC the value 140356: 4345 -> 4332 equal |

Tests in `tools/npl/test_kernel_match.py`: listing_distance, place_lone_groups MORE, listing_line_addresses, the U15 local_shifts check (seen failing against HEAD's kernel-match.py; `AttributeError: listing_distance` for the others), and clash_values for a MAC-only name (it passes on HEAD too: the change for it is in `all_units.py`). 223 checks pass.

**Run** (fresh Release build in a new WSL /tmp folder, deleted after; every npl and mac call under `ulimit -v 2000000` and `timeout 60`; three `--build-macros`, `--rounds 20`, `--build-listing s3vs-4.symb`, `--rebuilt-lines`). Before, HEAD aaef480ce: 71,712 / 77,308 (the same as `result-L07-rebuilt-lines.json`). After: `result-L07-listing-place.json`, **71,824 / 77,308**. Changed units, the other 42 the same, none worse:

| Unit | Before | After | Why |
|---|---|---|---|
| U24 | 738/739 | 739/739 | XRTEN 021361 (clash_values) |
| U26 | 1309/2124 | 1418/2124 | six one-label groups (DELAY, TFECH, MNINS, MNOUD, MTINS, MTC14) now take the listing distance: DELAY 1 -> 38 of 67, MTC14 7 -> 47 of 81 |
| U35 | 25/135 | 27/135 | compared in 016-S3SRPIT at 124443. The rest is B50: L07 holds both regions of every mark pair |

`ctest -R 'npl|mac' </dev/null` on the same build: 23 of 23 passed. No npl or mac change.
