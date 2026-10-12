# The NDInsight file-format documents, checked against our measurements and the real files

Written 2026-10-12.

**Next:** the owner reads section 4 (the doc bugs) and says which corrections go into the NDInsight
repository; the todos for `PLAN.md` that this review gives are in section 6 (`PLAN.md` was not touched).

## 0. How this was done, and what counts as "checked"

- Every claim called a bug below was tested on real bytes, in order: the objects, programs and
  domains of `tests/nd100-golden`, `tests/bytes/golden`, `tests/ndlink` (the packed real domains),
  the real libraries and domains of the oracle SINTRAN root, and the real BRF, `:PROG`, BPUN and
  `:LINK` files that lie in the NDInsight repository itself. The checking scripts are small and
  were kept outside the repository; each result below says what was counted.
- A claim I could not test on a real file is written "not verified", never "bug".
- Nothing inside the NDInsight repository was changed. The corrections are proposals.
- Names of NDInsight files are written `NDInsight/...` (a sibling repository, not a place on disk).
- "LM nnnn" is a line of the ND Linker manual, as in `docs/ndlink/`.

## 1. The documents, one verdict each

Read in full (13): `NDInsight/SINTRAN/File-Formats/README.md`, `BRF-FILE-FORMAT.md`,
`BRF-GHIDRA-LOADER-HANDOFF.md`, `PROG-FILE-FORMAT.md`, `prog-fileformat.md`, `NRF-FILE-FORMAT.md`,
`DOM-FILE-FORMAT.md`, `LINK-FILE-FORMAT.md`, `HANDOFF-DESC-AND-NRF-STATE-2026-08-11.md`,
`HANDOFF-NRF-LDN-PARSER-BUG-2026-08-11.md`, `NDInsight/SINTRAN/Filesystem/on-disk-format/README.md`,
`NDInsight/SINTRAN/ND500/DOMAIN-INFORMATION-TABLE-SYNTHESIS-2026-07-23.md`, and the BPUN section of
`NDInsight/Installation/Communication/Ethernet/x/stripped/README.md`.

Read in part (4): `DESCRIPTION-FILE-FORMAT.md` (sections 1 to 4 of it; the samples part not),
`NDInsight/SINTRAN/Filesystem/on-disk-format/object-entry.md` (first 140 lines),
`NDInsight/Developer/Workflow/LINKING-GUIDE-500-DEEP-DIVE.md` and
`NDInsight/Developer/ND500/ND-LINKER-PRACTICAL-GUIDE.md` (the places that name control numbers, the
domain layout and COMPRESS; found by search, then read).

Not read: the four `.json` format files, `samples/README.md`, the viewer, the other six filesystem
documents (`boot-sector`, `directory-label`, `extended-info-block`, `page-bitmap`, `user-entry`,
`OBJECT-ENTRY-CARVE-BYTES-32-35`), `ND500-LINKAGE-LOADER-NLL-OVERVIEW`, `CONVERT-DOMAIN-...`,
`LINKING-GUIDE.md`. NDInsight has **no document for a.out or a.out16, and none for symbol files or
listings**: the only search hit for "a.out" is a PLANC manual.

| Document | Verdict |
|---|---|
| `BRF-FILE-FORMAT.md` | Good as a reader's guide: all 1313 units checked parse with its table. Two statements are wrong against real bytes: the checksum (doc bug 1) and, for PLANC-100 F units, where a relative address points (doc bug 2). |
| `BRF-GHIDRA-LOADER-HANDOFF.md` | The reference linker follows the digest, so it carries bugs 1 and 2 over (its `self.pb = self.clc` puts every `LR` word one too high on PLANC-100 F units). Its REF rule (a REF takes its own word) agrees with `docs/be-nd100/brf-decoded.md`. |
| `PROG-FILE-FORMAT.md` | The older operational digest; its own header says it is superseded by `prog-fileformat.md` for the layout. Nothing wrong that the newer file does not already correct. |
| `prog-fileformat.md` | The layout is right in everything but one place: the data-bank-copy word is at byte 0EH (the eighth header word), not 0CH (doc bug 6); and what follows that region is not zero padding (doc bug 7). The "no second header at 20000H" finding is right (checked in 19 two-bank files). |
| `NRF-FILE-FORMAT.md` | The control-byte layout and the control-number table read 246 objects and 12 libraries to the last byte (LDN with its count, as the handoff says). Three rows are wrong or incomplete against the real linker or the real files: END (bug 3), AJS (bug 4), LRF (bug 5). |
| `DOM-FILE-FORMAT.md` | Checked on 15 real domains: header offsets, segment table at 254H + 56 * N, attribute bits 13 and 28, the linked-segment descriptor, FLAGS bits. No bug found. Two points are not in it and are useful (section 3: VERSION/REVISION, LINKLOCK). "Random lock value" is too loose (section 4, unclear 2). |
| `LINK-FILE-FORMAT.md` | Decoded 4a was re-run on the 11 samples: 10 of 10 conform with the cell counts it names (355, 470, 516, 884, 344, 834, 697, 1309, 880, 392) and ascending values. No bug found. |
| `DESCRIPTION-FILE-FORMAT.md` | Not our format (old `:PSEG`/`:DSEG` domains); read sections 1 to 4 only. Not verified against files. |
| `HANDOFF-DESC-AND-NRF-STATE-2026-08-11.md`, `HANDOFF-NRF-LDN-PARSER-BUG-2026-08-11.md` | The LDN story is right: with the count rule, 10 of 12 libraries parse to the end of the file and the other two stop at their EOF group with 8 bytes left over. The DESC parts were not checked. |
| `Filesystem/on-disk-format/README.md`, `object-entry.md` | Spot check on a copy of the ND-PLANC pack: the three entries I looked up (`BRF-LINKER-C01:PROG`, `PLANC-1BANK-F00:BRF`, `PLANC-1BANK-I01:BRF`) have pages at +52, bytes minus one at +56, block pointer at +60 and the type text with its 27H end byte exactly as the document says, and agree with `ndtool -t`. Header byte 90H (the open question in 4.1) is on 50 of 112 entries found, of types DOM, PROG, DSEG, DATA, INST, LOGG, MODE, 47 of them without holes: it is no mark of segment files and none of holes. |
| `DOMAIN-INFORMATION-TABLE-SYNTHESIS` | About the ND-5000 emulation, not a file format. Nothing for this repository. |
| `Ethernet/x/stripped/README.md` (BPUN) | The container layout is right for 12 bank files and for 13 other BPUN files (section 3, fact 6). Seven BPUN files do not fit it (not verified). |
| `LINKING-GUIDE-500-DEEP-DIVE.md`, `ND-LINKER-PRACTICAL-GUIDE.md` | The domain layout numbers (debug at 2000H, link information 202000H, program 402000H, data 602000H, compressed layout at 1000H) agree with `docs/ndlink/measurements.md` section 3. Nothing new. |

## 2. What the NDInsight documents do NOT settle (the open points)

| Point | Result |
|---|---|
| N1 MIS ADD/SUB/MUL/DIV | No new fact. The NRF digest repeats the manual. 0 MIS groups in the 1789 modules of the 12 libraries and in 250 objects. |
| N2 REP with count 0 | No new fact. No REP with count 0 in any real file. |
| N3 common blocks | One pointer: the old linker's real `:LINK` entries for common blocks (section 3, fact 7). Not B01. |
| N4 LRF | Closed already; the NDInsight row is wrong for B01 (doc bug 5). |
| N10 target machine and OS id in BEG | Not settled. Section 3, fact 5, and `BUGS.md` N10 hold what was counted. |
| N14 segment numbers / LINKLOCK | More real LINKLOCK values (fact 5); the default pair stays the owner's decision. |
| N19 REF/DRF/LRF numeric field | Not settled: the NDInsight rows copy the manual. |
| N5, N6, N7, N9, N11, N12, N15 to N18, N20 | Nothing in these documents. |

## 3. New facts we can use

"Affects" names a todo of `PLAN.md` or an entry of `BUGS.md`. Every fact was tested on real files as
said in the third column.

| # | Fact | Where in NDInsight / how checked | Settles, affects |
|---|---|---|---|
| 1 | **`:PROG` header is eight words, not seven.** Word 0 start, 1 restart, 2 bank-1 first, 3 bank-1 last, 4 bank-2 first (`177777` when there is none, then word 5 is 0), 5 bank-2 last, 6 unknown (0 in 53 of 54 files; `177777` in `COS-XFTRA-E02`), **7 data-bank-copy last word** (0 when there is none). Words are big-endian. Bytes 16 to 511 are zero in all 373 of our `:PROG` files (made by the real BRF-LINKER). The image starts at byte 200H; **bank 2 at byte 20000H; the data-bank-copy at 40000H, exactly `word7 + 1` words long** (the last word of that stretch is not zero in 12 of 12 files that have one: `FTP-SERVER-B05`, `FTP-CLIENT-B05`, `FTPRT-B05`, `TELNET-CLIEN-B05`, `TELNET-SERV-B05`, `FTP-SERVER-C07`, `FTPRT-D02`, `PO-PWRFAIL-D02`, `PO-STOP-D02`, `TCPP-D02`, `COS-CONN-TO-E02`, `XMSG-FIDO-L03`). Bank 2 starts at 20000H in all 19 two-bank files with data (duplicates counted), with no second header. | `NDInsight/SINTRAN/File-Formats/prog-fileformat.md` sections 1 to 3, 5. Checked on 373 + 54 files by reading the header and the non-zero stretches. | `PLAN.md` phase 3 todo 9 and phase 9 todo 4 (own `:PROG` writer). Corrects `docs/be-nd100/byte-rules.md` section 4 ("file word = data address + 170000"), which did not say which word count it meant: bank 2 of `PLANC-100-F00:PROG` starts at byte 20000H, file word 200000 octal. |
| 2 | **Length of a `:PROG` made by BRF-LINKER:** the file is `512 + 2 * (bank-1 last - first + 1)` bytes rounded up to a multiple of 2048 in 373 of 373 files; the two two-bank real files (`BRF-LINKER-C01:PROG` 155648 bytes, `PLANC-100-F00:PROG` 169984) are multiples of 2048 too. Other producers do not follow it (11 of the 54 `:PROG` files of the NDInsight repository). Stretches of zero pages between the regions are holes in the file system: `BRF-LINKER-C01:PROG` is 155648 bytes in 44 pages (76 would be needed without holes). | `prog-fileformat.md` 3.4 says the rounding "is not constant"; true across producers, constant for ours. | Own `:PROG` writer: write the same length, so the file is the same file. |
| 3 | **BRF checksum = two's complement of the 16-bit sum** (BEG byte to END byte, S-groups as words): `sum + checksum = 0` in 1313 of 1313 units. `HELLO.BRF`: END group at 7FH is `11 B9 FD`; the sum is 043003 octal and B9FD is 134775 octal. | `BRF-FILE-FORMAT.md` section 5 says `177777`; section 9 fact 2 repeats it. See doc bug 1. | `PLAN.md` phase 3 todo 9 (a.out16 to BRF converter); our `src/brf` reader already does it right. |
| 4 | **A relative address in BRF counts the first word of a unit as 1** (`LR W1` loads `L + W1 - 1`; `AFR W1,W2` patches the word at `L + W2 - 1`): 6133 `LR` words in 370 programs. | `BRF-FILE-FORMAT.md` section 3 table and the handoff's linker say `PB = CLC` at BEG and `W1 + PB`. See doc bug 2. | The question "does a MAC unit count from 1": **not verified** - none of the 373 programs loads a unit without LONGF. Needs a real program file made from a MAC unit. |
| 5 | **Domain header bytes seen in 15 real domains** (13 vendor domains of the oracle root, TRAP2, LEX46). VERSION byte 04H and REVISION byte 05H hold an ASCII letter and a number: 42H, 01H ("B", 1 = B01) in `TRAP2`, `LEX46` and `TEST-REAL`; 42H with FBH in four (`LINKER-B01` itself, `CPU-STAT`, `CONVERT-DOM-A03`, `BM-FILERE`); 61H ("a") with 2 or 3 in six and with FBH in two (`AUTOMAKE-500`, `NC-A06`). FLAGS is F0H in 5 and F8H in 10: bit 3 (trap block valid) is the only difference, and F0H is what B01 writes without SET-TRAP-CONDITION (agrees with `measurements.md` section 3). **MACHINE (07H) and OS_ID (08H) are 0 in all 15.** **LINKLOCK:** `FFFF0000H` in 9 of the 13 vendor domains, a 16-bit number in the upper half in 4 (`973C0000H`, `B0600000H`, `A04A0000H`, `4C3C0000H`), 0 under nd500x; the **lower 16 bits are 0 in every one**, also in the four made on real SINTRAN (`06360000H`, `06350000H`, `08040000H`, `09C40000H`). Segment attribute bit 15 (ROUTINE_VECTOR) is set in 4 vendor domains (`1000A000H`); bit 16 (INSUFF_LOADED) is the bit `measurements.md` section 13 found. | `DOM-FILE-FORMAT.md` sections 2, 5 to 7; read from the first 4096 bytes of each domain. | `BUGS.md` N10 (not settled; counts written there), N14 (LINKLOCK facts written there). |
| 6 | **BPUN container, tested on real files:** a leader of 63 zero bytes (more with a text part), `!` (21H), load address word, word count (0 means 65536), the data words, a checksum word that is the 16-bit sum of the data words, an action word, then zeros. 12 bank files (`ENCOS-SER-B0..B3`, `TCP-SER-B0..B3` B05 and D02: the `!` at byte 63, count 0, all 12 checksums right, action 0000, 61 bytes left after it). 13 more files with a text part (the MAC family `DMAC`, `FMAC`, `F32-FMAC`, `F32-MAC`, `MAC`, and `NPL`, `QED`, `DITAP`, `XMSG-KERNEL` (two files), `XMSG-XROUT`, `COS-TADADM`): the `!` at byte 430 (507 and 920 in two of them), the checksum right, action 0000. **Seven BPUN files (six COSMOS ones: `COS-COSP`, `COS-FAU`, `COS-FSART`, and `BACKUP-SYSTEM-B`) do not match this reading: not verified.** | `NDInsight/Installation/Communication/Ethernet/x/stripped/README.md`, section "Source BPUN container format". | `PLAN.md` phase 9 todo 4 (BPUN writer). |
| 7 | **The old linker's `:LINK` entry is our link-information entry in a fixed 32-byte cell**, with the same flag bits (UDEF 01H, DSYM 04H, DMPF 10H; `1EH` = common block; `11H` = undefined), so `NRF-FILE-FORMAT.md` section 4 (the CW bits) is right for B01 too. A common block entry has its size in the size field (`LOADSTACK` 8000H, `SSTACK` 68000H in `FORTRAN-500-K02.LINK`). NLL's link word is `18000000H` + file position in 8 of 11 samples: that linker also saw its file as segment 3. | `NDInsight/SINTRAN/File-Formats/LINK-FILE-FORMAT.md` 4a; the 11 sample files. | `BUGS.md` N3 (a first real common-block entry, from NLL), `docs/ndlink/link-information-format.md` section 12. |
| 8 | **Reader facts for an a.out to NRF converter** (all from real files): in the 1786 END groups of the 12 real libraries only 22 have a checksum (NL = 2); the other 1764 and all 250 PLANC-500 G objects have NL = 0 (no test). BEG has 2 numeric bytes (priority, language: 0 and 2 for PLANC) or 3 (the address length); none has more. AJS has no symbolic field. LRF is carried out like REF. LDN: the numeric bytes are a count and that many raw bytes follow. | `NRF-FILE-FORMAT.md` section 3 (wrong rows: bugs 3 to 5). | `PLAN.md` phase 3 todo 7. |

## 4. Doc bugs (confirmed on real bytes)

Corrections are for the owner of NDInsight to take or leave. Seven confirmed, two unclear.

| # | Document and section | What it says | What the real bytes show | Proposed corrected text |
|---|---|---|---|---|
| 1 | `BRF-FILE-FORMAT.md` section 5 and section 9 fact 2; `BRF-GHIDRA-LOADER-HANDOFF.md` section 2 rule 2 and 4b | "the stored checksum is the complement, so that `(sum + checksum) AND 177777 = 177777` (one's complement)"; "verified against 348 units" | `sum + checksum` is 0 in 16 bits in **1313 of 1313** units, with the document's own definition of the sum (BEG byte to END byte, control bytes as 8 bits, P-groups as 16, S-groups as 2 or 3 words). It includes both ENCOS files the document names: 174 + 174 units, all 0. `tests/nd100-golden/HELLO.BRF`: END group at offset 7FH is `11 B9 FD`; the sum is 043003 octal, B9FD is 134775 octal, together 200000 octal = 0 in 16 bits. | "The checksum word is the two's complement of the 16-bit sum, so that `(sum + checksum) AND 177777 = 0`." |
| 2 | `BRF-FILE-FORMAT.md` section 3 table (BEG, LR, AFR, ARF, ARR, SRL, INL ...: `W1 + PB`, `PB = CLC at BEG`); `BRF-GHIDRA-LOADER-HANDOFF.md` 4a (`self.pb = self.clc`, `LR` stores `ws[0] + self.pb`, `AFR` patches `ws[1] + self.pb`) | A relative address is added to the load address of the unit's first word. | For PLANC-100 F units linked by BRF-LINKER, the word is `L + W1 - 1`: `HELLO.BRF` `LR 1` (offset 27H, `02 00 01`) is loaded at address 476 and the word at `HELLO.PROG` byte 47CH is 0000; `LR 456` (offset 59H, `02 01 2E`) is loaded at 522, byte 4A4H is `01 2D` = 455 octal. 6133 `LR` words in 370 programs agree, none the other way. Not checked: a unit made by the MAC assembler. | "For units made by PLANC-100 F, a relative address counts the first word of the unit as 1: `LR W1` loads `L + W1 - 1` (L = load address of the unit's first word). Not checked for MAC units." In the handoff linker: `pb = clc - 1` at BEG. |
| 3 | `NRF-FILE-FORMAT.md` section 3, END row | "Checksum = sum of all bytes from BEG to END inclusive, ignoring overflow, 2's complement." and "NL = checksum size (0 = no test, 2 = default)" | The stored two bytes are the **plain sum**, not its two's complement: **22 of 22** END groups with NL = 2 (15 different modules: 7 in `PLANC-LIB-F00`, 7 in `PLANC-LIB-B`, 1 in `DEBUGGER-B`; `PLANC-LIB` is the same file as `-F00`), none the other way. `PLANC-LIB-F00.NRF`: BEG at 3895H, END group at 3A07H is `12 80 7F`; the sum of bytes 3895H to 3A07H is 807FH (the two's complement would be 7F81H). Also 1764 of 1786 END groups have NL = 0. (The ND Linker manual, LM 8220, says the same as the digest; `docs/ndlink/measurements.md` section 4 has the rule.) | "Checksum = the 16-bit sum of all bytes from the BEG control byte to the END control byte (the checksum bytes not included), stored in NL bytes, low part kept. NL = 0: no test (what most compilers write)." |
| 4 | `NRF-FILE-FORMAT.md` section 3, AJS row | "BP += signed numeric value (+ symbol value if SL != 0, per Linker-manual revision)" | AJS has no symbolic field. `PLANC-LIB-F00.NRF` offset 38DCH: `61 04` (AJS, NL 1, value 4), then `A1 04` is the next group (ADA). Read with a symbolic field the stream breaks at once (control numbers 34 to 37 octal appear). 53 AJS groups in `PLANC-LIB-F00`, `PLANC-LIB-B` and `COBOL-85-LIB` read cleanly to the end of each file with no symbolic field. The Linker manual's table (LM 8452) gives AJS "N" only. | "AJS: BP += signed numeric value. No symbolic field." |
| 5 | `NRF-FILE-FORMAT.md` section 3, LRF row | "Like REF if the symbol is already defined; if undefined/absent, stores zero instead." | ND Linker B01 has no LRF routine; it sends message 40CH and uses REF. `tests/ndlink/order/N4A.packed` (the real linker's file): `LRF AA` (defined) stores the value `08 00 00 04`; `LRF BB` (never defined) stores `00 00 00 00` at program byte 0AH **and** leaves an entry in the link information (flags 01H, value 0800000AH): the place waits like a REF. One real run, hand-made object; no real file holds an LRF. | "LRF: ND Linker B01 treats it as REF (message 40CH 'LRF NRF control group used'); an undefined name leaves an undefined entry. The manual's 'a zero is written' is the first state of the waiting place." |
| 6 | `prog-fileformat.md` section 2 table (word 6), 2.1, 3.3, 5 (`dbc_last = header[6]`), 4.4 | "The header is 7 words; word 6 (byte offset 0CH) = data-bank-copy last address." | The value is at byte **0EH** (word 7). `XMSG-FIDO-L03.PROG`: bytes 0 to 15 are `8D0D 8D0D 0000 9A52 FFFF 0000 0000 346C`: byte 0CH is `0000`, byte 0EH is `346C`. In 12 of 12 files with a data-bank-copy the non-zero data at 40000H ends exactly at `(word7 + 1) * 2` bytes; byte 0CH is 0 in all 12 and in none holds that length. Word 6 itself: 0 in 53 of 54 files, `177777` in `COS-XFTRA-E02` (not understood). | "The header is at least eight 16-bit words; word 7 (byte offset 0EH) is the last address of the data-bank-copy at 40000H, 0 if none; word 6 is not understood (0 in 53 of 54 files)." The NPL source of `@RECOVER` reads 7 words from block 0; whether the monitor looks at word 7 is not known. |
| 7 | `prog-fileformat.md` section 4.4 (and 3.3) | "The remainder of the 0x7000-byte tail region is zero sector padding." | In `XMSG-FIDO-L03.PROG` (the copy under `NDInsight/SINTRAN/XMSG/`) bytes 40000H to 46FFFH are non-zero in every 512-byte block (56 blocks); the stated length ends at 468DAH, and e.g. bytes 46C00H on read `6A2D 697B 000A 793D`. In all 12 files with a data-bank-copy non-zero bytes follow the stated end (by 512 bytes in 6 files, by 1052 to 2474 in the other 6). What these bytes are is not known. | "Behind the `word7 + 1` words of the data-bank-copy there are more non-zero bytes (up to 2474 in the files looked at); not understood. Do not treat the tail as padding." |
| (a) | `DOM-FILE-FORMAT.md` section 2, LINKLOCK | "Random lock value." | Only the upper 16 bits vary; the lower 16 are 0 in all 17 real non-zero values; `FFFF0000H` is the value in 9 of 13 vendor domains. Unclear rather than wrong. | "A 32-bit lock; in the files looked at the lower 16 bits are 0, and the upper 16 are `FFFF` or a number that differs from link to link." |
| (b) | `DOM-FILE-FORMAT.md` section 10 | FLAGS `F8H` "exactly matching" a converted domain. | Both F8H and F0H occur in real domains (10 and 5 of 15); bit 3 follows whether SET-TRAP-CONDITION was done. Not a bug; add the other value. | Add: "F0H when no trap block was set up". |

### A trap in the files, not a bug in a document

The copies of `XMSG-IN-L03.PROG` and `XMSG-FIDO-L03.PROG` under
`NDInsight/SINTRAN/XMSG/DOC/COSMOS-RE/ENNS0-Startup-RE-2026-07-23/xmsg-L-binaries/` have the same
length and header as the real files but **zero where the data should be** (bank 2 at 20000H of
`-IN-`, the data-bank-copy at 40000H of `-FIDO-`): their md5 differs from the copies in
`NDInsight/SINTRAN/XMSG/`, which have the data. A file taken off a disk by a tool that drops
non-zero pages of a sparse file gives exactly this. Use the copies one folder up.

## 5. Not verified

- Whether a unit made by MAC counts from 1 (bug 2): no real pair of a MAC unit and its program file at hand.
- Whether `LRF` in the real Linker only copies REF in every case (one hand-made run).
- What header word 6 and the bytes behind the data-bank-copy are (bugs 6 and 7); whether the ND-100
  monitor reads word 7 at all.
- The seven BPUN files that do not fit (fact 6; six COSMOS ones and `BACKUP-SYSTEM-B`): the `!` was searched in the first 4096 bytes and no checksum fits.
- `DESCRIPTION-FILE-FORMAT.md`, the segment entry and domain entry offsets: not checked against the 13 samples.
- `DOM-FILE-FORMAT.md` sections 3, 8 and 9 (mother and child references, the `:SEG` header, the name
  pool): no real domain with children, no `:SEG` file at hand.
- The meaning of header byte 90H in an object entry; the other filesystem documents.
- `NRF-FILE-FORMAT.md`: MIS and REP numeric meanings (no real file holds a MIS group; REP only with counts of 1 and up).

## 6. For `PLAN.md` (the owner of that file decides; nothing was changed there)

1. Phase 3 todo 9 (a.out16 to BRF) and the `:PROG` writer: write the checksum as the two's complement
   (fact 3), count relative addresses from 1 (fact 4), and take the `:PROG` layout of fact 1 and the
   length rule of fact 2. Add a unit case that reads the 373 golden `:PROG` headers and checks the length rule.
2. Phase 3 todo 7 (a.out to NRF): END with NL = 0 is what the real compilers write; if a checksum is
   wanted it is the plain sum (fact 8). AJS and LRF as in bugs 4 and 5.
3. The BPUN writer (phase 9 todo 4): layout of fact 6; add a case that reads the 12 bank files of the
   NDInsight repository when it is present. Say that the COSMOS files are not understood.
4. A test with a hand-made BEG with four and five numeric bytes against B01 (settles `BUGS.md` N10), and
   one with a LIB in data mode with a size (starts `BUGS.md` N3).
5. If a real MAC-made program file turns up (the question of fact 4), add its pair to the golden files.
6. Q-list: the NDInsight corrections (section 4) are for the owner; nothing in them blocks a todo.

## 7. Changes made in this repository by this review

- `docs/ndinsight-format-review.md`: this file.
- `docs/ndlink/measurements.md` section 11: the AJS bytes read `61 04`, not `60 04`; the check over 53 AJS groups.
- `docs/ndlink/link-information-format.md`: section 12 (the `:LINK` entry compared).
- `docs/be-nd100/brf-decoded.md` sections 3 and 5: the counts of bug 1 and bug 2.
- `docs/be-nd100/byte-rules.md` section 4: the data bank of `PLANC-100-F00:PROG` starts at byte 20000H.
- `BUGS.md`: N10, N14 and N4 got the measurements above; no entry was opened or closed.
