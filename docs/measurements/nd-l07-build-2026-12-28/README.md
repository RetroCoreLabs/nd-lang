# How was L07 built? B50 follow-up (measured 2026-12-28)

Question (B50, `docs/measurements/nd-l07-both-blocks-2026-12-27.md` and `nd-l07-marks-2026-12-27/`): L07 holds the
code of both `"NAME` and `"-NAME` regions, but the real MAC (FMAC-1408D) and DMAC-1915F leave a `"-NAME` region out
when NAME is a library mark. How did ND's build get both?

Short answer: **the cause is still not found**, but it is narrowed down. What is new:

1. **The version J build shows the same thing as L.** It is the one build where the log, the listing and the symbol
   table all come from the same run (NDInsight `SINTRAN/NPL-SOURCE-2`). So B50 is not something special about L07.
2. **The real assembler's listing (`)9SLPL`) leaves out skipped regions, and prints a `"` at the start of the line
   where skipping ends** (measured on FMAC-1408D). ND's J and L listings print every region's text, and they have
   that `"` after almost every `*"` line. So in ND's builds, skipping started at almost every conditional line and
   ended again at once, before the region's code. The code was then assembled.
3. Three ways it could have happened were tested on the real NPL + FMAC/DMAC-1915F and **ruled out** (section 3).

## 1. What the archive and the documents hold

- Software archive (`catalog-search.py`, read only). Floppies for L07: `250305L07-XX-01D` (MACM-1718L:BPUN, SINTRAN-L-1:DATA),
  `-02D` (SINTRAN-L-2:DATA), `-03D` (NEW-SYSTEM:PROG, DMAC-1915G:BPUN, F32-FMAC-1920C:PROG, F48-FMAC-1408D:PROG,
  the symbol lists, LIBRARY-MARKS:SYMB, XMSG files). **No build files**: no GEN-LIB, SIN?-GEN, MACROES, PIT3-OBJ,
  SEMCHK, BPUN3, S3VS or BOUT file is on any of the 1145 floppies.
- Assemblers in the archive: DMAC-1915 (2 floppies, 1984/1987), 1915D (1981), 1915E (1982-86), 1915F (1984-88),
  1915G (only on the L07, M05 and M06 `-03D` floppies, 57476 bytes, the segment form that cannot be started,
  `nd-l07-marks-2026-12-27` section 6), DMAC-SEGMENT:SEGM (volume FLOPPY-SINTRAN, 1985), F32-FMAC-1920B/C,
  F48-FMAC-1408D, F32-MAC-1628C. **NOT VALIDATED:** whether DMAC-SEGMENT:SEGM is a 1915F or another version.
- The only real build log is version J's `BOUT-6.SYMB` (SI-GEN, 8 October 1985). Its listing is `S3VS-6.SYMB`. What
  it shows:
  - Marks are set by MAC lines at 175777 that name them (`175777/000000  8REST MAGTP 8ECBR ...`). Then
    `)9ASSM (SINTRAN)GEN-LIB,1` prints `"MARK;` lines for marks that are set, and none for 8BACS or 8N500 (which are
    not marks). GEN-LIB itself is not available, so it is NOT VALIDATED that it has lines for those two that were left out.
  - The NPL parts come as files ready to assemble ((SINTRAN)OB2, OB32, PIT3-OBJ, ...). They are assembled with
    `)9SLPL` and the listing goes to file 105 (`@CONNECT-FILE (AUX)S3VS-6:SYMB,105,WA`).
  - The assembler is `@FMAC`, and it prints `- MACF -`. The pieces are joined with `)9READ`, `)ULIST`, `)SYSDF` +
    `)9ASSM ...LIST`, as the MAC manual says (ND-60.096.01, appendix C.1.1.2).
  - The MAC command `?` (it prints the undefined symbol table) is run after the driver assemblies. Its output still
    has 8IOAC, 8RON, BADAD and 8XON, so they are marks at that point.
- The MAC manual, section 4.2.10.5: `)9SLPL` needs NPL to be run with `@DEV INPUT, OBJECT, OBJECT`, so that each
  source line comes into the object file with a `%` in front of it.

## 2. The J build has the same thing as L07

`j-regions.py` takes every `*"` line in S3VS-6 and works out its value from the marks in the `?` list. **That list is
the table at one moment of the run**, so the value for each region is only an estimate. It also measures each
region's size from the listing addresses.

| Value under the measured rule | size 0 | size > 0 | not measurable |
|---|---|---|---|
| false | 69 | **104** | 16 |
| true | 14 | 73 | 1 |

Two examples that can be read from the evidence directly:

- **`*"-8IOAC`** (S3VS-6 line 8311, unit CDR3). 8IOAC is in the mark list at 175777 and in the `?` output. The region
  holds the accounting code of BIOACCOUNT, 072371-072437. The run's own symbol table has `BIOAC=072371` followed by
  `XWT05=072452`, so those words are in that build.
- **`*"8N500`** (line 10720, 160B words) in a VSE system. 8N500 is in neither list.

## 3. Ways it could have happened, tested on the real compilers (ND-100 oracle lane, one boot per run)

The probes are in `probes/`, with outputs `run*/`, `mac*/`, `slpl-*/`, and BRF groups `MAC-*.groups` / `DMAC-*.groups`
(read with `docs/measurements/nd-source-shifts-2026-12-26/brfgroups.py`).

| Idea | Probe | Result |
|---|---|---|
| Listing and object written into one file, as ND's build did | LZ1, LZ2, LZ3 (`run-npl-combined.sh`) | real NPL-1896D: `@DEV ,"X:MAC",X:MAC` gives the combined file, with `% <source line>` before each line's MAC text. `"X","X"` gives the listing only. LZ3 (two files) is the control |
| The combined file changes what MAC skips | LZ2N/P, LZ4N/P (CC-P2-COMMON lines 4-47 + `JMP 8BACS`, with and without `)9SLPL`), LZ5M (two-file control) (`run-mac-combined.sh`) | **ruled out**: FMAC-1408D and DMAC-1915F give the same words for the combined and the two-file text. The `-8BACS` blocks are left out. LZ5M is equal to CCB02 (our npl), so the real NPL and ours give the same object for this text |
| A `"` inside a listing line (an NPL quoted name such as `"9LTBP"`) ends the skipping early | LZ6, LZ8, LZ9 (N = combined, C = the same text with the `%` lines taken out) (`run3-mac.sh`) | **ruled out**: N = C on FMAC and DMAC. The skipping goes on past quotes inside `%` lines |
| A different assembler (DMAC-1915G) | - | not run: it cannot be started as a program (`nd-l07-marks-2026-12-27` section 6) |
| Each segment assembled twice with different marks, then joined | - | **ruled out by the addresses**: in CC-P2-COMMON, 50 of 51 labels have offset 0 against L07, and the `-8BACS` (2 words), `8BACS` (16) and `-8BACS` blocks come one after another in one layout. One assembly with 8BACS on or off cannot give that layout, and neither can two assemblies joined together |
| No mark ended before CC-P2-COMMON | LZ7 (no `JMP 8BACS`) | the same as CCN01: `-8BACS` on, `8BACS` off. So L07's pattern (all on) does not come from any one state of the mark either |

### What the real listing shows (`run-slpl.sh`, FMAC-1408D, `slpl-MAC/`)

The NPL source sends listing and object to NAME:MAC (`@DEV ,,"LZTn:MAC"` then `@DEV ,NAME:MAC,NAME:MAC`) and asks
for `)9SLPL` with a `*` line. Then MAC assembles it with a listing (`LZ10.LST`, `LZ12.LST`, `LZ13.LST`):

- A skipped region is **not printed**: not its lines, and not its closing `*"`. LZ10: after `*"-8BACS` the next
  printed line is `"000003   *"8ZZZZ`.
- A `"` comes first on the printed line **only where skipping ended**. A true conditional, and the closing `*"`
  after a true region, print no `"` (LZ13: `*"8BACS` / `A:=2` / `*"` / `A:=3`, no quote. After `*"-8BACS`, the next
  line is `"000005   A:=5`).
- LZ12 (CC-P2-COMMON, 8BACS a mark) prints `000034 *"-8BACS` / `"000034 EXIT`. ND's L listing has, at the same place,
  `017332 *"-8BACS` / `"017332 X:=XBCKTAB(A)` / `017334 *"` / `"017334 EXIT`.

Counted in ND's listings: in S3VS-6 (J), 346 of the 349 `*"` lines have a quoted next line. In s3vs-4 (L), 441 of
558 do. 117 do not, among them `*"8CP55`, `*"-BADAD`, `*"-8RFAC`, `*"8XMSG`.

**What this proves (with the FMAC listing rule):** in ND's builds, at almost every NPL conditional, the assembler
started skipping and stopped again at once, before the region's text. That text was then printed and assembled.
The ones with no quote behave like true conditionals. So ND's build did not turn the regions off: they were all
assembled, as B50 and the J17 `@LIB` result (`npl-j17-listing-build-2026-12-21.md`) both found.

**What it does not prove:** what made the skipping end at once. Possible causes, all GUESS, NOT VALIDATED:
- the build's NPL wrote something else after each `*"` line, for example a line that starts with `"`;
- MACF-1985 / DMAC-1915G end skipping on a different character than FMAC-1408D;
- the (SINTRAN) object files were changed after the NPL run.

DMAC-1915F cannot check the listing rule: with `)9SLPL` it stops with `ERROR 24 AT 53; ILLEGAL INSTRUCTION`
(`slpl-DMAC/LZ13/mac.log`).

## Next concrete step

Find out what one of the (SINTRAN) NPL object files looks like after the `*"` line: OB32, PIT3-OBJ or MRES-*. This
is the text MACF assembled. None of those files is in the archive (section 1). Where to look next: the disc images
outside the floppy catalogue (`BIGDISK0-K`, the M packs, the backup volume that held BOUT-6 (NDInsight `SINTRAN/NPL-SOURCE-2/README.md`)), searched for user
SINTRAN files of type :SYMB / :MAC that contain `% *"`. If one is found, assemble it with FMAC-1408D and compare the
listing with S3VS-6.

## 4. Search for ND's NPL object files on disc images outside the catalogue (2026-12-28)

`npl-output-search.py` opens every `.img/.ndfs/.ima/.dsk` under the given folders read only and lists (a) files
named like build files (OB*, PIT3*, MRES*, BOUT*, S3VS*, GEN-LIB, SIN?-GEN, MACROES, SEMCHK, BPUN3, *-OBJ) and
every file of users S-S-* / SINTRAN*, and (b) text files (:SYMB :MAC :NPL :TEXT :LIST :OUT :DATA, up to 8 MB) whose
text holds `% *"` or three or more lines that start with `*"`. RetroCore folders and the floppy archive are skipped.

Run on D:, E:, F:, G: (Windows python): **1800 images opened, 2045 refused** (1985 "not NDFS", 56 IndexError,
4 out of memory - all four are Raspberry Pi / Amiga card images). Run on WSL `~/repos` (WSL python3, the
`\\wsl.localhost` path gave no images from Windows): **122 opened, 186 refused**. This covers the K packs
(`BIGDISK0-K*.IMG` on D: and in nd100x), the oracle pack `nd100x/BIGDISK0-K-100.IMG`, the M packs and the
D:\ND\Frode backup images.

Result: **no ND NPL object file was found.**
- Name hits: `(SYSTEM)BOUT:TXT` (2048 bytes) on the K-100 / K-5000 / B05 / D02 packs is all spaces.
  `(LAW)OB1-*` (F:\Prog\Gandalf), `(N500-USER-TEST)OBJ:NRF`, `(DUNGEON)OBJCTS:FTN` are other programs.
  No S-S-J, BOUT-6 or S3VS file on any image.
- Content hits: only `F:\RC\RonnyTest\TCP-M\WD0-TCP.IMG`, user NPL, 17 files. They are NDInsight's own split
  files (`SINTRAN/NPL-SOURCE-2/NPL-CLEAN/*.NPL`, byte-equal after line ends, checked on 07-SINB-X and
  22-WINCHESTER-RES), put on that pack by a tool (creation date 0). Not a new source. They worked as the
  positive control for the content test.
- Where BOUT-6.SYMB came from: NDInsight `SINTRAN/NPL-SOURCE-2/README.md` says only "a backup volume"; its git
  history starts at a squash merge (0bd8c8fb). No image holding BOUT-6 was found in this search. NOT FOUND.

**One real sample of ND's NPL object text is already in S3VS-6.** Where a file's text is listed before its
`)9SLPL` line, the listing prints the object text raw. In the WINCHESTER:NPL head (S3VS-6 lines 18386 and 19090):

```
147000  % *"8WDIS+8WDIM+8ZWDI
147000  "8WDIS+8WDIM+8ZWDI
147000  %
147000  % *)9SLPL
147000  )9SLPL
```

So in ND's build, NPL wrote a conditional as the `% *"...` source line followed by a MAC line `"NAME...`. That is
the same form the real NPL-1896D writes (`tests/npl/probes/E05-QQQ-END.npl` `*"8X` gives `"8X` in
`E05-QQQ-END.mac`). It is the only `% *"` pair in S3VS-6 (2 of 233 `% ` lines; the rest are MAC comments), and it
comes before `)9SLPL`, so it does not show what came after a conditional inside a listed region.

Next: the object text after `*"` inside an `)9SLPL` region is still not in hand. Left: the backup volume that held
BOUT-6 (ask whoever exported it; not on any image on D:/E:/F:/G: or WSL), and the 2045 refused images
(`--show-failures` list in the run output) if any of them is an ND pack in another format.

## 5. DMAC-1915G run: it is the lane-2 L system's own segment 7 (measured 2026-12-28, evening)

The file is not needed. The lane-2 pack (`ND5000.IMG`, boots `SINTRAN III - VSX/500 L`, `GENERATED: 09.34.00 16
DECEMBER 1988`) already has DMAC-1915G as segment 7. Logged in as SYSTEM, `DMAC` prints:

```
* DMAC-1915G *

JULY 22, 1988
```

(`probes/sdmacg-LZ2N/transcript.txt`). So DMAC-1915G:BPUN on the L07 floppy is the segment-7 content, not a program;
installing it was not needed. **NOT VALIDATED:** that the floppy file's bytes are equal to this segment 7.

Run: `run-lzd.sh OUT-DIR NAME`, one boot per probe on a private pack copy (`tools/image/lane2-commands.sh`,
`ND_WORK_USER=SYSTEM`): `DMAC`, `)9ASSM NAME:MAC,1,"NAME:BRF"` (listing on the terminal), `)9TSS`. Unlike the K
pack's 1915F (section 7 of `nd-l07-marks-2026-12-27`, 0-byte BRF), 1915G writes a BRF. Every run: `**** 000000
DIAGNOSTICS ****`. `cmp-lzd.sh` compares the BRF groups (`probes/DMACG-NAME.groups`) with FMAC-1408D and DMAC-1915F:

| Probe | BRF | Same words as FMAC-1408D | Same as DMAC-1915F |
|---|---|---|---|
| LZ2N (`JMP 8BACS`, then `"-8BACS` / `"8BACS` / `"-8BACS`) | 140 bytes | yes | yes |
| LZ2P, LZ4N, LZ4P, LZ5M, LZ6N, LZ7N, LZ8N, LZ9N | 134-340 bytes | yes, all | yes, all |
| LZ12S, LZ13S (the FMAC `)9SLPL` texts) | 340, 152 bytes | no FMAC BRF kept to compare | 1915F stops on `)9SLPL` |

LZ2N's words: `SAA 1`, `JMP`, `SAA 3`, `SAA 5`. `A:=2` and `A:=4`, the two `"-8BACS` regions, are left out, the same as
in FMAC and 1915F.

`)9SLPL` (which 1915F refused with `ERROR 24`) runs in 1915G. Its listings of LZ12 and LZ13 are equal to FMAC-1408D's
`slpl-MAC/LZ12/LZ12.LST` and `LZ13.LST` line for line (one empty line more at the end). LZ12 prints, as FMAC does:

```
000034   *"-8BACS

"000034           EXIT
```

**Result: DMAC-1915G handles `"` and `"-NAME` exactly as FMAC-1408D and DMAC-1915F do.** The L07 assembler does not
explain B50: with these texts it leaves the `"-NAME` regions out. What is left from section 3: the build's NPL
wrote different text after each `*"`, or the object files were changed after the NPL run (both GUESS, NOT VALIDATED).
MACF-1985 (J's assembler) was not run; it is not in the archive (section 1).

Next step: the object text after a `*"` inside an `)9SLPL` region (section 4), still not in hand.

## Files

- `catalog-search.py`: catalogue search (WSL python3, read only).
- `j-regions.py`: the J region table in section 2.
- `run-npl-combined.sh`, `run-npl-combined2.sh`, `run-npl-combined3.sh`: real NPL runs.
- `run-mac-combined.sh` (usage `MAC|DMAC <out> <files>`), `run3-mac.sh`: assembler runs.
- `run-slpl.sh` (`MAC|DMAC`): listing runs.
- `npl-output-search.py ROOT...`: the image search in section 4 (read only; needs PYTHONPATH to ndfs-py/src).
- `run-lzd.sh OUT-DIR NAME`, `cmp-lzd.sh WORK-DIR`: the DMAC-1915G runs in section 5 (lane-2 pack, WSL); outputs in
  `probes/sdmacg-NAME/` and `probes/DMACG-NAME.groups`. `probes/LZ12S.mac`, `LZ13S.mac` are copies of
  `slpl-MAC/LZ12/LZ12.MAC` and `LZ13/LZ13.MAC`.

All are run from the repository root through `tools/oracle/npl-oracle.sh`. Each run starts its own nd100x and stops
it by its PID.
