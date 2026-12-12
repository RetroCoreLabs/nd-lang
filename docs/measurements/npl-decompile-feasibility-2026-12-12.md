# Can SINTRAN's ND-100 code be turned back into NPL? Part 1: what we hold, and one round trip

Date 2026-12-12. Part 1 of 2 (inventory and one round trip). Part 2, the table of what each NPL
construct becomes in MAC, is a separate study. Nothing here changes the compiler.

## 1. What we hold

All paths below are in the sibling repository NDInsight unless named otherwise.

### NPL source

| Source | Where | Size (counted 2026-12-12) | Which build |
|---|---|---|---|
| s3vs-4 build job, pass-2 units | `SINTRAN/NPL-SOURCE/NPL/` (45 files) and the full listing `SINTRAN/NPL-SOURCE/s3vs-4.symb` | 45 files, 52,946 lines (`cat NPL/*.NPL \| wc -l`) | NOT identified. `SINTRAN/NPL-SOURCE/NPL-COVERAGE-AND-GAPS.md` section 1: not L07 (M1 at 071455 in the listing, 071633 in L07) |
| Version J generation (SI-GEN, 8 October 1985) | `SINTRAN/NPL-SOURCE-2/NPL-CLEAN/` (25 files), listing `S3VS-6.SYMB`, build log `BOUT-6.SYMB` | 25 files, 23,973 lines | VSX J, one ND-102 (`NPL-SOURCE-2/README.md`) |
| The same units, made compilable | WSL `~/npl-work/units` (U01..U45), `~/npl-work/junits` (J01..J25) | `wc -l units/*.npl`: 59,305 lines | outside every repository |

What the source covers (from `NPL-COVERAGE-AND-GAPS.md` sections 2 and 3, and
`SINTRAN-SOURCE-RECOVERY-PLAN.md`): the resident kernel - level-14 interrupts and the MON stubs,
resident MON calls, segment administration, start-up, terminal, ND-500, TAD, SCSI, HDLC, PIOC, X21,
performance drivers. NOT covered: file system (S3FS), command processor (S3CP), RT-loader, error
program, DMAC, service program, XMSG, servers, ND-500 monitor, NEW-SYSTEM, MACM. The J source is
only the configuration-dependent part of that build (`NPL-SOURCE-2/README.md`, "The Two Original
Files").

Also missing from the s3vs-4 source: the pass-1 declarations. Names like `MIFLAG`, `TODF`, `DNOBY`
are used but not declared in any of the 45 files (`grep -n MIFLA s3vs-4.symb` finds uses only).
Their values are in the symbol lists; their kind (datafield offset, constant, MAC symbol) is not.

### Binaries

| Version | Where | What | Checked |
|---|---|---|---|
| K05 | `tools/sintran-segment-carver/versions/K-VSX-500/` | carved segments and resident code, no analysis | listed (`versions/README.md`) |
| L07 | `tools/sintran-segment-carver/versions/L-VSX-500/` | 79 segments in `segments/`, `resident/` common code and RT-loader images, `re/` disassembly per segment | listed |
| M06 | `tools/sintran-segment-carver/versions/M-VSX-500/` | carved segments and resident code | listed |
| J, N | none carved (`versions/README.md`: "No J or N version has been carved") | - | whether a J disk image exists on this machine: NOT CHECKED |

### Symbols

`SINTRAN/NPL-SOURCE/SYMBOLS/` has J, K03, K05, L07, M06 (SYMBOL-1/2-LIST, FILSYS, RTLO, LIBRARY-MARKS;
N500 from K03; XMSG for L07 and M06; N5000 for M06). Names cut to 5 characters, octal values
(`NPL-COVERAGE-AND-GAPS.md` section 1). The J build log `NPL-SOURCE-2/BOUT-6.SYMB` ends with a
4,315-entry address-ordered symbol list. The s3vs-4 listing carries its own addresses in column 1.

### Where source and binary overlap

There is no version with both full source and a binary of the same build:
- J: source and symbols, no binary carved.
- s3vs-4: source, build unknown, no binary known to be that build.
- L07: binary and symbols, no source.

But the s3vs-4 source matches L07 code routine by routine, shifted: `SINTRAN/ND500/ND500-MAILBOX-MESSAGE-CATALOG.md`
(R-section provenance) found a constant +200B shift in the ND-500 driver region (NOUTSTR 140627 in
the listing, 141027 in L07). The test below uses that overlap: s3vs-4 source, L07 bytes, L07 symbols.

## 2. Round trip: NOUTSTR (ND-500 driver, direct output string)

- Source: `SINTRAN/NPL-SOURCE/NPL/MP-P2-N500.NPL` lines 1688-1730 (NOUTSTR, 140627..140711 in the
  listing, then `*)FILL`, `INTEGER CCMESS`, `STTDRIV: X=:CCMESS`).
- Binary: L07 `segments/026-S3IMPIT.bin` (S3IMPIT, image of MPIT, load address 32000B in its
  `meta.json`), word address 141027 = `NOUTS=141027` in `SYMBOLS/L07/SYMBOL-2-LIST.SYMB.TXT`.
- Tools: `npl` and `mac` of this repository, built with `cmake -S . -B /tmp/npldec-build`,
  `cmake --build /tmp/npldec-build -j8 --target npl mac`.

What had to be added around the copied source lines, because the real build's declarations are not
in the source:

| Added | Why | Value from |
|---|---|---|
| `SYMBOL EC174=174, WSMC=0, 3RMED=10, MSGN500=1` | they load as `SAA n` in L07 | L07 SYMBOL lists (`EC174=000174`, `WSMC=000000`, `3RMED=000010`, `MSGN5=000001`) |
| `INTEGER 5MBBANK, N5MESSAGE` | loaded through a pointer (`LDT I (5MBBA`) | kind read from the L07 bytes (`LDT I 62`) |
| `DISP -10` `INTEGER MIFLAG` `PSID` | `IF MIFLAG NBIT WSMC` is `LDA ,B -10` in L07 | `MIFLA=177770` |
| a `SUBR NXTMSG,NORMMC` with both labels, BEFORE the routine | with the labels undefined, `GO NXTMSG` compiles to `JMP NXTMS`; defined earlier (as they are in the real file, `NXTMSG:` at 134667) it is `JMP I (NXTMS`, which is what L07 has | `s3vs-4.symb` line 58993 |
| mac `-d` for TODF, DNOBY, XMICF, NRBYT, 5DITN, OSTRA, N500A, ABUFA, N100A, SPFLA | MAC symbols in the `*` lines | L07 SYMBOL lists |
| mac `-d` for 5GTDF, NORMM, EMONI, XACTR, NXTMS, OSTRS, WN5ST, 5MBBA, N5MES | addresses in the literal pool, outside the routine | L07 SYMBOL lists |
| mac `-d` LDATX=143300, LDDTX=143302, STATX=143304, STZTX=143305, STDTX=143306 | our `mac` does not know these instructions | ND-100 Reference Manual ND-06.014.2A page 244 (NDInsight `Reference-Manuals`) |
| `141027/` at the top of the MAC text; the dummy labels and the two `=*;0` lines taken out | place the code at the L07 address, take the outside names from `-d` | - |

**Result: 64 of 64 words equal**, 141027..141126: the 51 code words of NOUTSTR, the 11-word literal
pool after `)FILL` (5GTDF, NORMM, N5MES, 5MBBA, 4000, EMONI, XACTR, NXTMS, OSTRS, STTDR, WN5ST), the
`CCMESS` word (000000) and `STX CCMESS` (014377). First words: `135063 125063 146115 055062 051062
173542 143304 ...`; the words are the same as L07's `re/segments-ref/026-S3IMPIT/026-S3IMPIT.asm`
lines 37652 onward. The same 64 words fit the listing's own addresses (140627..140726), so
s3vs-4 and L07 have this routine word for word, only placed 200B apart.

Two differences on the way, both mistakes in the test, not in the compiler:
1. `INTEGER CCMESS` left out: STTDRIV one word early, two words wrong (the `JMP STTDR` and its pool
   entry). Fixed by copying the source line.
2. Without the earlier `NXTMSG` label: `JMP` instead of `JMP I (`. The real NPL compiler (and ours)
   chooses the jump form by whether the label is already known, so a unit cannot be compiled alone
   with the right code: the units before it must be compiled first, in order.

Seen on the way: the `units` folder (U20 = MP-P2-N500) is equal to the real compiler's text, but
that text is not the build's code. Its stand-in prelude declares every outside name as `INTEGER`,
so `A:=EC174` becomes `LDA I (EC174` (L07: `SAA 174`), `CALL EMONICO` gives an empty line, and our
`U20.ours.diag` has 858 lines of errors (`grep -c .`). "Equal units" proves the compiler, not a build.

Also seen: our `mac -L` listing leaves out a literal-pool word whose value is a forward label (the
`(STTDR` entry); the image (`-o`) has it. Tool remark only; nothing changed.

## 3. What this means for decompiling

Easy (shown here):
- One NPL statement gives fixed MAC words, chosen by declarations and order only. Our compiler and
  assembler reproduce 64 real SINTRAN words exactly from source, so going backwards from words to
  statements can be checked by the same round trip, word for word.
- Inline `*` MAC lines, `IF ... THEN ... ELSE IF ... FI; FI`, `CALL`, `GO`, `SAA`, B-relative loads,
  the literal pool after `)FILL`: all came out in the order the source has.

Hard:
- The declarations. The binary shows how a name is used (`SAA n` = constant, `,B n` = datafield
  offset, `I (x` = pointer word), but not the NPL declaration or the long name. Symbol lists give
  5-character names and values only.
- Context: the jump form depends on whether a label was defined earlier in the same compilation,
  so a decompiled unit is only checkable when the units before it are rebuilt too, or the jump
  forms are forced by declarations.
- Our `mac` has no ND-100 physical-memory instructions (LDATX..STDTX); SINTRAN uses them. Needs a
  decision whether they belong in `mac` or in a SIN-GEN prelude (the real build's prelude was not
  checked for them: NOT CHECKED).
- Where code ends and data begins, and the literal pool, must be found per routine (`)FILL` places).

Unknown (NOT CHECKED):
- Which build s3vs-4 is, and whether all of it equals L07 shifted, or only this region.
- Whether a version-J disk image exists anywhere, which would give a source-and-binary pair for the
  J part.
- How much of L07 without source (S3FS, S3CP...) is NPL output at all, rather than hand-written MAC.
  A round trip there needs a decompiled NPL text first.
