# How the version J listing 17-MRES-CDR2 was made (2026-12-21)

Open point 5 in `docs/npl/language.md`. In the version J listing `17-MRES-CDR2` (NDInsight
`SINTRAN/NPL-SOURCE-2/NPL`), the addresses grow after both `@LIB CXCPU-,` and `@LIB CXCPU`. On the real
NPL-1896D, one compile cannot include both (`docs/measurements/npl-lib-blocks-2026-12-20.md`, LX23/LX24).

## Answer

The listing comes from ONE NPL compile, followed by ONE MAC assembly in the 1985 SINTRAN generation. That
compile included every `@LIB` region in the file: `CXCPU` and `CXCPU-,` alike. It also included the
regions under `@LIB OLDPIOC`, and in the older listing `s3vs-4.symb` it included the regions under
`@LIB FALSE`, `@LIB OLD` and `@LIB JZK`.

Under NPL-1896D's measured rules, `X-,` is always NOT X, whatever state X is in. So the compiler that made
these objects did not apply NPL-1896D's `@LIB` rules. We do not know which compiler version or setting
it was (see "Still unknown" below).

## Evidence

1. **The address column comes from MAC, not NPL.** NPL-1896D's own listing has no address column (every
   `.list` in `tests/npl/probes`). The NPL manual (ND-60.047.03, 8.4) and the MAC manual (ND-60.096.01,
   4.2.10.5) say that `)9SLPL` prints "the current location counter followed by the NORD-PL source
   statement(s)", when NPL was run with `@DEV INPUT, OBJECT, OBJECT`. The build log `BOUT-6.SYMB` shows
   `)9SLPL` before the `)9ASSM (SINTRAN)OB32,105`-style assemblies that write to `S3VS-6:SYMB` (file 105).
   So the addresses grow only where NPL wrote code.
2. **NPL-1896D leaves skipped lines out of its listing.** Probe LX24 (`.list`) and probe JA04 below show
   this: the skipped region's text and its `@ELIB` are missing. In J17, every region's text and every
   `@ELIB` is listed. So no region in J17 was skipped.
3. **The 1985 build's symbol table** (the tail of `BOUT-6.SYMB`, names cut to 5 characters) holds names
   from both kinds of region, each at the listing's address:
   ```
   M8OTE=125646   (M8OTERM, line 299, region "@LIB CXCPU-," from line 292)
   M8OIN=126242   (M8OINDV, line 366, same region)
   M8IIN=127434   (M8IINDV, line 578, region "@LIB CXCPU" from line 575)
   B4IIN=127742   (B4IINDV, line 636, region "@LIB CXCPU" from line 634)
   CHDFP=060336   (07-SINB-X CHDFPAGE, region "@LIB CXCPU-,")
   PIOFL=060337   (07-SINB-X PIOFLBYT, region "@LIB CXCPU")
   ```
4. **The regions are pieces of one subroutine and refer to each other**, so one NPL compile saw both:
   ```
   296  125645   SUBR M8OTERM,M8OINDV                       (in the "-," region)
   366  126242   M8OINDV: IF "IOTRANS"><"IPTCH" GO M88IWORD  ("-," region, jumps into the plain region)
   369  126254   NOSPACE:     DFOPP=:B; GO WDX                ("-," region)
   377  126274   M88IWORD:  DFOPP=:B; CFREE=:D; IF A-4<0 GO NOSPACE   (plain region, jumps back)
   389  126370   RBUS                                        (plain region)
   530  127233   SUBR B8INTERM,B8IINDV,M8IINDV,IB8INTERM    ("-," region); entries at 577/578 in the plain region
   ```
   Local labels are resolved inside one SUBR during one compile. If two compiles were pasted together,
   these cross-references could not exist.
5. **The source structure needs both regions.** The SUBR headers are in the `-,` regions and the RBUSes are
   in the plain regions (lines 296/389, 393/451, 530/590, 599/649). If only one kind were compiled, the
   result would be either a SUBR with no RBUS, or labels and an RBUS with no SUBR.
6. **The same thing is in the older listing** `NPL-SOURCE/s3vs-4.symb`. Lines 39001-39006:
   `@LIB CXCPU` / `*IOF; CALL NW9ERR; *ION` (123541 to 123544) / `@ELIB` / `@LIB CXCPU-,` /
   `GO RETXIT`. Both kinds of region are compiled there too. The region under `@LIB FALSE` (line 77270,
   SUBR RLMBPAGES, 026314 onwards) is also compiled.
7. **The MAC library mark CXCPU was false in this build.** In `BOUT-6.SYMB`, the patch text after
   `"CXCPU` is echoed as skipped (run together on one line), and the text after `"-CXCPU` is assembled.
   An example is `"CXCPUBYPFI+146/ PP=^-124000"-CXCPU` followed by `BYPFI+104/124011`. So the NPL regions
   were not chosen by the MAC mark either.

## The four candidates

| Candidate | For | Against | Verdict |
|---|---|---|---|
| (a) several compiles or a library tool, pasted together | none | addresses run on with no break at every border (e.g. 371 `126260 @ELIB`, 372 `126260 @LIB CXCPU`, 373 `126260 M8IDRET:`); no page headers or command lines at the borders; labels refer across the borders inside one SUBR (evidence 4) | ruled out |
| (b) CXCPU changes state inside the file | none | `CXCPU` appears in the J NPL text only in `@LIB` lines. Probes JA01/JA02: a MAC line `*"CXCPU` or `*JPL I (CXCPU` does not make it true. Also, `X-,` is NOT X in every state (LX12, LX16, LX24), so no state can make region 372 (plain, never closed) and region 391 (`-,`, nested inside it) true together | ruled out for NPL-1896D |
| (c) a different NPL version or setting | it is the only candidate left that fits evidence 1-6, including `@LIB FALSE` being compiled | there is no compiler banner in `S3VS-6.SYMB` or `BOUT-6.SYMB` (no NPL run in the log; the objects were made before the generation); no other NPL version is available to probe | GUESS, NOT VALIDATED: which version, and whether it included everything or had other rules |
| (d) the listing's source differs from NPL-CLEAN | none | NPL-CLEAN is made from this listing; the listed lines are the lines NPL read (evidence 2) | ruled out |

## Probes run on the real NPL-1896D (tools/oracle/npl-oracle.sh --batch, one boot)

| Probe | Source (`\|` = line end) | Real result |
|---|---|---|
| JA01 | `SUBR S\|*"CXCPU\|@LIB CXCPU\|A:=1\|@ELIB\|@LIB CXCPU-,\|A:=2\|@ELIB\|T:=4\|RBUS` | `"CXCPU`, `SAA 2`, `SAT 4`: the MAC line does not make CXCPU true |
| JA02 | the same with `*JPL I (CXCPU` | `JPL I (CXCPU`, `SAA 2`, `SAT 4`: same |
| JA03 | J17 split shape: `@LIB CXCPU-,\|SUBR S,SB\|S: A:=1\|@ELIB\|@LIB CXCPU\|SB: A:=2\|RBUS\|@LIB CXCPU-,\|...` | `WARNING: SUBROUTINE ENTRYPOINT CHANGED TO ,SB`, `END OF FILE`, no text |
| JA04 | `@LIB FALSE\|SUBR S\|S: A:=1\|RBUS\|@ELIB\|SUBR R\|R: T:=4\|RBUS` | listing `@LIB FALSE`, `SUBR R`, ...: the skipped region is not listed; text `R=*`, `SAT 4` |

These probes were run into a scratch folder and are not added to `tests/npl/probes`.

## Other NPL versions (searched 2026-12-21)

The aim was to find an NPL version other than NPL-1896D and run LX23 and JA04 on it. None was found.

Where we looked:

- The ND software archive (`norskdata-software-archive`, catalog `catalog/floppies.json`, 1145 floppies).
  We searched file names, volume names and product numbers for `NPL`, `NORD-PL`, `1896` and the 210xxx
  product numbers. NPL appears only as `NPL-1896D:BPUN` (62288 bytes), on 9 floppies: ND-10044Q (two
  images), ND-10400A (three) and 210400B00-XX-01D (four). All nine copies have the same MD5,
  `54bf7acd966fb33479db92e07f61f94b`. One more ND-10400 image lists `NPL-1896D`, but ndfs cannot read that
  image. The other `NPL` names (`NPL-SC-MP`, `NPL-LIBRARY`, `BACK-UP-NORD-PL` on OMAR-A, and games on
  other floppies) are user programs. `BACK-UP-NORD-PL:SYMB` is a Swedish user's BASIC routines, not ND's
  compiler.
- Disc images: the oracle pack `BIGDISK0-K-100.IMG` (`(BPUN-FILES)NPL-1896D:BPUN`, the same 62288 bytes),
  the other nd100x, nd100em, ndcompile, SMD-Backup and simh packs, the nd100x image cache, and every image
  under the RonnyTest folder. The only other NPL binary is `(SYSTEM)NPL-1896D:PROG` (62236 bytes, dated
  1986-08-07) on the SINTRAN M packs `WD0-M*.IMG`. Two loose copies, `system/npl-1896d.prog` in two backup
  folders, have the same MD5, `ae1f8f3934c641328c6be9483ecf44d5`.

| Version | Form | Date | Where |
|---|---|---|---|
| NPL-1896D | `:BPUN`, 62288 bytes | not stated | 9 archive floppies, oracle pack (all byte-equal) |
| NPL-1896D | `:PROG` (dumped), 62236 bytes | 1986-08-07 | SINTRAN M pack and two backup copies (all byte-equal) |

The `:PROG` is the only binary that is not the oracle's `NPL`, so we ran the probes on it too. We copied it
byte for byte into a copy of the oracle pack as `(SYSTEM)XNPLM:PROG`. Then we ran
`tools/oracle/npl-oracle.sh --batch` twice on that copy, in our own work folder, with one boot per batch:
once with the oracle's `NPL`, once with `NPL_PROGRAM=XNPLM`. JA01-JA04 were rebuilt from the table above.
In JA03, the part after the third `@LIB CXCPU-,` is `T:=4|@ELIB`.

| Probe | Oracle `NPL` (1896D, from `:BPUN`) | `NPL-1896D:PROG` from the M pack |
|---|---|---|
| LX23 | END OF FILE, no text (equal to the golden) | the same |
| LX24 | `SAA 2`, `SAA 4`, `SAT 6` (equal to the golden) | the same |
| JA01 | `"CXCPU`, `SAA 2`, `SAT 4` | the same |
| JA02 | `JPL I (CXCPU`, `SAA 2`, `SAT 4` | the same |
| JA03 | `WARNING: SUBROUTINE ENTRYPOINT CHANGED TO ,SB`, END OF FILE, no text | the same |
| JA04 | the listing leaves out the `@LIB FALSE` region; text `R=*`, `SAT 4` | the same |

For every probe, the MAC text and the listing are byte-equal between the two binaries. Neither binary
compiles both kinds of region, as the J17 listing does.

Result: no NPL version other than 1896D exists in the archive or on the disc images we have. The NPL that
compiled the SINTRAN J (1985) and s3vs-4 objects is not available. Candidate (c) stays a GUESS, NOT
VALIDATED. A copy of another NPL version (for example on an ND-10044 floppy with a version letter other
than D, or on a SINTRAN J/K generation pack) would be needed to test it.

## Still unknown

- Which NPL version (or which command or setting) ND used to compile the SINTRAN J (1985) and s3vs-4
  objects, and what its `@LIB` rule was: all regions included, or `-,` read differently together with
  never-met names counting as true. To settle it, find another NPL version on the ND floppy or disc
  images and run LX23 and JA04 on it.
- What CXCPU was meant to select. No document in NDInsight explains it.
