# How the real kernel reaches a later word P-relative (2026-12-21)

Question: in L07 `006-S3FS`, 624 lines of `006-S3FS.npl` are `*` lines of the form `*OP *+d` whose target is a word
of a LATER piece (`npl-segment-006-S3FS-2026-12-21/README.md` section 12). Round 12 measured that NPL has no direct
form for a word of a later SUBR (RL03, RL04, RL06; the real MAC refuses a forward alias, RM02). How did the real
source make these words?

## Answer

The later word was **not in a later SUBR in the real source**. In every kernel routine whose real source is known,
a forward P-relative reference lands inside the same `SUBR ... RBUS` block as the instruction. NPL makes such
references in three ways, all measured on the real NPL-1896D below:

1. **the literal pool** that NPL writes at RBUS (`)FILL`), after all the code of the SUBR, after all its entry points;
2. **a `*)FILL` line in the middle of the SUBR**, which puts the pool built so far at that point, with more code after it;
3. **a local name declared `NAME=?` at the top of the SUBR and defined later in the same SUBR**, either after the
   code or in the middle of it (real source 5P-P2-MON60 `5TOERS`), stored and read directly (`STA`, `STX`, `STD`,
   `MIN`, `LDA` with no `I`).

`disk-reverse` cuts `006-S3FS` into one piece per routine the browser lists. A real SUBR with several entry points,
or with data, a pool or a `*)FILL` pool between its code parts, is then cut into several pieces. A word in "a later
piece" is then a pool word or a local variable of the **same real SUBR**. The 624 lines do not need a form NPL
lacks; they need the pieces joined back into one SUBR.

For 006-S3FS itself this is shown only in structure (the next section): no routine of 006-S3FS is linked to real
source (match-L07.json: 439 routines in 006-S3FS, all `none`). **GUESS, NOT VALIDATED: that every one of the 624
targets is of kind 1, 2 or 3.** It is validated only when the joined SUBR compiles back to the same words.

## 1. The linked routines (method step 1)

Data: `npl-kernel-match-2026-12-19/match-L07.json`, the 82 routines of kind `source`, each with its unit, its source
lines and their addresses, and `words_compared` (from the label to the end of its SUBR..RBUS block, pool included).
Image: the L07 carve (`L-VSX-500`), read with `kernel-match.py`'s own loader. Every image word of each block was
decoded; a word counts when it is a memory-reference instruction (STZ..JPL), with no X and no B bit, and a positive
displacement; a plain `JMP *+d` (a jump to a label) is left out.

| where the target is | count |
|---|---|
| inside the block, in the pool at RBUS | 505 |
| inside the block, in a pool made by a `*)FILL` line in the middle of the SUBR (U18 MP-P2-HASP-ETC 183, U14 MP-P2-1 12) | 195 |
| inside the block, the word after a MAC line `*JPL I *1; XENDX` (U04 CC-P2-N500, lines 196-203) | 8 |
| inside the block, from a `*)FILL` pool word that only decodes like `STZ *+177` (U18 101716, 101773) | 4 |
| past the end of the block | 86, every one from a word of the pool or of a `*)FILL` that only decodes like an instruction (its source line is `RBUS` or `*)FILL`) |

Some routines are listed twice in match-L07.json (e.g. U37 102366); these counts take each listing, so a word can be
counted twice. Total 798.

So in the real kernel source, **no instruction reaches a word past its own SUBR's end**, and the only forward
targets are pool words, `*)FILL` pool words, and one MAC `*` idiom. (This set has no case of kind 3; kind 3 is shown
from the source listing in section 2.)

Three of them, source / real NPL / image:

| unit, line | real source | instruction in the image | target word |
|---|---|---|---|
| U33 RP-P2-1.NPL 34 | `GTRT:  CALL GET0; CURPROG=:ZAREG; GO RET` | 072036 `135004` `JPL I *+4` | 072042 `000374` (GET0), pool after line 35 `RBUS` |
| U18 MP-P2-HASP-ETC.NPL 57 | `MOSW3: CALL XPUT` | 101356 `JPL I *+50` | 101426 `101315` (XPUT), pool at line 68 `*)FILL`; the SUBR goes on after it (line 73 `MOSW0: ...`) |
| U41 RP-P2-SEGADM.NPL 991 | `"RET"=:"CRETADR"` | 071540 `LDA *+54` | 071614 `010341`, pool at RBUS line 1018 |

## 2. A forward local in the middle of the code (kind 3)

NDInsight `SINTRAN/NPL-SOURCE/NPL/5P-P2-MON60.NPL` lines 330-342 (the address column is the listing's):

```
026100   SUBR 5TOERS
026100   INTEGER POINTER LREG
026101   INTEGER 9FLRMSG=?,9FLRSIZE=?
026101
026101   5TOERS: *IOF
026102         A=:9FLRSIZE; X=:9FLRMSG
026104         A:=L=:"LREG"
026106         CALL 9FLER
026107   INTEGER 9FLRMSG
026110   INTEGER 9FLRSIZE
026111         *ION
026112         GO LREG
026113   RBUS
```

Probe FD01 is these lines as they are. Real NPL-1896D: 0 errors; real MAC: 000000 diagnostics. Words (our mac on the
real compiler's MAC text, `FD01.words.txt`; 9FLER set to its L07 value 012325) against the L07 image, segment
050-S3I5PIT:

| address | image | FD01 | real NPL MAC text |
|---|---|---|---|
| 026100 | 000000 | 000000 | `LREG=*;0` |
| 026101 | 150401 | 150401 | `IOF` |
| 026102 | 004006 | 004006 | `STA 9FLRS` (forward, to 026110) |
| 026103 | 014004 | 014004 | `STX 9FLRM` (forward, to 026107) |
| 026104 | 146145 | 146145 | `COPY SL DA` |
| 026105 | 004373 | 004373 | `STA LREG` |
| 026106 | 135005 | 135005 | `JPL I (9FLER` |
| 026107 | 000000 | 000000 | `9FLRM=*;0` |
| 026110 | 000000 | 000000 | `9FLRS=*;0` |
| 026111 | 150402 | 150402 | `ION` |
| 026112 | 125366 | 125366 | `JMP I LREG` |
| 026113 | 012325 | 012325 | `)FILL` (the pool: 9FLER) |

Every word is equal. Here data sits between two runs of code in one SUBR, with direct forward stores to it. If you cut
this block at 026107, the stores at 026102/026103 point into "a later piece".

## 3. Probes on the real NPL-1896D and real MAC (probe folder `npl-forward-data-references-2026-12-21/`)

Run with `ORACLE_MAC=1 tools/oracle/npl-oracle.sh --batch` (one boot, its own output folder). Files per probe:
`.npl` source, `.mac` the real compiler's MAC text, `.diag` the compile console, `.mac-lst` the real MAC's listing,
`.words.txt` our mac's address listing of the real `.mac` (our mac is the repo's copy of the real MAC, checked against it by the mac unit tests;
the real MAC listing has no word column). Every probe: `0 ERRORS DETECTED`, real MAC `000000 DIAGNOSTICS`.

| probe | source (`\|` = line end) | real MAC text and words | shows |
|---|---|---|---|
| FD01 | 5TOERS, section 2 | section 2 | kind 3, equal to the image |
| FD02 | `INTEGER G1:=5\|INTEGER G2:=6\|SUBR S1,S2\|S1: A:=G1; CALL X1\|EXIT\|S2: T:=G2; CALL X2\|EXIT\|RBUS` | S1's `LDA I (G1` = `045006` and `JPL I (X1` = `135006` reach the pool at 000010, past entry S2 | kind 1: S1 reaches a word after the next entry |
| FD03 | `SUBR S1,S2\|S1: CALL X1\|EXIT\|*)FILL\|S2: CALL X2; CALL X1\|EXIT\|RBUS` | pool word at 000002 between S1 and S2; at RBUS a second pool `002222 001111` (X1 is put again) | kind 2: a pool in the middle; a literal is not shared across a `*)FILL` |
| FD04 | `SUBR S1,S2\|INTEGER V=?\|DOUBLE DV=?\|S1: A=:V; AD=:DV\|EXIT\|S2: A:=V; MIN V\|EXIT\|INTEGER V\|DOUBLE DV\|RBUS` | `STA V` `004006`, `STD DV` `020006`, `LDA V` `044003`, `MIN V` `040002`; V, DV after S2's code; `)KILL V DV` at RBUS | kind 3 after a later entry: direct STA/STD/MIN to a word after the next entry |
| FD05 | `SUBR S1\|S1: *LDA GX; STA GX\|EXIT\|RBUS\|INTEGER GX:=5` | `044003 004002` | a MAC `*` line can reach a later word OUTSIDE the SUBR: NPL passes the text through, the real MAC resolves the forward name. Not seen in any linked routine |

## 4. How the real build joins units (method step 3)

The 1985 version J generation log (NDInsight `SINTRAN/NPL-SOURCE-2/BOUT-6.SYMB`) runs one `@MAC` and one `@FMAC`
session, and inside it 100 `)9ASSM` commands, one per already-made MAC text (`)9ASSM (SINTRAN)OB2`,
`)9ASSM (SINTRAN)OB32,105`, `)9ASSM (SINTRAN)MRES-SIN2`, ...), with `)9SLPL` before some. So **several NPL outputs
are assembled in one MAC run with one symbol table**: an outside-SUBR name or SUBR entry from one file is known in the
next. But this does not give the direct forward form either: NPL resolves (or refuses) names per compile, before MAC
sees them. In one compile a later outside name gives a literal (RL04) or `ILL. OPERATION` (RL03); a forward alias is
refused by MAC (RM02). Only a `*` line (FD05) would carry a direct forward name through to MAC, in one unit or across
`)9ASSM` files alike.

The J17 note (`npl-j17-listing-build-2026-12-21.md`) shows the listings come from one NPL compile per file, then one MAC
assembly.

Whether ONE NPL unit in address order can give these words: **yes in principle**, if each real SUBR is written as one
SUBR with all its entry points, its local data with `=?` declared at the top and defined at its address, and its
pools at RBUS or at `*)FILL` lines (FD01-FD04). The several-units-in-one-MAC-run form is not needed for these words,
and gives them only through `*` lines.

## 5. 006-S3FS in the same light (structure only)

The 624 lines, matched to their image addresses (614 found by op and displacement in address order, 10 not matched),
by what the instruction does with the target and whether the target has a name in the segment's symbol list:

| target | indirect (`I`) | load / arithmetic | store (`STZ STA STT STX STD MIN`) |
|---|---|---|---|
| unnamed, in a routine piece | 351 | 103 | 25 |
| unnamed, in a data piece | 75 | 37 | 18 |
| named in the symbol list | 4 | 1 | 0 |

- Indirect and load references to unnamed words (566) fit pool words (kind 1 or 2). Example: `7LOGG` 031460, 031507,
  031510, 031512 `JPL I` all to 031612 `040730`, 031613 `040336` (the same call address many times, as a pool
  holds it), inside the piece `RV2` (031610-032424), a name disk-reverse made, not from the symbol list.
- Stores to unnamed words (43) cannot be literals; they fit kind 3 (locals of the same SUBR). Example: `7LOGG` 031474
  `STD` to 031651, 031500 `STD` to 031643, 031514 `STD` to 031634.
- 433 of the 614 targets are in the very next piece, 63 two pieces on, 45 in the same piece as the line.

**GUESS, NOT VALIDATED:** each source piece and its targets' pieces are one real SUBR. The test is section 6.

## 6. Proposal (not done; disk-reverse is not changed)

A disk-reverse option `--join-forward` (name open): for each `*OP *+d` line to a later piece, join the source piece
through the target piece into ONE SUBR (the extra pieces' names become extra entry points in the SUBR line). Then
write each target word as one of these:
- a pool literal: `(NAME` / the number, in the statement, with a `*)FILL` where the pool sits between code parts
  (FD03); this needs the pool order of the real NPL (literals in first-use order, one copy per pool, FD03), else the
  words move;
- a local `INTEGER Dn=?` (or `DOUBLE`/`POINTER`) at the top of the SUBR, defined at its word (FD01, FD04).
The join is kept only if the whole text still gives 54,272 of 54,272 words, as `alias_earlier_words` is. Tests must
fail first: FD01 (5TOERS words above) as the first case, then the FD02-FD04 shapes.

## Searched

- match-L07.json: 82 linked routines, 798 forward P-relative words decoded (all in segments 025, 026, 050 and the
  resident code; none in 006-S3FS).
- NPL-SOURCE/NPL: `=?` forward declarations in 30 files; `*)FILL` in 35 files (e.g. PH-P2-OPPSTART 87, MP-P2-TERM-DRIV 52,
  MP-P2-N500 50, 5P-P2-MON60 66).
- BOUT-6.SYMB: the `@MAC` / `@FMAC` session and its 100 `)9ASSM` lines.
- Not searched: the decompiler corpus units U41-U45/J (the linked routines already gave source and words together).
