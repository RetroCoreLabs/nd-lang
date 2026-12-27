# How did ND's L07 build assemble both `"NAME` and `"-NAME` blocks? (B50, measured 2026-12-27)

Question from docs/measurements/nd-l07-both-blocks-2026-12-27.md: the real MAC FMAC-1408D turns a `"-NAME` block off
when NAME is a library mark, yet L07 holds the code of the `X` and the `-X` blocks both.

Short answer: **not solved.** Three things were found. (a) The real MAC's rules cannot give CC-P2-COMMON's
on/on/on pattern from that text, whatever state the mark starts in. (b) ND's own listing shows the same blocks as on.
(c) ND built SINTRAN with **DMAC-1915**, not FMAC: its job uses commands and an operator that FMAC does not have.
Whether DMAC treats `"` differently is GUESS, NOT VALIDATED.

## 1. What the real MAC does (probes in `probes/`, FMAC-1408D, ND-100 oracle lane)

Run with `ORACLE_MAC=2 tools/oracle/run-probes-npl.sh probes/NK0*.mac` (one boot each set). Each probe has its MAC
text (`.mac`), the console (`.log`), the object (`.brf`) and its groups in octal (`.groups`, read with
docs/measurements/nd-source-shifts-2026-12-26/brfgroups.py). `SAA n` is the word 17040n. `JMP P1` (123777) makes P1 a mark.

| Probe | Text | Words | What it shows |
|---|---|---|---|
| NK01 | `JMP P1`, `"P1 SAA 1 "`, `P1=5`, `"P1 SAA 2 "`, `"-P1 SAA 3 "` | SAA 1, SAA 3 | defining a mark ends it: after `P1=5` `"P1` is false and `"-P1` true |
| NK02 | `JMP P1`, `"P1 SAA 1`, `"-P1 SAA 2`, `"`, `SAA 3` | SAA 1, SAA 3 | a `"EXPR` line inside an open true region is evaluated as a new test (it does not just close it) |
| NK03 | `"P2 SAA 1`, `"-P2 SAA 2`, `"`, `SAA 3` | SAA 2, SAA 3 | the same inside an open false region |
| NK04 | CC-P2-COMMON's form: `JMP Q8BAC`, `"-Q8BAC SAA 1 "`, `SAA 2`, `"Q8BAC SAA 3`, `"-Q8BAC SAA 4 "`, `SAA 5` | SAA 2, 3, 5 | with a mark, both `-` blocks are off |
| NK05 | `JMP P1`, `"P1; P1=0`, then `"P1 SAA 1 "`, `"-P1 SAA 2 "` | SAA 2 | ND's own form `"8WDIS; 8WDIS=0` (s3vs-4.symb line 29896) turns a mark off |
| NK06 | `JMP P1`, `)KILL P1`, `"P1 SAA 1 "`, `"-P1 SAA 2 "` | SAA 2 | `)KILL` of a mark ends it too |
| NK07 | `P1=1`, `P1<P1+4`, `SAA P1` | SAA 1 | FMAC does not take `<` as a new value, and gives no diagnostic |
| NK08 | `)SYSDF`, `SAA 1` | SAA 1 | FMAC: `WHAT? SYSDF`, 1 diagnostic |

So in FMAC a mark only goes from "not a mark" to "mark" when it is referenced. It goes back only when it is defined
or killed. CC-P2-COMMON (s3vs-4.symb lines 14254-14281) has `"-8BACS` (on), then `"8BACS` (on), then `"-8BACS` (on)
within 30 lines, and no line references, defines or kills 8BACS. No starting state gives that in FMAC.
L07's own symbols agree that the first `-8BACS` block is there: GETDA=017307 and GBPIU=017343 are the listing
addresses, so the 2 words at 017332 exist. (Corrected in section 6: an earlier version said 9GTLO differs by 030.
That compared the SUBR line, 017377; the label 9GTLOGDV is at 017427 in the listing too.)

The manual says the same as the probes: ND-60.096.01 section 3.2.3.10 (NDInsight `Reference-Manuals`). A symbol is
true when it is "referred, but not defined". Space means AND, `+` OR and `-` NOT. Text up to the next `"` is assembled
or skipped. Nothing there about a second meaning of `-`. The two-pass note (same manual, before the two-pass
listing section): no symbols go into the undefined table in pass 1, so marks must be there before `]1PASS`.

## 2. A positive block assembled with no mark: `"8CP55`

s3vs-4.symb line 614: `*"8CP55` comes after the CPU51..CPU54 blocks and has no closing `"` until `"8F5UD` (line
691). Our npl turns it into MAC with nothing in between that ends the region (`"8CP55` then `NNTAB=*` ...; checked
with build/new-planc-release/npl). 8CP55 is in neither part of `SYMBOLS/L07/LIBRARY-MARKS.SYMB.TXT`, and L07 has no
CPU55. Yet every table in that region is in L07 at its listing address: NNTAB=011641, ENNTA=011665, MNJTA=011666,
MNTTA=011713, RNTTA=011745, 5NTTA=011763, MNCTA=011773, RNCTA=012042. So this is a `"X` block that is on with X
not a mark (if the marks file lists every mark, which is NOT VALIDATED). So the problem is wider than `-`.

## 3. What ND's listing shows

The listing's addresses are MAC's, not NPL's. A use of the 3-word build macro (`*NNC04, CNVBYADR`, line 15618)
moves the address 022730 to 022733, and NPL cannot know a MAC macro's size.

`listing-regions.py` walks every `*"` line in s3vs-4.symb (run: `python3 listing-regions.py s3vs-4.symb`).
Of 407 regions with an expression, 366 have a higher address at the next `*"` line. The 30 the script prints as
"flat" are declarations (`SYMBOL`, `DISP`, `INTEGER ...=?`), `@DEV`/`@EOF` unit boundaries, labels, or ends where the
next `*"` sits in another unit. The first body line of all 30 was read, and 4 (lines 614, 29896, 32108, 44482)
were opened in full: 32108 (`CLPUT`) does move from 074770 upward, and its next `*"` is in another unit. No region with code words is shown with a standing
address. So in ND's own build of this listing, every `*"` block whose size can be seen was assembled, including the
`-8BACS` and `8BACS` blocks of CC-P2-COMMON and PH-P2-OPPSTART. Either ND's assembler put out all of them, or its
listing leaves out skipped text (manual example step 7: a false region is "not assembled (printed)"). Which of the two
it is was not decided.

## 4. The assembler ND used: DMAC-1915

- The generation job that wrote `(AUX)S3VS-4:SYMB` (this listing) sits as left-over text inside
  `DMAC-1915G:BPUN` (WSL `~/lc2-work/root/BPUN-FILES/`, parity bits removed, `strings`). The text there, in order:
  `)9ASSM TERM,,(AUX)BPUN-04-A:BPUN`, `)BPUN ZRO`, `)ULIST`, `)9EXIT`,
  `@CONNECT-FILE (AUX)S3VS-4:SYMB,105,WA`, `"LISTZ`, `)9ASSM (SINTRAN)PIT3-OBJ,105`, `"-LISTZ`, `)LIST`,
  `)SYSDF`, `)9ASSM (SINTRAN)FILELIST,0,0`, `)SYSDF`, `)9ASSM (SINTRAN)ESLIST,0,0`, `0<98END`,
  `XS3=XSPT3; XD3=0; ...`, `)9MOVE XS3 XD3 XN3`, `XD3<XD3+XN3`, `)9READ (AUX)NNET-04-S:BPUN`, ...
- `)SYSDF`, `)ULIST`, `)BPUN`, `)9MOVE`, `)9READ` and the `<` operator are used there. FMAC has no `)SYSDF` (NK08) and
  ignores `<` (NK07).
- The listing itself uses `<`: line 13468 `DMCLT<DMECT-1`, line 48115 `PTABL<PTABL 27`. FMAC would give the wrong
  value there, with no message.
- DMAC-1915E's own binary still holds pieces of its source: `"MACM+MACF+SYSUL+MACD`, `%FOR SYSTEM DEFINITION MODE:`,
  `%SEARCH UNDEFINED TABL`, `%NOT REFERENCED, NEGLECT EQL.DEF.`. So DMAC is built from the MAC source with its own
  marks (MACD), and in system definition mode it skips a `NAME=value` when NAME was never referenced.
  How that mode, or DMAC in general, treats `"` was not read.
- DMAC-1915F:BPUN is on the oracle pack (`BIGDISK0-K-100.IMG`, entry 0016). The pack also has MAC-1415C, F32-MAC-1628C
  and F32-FMAC-1920C. Only FMAC-1408D was run here.

## What stays unknown

- Which rule produced the all-on result. DMAC's `"` handling: GUESS, NOT VALIDATED. A build step that rewrote the
  text (taking `*"` lines out) is also GUESS, NOT VALIDATED: no such file or step was found
  (docs/measurements/nd-build-files-search-2026-12-26.md). The listing is another build of L (NDInsight `SINTRAN/NPL-SOURCE/README.md`: "other options than the L07 system").
- Whether the listing prints skipped regions at all.

## 5. The same probes through DMAC-1915F (measured 2026-12-27, evening)

`tools/oracle/npl-oracle.sh` now takes `ORACLE_ASM=MAC|DMAC` (default MAC). It is one path: the MAC stage sends `MAC`
or `LOAD-BINARY (SYSTEM)DMAC-1915F`, and the rest is the same. Run:
`ORACLE_MAC=2 ORACLE_ASM=DMAC tools/oracle/run-probes-npl.sh <files>`. DMAC files in `probes/` are `NAME.dmac.log`,
`NAME.dmac.brf`, `NAME.dmac.groups`. The FMAC files are `NAME.log`, `NAME.brf`, `NAME.groups`.

DMAC does not hang. It prints `* DMAC-1915F *` and `MAY 22, 1984`, then assembles. After `)9TSS` it ends with
`ERROR 00 AT 136735; ILLEGAL MONITOR CALL` / `133`. That is after the object file is written (the BRF is complete in
every probe). Which MON call it is (133 as printed) and why the pack's SINTRAN refuses it were not read.

| Probe | DMAC against FMAC (BRF groups) |
|---|---|
| NK01-NK06 (mark rules) | the same words |
| NK07 `P1<P1+4` | the same: SAA 1, so in DMAC too `<` does not give P1 the value 5. What `<` does was not found |
| NK08 `)SYSDF` | the same words; DMAC gives 0 diagnostics where FMAC gives `WHAT? SYSDF` |
| CCB01 / CCB02: a copy of CC-P2-COMMON lines 4-47 compiled by our npl (`CCB01.npl`), with `JMP 8BACS` first | the same. With 8BACS a mark, both `-8BACS` blocks are off in both assemblers: no `LDX I (XBCKT`, and no `,0001=*` / `EXIT` after the 8BACS block. CCB01 has no `"` after the last `"-8BACS`, so the rest of the file is skipped and both give `I/O-ERROR` / `NO SUCH PAGE` at 000070. CCB02 adds one `"` before `)LINE`: 0 diagnostics in both |
| CCN01 (the same text without `JMP 8BACS`) | the same in both |
| MKB01 (tests/npl/probes), MM04 (tests/mac/mark) | the same in both |

**So DMAC-1915F handles `"` exactly as FMAC-1408D does.** The assembler does not explain B50. DMAC-1915G (the copy
holding the S3VS-4 job) was not run. Whether it differs from 1915F: NOT VALIDATED.

The default path is unchanged: FMAC's MM04 groups equal `tests/mac/mark/MM04.groups`, and FMAC's MKB01 BRF is
byte-equal to `tests/npl/probes/MKB01.brf`.

What is left as possible causes, all GUESS, NOT VALIDATED: L07's text had different `"` lines than this listing
(the listing is another build, section 1). Or ND's build changed the marks between program units in a way not seen
in this listing. Or it used DMAC-1915G or another assembler.

## 6. DMAC-1915G, and CC-P2-COMMON's labels against L07 (measured 2026-12-27, late evening)

### DMAC-1915G is not a program that can be started

- Taken from the L07 floppy `250305L07-XX-03D` (archive `images/0eb417301143394ee8c3a45609cc442d/`, unpacked in memory
  into the session's temporary folder; the unpacked image's md5 is 0eb417301143394ee8c3a45609cc442d, the catalogue's).
  `ndtool -x -F SYSTEM/DMAC-1915G:BPUN`: 57476 bytes, md5 fb303fb06bb224dddd741d6db50b4915. That is the catalogue's
  size and the same bytes as WSL `~/lc2-work/root/BPUN-FILES/DMAC-1915G.BPUN`.
- `tools/oracle/npl-oracle.sh` takes `ORACLE_ASM=BPUN` with `ORACLE_ASM_BPUN=<host file>`. It puts the file on the
  image copy as the user's `NAME:BPUN` with `ndtool --put` (no parity change) and starts it with `LOAD-BINARY NAME`.
  This goes through the same MAC-stage path as MAC and DMAC. The copy on the image was read back: the md5 is the same.
- `LOAD-BINARY DMAC-1915G` answers `END OF FILE`, then `@` (`probes/NK04.dmacg.log`, `CCB02.dmacg.log`,
  `MKB01.dmacg.log`). No assembler runs, so there is nothing to compare.
- Why: the file is one block at 064000B, 070000B words, with no start address. The preamble is 63 NUL bytes, then `!`
  (docs/measurements/nd100-compilers-shell-2026-11-30.md section 2). ND-60.062.01D section 4.2.4.7, as that page
  cites it: DMAC is SINTRAN's segment 7, called as a subroutine by the command routine. The same END OF FILE was
  measured on a real-SINTRAN boot (docs/measurements/applications-table-2026-12-27.md, the row of 11 BPUN files).
  ND's own TCP install mode file (`DEFINE-TCPP-D02:MODE`, user TCP-IP) runs it as the SINTRAN command `@DMAC`
  (`)RESSM`, `)CLEAR`, `)CLOAD S3PATCH`, `)SYSDF`, `)9ASSM SYMBOL-1-LIST` ...). So 1915G is the assembler built into
  SINTRAN, and it changes the running system's memory.
- `@DMAC` typed as the oracle user NPC: `PROTECTED COMMAND` (tried once, then the setting was taken out of the script
  again). Running it as SYSTEM would assemble into the running SINTRAN of the image copy, and that was not done.
  The `@DMAC` on that pack is the K pack's own segment 7. That is not the 1915G file.
- So whether 1915G treats `"` as 1915F does is still NOT VALIDATED.

### CC-P2-COMMON: every label against L07 (`label-offsets.py`, read only)

`python3 label-offsets.py <NDInsight>/SINTRAN/NPL-SOURCE/NPL/CC-P2-COMMON.NPL <NDInsight>/SINTRAN/NPL-SOURCE/SYMBOLS/L07`
prints every code label with L07 value minus listing address, and every `*"` line where it falls.
50 of 51 labels have offset 0, from GETDATAFIELD (017307) to MTCLD (022100). The one that differs is VDMAC, the last
label: listing 022120, L07 022137 (+017). Why it differs was not read.

The regions that hold code between two labels with offset 0. Marks are from `SYMBOLS/L07/LIBRARY-MARKS.SYMB.TXT`.

| `*"` line (unit line, address) | Name a mark in L07? | Words in the region | In L07? |
|---|---|---|---|
| `"-8BACS` (18, 017332) | yes | 2 | yes |
| `"8BACS` (38, 017351) | yes | 16 | yes |
| `"-8BACS` (45, 017371) | yes | rest of GBPIUSINDX | yes (9GTLOGDV offset 0) |
| `"-BADAD` (388, 020271), open to line 547 | yes | 433B (020271-020724: FILUS, GETFUDSEG, SVRBLK) | yes |
| `"-8RFAC` (547, 020724), open to line 625 | yes | 214B (CHLAM, COLAM, CLLAM) | yes |
| `"8UDMA+8VICO`, `"8NSDB`, `"8DLP1+...`, `"8XMSG`, `"8CXHD+...` | yes (8VICO is not, `+` is OR) | various | yes |

So in this one unit, every `-NAME` region with NAME a mark is in L07: three of them, the biggest 433B words. Under the
rules measured on FMAC and DMAC-1915F (sections 1 and 5), all three would be left out. No region in CC-P2-COMMON is
measurably left out of L07.

## 7. `@DMAC` as SYSTEM on the image copy (measured 2026-12-27, night)

- What the manuals say. ND-60.128.5 (`@DMAC`): "special version of the MAC assembler used for patching or debugging
  RT-programs. Also used for patching of SINTRAN segments"; users SYSTEM and RT only. The operator handbook
  ND-30.003.7 section 12.3: DMAC is loaded onto a segment at a cold start; it patches any segment of a segment file,
  and `)CLOAD <segment>` picks the segment it works on. Neither text says how DMAC writes an object file.
- Run: `ORACLE_MAC=2 ORACLE_ASM=SDMAC ND100_USER=SYSTEM`, one boot per probe. With several probes in one boot, SYSTEM's
  file limit is reached at the second probe (`ATTEMPT TO CREATE TOO MANY FILES`). The script sends `DMAC` where it
  sends `MAC` otherwise, which is one more value of the existing setting, not a second path. No `)CLOAD` was given.
- Which DMAC: the pack boots `SINTRAN III - VSX/500 K` (session log), and `@DMAC` prints `* DMAC-1915F *` /
  `MAY 22, 1984`. So the built-in DMAC of this K system is 1915F, the same version as the file run in section 5.
  DMAC-1915G (the L07 floppy's) is not on this machine's segment 7.
- Result for NK04, CCB02 and MKB01: `**** 000000 DIAGNOSTICS ****`, and `)9TSS` returns to `@` with no error. The
  object file `NAME:BRF` is created with **0 bytes** every time. So the built-in DMAC puts no words in the object file.
  Where the words went (the current segment, or memory) was not read. There is nothing to compare with FMAC.
  Logs: `probes/NK04.sdmac.log`, `CCB02.sdmac.log`, `MKB01.sdmac.log`.
- Memory: whether this patched the running SINTRAN of the image copy is NOT VALIDATED. The copy was thrown away. My
  emulator was stopped by the script, by its PID, and none was left running.
- Comparing these words needs DMAC's own display after `)9ASSM` (for example `0/` to read a cell). The script has no
  step for commands after the assembly, and that would be a second code path, so it was not added.

## Next step (not done here)

Read DMAC's words back with a step after `)9ASSM`. The other way: install DMAC-1915G as segment 7 on a throwaway copy
of the L07 lane. Either needs an owner decision (section 7). Older note: DMAC-1915G can only be run as SINTRAN's own `@DMAC`, logged in as SYSTEM, and that writes into the running SINTRAN's
memory. Proposal: `@DMAC` on a disposable image copy, as SYSTEM, assembling NK04 into a BRF only. This needs a check
first that `)9ASSM SRC,,"OBJ"` in DMAC does not also put the words into memory. NOT VALIDATED.
