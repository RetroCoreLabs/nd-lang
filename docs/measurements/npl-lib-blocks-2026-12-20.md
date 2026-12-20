# NPL `@LIB` / `@ELIB` on the real NPL-1896D (2026-12-20)

What `@LIB` and `@ELIB` really do, measured on the real NPL compiler (NPL-1896D) under nd100x with
`tools/oracle/run-probes-npl.sh` (one boot per batch). Every probe below is in `tests/npl/probes` with the real
compiler's `.mac`, `.diag` and `.list`, and in its `MANIFEST`, so `npl_unit_tests` compares ours with it.
Each probe is a whole source file; `|` stands for a line end. "Text" is the code the real compiler wrote (empty lines,
`)FILL`, `)LINE`, `%` left out).

## Where the forms come from (real lines, version J listings, NDInsight `SINTRAN/NPL-SOURCE-2/NPL`)

```
07-SINB-X.NPL  57  060336   @LIB CXCPU-,          (a "-," module ended by @ELIB, then a plain one)
07-SINB-X.NPL  61  060337   @ELIB
07-SINB-X.NPL  62  060337   @LIB CXCPU
07-SINB-X.NPL  82  060350   @LIB CXCPU            (inside SUBR GETBIT: two @LIB in a row, one @ELIB)
07-SINB-X.NPL  83  060350   @LIB CXCPU-,
07-SINB-X.NPL  84  060350   SSCGETBIT:
07-SINB-X.NPL  86  060350   @ELIB
17-MRES-CDR2.NPL 292 125645 @LIB CXCPU-,          (the HDLC regions: -, / @ELIB / plain / -, with no @ELIB ...)
17-MRES-CDR2.NPL 371 126260 @ELIB
17-MRES-CDR2.NPL 372 126260 @LIB CXCPU
17-MRES-CDR2.NPL 391 126374 @LIB CXCPU-,
17-MRES-CDR2.NPL 846 "130444 @LIB OLDPIOC         (no @ELIB after it)
```

The name `CXCPU` appears in the J sources only in `@LIB` lines (and as MAC library marks `"-CXCPU` in 01-SIN1-GEN);
no `@STLIB` or `@NSLIB` is in any of the 25 files.

## 1. What makes a name true

| Probe | Source | Real result |
|---|---|---|
| E08 (old) | `@LIB XX` with XX never met | false: END OF FILE |
| LX01 | `SUBR S\|CALL ZZ\|@LIB ZZ\|A:=1\|@ELIB\|T:=4\|RBUS` | `JPL I (ZZ`, `SAA 1`, `SAT 4`: true |
| LY10 | `SUBR S\|GO LL\|@LIB LL\|A:=1\|@ELIB\|LL: T:=4\|RBUS` | `SAA 1` written: true |
| LX03 | `SUBR S\|@LIB S\|A:=1\|...` (S in the SUBR list, no label yet) | `SAA 1`: true |
| LX02 | `SUBR S\|S: A:=0\|@LIB S\|A:=1\|...` | no `SAA 1`: false |
| LX04 | `INTEGER ZZ\|SUBR S\|@LIB ZZ\|A:=1\|...` | false |
| LY11 | `SUBR S,ZZ\|CALL ZZ\|ZZ: A:=0\|@LIB ZZ\|...` | false (defined after the call) |
| LY14 | `CALL ZZ` in S, RBUS, `@LIB ZZ` / `SUBR ZZ` / `ZZ:` ... `@ELIB`, `@LIB ZZ` again | first true (still true after the RBUS of S), second false |
| LX05 | `@NSLIB ZZ` / `@STLIB ZZ` / `@NSLIB ZZ` before three `@LIB ZZ` | false, true, false |
| LY12 | `CALL ZZ\|@NSLIB ZZ\|@LIB ZZ` | false |
| LW08 | `CALL ZZ\|@NSLIB ZZ\|CALL ZZ\|@LIB ZZ` | false: a second reference does not make it true again |
| LY13 | `@STLIB ZZ\|ZZ: A:=0\|@LIB ZZ` | false: a definition makes it false after `@STLIB` |
| LY16 | `CALL ZZ\|@LIB ZZ-,` | false |

Rule: a name is true while it stands in the symbol table undefined (a jump or call target, an entry name), or after
`@STLIB`; false when never met, after `@NSLIB`, and from its definition on. This is the manual's "true while the
symbol is UNDEFINED" (M 7.2): a library module is compiled when an earlier module refers to its name and nothing
has defined it yet. Whether the SINTRAN build used this, `@STLIB` lines outside the sources, or something else to
select `CXCPU` is NOT measured (no `@STLIB`/`@NSLIB` in the J sources; section 5).

Not measured: `@STLIB` on a name that is already defined.

## 2. The operators and the trailing `-` and `,`

| Probe | Expression (flags) | Real result |
|---|---|---|
| LX16 | `XX-,` (XX unset), then `@LIB XX` | first true, second false |
| LX12 | `XX-,` (XX set) | false |
| LY06 | `XX-,-,` (unset) | false |
| LY07 | `XX-,\/YY` (both set) | true |
| LY08 | `XX\/YY-,` (XX set) | false: `-,` is NOT of the whole value so far |
| LY09 | `XX\/YY/\ZZ` (XX set) | false: strictly left to right |
| LX10 / LX13 | `XX-` (unset / set) | `ILL. CONDITION`, the next statement lost |
| LX11 / LX14 | `XX,` (unset / set) | `ILL. CONDITION`, the next statement lost |
| LX17 | `XX-` then `@ELIB`, `@ELIB` | `ILL. CONDITION`; no level opened |
| LX15 / LY01 | `XX,YY` (YY set / unset) | `ILL. CONDITION`, the text after it compiled, nothing lost |
| LY04 | `XX-YY` | `ILL. CONDITION`, nothing lost, compiled |
| LY02, P11 (old) | `-XX` | `ILL. CONDITION`, nothing lost, compiled |
| LY03 | `XX YY` | `ILL. CONDITION`, the next statement lost |
| LY05 | `XX\/` | `ILL. CONDITION`, the next statement lost |
| LW01..LW04 | the four "lost" forms with `A:=1\|A:=2` after | `SAA 2` only: A:=1 is lost, A:=2 compiled, so the @LIB skips nothing |
| LW05 | `XX,YY\|A:=1\|@LIB ZZ\|A:=2\|@ELIB\|A:=3\|@ELIB` | `SAA 1`, `SAA 3`: the refused @LIB opened no level |
| LW06 | `XX-YY\|@LIB ZZ\|A:=2\|@ELIB\|A:=3\|@ELIB` | `SAA 3` |

So `-,` (one element) is the NOT; a bare `-` or `,` is no operator at all. `CXCPU-,` means "CXCPU is not wanted".
An `@LIB` the compiler refuses opens no level and skips nothing; when the fault is seen at the line end (a bare `-`
or `,` at the end, an operator at the end, two names) the statement after the `@LIB` line is lost as after other
errors that read the line end.

## 3. Does a new `@LIB` end the open one? Does `@LIB` nest? What does `@ELIB` end?

| Probe | Source (inside `SUBR S` ... `RBUS`) | Real result |
|---|---|---|
| LX22 | `@LIB XX-,\|A:=1\|@LIB YY\|A:=2\|@ELIB\|A:=3\|@ELIB\|T:=4` | `SAA 1`, `SAA 3`, `SAT 4` |
| LX20 | `@LIB YY\|A:=1\|@LIB XX-,\|A:=2\|@ELIB\|A:=3\|@ELIB\|T:=4` | `SAT 4` only |
| LX32 | `@LIB YY\|@LIB ZZ\|A:=1\|@ELIB\|A:=2\|@ELIB\|T:=4` | `SAT 4` only |
| LY15 | `@LIB YY\|A:=1\|@LIB XX-,\|A:=2\|@ELIB\|@ELIB\|@LIB ZZ-,\|T:=4\|@ELIB` | `SAT 4` |
| LW07 | `@LIB ZZ\|@LIB XX-\|A:=2\|@ELIB\|A:=3\|@ELIB\|T:=4` | `SAT 4`, no message: in skipped text even a bad `@LIB` counts as a level and is not checked |
| LQ06 (old) | a surplus `@ELIB` | does nothing |

Rule: `@LIB` always nests, in true and in skipped text; a new `@LIB` does not end the open one; `@ELIB` closes
the innermost level.

## 4. The SINTRAN shapes and the end of the file

| Probe | Source | Real result |
|---|---|---|
| LX23 | J17 shape, CXCPU unset: `-,` A1 `@ELIB` / plain A2 / `-,` A3 `@ELIB` / plain A4 / `-,` A5 `@ELIB` / T6 | END OF FILE, no text: the plain `@LIB CXCPU` is false and every later `@LIB` nests inside it |
| LX24 | the same after `@STLIB CXCPU` | `SAA 2`, `SAA 4`, `SAT 6` |
| LX25 | J07 GETBIT shape, CXCPU unset | END OF FILE |
| LX26 | the same after `@STLIB CXCPU` | `S=*`, `SAA 1`, `EXIT` |
| LX30 | `@LIB XX-,` (true), no `@ELIB` to the end | compiled, no message |
| LX31 | true `@LIB`, then a false one, no `@ELIB` | END OF FILE |
| LX33 | `@LIB OLD` twice, one `@ELIB` | END OF FILE |
| LX21 | false `@LIB` containing a true one and an RBUS | `13 IN S ERROR, ILL. STATEMENT`, `SAT 4` |

The end of the file inside skipped text is `END OF FILE` (the appended `@EOF` is lost in the skip); inside a true
`@LIB` with no `@ELIB` nothing happens.

## 5. J17 and J25 with the listing quotes taken off

NPL-CLEAN kept the listing's quote mark in front of 348 lines (`" @ELIB`, `" @LIB OLDPIOC`), which hides those lines
inside an NPL string. The quotes were taken off the lines whose listing line has a quote before the address
(9 lines in J17, 37 in J25; the same rule as `kernel-match.py --listings`) and both units were run on the oracle:

| Unit | Real NPL-1896D | Ours (before and after this change) |
|---|---|---|
| J17, quotes off | 121 errors, END OF FILE; only the first `@LIB CXCPU-,` region (SUBR M8OTERM) reaches the text | the same, text and console byte-equal |
| J25, quotes off | 33 errors, no END OF FILE | the same, text and console byte-equal |

So the real compiler itself runs to END OF FILE on J17 when CXCPU is undefined at the start. The listing shows
growing addresses after both `@LIB CXCPU-,` (267, 143, 59, 209, 129 words) and `@LIB CXCPU` (76, 54, 69, 322 words).
With the measured rules no single compile gives both: CXCPU undefined gives END OF FILE after the first region, CXCPU
set (LX24) compiles only the `@LIB CXCPU` regions. How the SINTRAN build made these listings is not known (open
point 5 in `docs/npl/language.md`).

## Error counts, all units (our npl, before and after the change)

All 25 J units and 45 U units (`~/npl-work`, sources not in this repository) give the same error count, the same
END OF FILE and the same text equality before and after; every count equals the real compiler's.
