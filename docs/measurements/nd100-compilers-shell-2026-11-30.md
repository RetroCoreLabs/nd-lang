# ND-100 compilers on the disk images, and where each stops in nd100x shell mode (2026-11-30)

Run by the nd-lang session. Plan step M6 (`src/docs/plan-monitor-calls.md` in the sintranx repository): every native ND-100 compiler runs in
`nd100x --shell`. No real ND hardware: the images were read with the ndfs Python library
(norskdata-ndfs `ndfs-py`, read-only, each image read whole into memory, so the original files
were only read), the programs were run in nd100x shell mode (nd100x 85ed59f with external/ndmonlib
d636a60), and one probe ran under SINTRAN III VSX/500 L on nd100x (lane 2,
`tools/image/lane2-nd100.sh`).

## 1. Where the compilers are

Searched: every `.img`, `.ndfs`, `.ima` and `.dsk` file between 100 KB and 400 MB in the owner's
ND image archive (folders `ND`, `ND-210190`, `ND-211226`, `nd500x`; the paths in the table below
are relative to the archive) and in the WSL folder `~/repos/nd100x` (its pack copies, ND5000.IMG
among them). The search was stopped at the 180-minute limit before `~/repos/nd500x`,
`~/ND100USERS`, `~/ND500USERS` and the development folders: those were NOT searched. Identical images were counted
once. Program types looked at: `:PROG`, `:BPUN` (ND-100), `:PSEG`/`:DSEG`/`:DOM` (ND-500, left out
below). Not found anywhere: an ND-100 PASCAL, SIMULA or COBOL compiler (COB-GEN-C00 is the COBOL
generator, not the compiler).

| Program | Type and banks | One image that holds it (copies found) |
|---|---|---|
| `(SYSTEM)NPL-1896D` | :PROG 1-bank; also :BPUN | `ND/SI1.img` (15 :PROG, 22 :BPUN) |
| `(SYSTEM)MAC-1415C` | :PROG 1-bank, start 177777B; also :BPUN | `ND/c3/Tingo-HDD/raw/tingo_raw_debug.img` (2); :BPUN on `ND/c3/2024/WD0-M.IMG` (21) |
| `(SYSTEM)MAC-1628C` | :PROG 1-bank | `ND/SI1.img` (25) |
| `(SYSTEM)FMAC-1408D`, `FMAC-1920C` | :PROG, see section 3 | `ND5000.IMG`; `ND/SI1.img` (23, 39) |
| `(SYSTEM)DMAC-1915D..G` | :BPUN, no start address (section 2) | `ND5000.IMG`, `ND/110.2/BIGDISK0-M.IMG` and others |
| `MACM-1718K/L` | :BPUN | `ND/cv/BD.IMG` (9) |
| `(SYSTEM)PLANC-100-F00` | :PROG 2-bank | `ND/Mega64/nd120/WD0.IMG` (3) |
| `(SYSTEM)PLANC-100-C` | :PROG 2-bank | `ND/cv/BD.IMG` (5) |
| `(SYSTEM)PLANC-100-A-I01`, `-B-I01` | :PROG 2-bank | `ND/c3/1325.img` (13, 12) |
| `PLANC-100-A` | :BPUN | a floppy, `ND/tingo/8_nd_f0b_nd-10309a.img` (1) |
| `(SYSTEM)FORTRAN-100-G02`, `-F02`, `-E00`, `E-FORTRAN-100` | :PROG 2-bank | `ND/c3/1325.img`, `ND/Frode2/.../SMD0.IMG` |
| `(SYSTEM)FTN-2090I` | :PROG 1-bank; `FTN-2090H/I` :BPUN | `ND/c3/Tingo-HDD/raw/tingo_raw_debug.img` (2) |
| `(SYSTEM)BASIC` (BASIC COMPILER, JANUARY 85) | :PROG 1-bank | `ND/HDD/BIGDISK0-L.IMG` (3) |
| `(SYSTEM)CC-100-A`, `CC-COM-100`, `CC-BRF-100` (ND C for the ND-100) | :PROG 2-bank | `ND/HDD/BIGDISK0-L.IMG` |
| `(USER-ENVIRONMENT)NDP-COMPILER-D`, `-E` | :PROG 1-bank | `ND/SI1.img` (8, 11) |
| `(OTS-PICASSO)PICASSO-COMPILER` | :PROG 2-bank | `ND/c3/2024/c3-recovered.img` (7) |
| `(FLOPPY-USER)COB-GEN-C00` | :PROG 2-bank | `ND/S/COBOL/8_nd_f17b_10535c00-xx-1d_fe.img` (1) |
| `(SYSTEM)GPM-2365B` (macro processor) | :PROG 1-bank | `ND/SI1.img` (20) |
| Linkers: `BRF-LINKER-B00`, `-C01`; `NRL-1935I/J/L` | :PROG 2-bank; NRL 1-bank | `ND/SI1.img` and others |

## 2. DMAC-1915G:BPUN has no start address

Bytes 0 to 62 are NUL, byte 63 is `!`, then load address 064000B, 070000B words (064000B to
153777B), checksum 046101B (the sum of the words checks), action 0. A BPUN made by MAC `)BPUN`
(M2.BPUN) has an octal preamble with `164316/` before the `!`; DMAC's has none, so the file carries
no start address. The shell's 000000B was the loader's default. ND-60.062.01D section 4.2.4.7: DMAC is
SINTRAN segment 7, and command routine XMACD calls it as subroutine MACD; it is not a user program.
Fixed in nd100x 85ed59f: the loader says whether the preamble gave a start (`hasStart`), and
RUN-PROGRAM refuses a file without one by name. Test `load_bpun_tests`.

## 3. FMAC-1408D:PROG (open)

Header words 0 to 3: start 177777B, restart 177775B, bank 1 144304B to 177777B. The bank 1 image
exactly fills the file (512 + 14140 words; SINTRAN's byte count, 28791, stops one byte short of the
last word, so a copy cut at the byte count loses the low byte of word 177777B and the loader
reports it truncated; read the whole pages). Bytes 8 to 511 of block 0 are old text (a mode file:
`@DEV FIL-0,...`, `)9ASSM ...`), so header words 4 and 5 (142526B, 120306B) are not a bank 2
range, and the loader takes the file for a 2-bank program. `FMAC-1920C:PROG` has the same first
four words and 0, 0, 1, 0 after them. Inference, not checked: the program that wrote these files
wrote four header words only.

Start word 177777B and restart word 177775B both hold 125377B, `JMP I *-1` (P-relative, indirect,
no ,B; nd100-dis): the start goes through the word at 177776B (167400B) and B plays no part. An earlier
reading, `JMP I ,B -1`, was wrong (section 17, odd-length-prog-files-2026-12-02.md section 2).
MAC-1415C:PROG starts the same way (header 177777B, 177775B, 145000B, 177777B).

What a :PROG gets from SINTRAN at its start, probe `tools/image/nd100-probes/MONP9.MAC` (stores A,
D, T, X, B, L as its first instructions), under SINTRAN III VSX/500 L on nd100x, one run:

    01 000000 003777 000001 027514 002602 027515        A D T X B L

These registers do not matter for FMAC's start.

## 4. Where each stops in nd100x shell mode

No input given; each run is `RUN-PROGRAM <name>` with the program copied page-exact into a private
root. Every stop is by name, at a call with no ND-100 calling form.

| Program | Instructions | Stops at |
|---|---|---|
| NPL-1896D:PROG | 40326 | 1B InByte |
| NRL-1935J:PROG | 1751 | 1B InByte |
| BASIC:PROG | 497 (printed `- BASIC COMPILER, JANUARY 85.`) | 3B SetEcho (ND-100 form given in ndmonlib 7655d79) |
| MAC-1415C:PROG | 320 | 3B SetEcho (as above) |
| GPM-2365B:PROG | 2 | 4B |
| NDP-COMPILER-E:PROG | 68 | 11B GetBasicTime |
| PLANC-100-A-I01:PROG | 145 | 27B GetRTDescr |
| FTN-2090I:PROG | 2100 | 113B |
| COB-GEN-C00:PROG | 217 | 321B |
| PLANC-100-C, CC-BRF-100, CC-100-A, CC-COM-100 | 26, 21, 21, 21 | 50B (another agent's) |
| FORTRAN-100-F02, E-FORTRAN-100, BRF-LINKER-C01, PICASSO-COMPILER | 882, 122, 115, 102 | 143B (another agent's) |
| PLANC-100-F00:PROG | - | no stop in 30 s: a loop, section 6 |
| FMAC-1408D:PROG | - | loops at its start, section 3 |
| DMAC-1915G:BPUN | - | refused: no start address, section 2 |

The table above is the first run. Second run, nd100x 52d66a7 (ndmonlib c46d229: 1B terminal input,
3B, 4B, 11B and 113B have their ND-100 forms). Stop lines from nd100x, which now also print the
registers at the MON:

| Program | Input on stdin | Stops at |
|---|---|---|
| NPL-1896D:PROG | a four-line NPL source and `@EOF` | 0B: prints `END OF COMPILATION, 0 ERRORS` and leaves |
| NRL-1935J:PROG | `HELP`, `EXIT` | prints its command list, then 321B (no ND-100 form) |
| GPM-2365B, BASIC, MAC-1415C, FTN-2090I | none | 1B: waits for input on device 1B and the input has ended |
| NDP-COMPILER-E:PROG | none | 114B (no ND-100 form; not measured yet) |
| PLANC-100-A-I01:PROG | none | 27B (no ND-100 form; section 5) |
| COB-GEN-C00:PROG | none | 321B (no ND-100 form; section 5) |

The compilers' terminal output has bit 7 set on every byte (even parity), so the shell console showed
it garbled. SINTRAN III sends terminal output with even parity in bit 7 and the terminal shows bits 0
to 6 (ND-60.062.01, TYPRING bit 5TERM); ndmonlib 8ee1177 now clears bit 7 on terminal output unless
8-bit output is set (336B function 12B). Section 7.

## 5. MON calls measured from an ND-100 program (probe MONPA)

Probe `tools/image/nd100-probes/MONPA.MAC`, run by the nd-lang session on lane 2 (SINTRAN III VSX/500 L on
nd100x, `tools/image/lane2-nd100.sh`), one boot per run, 2026-11-30. Result line: case, N (P+1) or S
(skip), then A D T X after the call, octal.

| Case | Call and registers loaded | Result |
|---|---|---|
| 01 | 4B A 0, T 1 | N 000000 000000 000001 000000 |
| 02 | 4B as BASIC: A 1, D 155242, T 22, X 23 | N 000001 155242 000022 000023 |
| 03 | 4B as MAC-1415C: A 2, D 0, T 173016, X 173025 | N 000002 000000 173016 173025 |
| 04 | 4B A 7, X a table, D 5, T 1 | N 000007 000005 000001 000155 |
| 05 | 4B A 12 (not in the manual list) | N 000012 000000 000001 000155 |
| 13 | 4B as GPM-2365B: all 0 | N 000000 000000 000000 000000 |
| 06 | 11B, A 7, X 26 (as NDP-COMPILER-E) | N, A 000000 D 002124: the time as a double word, A high; T and X as loaded |
| 07 | 113B, A the list address | N, A D T X as loaded; the words 46 26 42 11 20 14 3704 |
| 10 | 27B, list (RT description 0, buffer) | N, A 0, T and X as loaded; 26 words written (below) |
| 11 | 27B, RT description address 177777 | no return within 60 s; the case was removed from the probe |
| 12 | 321B as COB-GEN-C00: A 1, D 27, T 0, X 337 | the line printed only `12 S 00000`, then SINTRAN stopped: `System malfunction. Sintran halt in ERRFATAL. L-reg: 072767` |

- 113B: word 0 is the basic time units within the second (46B, below 50), then seconds, minutes,
  hours, day, month and the full year (3704B = 1988). ndmonlib wrote the units since midnight;
  changed in ndmonlib a3fdfab for both CPUs.
- 27B, own program, the 26 words: 000000 001055 000000 001036 000000 000000 042105 000403 000116
  000032 000001 000065 000000 000110 000244 002602 014567 000401 100016 042312 000000 000000 050260
  000000 000000 000000. What each word means is not proven, so 27B has no ND-100 form yet; giving
  these words back as they are would be a fake.
- 321B: the skip return and the SINTRAN halt are from one run. Whether the halt is caused by 321B or
  by the probe's printing after it is not known. 321B keeps no ND-100 form.

Done from these: ndmonlib a3fdfab (11B, 113B), c46d229 (4B; the strategy is set on the own terminal,
as the manual says background programs use the own terminal), NDInsight e3d0064f and 07a41833.

## 6. PLANC-100-F00:PROG: a loop, not a wait

Seen by the nd-lang session with the nd100x DAP trace ring, shell mode. The program runs in 054476B-054517B
for ever: it walks a chain of blocks starting at X = 154023B, and the size word it reads
(`LDA ,X 2`) is 0, so it never moves on. 154023B is above the end of the program's image (bank 2
ends at 045015B), in memory nothing has written. What should have set that block up (a MON call
the program made earlier, or a part of the image not loaded) is not found yet. Open.

## 7. Compilers fed from files and the terminal, compared with lane 2 (2026-11-30 and 12-01)

Run by the nd-lang session. Shell: nd100x `--shell` with a private root (the programs copied page-exact, a
USERS.JSON naming SYSTEM with directory 0 and user 0), input on stdin with LF line ends. Lane 2:
SINTRAN III VSX/500 L on nd100x, user SYSTEM, the same programs and sources put on a private copy of
the pack with `ndtool --put` (text files with `-p`, even parity in bit 7, as SINTRAN keeps text;
binary :PROG files without `-p`). "Byte-equal" means `cmp` of the file the program wrote, taken back
from the pack with `ndtool -x`.

| Program | Input | Shell (nd100x 8f47732 to 86cdf74 of ndmonlib) | Lane 2 |
|---|---|---|---|
| FTN-2090I | `COMPILE FSRC,1,"FOBJ"`, `EXIT` (a 4-line source) | listing, `4 LINES COMPILED . OCTAL SIZE= 43`, FOBJ.BRF 136 bytes | the same; FOBJ.BRF byte-equal |
| GPM-2365B | `Y`, `"GPMOUT"`, `GSRC`, an empty line | GPMOUT.SYMB 25 bytes, then `AMBIGUOUS FILE NAME` | the same; GPMOUT.SYMB byte-equal |
| BASIC | `10 PRINT "HELLO"`, `20 END`, `RUN` | prints HELLO, then BYE | the same (the shell does not echo piped input) |
| MAC-1415C | ` SAA 5`, ` JMP *`, `)9TSS` (terminal) | as lane 2 | - |
| MAC-1415C | `)9ASSM MSRC:MAC,,"MOBJ:BRF"` | stops at 15B (no ND-100 form) | MOBJ.BRF 392 bytes |
| NDP-COMPILER-E | none | 143B, 13B pass; then `'DDBTABLES-D/E   :VTM' FILE DOES NOT EXIST`, `NO ROUTINEERROR HANDLER, ERRETURN=000056B`, leaves | lists the terminal types and asks `What is your terminal type?` |
| PLANC-100-F00 | none | loops for ever before any MON call (section 6, below) | prints its banner, `*`, HELP and EXIT work |

GPM-2365B checks the parity of what it reads: from a file written without parity it printed
`PARITY ERROR. ? INSERTED.` for each byte. That is not a library fault: probe MONPI (below) shows that
SINTRAN's 1B gives a file byte back as it is stored. The first lane-2 runs of NDP-COMPILER-E and
PLANC-100-F00 used `ndtool -p` on the :PROG files, which set bit 7 on the program words; those runs
(`ERROR 24 ... ILLEGAL INSTRUCTION`, `NO SUCH PAGE IN DATA BANK`) are void.

### Probes, ND-100 programs on lane 2 (`tools/image/nd100-probes/`)

Result lines: case, N (back at P+1) or S (skip), then A D T X after the call, octal.

- MONPB, MONPC: 64B WarningMessage for every code 1 to 377B; the texts are ndmonlib
  `metadata/sintran_error_texts.txt`. D holds the code; 0, 400B and 177777B print nothing.
- MONPD: 114B GetTimeUsed: P+1, the time as a double word in A and D (0 17B, then 0 52B), T X kept.
- MONPE: 15B (not in the manual): P+1, registers as loaded, five words written at X:
  100 100 100 104 17. Meaning not known.
- MONPF: 7B ReadBlock and 10B WriteBlock with 76B at 400B words: T the file, A the block, X the
  buffer; skip on success with A, T, X kept; block 0 of a new, empty file 022B; 101B 132B; 1 133B; a
  new file written at block 2 is 3000B bytes long (62B).
- MONPG: 73B SetMaxBytes, A and D the last byte pointer (A high): after a close 62B gives the pointer
  plus one (206B -> 207B, 0 -> 1, 2000B -> 2001B); 101B not open 132B.
- MONPH: 13B ClearInBuffer: T 1 skips; T 0, 777B and 100B give 002B Bad file number at P+1.
- MONPI: 2B to a file opened with access 0 wrote 104B 105B 305B 15B 12B (skip each time); 1B from
  it opened with access 1 gave 104B 105B 305B 15B 12B, then 003B at P+1. A byte comes back as stored:
  no parity is added (105B stays 105B) or checked.
- MONPJ: 321B with the registers COB-GEN-C00 gave it (A 1, D 27B, T 0, X 337B), then MON 0 with
  nothing printed: ` - STACK OVERFLOW AT 000021B`, back at `@`, no SINTRAN halt. The halt of section 5
  case 12 came from what the probe did after 321B. 321B keeps no ND-100 form.

27B: the 26 words of section 5 are the RT description, named in ND-60.062.01 Figure 3.3 (TLNK,
STATE/PRIORITY, DTIM1, DTIM2, DTN1, DTN2, STADR, SEGM, DPREG to DBREG, WLNK, ACTSEG, ACTPRI, BRESLINK,
RSEGM, BITMAP, BITM1 to BITM3, WINDOW); recorded in the 27B YAML. They are SINTRAN's own state of the
program, so the shell has no true value to give; 27B stays a stop.

PLANC-100-F00 (section 6), more found: the loop's `LDA ,X 2` is a data reference, so it goes through
the alternative page table, the data bank (file bank 2, 0 to 045015B). The chain head 154023B is word
027215B of that bank, in a table of addresses 150000B to 155124B, all above the end of the data
bank's image. Under SINTRAN the program runs, so those pages hold something there; in the shell they
are 0. (Solved in section 11: the data bank was loaded from the wrong file offset.) The SINTRAN routine that sets up a two-bank program (2BDBRECOVER) is called in the NPL source
in NDInsight (`SINTRAN/NPL-SOURCE/s3vs-4.symb`) but not defined there. Open.

### ndmonlib calls given ND-100 forms (each: lane-2 probe, YAML in NDInsight and ndmonlib, generated code, tests)

| Call | ndmonlib | NDInsight |
|---|---|---|
| terminal output without the parity bit (2B, 22B, 24B, 32B, 162B, 504B) | 8ee1177 | - |
| 50B OpenFile | d5c51cf | 58e2193d |
| 64B WarningMessage | ecc9e98 | cd193e73 |
| 114B, 43B, 76B, 62B | 3a3e732, a9eb328, 689d6eb, f0fa497 | pushed with them |
| 7B ReadBlock, 10B WriteBlock | 52682ee | pushed with it |
| 73B SetMaxBytes; 7B and 10B registered IN_PROGRESS | 8f47732 | b45ba8e9 |
| 143B ExecutionInfo (split; form measured before) | 3a2413f | cb5e07ef |
| 13B ClearInBuffer | 86cdf74 | 5ea3654e |
| 27B (names of the words, no form) | 5e80fc9 | de52ece7 |

## 8. 117B with a list, the form the C and PLANC compilers read their own :PROG with (probe MONPK, 2026-12-01)

Run by the nd-lang session on lane 2 (SINTRAN III VSX/500 L on nd100x), user SYSTEM. PLANC-100-C, CC-100-A,
CC-COM-100 and CC-BRF-100 read their own :PROG file with 117B and A the address of a list of five
addresses: file number, return flag, buffer, block number, byte count. The count is two words in
the manual (NoOfBytes LONGINT). MONPK showed that SINTRAN takes the first word as the count in
16-bit words: a count of 0 N read nothing, 20B 0 read 20B words. The rule is in ndmonlib's 117B
YAML and handler.

## 9. More calls from ND-100 programs, measured for the shell (2026-12-01)

Run by the nd-lang session. Lane 2 as in section 7; each probe in `tools/image/nd100-probes/`, run with
`tools/image/lane2-nd100.sh` (RUN_ARGS: the text after the program name; RUN_INPUT: lines typed
while it runs). Result lines: case, N (back at P+1) or S (skip), then A D T X after the call, octal.

- MONPN, 1B from device 0 (T 0): `PMONPN HELLO:C` gave ` HELLO:C` and CR, the space after the
  name included, each byte with even parity; after that line 1B T 0 read the terminal. Two runs.
  What device 0 gives when nothing follows the name was not measured.
- MONPO, 117B past the end of a file of 445B bytes, block 0, 2000B words: A 0, the file's bytes
  and then the rest of its page; block -1 after that, and block 1: 022B.
- MONPQ, 41B ReadObjectEntry, T the file, A a 40B-word buffer: the skip and the object entry (first
  word 110001B, the name, DATA, the dates, one page, the byte count - 1). Device 1: 133B; a file
  not open (121B): 132B. ndmonlib's first word is 100000B; the other fields were not compared.
- MONPR, 120B WriteToFile with a list (file, wait flag, buffer, block, count; the count is the first
  word, in 16-bit words): P+1, A 0 on success; a write starting after the end fills the gap with 0.
- MONPS, 74B and 75B, T the file, the pointer in A (high) and D (low), the skip: 75B on the scratch
  file at the start 0 0; 74B to 40B on a 5-byte file, then 1B gave byte 3; 74B to 20000B gave 022B,
  but 75B then gave 20000B (the pointer was set all the same; ndmonlib stops by name there).
- MONPT, the scratch file 100B: 120B block 0, 53B words, then 75B gave 126B (a write moves the byte
  pointer); 117B block -1, 10B words then gave A 0 and 0 words (after the end of the file, inside
  its page) and 75B 146B.
- MONPU and MONPV, 70B from an ND-100 program, A the text ending in an apostrophe:
  `ZZNOSUCHX` printed `"ZZNOSUCHX"`, CR LF, `NO SUCH FILE NAME`, CR LF, and came back at P+1 with
  A 26B; `WHO-IS-ON` printed the user list and came back at P+1 with A 34B (what 26B and 34B are is
  not known); `PMONPV A1,B2  -X` started PMONPV, which read ` A1,B2  -X` and CR from device 0 (both
  inner spaces kept), and the caller did not come back.
- MONPW, 221B CreateFile with A 47B D 155023B (the registers CC-COM-100 gives it) and with A 0 D 5,
  the page count 0 0: both made the file and skipped. With a page count of 0 the start address is
  not looked at.
- MONPX, the registers a :PROG finds at its start: A 0, D 3777B, T 1, X 27514B, B 2602B, L 27515B.
  The shell starts a program with every register 0. The C run time does not read them at its start
  (CC-BRF-100 begins `SAX 0`, `JPL I`), so they do not explain the missing output below.

What the shell does now (nd100x 71b1c0f, ndmonlib 1683188; NDP-COMPILER-E with ndmonlib 09d739b):

| Program | Input | Shell | Lane 2 |
|---|---|---|---|
| PLANC-100-C | `COMPILE AS1:PLNC,"AS1:LIST","AS1"`, `EXIT` | AS1.LIST 632 bytes, AS1.BRF 250 bytes | both byte-equal |
| CC-100-A | `HELLO:C` (after the name) | starts CC-COM-100 through 70B with `  -O HELLO -1`; HELLO.BRF 139 bytes, nothing printed | banner, `Errors: none`, `Code: 19w`; HELLO.BRF 143 bytes |
| CC-BRF-100 | none, or `-H HELLO:BRF` | nothing printed, no output call made | prints its usage text |
| NDP-COMPILER-E | `6`, `HELP`, `EXIT` | terminal type list, banner, `NDP:`, the HELP text, `Exit NDP Compiler` | the terminal type list and the question (the rest not run on lane 2) |

HELLO.BRF: the first 138 bytes are equal. At the end CC-COM-100 reads one word at byte 138
(after the end) with 117B, writes it back with 120B and sets the end with 73B; the shell file ends
with byte 022B, lane 2 with 050B 021B 023B 341B 023B. Why is open.

CC-COM-100 and CC-BRF-100 make no MON 2B, 32B or 120B to the terminal in the shell; they read their
command line, close file 1 three times (43B) and end. Where their run time decides not to print is
not found (its output routine is at 13170B in CC-BRF-100). Open.

- MONPY, 144B DeviceFunction with A the list (FUNC, BUFF, DEVNO, PARA1, PARA2), function 0 on
  (SYSTEM)DDBTABLES-G:VTM opened with access 3, byte pointer 0: PARA1 20B read 20B WORDS and 75B then
  gave 40B; PARA1 3 read 3 words and 75B gave 46B; PARA2 got PARA1; back at P+1 with A 0. From an
  ND-500 program PARA1 is a count of bytes. An earlier run with a 10B-word buffer inside the probe
  ended with ` - STACK OVERFLOW AT 042460B`: the 20B words ran over the probe's code.
- MONPZ, 17B SetTerminalType, T 1: 16B first gave A 0 (no type set); A 166006B (what
  NDP-COMPILER-E gives it) skipped, and 16B then gave 166006B, all 16 bits kept; A 6 skipped, 16B 6.
- MONQA, 257B OpenFileInfo, X the name, A the type: no such file 056B; a file opened with 50B access
  0: the skip, T 101B (the file), A 1; the same name with type ERR (no such file) 056B; the file after
  43B closed it: 255B FILE NOT OPEN. ndmonlib's ND-500 entry gives 056B for every file not open; the
  ND-500 answer was not measured.

NDP-COMPILER-E (nd100x with ndmonlib 09d739b, UE-ERMSG-EN-C05:ERR and the VTM files copied into the
private root, NDMON_TERMINAL_TYPE=0 so 16B gives 0 as on lane 2): lists the terminal types and asks
`What is your terminal type?` as on lane 2; after `6` it prints `NDP Table Compiler - Version 5.3
AUGUST 1, 1986` and `NDP:`; HELP lists its commands and EXIT ends it. With the type left at the
shell's default 6 it goes straight to `NDP:`.

15B: SETUP at 103417B in segment 006-S3FS (carved) stores the registers into an area at X = B
(`STD I 37`, `COPY SL DA`, a call through 3752B, then `STT ,X 0/1/2`, `STA ,X 3`, `STA ,X 4`).
What those five words mean is not proven, so 15B stays a stop.

## 10. The scratch file between CC-100-A and CC-COM-100, and 321B (2026-12-01)

Run by the nd-lang session. Lane 2 as in section 7 (`tools/image/lane2-nd100.sh`; probes in
`tools/image/nd100-probes/`). The ND C runs on lane 2 used a private pack copy with CC-100-A,
CC-COM-100, CC-BRF-100 and the CC-*.BRF files from `ND/HDD/BIGDISK0-L.IMG` on user SYSTEM, and the
machine of `lane2-lib.sh` (cpu ND120CX, fpp 32). Put the :PROG files with `ndtool --put` WITHOUT
`-p`: with `-p` (parity on) CC-100-A stopped with `ERROR 24 AT 31637; PRIVILEGED INSTRUCTION`.

Why CC-COM-100 failed in the shell: CC-100-A writes the source to the scratch file 100B with 120B
(an odd count rounds up to whole words), reads the last word back with 117B, writes it with 120B,
sets the end with 73B and the byte pointer one byte on with 74B, then starts CC-COM-100 through 70B.
CC-COM-100 asks the size with 62B. The shell gave the host length (one byte too many) and closed the
scratch file at the end of CC-100-A, so CC-COM-100 read a 0 byte as the last character
(`illegal character: 000 (octal)` with an odd-length source).

- MONQB, the same steps on 100B: 120B 31B words, 75B 62B, 117B block -1 one word (0, after the end),
  74B 0 62B, 120B one word, 73B 0 62B, 74B 0 63B; then 62B gave 0 63B (the shell 0 64B), 75B 63B,
  and 117B read the word written at byte 62B and zeros after it.
- MONQC, run next in the same session: 62B on 100B 63B, 75B 100B (where MONQB's last read left
  it), and 117B the words MONQB wrote. The scratch file stays open across the end of a program,
  with both pointers.

Fixed in ndmonlib 17a5fe0 (62B gives the length 73B set) and 8372677 (0B and 70B leave the scratch
file open; that the ND-500 side does the same is an inference), nd100x 852a816. With them, in the
shell and on lane 2:

| Source | Printed (both lanes) | .BRF bytes, shell / lane 2 |
|---|---|---|
| HELLO:C (47 bytes, on the pack) | banner, `Errors: none`, `Code: 14w`, `Data: 15w`, `Chks: 121520` | 138 / 138, equal |
| HELLO2:C `printf("hello\n")` (36 bytes) | `Code: 14w`, `Data: 7w`, `Chks: 122420` | 114 / 114, equal |
| HELLO3:C (two functions, a loop; 129 bytes) | `Code: 46w`, `Data: 7w`, `Chks: 76156` | 266 / 266, equal |
| HELLO4:C `main(){printf("ab");}` (23 bytes) | `Code: 14w`, `Data: 3w`, `Chks: 123157` | 102 / 102, equal |

CC-BRF-100 with no arguments prints the same usage text on both lanes, and `-H HELLO3:BRF` the same
banner, `FILE = HELLO3:BRF`, `MODULE = 1`. (Section 9's "prints nothing" no longer holds with nd100x
8df9df9; which change made the output appear was not looked for.) The 143-byte HELLO.BRF of section
9 came from a different source and the 62B fault above; it was not compared again.

321B, with the registers E-FORTRAN-100 and COB-GEN-C00 give it (T 0, A 1, D 27B), printing nothing
after the call:

- MONQD, X 337B: the skip return, A 1, D 27B, T 0, X 337B unchanged; the program went on (120B, MON 0)
  and SINTRAN did not halt.
- MONQF, X an area of 100B-word buffer filled beforehand: 321B wrote 30B words at X: 0 0 0 0 75B
  7770B and then 22B zeros; the word after them was untouched (MONQG printed them).

The carve (NDInsight `mon-analysis/321B-UEAdministrator`) has UEADM read a per-user record; which
fields words 4 and 5 are is not known, so the shell does not give these words back and 321B stays a
stop. E-FORTRAN-100 asks 312B for 321B first (ndmonlib gives 065453B, UEADM's MCTAB entry) and then
calls it with X 026712B.

15B: the routine the earlier note names (103417B in 006-S3FS) does not read as a monitor-call worker
(it is a JPL-called routine, and the words after its first lines read as data); not taken further.

## 11. 321B and 70B built, Bank 2 at 0x20200, 263B (2026-12-01)

Run by the nd-lang session. Lane 2 is SINTRAN III VSX/500 L on nd100x; the shell is nd100x `--shell` with a
private root, as in section 7.

### 321B UEAdministrator, functions 1 and 2 (probe MONQH)

`tools/image/nd100-probes/MONQH.MAC`, four cases, each buffer 40B words of 7777B first:

| Case | Registers | Return | A D T X after | Words at X |
|---|---|---|---|---|
| 1 | A 1, T 0, D 27B, X BUF1 | skip | unchanged | 30B words of 0 after log in; word 30B still 7777B |
| 2 | A 2, T 0, X BUF2 (word n = 1000B + n) | skip | unchanged | - |
| 3 | A 1, T 0, X BUF3 | skip | unchanged | 1000B .. 1027B, the words case 2 wrote |
| 4 | A 1, T 1, X BUF4 | skip | unchanged | the same as case 3 |

So function 1 copies the 30B words of the user's UEDAT record to X, function 2 writes them from X,
and T 0 and T 1 both mean the own user. D is not read on this path. The words written stay after the
program ends (the next run read them back). Read in the carve (NDInsight
`mon-analysis/321B-UEAdministrator/README.md`, section "Functions 1 and 2, read 2026-12-01"): UEADM
065453B, function 1 at 066455B, function 2 at 066332B, UEDAT 145463B, 30B words. A function outside
1 to 8 gives 201B: `LDA 124` at 065470B is P-relative and loads the word at 065614B, 000201B (an
earlier reading took 124 as the value). The words 4 and 5 that BRF-LINKER and FMAC set (section 10)
are an inference from an NPL routine of another revision (BSCPC names them CBC01/CBC02, a completion
code); the shell keeps all 30B words as given and does not interpret them.

Built in ndmonlib 244e581 (functions 1 and 2; functions 3 to 8 and other users stop by name). The
section 10 statement that 321B stays a stop no longer holds.

### 70B from an ND-100 program (probe MONQJ)

`tools/image/nd100-probes/MONQJ.MAC`, A the address of the text, D T X loaded 1 2 3. Every case came
back at P+1 with D T X kept and A = the text's own address (the values 26B and 34B of probe MONPU
were text addresses too):

| Case | Text | Printed |
|---|---|---|
| 01 | `ZZNOSUCHX` | `"ZZNOSUCHX"`, `NO SUCH FILE NAME` |
| 02 | `ZZNOSUCHXYZQ` | `"ZZNOSUCHXYZQ"`, `NO SUCH FILE NAME` |
| 03, 10 | `WHO-IS-ON` | `===>      1  SYSTEM`, `        670  SYSTEM` |
| 04 | `TERMINAL-MODE,,N,N,,` | nothing |
| 05 | `CREATE-FILE QQJ1:DATA,0` | nothing; the file is made |
| 06 | the same again | an empty line, `FILE ALREADY EXISTS` |
| 07 | `DELETE-FILE QQJ1:DATA` | nothing |

`LIST-FILES` was left out of the probe: it asks `OUTPUT FILE:` and waits for the terminal. Built in
ndmonlib 6375f6a: CREATE-FILE, DELETE-FILE and TERMINAL-MODE are carried out through the command
routines the ND-500 entry uses; WHO-IS-ON and other commands stop by name.

### Bank 2 of a two-bank :PROG is at file offset 0x20200

FORTRAN-100-F02 in the shell passed 321B but printed nothing and read device 0. Its call sequence was
the same as on lane 2 (312B, 143B, 16B, 312B, 321B twice), and the registers SINTRAN gave back were
the same (nd100x `ND100X_GUEST_MON_TRACE`, which prints each level-1 MON and its return). The
program's memory at its first 321B, dumped on both lanes (nd100x `ND100X_GUEST_MON_DUMP`), showed the
difference: on lane 2 the data bank holds the file words from offset 0x20200 (11756 of 11823 words
equal; the rest written by the program before the call), the shell had loaded them from 0x20000 (800
equal). The words 0x20000..0x201FF are the top 256 words of the Bank 1 address space; the file is the
header block, 64K words of Bank 1, then Bank 2. `XMSG-IN-L03.PROG` in NDInsight is exactly
0x20200 + 2 x its Bank 2 words long. Fixed in nd100x 5a2ea22; NDInsight `prog-fileformat.md` section
2.2 corrected (2a89af0e).

With it:

| Program | Shell now | Lane 2 |
|---|---|---|
| FORTRAN-100-F02 | banner, `FTN:`, `COMPILE FSRC,1,"FOBJ"`: `4 LINES COMPILED`, `PROGRAM SIZE=32 DATA SIZE=24`; FOBJ.BRF 218 bytes | the same; FOBJ.BRF byte-equal |
| PICASSO-COMPILER | banner, `=>`, the same messages for the FORTRAN source; FOBJE.PICO 1024 bytes | the same; FOBJE.PICO byte-equal |
| E-FORTRAN-100 | `NOT OPEN FOR SEQUENTIAL WRITE`, opens FORTRAN-100-E00:PROG, reads it (117B), then runs without a MON call | the same; ESCAPE gives `USER BREAK AT 31370B`. Without FORTRAN-100-E00 on the pack: `NO SUCH FILE NAME` and a runtime error. FORTRAN-100-E00 is parked. |
| PLANC-100-F00 | the loop of section 6 is gone (its data bank had been loaded from the wrong offset); banner, `*`; then 263B (below) | - |

PICASSO prints a NUL byte (MON 2B with A 0) 24 times in its statistics, on both lanes (the lane-2
trace shows the same calls); the lane-2 console log does not show it, the shell writes it out. Where
SINTRAN drops it (the terminal driver or the log) was not looked at.

### 263B GetDeviceType from an ND-100 program (probe MONQK)

`tools/image/nd100-probes/MONQK.MAC`, D 7 and X 3 loaded before each call:

| Case | T, A | Return | A D T X after |
|---|---|---|---|
| 1 | 1, 0 | skip | 0 5B 1 3 |
| 2 | 1, 1 | skip | 0 45B 1 3 |
| 3 | 0, 0 | P+1 | 33B 7 0 3 |
| 4 | 777B, 0 | P+1 | 33B 7 777B 3 |
| 5 | 1, 2 | skip | 0 45B 1 3 |
| 6 | 100B (the scratch file), 0 | skip | 0 0 7 3 |
| 7 | 100B, 1 | skip | 0 0 7 3 |

T in is the device and T out the type (case 6 and 7: 7); the attributes come back in A (high) and D
(low), the manual's `STD ATBUT`. Built in ndmonlib 37b257d, the ND-500 entry and the ND-100 form
sharing one routine.

PLANC-100-F00 in the shell with it: banner, `HELP` lists the commands, and
`COMPILE AS1:PLNC,"AS1:LIST","AS1"` (tests/oracle100/AS1.PLNC) gives `20 LINES COMPILED.
0 DIAGNOSTICS.` and an AS1.LIST (632 bytes) and AS1.BRF (250 bytes) byte-equal to lane 2's. When the
source in the shell's root is plain 7-bit text, the compiler adds `(PARITY ERRORS)` to that line;
with the bytes SINTRAN keeps (even parity in bit 7, as `ndtool --put -p` writes them) it does not.
SINTRAN III stores text that way, so the compiler checks it; whether the shell should add the parity
bit when it reads a host text file is not decided.

### NDP-COMPILER-E: a COMPILE job

`(USER-ENVIRONMENT)NDP-COMPILER-E:PROG` and `SPILL-MENY-NO:MENU` from `ND/SI1.img`, the VTM files and
UE-ERMSG-EN-C05:ERR in the shell root, NDMON_TERMINAL_TYPE=0. Input `6`, then
`COMPILE SPILL-MENY-NO:MENU,SPILL,"NDPOUT"`, then `EXIT`. Both lanes print
`Compilation complete.  Table name: SPILL.  Table size: 011307B words.` and write NDPOUT:BRF of
12324 bytes. The files differ in two words: bytes 57-58, the value the program got from 11B
GetBasicTime (465B in the shell, 1726B on lane 2: a time), and the last word, which changes with it
(taken to be a checksum; not checked). Lane 2 prints `out of 1 second`, the shell `out of 0 seconds`
(also a time).

## 12. Round of 2026-12-01: 15B, 20B, 25B, 42B, 321B, echo tables, NDP, more programs

Lane 2 is SINTRAN III VSX/500 L on nd100x; "the shell" is nd100x --shell. Probes are in tools/image/nd100-probes and tools/image/nd500-probes.

- **15B SETUP, 25B, 20B WCI** (MONQL, MONQN, MONQO, MONQP): the five-word byte buffer of segment 006-S3FS. 15B: words 0, 1, 2 = T-1; word 3 = T + ((A:D)-1)/2; word 4 = 7, plus 10B when the count is even. 25B: word 2 = word 0 + (D+1)/2, bit 2 of word 4 set when D is even; D 0 does nothing. 20B writes the byte in A into the left or right half (word 4 bit 2), skips with A kept, and gives 44B when the buffer is full. Built in ndmonlib 1db9f06 and 87177b5.
- **42B** (MONQQ), not in the manual: MCTAB[42B] = 103037B, one of the four entries into the open-file code (220B, 235B, 50B, 42B). It opens a file as 50B does, with the name taken from the 15B buffer up to the current byte. Results: a new name in quotes gives the skip with 101B; no such name gives 56B at P+1. Built in ndmonlib 6077d9c, which passes the name to the 50B work part.
- **MAC-1415C from a file** in the shell: `)9ASSM MONQL:MAC,,"MOBJ:BRF"` gives 000000 DIAGNOSTICS and a BRF byte-equal to a lane-2 MAC-1415C run on the same source. The program linked on lane 2 prints the same nine rows in the shell. The source must carry even parity in bit 7, the way SINTRAN stores text. Without it, MAC-1415C reports ILL. CHARACTER (the parity question is parked for the owner).
- **321B from an ND-500 program with function 9, 0 or -1** (G321F): the error return with ERRCODE -2, and the function word is not written. Where -2 comes from is not known, so ndmonlib now stops by name (ndmonlib BUGS.md M33, df30208).
- **32B OutMessage, ND-100 form** (MONQM), measured, not built yet: every case returns to P+1 with A D T X as loaded. The text runs to the apostrophe, which is not printed. Case 2 prints a CR from the text, case 3 shows that lower case is kept, case 4 shows that an empty text prints nothing, and case 7 printed `AB 'C`: 247B, the apostrophe with bit 7 set, does not end the text (corrected in section 13). QED-1644L stops at 32B in the shell.
- **Echo tables**: ECH0..ECH6, carved from 044-S3IDPIT at 006510B, are in ndmonlib (0a66a9f). The read calls do not use them yet. Making them do so needs the host terminal to stop echoing in nd100x and nd500x, which is a question for the owner.
- **NUL bytes**: SINTRAN TRTPUT (XC-P2-1) puts a 0 byte into the ring like any other byte. The nd100x terminal device drops 0 itself (src/devices/terminal/device_terminal.c, TERMINAL_WRITE_DATA, `if (value == 0) break;`), so a lane-2 log cannot show what SINTRAN sends. Not settled.
- **NDP-COMPILER-E**: with UE-ERMSG-EN-C05:ERR and the DDBTABLES VTM files from the lane-2 pack, the job compiles in the shell (`Compilation complete. Table name: SPILL`). NDPOUT.BRF was made with the 11B clock pinned to 1, pinned to 700000000, and not pinned. The pinned runs are byte-equal to each other. The unpinned run differs in one time word (byte 58) and in the END word at the end. brfdump reads that END word as the BRF checksum and says "checksum ok" for both (051702 against 051703). So the last word is a checksum, and pinning the clock makes the files equal.
- **More programs in the shell** (from private copies of 1325.img, cv/BD.IMG and the COBOL floppy):

| Program | In the shell |
|---|---|
| PLANC-100-A-I01, PLANC-100-B-I01 | stop at 27B, which has no ND-100 form |
| PLANC-100-C | stops at 65B ErrorMessage, which has no ND-100 form |
| COB-GEN-C00 | needs UE-ERMSG-EN-B:ERR, which is not on the images used here |
| QED-1644L | stops at 32B (measured above) |

## 13. Round of 2026-12-01 (night): 32B and 65B built, PLANC-100-C equal to lane 2, more programs

Run by the nd-lang session. Lane 2 is SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-nd100.sh`, one boot per
run); "the shell" is nd100x `--shell` (nd100x 80d0311, ndmonlib 1f0ed52) with a private root holding a
USERS.JSON that names SYSTEM with directory 0 and user 0. Probe sources were put on the pack with even
parity in bit 7, set on the host before a plain `ndtool --put` (the way SINTRAN keeps text); without
it MAC reports ILL. CHARACTER on every line.

### 32B OutMessage from an ND-100 program (probe MONQM)

A D T loaded 1 2 3, X the text. Console log of lane 2:

| Case | Text bytes | Printed | Return |
|---|---|---|---|
| 1 | A B C 047B | `ABC` | N, A D T X as loaded |
| 2 | A CR LF 047B | `A`, CR, LF | the same |
| 3 | a b 047B | `ab` | the same |
| 4 | 047B | nothing | the same |
| 5 | A NUL B 047B | `AB` | the same |
| 6 | 301B 302B 047B | `AB` | the same |
| 7 | A B 240B 247B C 047B | `AB 'C` | the same |

Case 7 corrects section 12: 247B, the apostrophe with bit 7 set, does NOT end the text; only 047B
does. Case 5: the nd100x terminal card drops a 0 byte, so whether SINTRAN sent the NUL cannot be
seen. Case 6: the console log is 7-bit, so bit 7 cannot be seen. Built in ndmonlib c1accaa (the
ND-500 entry stays the hand-written handler; both write through one routine). QED-1644L in the shell
now prints `QED 4.3` and its `*` prompt and reads commands; it stops only when the input ends.

### 65B ErrorMessage from an ND-100 program (probes MONQR, MONQS, MONQT)

D T X loaded 2 3 4, A the number, one probe per number:

| Probe | A | Printed | After |
|---|---|---|---|
| MONQR | 56B | CR LF `NO SUCH FILE NAME` CR LF | the program ended, `@` |
| MONQS | 0 | CR LF CR LF | the program ended, `@` |
| MONQT | 177777B | CR LF CR LF | the program ended, `@` |

The text is what 64B prints for the same number (section 7). Straight after the `@` SINTRAN printed
on the console, which on lane 2 is also the login terminal:

    ERROR   * 15B:35B * 1988-12-16 09:34:22 * BAK01.12B
              SINTRAN III Runtime System
              File-system error
              No such file name

(`SINTRAN` for 0, `177777B` for 177777B). Built in ndmonlib bf79280: the text, then the program
ends; the console report is not written (an owner question, below). The ND-500 entry, a stub that
returned -1, now stops by name. The generator lets form `no_return` take parameters.

### PLANC-100-C compiles in the shell, equal to lane 2

PLANC-100-C opens its own file as `PLANC-100:PROG` (50B, X `PLANC-100'`, A `PROG'`), so it must be
installed under that name; with the name PLANC-100-C its 50B gives 56B and it calls 65B. Installed as
PLANC-100:PROG in both lanes, input `COMPILE AS1:PLNC,"AS1:LIST","AS1"` (tests/oracle100/AS1.PLNC,
even parity), `EXIT`: both print `- ND-100 PLANC COMPILER - JANUARY 20, 1984   VERSION E` and
`20 LINES COMPILED.       0 DIAGNOSTICS.`; AS1.LIST (632 bytes) and AS1.BRF (250 bytes) are
byte-equal. `HELP` lists the commands in the shell.

### PLANC-100-A-I01 and 27B

PLANC-100-A-I01 gives 27B as its 145th instruction, at 045B, with A 3: a list in the data bank, words
5B (the RT description address, 0 = own program) and 26B (the buffer). The code after it, read by
hand from the dump (`ND100X_GUEST_MON_DUMP=27`): `JAZ *+2`, `MON 0` (leaves when A is not 0),
`SAX 26`, `LDA 24,X`, then stores A through two pointers. So on this path it reads word 24B of the
RT description, RSEGM (the reentrant segment number; 0 on lane 2, section 5). Whether it reads other
words later is not known. 27B stays a stop; what the shell may answer is an owner question.

### PED-ENG-J and error 5B (open)

Lane 2 (PED-ENG-J:PROG and :HELP from ND/SI1.img on a pack copy): it prints
`UE-ERRORS-ENG-A:ERR missing, PED terminated` and `NO SUCH FILE NAME`. Its first calls there, from
`ND100X_GUEST_MON_TRACE`, are 34B (P 5B), 33B, 34B (T 17B), 33B, 76B on 100B, 50B.

In the shell its first call reported is 2B with T 67B and A 7 (a bell) after 69468 instructions, at
P 152317B; ndmonlib answers 5B (device not reserved) and PED stops with
`NO ROUTINEERROR HANDLER, ERRETURN=000005B`. Probe MONQU shows SINTRAN gives an ND-100 program 5B
at P+1 for devices 67B, 3B, 77B, 66B and 70B too (A D T X: 5B 2 <device> 4), so ndmonlib's answer
is right; the shell goes a different way before that call. 33B and 34B are done inside nd100x in
the shell (`mms_alt_page_table`), not traced. Where the two runs part is not found yet; next step:
compare the instructions after the first 33B in both lanes.

### FMAC-1920C (open)

Header words: start 177777B, restart 177775B, Bank 1 144304B..177777B, then 0, 0, 1, 0. The file is
28791 bytes, one byte short of the last Bank 1 word (as FMAC-1408D, section 3). Words 4 and 5 (0 and
0) are read by the loader as a one-word Bank 2 at file offset 0x20200, past the end, so it refuses
the file. The rule SINTRAN's RECOVER uses (routine 2BDBRECOVER) is not in the NPL sources in NDInsight
(only calls to it); the symbol 2BDBR at 13635B falls on data in the carved images looked at. The
start is `JMP I *-1` (section 3). Not changed: no rule was found that the
bytes prove.

### COB-GEN-C00

`(SYSTEM)UE-ERMSG-EN-B:ERR` is on `ND/cv/BD.IMG` (21248 bytes). With it, and with
`DDBTABLES-E00:VTM` from the COBOL floppy (the program asks for `DDBTABLES-E:VTM`; the shell's
name lookup takes the shortened name, as SINTRAN does), COB-GEN-C00 sends its screen set-up and
stops at 71B DisableEscape, which has no ND-100 form.

| Program | In the shell now |
|---|---|
| QED-1644L | prompt `*`, reads commands; stops when the input ends |
| PLANC-100-C | compiles AS1.PLNC, output byte-equal to lane 2 |
| PLANC-100-A-I01, -B-I01 | stop at 27B (owner question) |
| PED-ENG-J | stops after a 2B to device 67B that lane 2 never makes (open) |
| FMAC-1920C | not loaded (open) |
| COB-GEN-C00 | stops at 71B DisableEscape |

Probes: `tools/image/nd100-probes/MONQR.MAC`, `MONQS.MAC`, `MONQT.MAC`, `MONQU.MAC`.

## 14. Round of 2026-12-01 (morning): 71B, 72B, 104B and 70B CC built; page table 2 for a one-bank program

The nd-lang session ran these; lane 2 is SINTRAN III VSX/500 L on nd100x (no real ND hardware).

### 71B and 72B from an ND-100 program

tests/moncall M71 and M72 (lane 2): back at P+1 with A D T X as loaded, also for device 177777B.
ndmonlib 984cde3 makes both return forms `no_skip` and splits the handlers into generated entries.
COB-GEN-C00 goes past them.

### 104B SuspendProgram from an ND-100 program (probe MONQV)

COB-GEN-C00 gives 104B with A 420B, a list of two addresses (416B, 417B) holding 1 and 1. Probe
MONQV (A a list of two addresses, D T X loaded 2 3 4, 11B read before and after):

| case | values | return | A D T X after | basic time units gone |
|---|---|---|---|---|
| 1 | 1, 1 | P+1 | as loaded | 1 |
| 2 | 62B, 1 | P+1 | as loaded | 62B |
| 3 | 0, 2 | P+1 | as loaded | 0 |
| 4 | 1, 2 | P+1 | as loaded | 62B |
| 5 | 1, 0 | did not come back within 150 s | | |

Built in ndmonlib e341b98 (calling block, unit type 0 stops by name).

### 70B CC (probe MONQW)

COB-GEN-C00 then gives 70B with the text `CC <Cob-Gen> CC`. Probe MONQW (D T X loaded 1 2 3):
`CC <Cob-Gen> CC`, `CC` and `CC HELLO` printed nothing and came back at P+1 with A D T X as loaded;
`COMMENT X` printed `"COMMENT"` and `NO SUCH FILE NAME` (taken as a program name). Built in ndmonlib
7a018b1 (CC does nothing), YAML 97d4c96. COB-GEN-C00 now draws its first screen (`ND-100 COB-GEN
ND-10536C00`, Input file, List file, Result file) and reads the input file name with 310B
In8AndFlag (T 1), after 4B with strategy 7 (its own break table) and 3B with strategy 7.

### 310B In8AndFlag from an ND-100 program (probes MONQX, MONQZ)

Both probes were assembled and linked with lane2-nd100.sh and run with lane2-commands.sh, which
types the input lines. T 1, A D X loaded 1 2 3; the table shows A D L X T after the call, skip
return every time, each character echoed:

| probe | before | typed | A | D | L | X | T |
|---|---|---|---|---|---|---|---|
| MONQX | nothing (strategies after the log-in) | A | 040400 | 2 | as before | 3 | 100001 |
| MONQX | | B | 041000 | 2 | as before | 3 | 100001 |
| MONQX | | C | 141400 | 2 | as before | 3 | 100001 |
| MONQX | | RETURN | 106400 | 2 | as before | 3 | 100001 |
| MONQZ | 4B A 1 T 1 (strategy 1) | ABC RETURN | 040502 | 141615 | as before | 3 | 100004 |
| MONQZ | | ABCDEFGHIJK RETURN | 040502 | 141504 | 142706 | 043510 | 10 |
| MONQZ | | (the rest) | 144712 | 045615 | as before | 3 | 100004 |
| MONQZ | | RETURN | 106400 | 2 | as before | 3 | 100001 |

So: the bytes go two a register, left byte first, into A, D, L and X (the manual's MAC example);
a register past the bytes read keeps what it had; one byte leaves the low half of A 0; T is the
count, with bit 15 when the last byte broke; each byte has its even-parity bit (C, I, K and
RETURN). After the log-in every character breaks (as 313B showed in MC26). Not measured: the low
half of the last register for an odd count other than 1.

Built in ndmonlib e56aebb and 666956e (calling block; the driver step of 21B now also gives echo
and drop, mon_terminal_take_own_char; the parity helper of 1B shared). An odd count other than 1,
input that ends before 8 bytes and before a break, another device and the ND-500 form stop by
name.

COB-GEN-C00 in the shell then stops in its first 310B: `the input ended after 1 bytes, before 8
and before a break character`. The shell gives typed bytes to the terminal card one at a time, and
a monitor call runs between two machine steps, so the rest of the line is not there yet. SINTRAN
waits for the rest. The call can only wait without losing bytes if it can see the waiting bytes
without taking them; the shell console has no peek_waiting (open).

### 50B with X 0 (probe MONQY)

DITAP (cv/BD.IMG, now loadable, see FMAC below) gives 50B with X 0, D 1, T 0, A the address of
`BPUN'`. The manual says X 0 reads the file name from the terminal. Probe MONQY (X 0, D 1, T 0, A
the address of `PROG'`, address 0 of the probe is code): SINTRAN printed nothing and read a line
from the terminal; typed PMONQY it opened (LANE2)PMONQY:PROG, skip return, A 101B (the file
number), D 1, T 0, X 0. The same again (the file still open) gave the normal return with A 105B.
Not built yet (open); ndmonlib still stops 50B with X 0 by name.

### PED-ENG-J: page table 2 of a one-bank program

The earlier stop (`NO ROUTINEERROR HANDLER, ERRETURN=000005B` in the shell, section 13) came from the
memory dumps compared at the same call (`ND100X_GUEST_MON_DUMP`): at 33B P 153553B the program
words 12B and 45B to 64B were 0 in the shell and still the file's words on lane 2. Between its two
33B calls PED-ENG-J writes 0 there through X/B-relative addresses with status bit 0 set. On lane 2,
dumped at its 34B (P 153530B, after 33B), its data space through the alternative page table read 0
in all 64K words (an unmapped page dumps as 177777B), while its program space was the file. So
SINTRAN gives a one-bank background program a page table 2 of zero pages, and its writes there do
not reach the program. The shell had paging off for a one-bank program, so the writes cleared code.

nd100x (992bb21, committed, not pushed) now gives every :PROG page tables 1 and 2: page table 1 maps
the program as loaded, page table 2 maps 64K words at physical word address 200000B, cleared to 0,
where Bank 2 of a two-bank file is loaded (machine_prog_map_two_bank, machine.c).

PED-ENG-J after that, both lanes, with UE-ERRORS-ENG-A:ERR (cv/BD.IMG) in SYSTEM:
- Without DDBTABLES-C:VTM the shell prints `'DDBTABLES-C     :VTM' FILE DOES NOT EXIST`,
  `MAIN - No such file name`, ` - ND Program Editor - Version J - 1983-06-30` and `PED:`. With
  DDBTABLES-C:VTM (cv/BD.IMG, 27798 bytes) it reads the table (50B, 74B, 144B, 74B, 144B, 43B).
- 16B GetTerminalType: lane 2 gives 0 for the LANE2 terminal and PED lists the terminal types and
  asks `What is your terminal type?`; the shell gives 6. Typed 6 on lane 2, it then makes the same
  50B, 74B, 144B, 74B (D 3126B), 144B, 43B, 17B, 143B as the shell, and draws its screen (`Line:
  1-20  Column: 1-80  Region: MAIN`, `PED:`).
- 143B gives X 11B on lane 2 (user LANE2) and 0 in the shell (user SYSTEM). After it lane 2 gives a
  70B, two 12B, then 4B, 3B and 310B (reading the terminal); the shell gives one 12B, 117B three
  times and 64B with A 10032B, prints two empty lines and leaves. Whether the user index is the
  reason is not known; the next step is a lane-2 run as SYSTEM (open). PLANC-100-C still compiles AS1.PLNC (CR LF line ends, even parity) to an AS1.BRF
byte-equal to tests/nd100-golden/AS1.BRF; COB-GEN-C00 stops at the same 310B as before.

### FMAC-1920C: the loader rule

SINTRAN's resident 2BDBR / 2BREC / 2BSRE / 2BDUM (013635B, 013641B, 013637B, 013631B) check a
:PROG header: for Bank 2 (013703B) `LDD ,X 4`, `SKP IF DD MGRE SA`, then `LDT ,X 6`, `SKP IF DT EQL
0`; Bank 1 the same way at 013667B. nd100x (load_prog.c read_header) now reads 7 header words and
takes Bank 2 only when last >= first and word 6 is 0. That X points at header word 0 and what word 6
means are inference. FMAC-1920C (cv/BD.IMG, 28791 bytes) then has Bank 1 144304B to 177777B, which
needs 28792 bytes: the file is one byte short. The byte after the end on its last disc page
(page 18868 of BD.IMG, byte 119 of the page) completes it; with that copy (28792 bytes) FMAC-1920C
starts and waits for input on device 1. That SINTRAN reads the whole last page is inference; the
shell loader still refuses the 28791-byte file (open).

## 15. Round of 2026-12-01 (morning): echo and whole-line reads in both shells

The nd-lang session ran these. "The shell" is nd100x `--shell` or nd500x `--monitor`; no real ND hardware is used.

Owner decisions of 2026-12-01: the shells echo typed characters as SINTRAN does, with the host
terminal's own echo off; the console can be looked at without taking bytes, so a call can wait for a
whole line.

- **ndmonlib f34495e, 5d07518**: `mon_console_line_waiting` looks at the bytes waiting
  (ConsoleIO peek_waiting) through the driver step on a copy of the terminal's words. 1B waits for a
  break character when it is the same call coming back after an empty wait (ndmonlib BUGS.md M35,
  probes G001B, G001C, G503K). 310B waits until 8 bytes or a break are there, where it used to stop
  after the first byte. 1B echoes through the driver step. The echo of 1B, 310B and 503B leaves out
  the parity bit, as SINTRAN's output path does. The stdio console puts the host terminal back on a
  crash signal too.
- **nd100x b82d32c** (not pushed): the shell console takes each typed byte off the terminal card into
  a 64-byte buffer, as SINTRAN's input interrupt does, and gives ndmonlib the look-ahead of that
  buffer. Bytes still on the line are not counted.
- **nd500x bb89409, 3c0221d**: the shell puts the terminal back through ndmonlib after each program,
  so the next program gets raw mode again. The telnet console waits for a new byte while a line is
  incomplete.

Runs in the shells, typed through a pseudo-terminal (`script`):

| Program | Result |
|---|---|
| COB-GEN-C00 (nd100x) | draws its first screen. `MYPROGX` RETURN is read in one 310B (T 100010B, each byte echoed once), then 50B and 117B on the name, then the next prompt |
| COB-GEN-C00, `MYPROG` RETURN (7 bytes) | stops by name in 310B: an odd count other than 1 is not measured |
| LED-FORTRAN-A01 (nd500x) | draws its screen, reads commands with 503B under its own tables, EXIT leaves it |
| LINKER-B01 (nd500x) | runs LINKER:INIT, reads `EXIT` and ends |

Open:

- **310B with an odd count other than 1.** A lane-2 run of MONQZ with RUN_INPUT `AB|ABCD|ABCDEF|`
  (lane2-nd100.sh) did not measure it: BRF-LINKER said `No main entry` and the program printed
  nothing. The run needs to be repeated the way MONQZ was first run.
- **50B with X 0** (MONQY): still a stop by name.
- **The time of the echo** (ndmonlib BUGS.md M36): ndmonlib echoes when a call reads a byte.
  SINTRAN echoes when the byte is typed. While 310B waits for a line, nothing is shown until the
  line is complete.

## 16. Round of 2026-12-01 (late morning): 27B carved, 310B odd counts and 50B X 0 built, MAC-1415C regression

The nd-lang session ran these. Lane 2 is SINTRAN III VSX/500 L on nd100x; no real ND hardware is used.

### 27B GetRTDescr: the worker, carved

MCTAB[27B] = RDSC 037404B (SYMBOL-1-LIST). The coherent overlay is segment 016-S3SRPIT (025-S3IRPIT
the same): RESRV 037103B, RELES 037156B and RDSC 037404B all start with `JPL I` to the frame routine
of the resident code (000366B, 000370B, 000372B: `SAT n`, then the common entry at 000375B), and the
body follows at 037405B. Read with nd100-dis (base 032000B, byte-swapped carve). S is the internal RT
description, U the 26 words the caller gets; constants from the pool at 037561B..037575B and
037736B..037744B:

| U | Name (ND-60.062.01 Fig. 3.3) | From |
|---|---|---|
| 0 | TLNK | S0 |
| 1 | STATE/PRIORITY | (S1 AND 177000B) OR ((S16 AND 3) shifted left 8) OR S3 |
| 2, 3 | DTIM1, DTIM2 | S4, S5 |
| 4, 5 | DTN1, DTN2 | S6, S7 |
| 6 | STADR | S10 |
| 7 | SEGM/SEGM2 | f(S11) shifted left 8 OR f(S12); f(x) = 1 when 376B < x (signed compare), else x |
| 8..15 | DPREG..DBREG | 8 words copied with MOVEW from the register block S25 points at (through the routine at 004177B) |
| 16 | WLNK | S13 |
| 17 | ACTSEG1/ACTSEG2 | f(S14) shifted left 8 OR f(S15) |
| 18 | ACTPRI | S17 AND 177B; OR ((S17 AND 3600B) shifted right 7) shifted left 7 when that is 3 or less; OR ((S17 AND 74000B) shifted right 11) shifted left 9 when 3 or less; bit 13 from S1 bit 8, bit 14 from S1 bit 9, bit 15 from S1 bit 0 |
| 19 | BRESLINK | S20 |
| 20 | RSEGM | S21 |
| 21 | BITMAP | 0 |
| 22 | BITM1 | S25 (the register block address) |
| 23..25 | BITM2, BITM3, WINDOW | not written |

Words 0..7 go to the caller in one copy of 10B words, 16..22 in one copy of 7 words (the routine at
001164B with SSK set). A is the count of connected devices: CNCNT (037350B) on S+4 plus on S+23.

Probe MONRA (tools/image/nd100-probes/MONRA.MAC), buffer of 29 words set to 052525B, two calls with
D T X 1111 2222 3333 and 4444 5555 6666, lane 2:

    1 N 000000 000116 002222 003333
    000000 001055 000000 001266 000000 000000 042105 000403
    007775 122362 001100 040010 106536 030465 000041 146661
    014567 000401 100016 042312 000000 000000 050260 052525
    052525 052525 052525 052525 052525
    2 N 000000 000116 005555 006666     (the 29 words the same as case 1)

- Words 23, 24, 25 and the guard words keep 052525B: not written, as the carve shows.
- D comes back 000116B in both cases, whatever was loaded; T and X as loaded. Where 116B comes from
  is not known.
- Words 8..15 (the saved registers) are not the registers at the call and are the same in both
  calls; they differ from the MONPA run of section 5. They are SINTRAN's saved state of the
  terminal's background RT program, not of this call.
- Word 3 (DTIM2) differs between runs (001036B in section 5, 001266B here): a time.

Not built. The words the shell has no state for are the saved registers (8..15), the time words
(2, 3), the queue links (0, 16, 19), the register block address (22) and the status bits of words
1 and 18. SINTRAN's values for them are its own state at that moment (the saved registers are
the same in two calls, different between boots), so no fixed value is "what SINTRAN does for such
a program". This is an owner question; 27B stays a stop by name.

#### 27B: the words PLANC-100-A-I01 and -B-I01 read (2026-12-02)

The nd-lang session measured this on lane 2 (nd100x 86019b3, DAP data watches for reads of data words 026B..062B
on level 1, set at the return of PLANC-100-A-I01's first 27B) and read the code of both programs
(Bank 1, nd100-dis). The buffer is data 026B..; word numbers below are DECIMAL, as in the table
above. Section 20 called the word read "word 24": that is the displacement 24B of `LDA ,X 24`,
so it is word 20 (data 052B), RSEGM, which SINTRAN DOES write (S21).

| Word | Read by | What the program does with it | Lane 2 (this run) | MONRA (section 16) | True value in the shell |
|---|---|---|---|---|---|
| A (device count) | both, `JAZ 2` after the call | not 0: MON 0, the program ends | 0 | 0 | 0 (the shell reserves no devices for the program; inference: no 27B count of its own) |
| 20 RSEGM | both, `SAX 26 / LDA ,X 24` | stored twice through `STA I 41` (two pointer words of the program), then `JPL I 40` | 000000B | 000000B | none recorded: RSEGM is the program's reentrant segment number; the shell loads no reentrant segment (inference) |
| 0..19, 21..28 | no read seen | - | written (0..19, 21, 22), 23..28 left as they were | same | - |

- Lane 2, this run: after the call the program read word 20 at P 051B and nothing else in 026B..062B
  before it gave 27B again at 045B; this repeated (three calls seen) while the program waited at its
  first prompt. Words seen at the return: 0 000000, 1 001055, 3 003770, 6 042105, 7 000403,
  8..15 007775 122335 001100 040010 172610 030465 000041 146661, 16 014567, 17 000401, 18 100016,
  19 042312, 20 000000, 21 000000, 22 050260, 23..28 0 (the start code zeroes data 0..47B first).
- PLANC-100-B-I01 has the same start code at 026120B..026146B (`MON 27` at 026134B, `JAZ 2`, `MON 0`,
  `SAX 26`, `LDA ,X 24`); read from its code only, it was not run (time). Its other 27B hit by the
  disassembler is the same code; PLANC-100-A has three more `153027` words (062045B, 126077B, 176456B)
  not checked as code.
- Not covered: reads after the program goes past its first prompt (no source was typed), and any read
  through another address than 026B..062B.

The owner's choices for the shell's 27B from an ND-100 program:
1. Give A 0 and write word 20 (RSEGM) as 0, the value SINTRAN gave both measured programs; leave
   every other word of the buffer as it was. Enough for what PLANC-100-A/-B read here.
2. As 1, and also write the words SINTRAN writes from fixed or program state (6 STADR, the program's
   start address; 7 and 17 the segment words), with the rest left as they were.
3. Copy all of the lane-2 words above (saved registers, times, queue links included): byte-equal to
   this one boot, but the values are SINTRAN's own state and differ between boots.
4. Keep 27B a stop by name.

**Decided by the owner (2026-12-02):** none of these; 27B copies from the RT description the central SINTRAN core keeps, word by word, and writes only the words whose source the core keeps (word 20 RSEGM 0, word 21 0, A 0). Built in ndmonlib 4a761bd; section 21.

### 310B with an odd count (probe MONQZ, run again as first run)

Built with lane2-nd100.sh, run with lane2-commands.sh, typed AB, ABCD, ABCDEF and X, each with
RETURN:

| typed | A | D | L | X | T |
|---|---|---|---|---|---|
| AB RETURN | 040502 | 106400 | 000016 | 000003 | 100003 |
| ABCD RETURN | 040502 | 141504 | 106400 | 000003 | 100005 |
| ABCDEF RETURN | 040502 | 141504 | 142706 | 106400 | 100007 |
| X RETURN | 154215 | 000002 | 000016 | 000003 | 100002 |

The low half of the last register written is 0 for an odd count, as for one byte. Built in
ndmonlib 495a2cb (the stop by name removed, test watched failing first).

The earlier failed rerun (section 15) was not the linker: "No main entry" is printed for every probe
and the programs still run. MONRA's first run hung because its parameter list held the RT address
itself instead of the address of a word holding it (the list holds addresses).

### 50B with X 0 (probe MONQY, two more runs)

Typed after the program was started: `pmonqy`, then `PMONQX` ctrl-A `Y`, then `PMONQY XYZ`:

| typed | result |
|---|---|
| pmonqy RETURN | skip, A 101B: lower case opens PMONQY:PROG |
| PMONQY:PROG RETURN (file open) | P+1, A 105B |
| PMONQX ctrl-A Y RETURN | skip, A 101B: ctrl-A took back X; the byte 001B was echoed |
| PMONQY XYZ RETURN | P+1, A 021B |

No prompt; each byte echoed; RETURN not echoed (the result line follows on the same line); the
line ends at RETURN although the program's break table broke on every character. Built in ndmonlib
fde824b: the call waits, not committed, until a RETURN is among the bytes waiting
(mon_console_cr_waiting), then reads the line that way. Other control bytes, ctrl-A on an empty
line and a trailing space stop by name. nd100x 7f70f1b takes ndmonlib fde824b (not pushed).

### MAC-1415C:PROG in the shell: no monitor call since nd100x 992bb21

Bisected in the nd100x checkout (built out of tree), MAC-1415C:PROG from
`ND/c3/Tingo-HDD/raw/tingo_raw_debug.img` on MONQL:MAC with parity: 31e55f9 and 80d0311 assemble
(000000 DIAGNOSTICS, MOBJ.BRF 1240 bytes); 992bb21 is the first that runs without any monitor call.

Why: the header gives start 177777B and restart 177775B; words 177775B..177777B are 125377B, 173415B,
125377B, so the start is `JMP I *-1`, through the word at 177776B (the reading `JMP I ,B -1` that the
points below rest on was wrong; section 17 has the real cause).
- Before 992bb21 a one-bank :PROG ran with paging off, where the CPU reads 177400B..177777B as the
  page-table shadow memory; the jump went to a page-table word (0 after the reset) and the program
  then ran through empty memory (000000B, STZ) up to its first word at 145000B. It worked by
  accident, not by SINTRAN's rule.
- Since 992bb21 paging is on, 177777B is the program's own word 125377B, and the jump goes to
  125377B, below the program: it loops there.

SINTRAN's rule for this start is still not known (section 3: B is 002602B at the start of a
BRF-linked program on lane 2). A lane-2 run of MAC-1415C with ND100X_GUEST_MON_TRACE showed the
command processor's calls up to 105B but no call of MAC itself, though MAC printed `- MAC -`; the
trace does not show what B MAC got. Not fixed: the fix needs that rule (measure B and the first
instructions of MAC under SINTRAN, for instance with a dump at its first call).

### The one-byte-short files (FMAC-1920C, DDBTABLES-G06)

- FMAC-1408D:PROG on ND5000.IMG has 28791 bytes in SINTRAN's own directory entry (ndtool -t), one
  byte short of its last word, and runs under SINTRAN on lane 2. So the byte count is SINTRAN's,
  ndtool copies it correctly; SINTRAN loads the header's words from the disc page (not whole pages,
  odd-length-prog-files-2026-12-02.md section 5). FMAC-1920C is the same case; the
  shell loader, not the extraction, is where it must be handled.
- DDBTABLES-G06:VTM: ndtool 0.0.9 extracts 72186 bytes from ND5000.IMG, as the directory says. The
  72185-byte copy in ~/ND500USERS/SYSTEM is dated 24 July and came from nd500x/GUEST, which no
  longer holds the file; its first 72185 bytes are equal. An old extraction, not today's ndtool.
- check_toolchain_files.py (ND_IMAGES set) reports two files changed: DDBTABLES-G06.VTM above and
  ~/ND500USERS/SYSTEM/UE-ERMSG-EN-C06.ERR (241664 bytes, md5 e79afefa..., expected 2064612d...).
  Neither was replaced.

| Program | In the shell now |
|---|---|
| MAC-1415C:PROG | loops at 125377B, no monitor call (regression from nd100x 992bb21, above) |
| PLANC-100-A-I01, -B-I01 | past 323B since ndmonlib a797b0b; loop with no output, as on lane 2 (section 22) |

## 17. Round of 2026-12-01 (noon): the MAC-1415C regression fixed at the loader, FMAC runs

The nd-lang session ran these. Lane 2 is SINTRAN III VSX/500 L on nd100x; "the shell" is nd100x --shell. No real
ND hardware is used.

### The start word was decoded wrong

125377B is `JMP I *-1` (P-relative, indirect, displacement -1; nd100-dis on the word), not
`JMP I ,B -1` as sections 3 and 16 say. B plays no part. MAC-1415C, traced in the shell from its
start:

    177777 125377 JMP I -1     through 177776B (173415B)
    173415 125377 JMP I -1     through 173414B (173010B)
    173010 054007 LDX 7        MAC sets X, then B (RADD SX DB), itself

So the start registers SINTRAN gives a program do not matter for MAC or FMAC; no rule for them
was needed, and none was built. What is known about them stays as section 3 measured (probe MONP9,
one BRF-linked program: A 0, D 3777B, T 1, X 027514B, B 002602B, L 027515B).

### The real cause: the program's last page went into the page-table shadow memory

The shell loads a :PROG right after cpu_reset(), with paging off. A CPU write to 177400B..177777B
with paging off goes to the page-table shadow memory (nd100x cpu_mms.c,
mms_is_address_shadow_memory), so the words of 177400B..177777B never reached memory. Since nd100x
992bb21 the program runs with paging on in ring 0, where 177777B is memory: it fetched 0 (STZ) and
ran through empty memory. Before 992bb21 it read the words back from the shadow memory, which is
why it worked then. SINTRAN brings a program in from the disc by DMA, which writes memory at every
address.

Fixed in nd100x 321b336: mms_dma_write_physical_memory (a bus write, the code dev_dma_write had),
used by dev_dma_write and by the :PROG loader. Test test_ndmon_shell test_prog_last_page (a program
started at 177777B through JMP I *-1, its last page checked in memory and run to its MON 0),
watched failing on HEAD (last page not in memory, stopped at P 000023B). ctest 109 of 109 passed.

Only programs whose Bank 1 reaches 177400B are touched. Of the compilers taken off the images
here, NDP-COMPILER-E (to 100641B), PED-ENG-J (to 177377B), QED-1644L, FTN-2090I and NPL do not; MAC-1415C
and FMAC-1408D do. PLANC-100-C, FORTRAN-100-F02, PICASSO and CC-100 were not rerun this round (their
images were not at hand); whether their Bank 1 reaches 177400B was not checked.

### MAC-1415C on MONQL:MAC, byte-equal with lane 2 again

The source must be wrapped as lane2-nd100.sh wraps a probe: `)9BEG`, the text, `)9END`, `)9EOF`,
`)LINE`, CR LF line ends, then even parity in bit 7. MONQL.MAC as it is in the repository (LF ends,
ending at `)FILL`) makes MAC read on past the end of the file: on lane 2 too it printed
`% **** ERROR AT: 000250 **** I/O-ERROR` and `NO SUCH PAGE`, with an empty MOBJ:BRF.

Wrapped: `)9ASSM MONQL:MAC,,"MOBJ:BRF"` writes a MOBJ.BRF of 1240 bytes in the shell, and `cmp`
with the MOBJ:BRF of the same run on lane 2 (taken back with ndtool -x) finds no difference.

### FMAC-1408D runs

Its directory entry on ND5000.IMG says 28791 bytes in 15 pages. The last word, 177777B, needs byte
28792, inside page 14 but past the byte count. With page 14 read whole from the image (ndtool -v
--stat lists the pages; the first 119 bytes of page 14 equal the end of the ndtool -x copy) the
word is 125377B. With that copy and nd100x 321b336 FMAC-1408D starts, prints `- MACF -` and
`IMAGE-FILE`, and reads the reply; given `)9ASSM ...` there it gives `NO SUCH FILE NAME` (42B, 56B),
which is FMAC's own question being answered with the wrong text, not a shell fault.

The loader was not changed for the byte count: a host file cut at the byte count does not hold the
byte SINTRAN reads from the disc page, so filling it would be a guess. The loader still refuses such
a file as truncated, by name. A copy for the shell must hold the whole last page.

| Program | In the shell now |
|---|---|
| MAC-1415C:PROG | assembles MONQL:MAC, BRF byte-equal with lane 2 |
| FMAC-1408D:PROG (whole last page) | runs to its IMAGE-FILE prompt |
| FMAC-1408D:PROG (byte-count copy), FMAC-1920C | refused: one byte short of the last Bank 1 word |

### MAC-1415C repeated after "run one program as a library call" (2026-12-01, evening)

Run by the nd-lang session. The exact setup, so it can be made again:

- `ndtool -x -F 'SYSTEM/MAC-1415C:PROG'` off `ND/c3/Tingo-HDD/raw/tingo_raw_debug.img` (28160 bytes),
  put in the private root as `MAC-1415C.PROG` and `SYSTEM/MAC-1415C.PROG`.
- `SYSTEM/MONQL.MAC`: `)9BEG`, tools/image/nd100-probes/MONQL.MAC, `)9END`, `)9EOF`, `)LINE`, CR LF
  line ends, bit 7 cleared, then even parity set in bit 7 (3239 bytes).
- `USERS.JSON` with SYSTEM directory 0, user 0; an ini with `[boot] device = none`,
  `[runtime] shell = yes`, `nd100_root` = the private root.
- In the root: `printf 'RUN-PROGRAM MAC-1415C\n)9ASSM MONQL:MAC,,"MOBJ:BRF"\n)9TSS\nEXIT\n' | nd100x --shell --config <ini>`.
- Lane 2: lane2-nd100.sh with `MAC_CMD=MAC-1415C` and a copy of ND5000.IMG that has
  MAC-1415C:PROG put on SYSTEM (plain `ndtool --put`).

Results: nd100x 70aa9c5 (before), a977655 (after) and 011a5c3 each give 000000 DIAGNOSTICS and a
MOBJ.BRF of 1240 bytes; all three are byte-equal (`cmp`) with the MONQL:BRF lane 2 wrote (nd100x
a977655 under SINTRAN). Nothing to fix.

## 18. Round of 2026-12-01 (night): five compilers rerun, PED-ENG-J as SYSTEM, COB-GEN-C00

The nd-lang session ran these. Lane 2 is SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh`, one
boot for all five); "the shell" is nd100x `--shell` at dbb5604 (external/ndmonlib 07abb2f). No real
ND hardware is used.

### The five compilers, rerun after the loader, records, run-one-program and echo changes

Programs taken off the images with ndtool 0.0.9 `-x`:
- PLANC-100-C from `cv/BD.IMG`, installed as PLANC-100:PROG (section 13);
- FORTRAN-100-F02 from `Frode2/Studio-54/adventure/nd100x/SMD0.IMG`. It is not on `c3/1325.img`,
  which has FORTRAN-100-G02 and -E00;
- PICASSO-COMPILER from `c3/2024/c3-recovered.img`;
- NDP-COMPILER-E and SPILL-MENY-NO:MENU from `SI1.img`;
- CC-100-A, CC-COM-100, CC-BRF-100 and the six CC-*.BRF from `HDD/BIGDISK0-L.IMG`;
- the DDBTABLES VTM files and UE-ERMSG-EN-C05:ERR from `ND5000.IMG`.

Sources, with even parity in bit 7 and CR LF line ends in both lanes:
- tests/oracle100/AS1.PLNC;
- FSRC:SYMB, a five-line FORTRAN program (PROGRAM, an assignment, WRITE, FORMAT, END);
- HELLO:C (`main() { printf("hello\n"); }`).

The shell root has USERS.JSON with SYSTEM directory_index 0, user_index 0. Lane 2 ran as user LANE2.

| Program | Input | Output file | Shell against lane 2 |
|---|---|---|---|
| PLANC-100-C | `COMPILE AS1:PLNC,"AS1:LIST","AS1"`, `EXIT` | AS1.LIST 632, AS1.BRF 250 bytes | both byte-equal; AS1.BRF also equal to tests/nd100-golden/AS1.BRF |
| FORTRAN-100-F02 | `COMPILE FSRC,1,"FOBJ"`, `EXIT` | FOBJ.BRF 263 bytes | byte-equal |
| PICASSO-COMPILER | `COMPILE FSRC,1,"FOBJE"`, `EXIT` (a FORTRAN text, so 5 errors/warnings in both) | FOBJE.PICO 1024 bytes | byte-equal |
| CC-100-A | `CC-100-A HELLO:C` | HELLO.BRF 114 bytes; `Errors: none`, `Code: 14w`, `Chks: 122420` in both | byte-equal |
| NDP-COMPILER-E | `6`, `COMPILE SPILL-MENY-NO:MENU,SPILL,"NDPOUT"`, `EXIT` (NDMON_TERMINAL_TYPE=0 in the shell) | NDPOUT.BRF 12324 bytes | bytes 57-58 (the 11B time) and 12321-12322 (the checksum) differ, as in section 12; the rest is equal |

The FORTRAN listing header shows the date each lane gives: `1 DEC 1996` in the shell (the decade
shift), `16 DEC 1988` on lane 2. FOBJ.BRF holds no date, so it is equal.

New stop, not followed up: given `HELP` at its `=>` prompt, PICASSO asks `COMMAND:`. Given a COMPILE
line there, it stops in the shell with `ReadFromFile (117B) from an ND-100 program on a file not open
for random read was not measured on SINTRAN III`. Not run on lane 2.

### PED-ENG-J as SYSTEM, both lanes

lane2-commands.sh can now run as a user the pack already has (ND_WORK_USER=SYSTEM): it adds the user
only when `ndtool -u` does not list it.

Files on SYSTEM in both lanes: PED-ENG-J:PROG and :HELP (SI1.img), UE-ERRORS-ENG-A:ERR and
DDBTABLES-C:VTM (cv/BD.IMG).
- Lane 2 printed `Format error in 'DDB-TABLES:VTM' file`, ` - ND Program Editor - Version J -
  1983-06-30` and `PED:`.
- The shell printed two empty lines and left (MON 0), as in section 14.

**The calls are the same in both lanes, up to the first 2B.** Traced with ND100X_GUEST_MON_TRACE on
lane 2 and ND100X_MON_TRACE in the shell, the calls match in order and registers: 76B, 50B, 76B, 143B,
16B, 1B, the 71B/72B pairs, 117B/120B, 312B, 143B, 13B, 263B, 16B, 50B, 74B, 144B, 3B, 4B and three
117B. This holds once the shell's 16B gives 0 as lane 2 does (NDMON_TERMINAL_TYPE=0). With the shell's
default of 6, the run goes another way at that 16B.

The first call after the three 117B is a 2B in both lanes: lane 2 prints `F` (the format error), the
shell prints CR.

**At that 2B, memory differs in one word.** Program and data space were dumped (ND100X_GUEST_MON_DUMP
`2@152320`), 64K words each. All words are equal except data word 021627B: 147410B in the shell,
147411B on lane 2. The 117B list at 022135B is the same in both.

Open: what word 021627B is, and which call or instruction sets it, is not found yet. The lane-2
trace does not show the return of the 50B, the 144B or the first two 117B, so their results cannot be
compared from it. Next step: dump at each of those calls in both lanes and find the first one after
which 021627B differs.

### COB-GEN-C00 (open)

Setup: COB-GEN-C00 (COBOL floppy) with DDBTABLES-E00:VTM and UE-ERMSG-EN-B:ERR, typed through a
pseudo-terminal.

What it does in the shell:
- it draws its first screen;
- it takes `MYPROG`, `MYPROGL` and `MYPROGR` for Input, List and Result file, each echoed in its
  field;
- after that, it shows the Result field again on each RETURN and makes no file;
- there is no stop by name.

Not run on lane 2 yet, so it is not known whether this is its answer to a wrong input or a shell
fault.

### nd120_tpe_pipe on GitHub (nd100x CI)

One run of nd100x CI failed nd120_tpe_pipe: run 46749435715, commit dbb5604. That commit changed only
a test CMake file over ca71f8f, where the test passed.
- The failure: `Impossible to clear IDENT on level 8` to `11` after 60 s.
- The same run had a UBSan report at src/cpu/cpu_instr.c:7263 (`(int)gA << 16`, left shift of 58618
  by 16 places).
- The rerun of the failed job passed.

A test that fails on one run and passes on the next with the same code is a defect. It is not written
into nd100x's BUGS.md yet.


## 19. Round of 2026-12-01 (late night): RDIV fixed, PED and COB-GEN same as lane 2, 117B 126B, FMAC past IMAGE-FILE, QED writes files

The nd-lang session ran these. Lane 2 is SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh`,
`lane2-nd100.sh`); "the shell" is nd100x `--shell` (7d21dda, then 49f6b2d with external/ndmonlib
086e99e, then 2d5712a). No real ND hardware is used.

### nd120_tpe_pipe on GitHub: the shift in RDIV

- The UBSan report is real: RDIV built AD as `((int)A << 16) | D`. With A >= 100000B that shifts a
  1 into the sign bit of int, undefined behaviour in C. The CI build has
  `-fno-sanitize-recover=undefined`, so nd100x stopped there and the test timed out after 60 s.
- Fixed in nd100x 7d21dda: AD is built as an unsigned 32-bit word, then made signed. The same shift
  in the old DIV routine and the two in MOVEW (A and X as bank bits) are changed too.
- Test test_rdiv: -7/2, -100000/7, -100000/-7, 100000/-7 and -2^31/1 (overflow, Z set). Built
  with the CI sanitizer flags, it stopped on the old line (`left shift of 65535 by 16 places`) and
  passes on the new one. ctest 111 of 111 in that build.
- Why only sometimes: TPE INSTRUCTION divides at 076623B by a count it measures against the clock.
  A temporary print of every RDIV, 16 runs: that count was different on every run (023446B to
  060746B), so it depends on host speed. The second RDIV, at 076626B, divides what the first one
  gave. Two runs of six with the old code hit the shift (A 177777B); the A value that makes the
  dividend at 076626B negative was not caught with the print on, so which count leads to it is an
  inference, not seen.
- `Impossible to clear IDENT on level 8` to `11` is printed on every run, passing ones too (16 of
  16 locally). It was not the cause. It is nd100x BUGS.md I1, with these facts added.

### PED-ENG-J: the same as lane 2, for both terminal types

Same files as section 18 (PED-ENG-J:PROG and :HELP from SI1.img, UE-ERRORS-ENG-A:ERR and
DDBTABLES-C:VTM from cv/BD.IMG), all on SYSTEM.

| Terminal type | Shell | Lane 2 |
|---|---|---|
| 0 (shell `NDMON_TERMINAL_TYPE=0`; lane 2 with none set) | `Format error in 'DDB-TABLES:VTM' file`, the banner, `PED:`; EXIT leaves | the same |
| 6 (shell default; lane 2 `@SET-TERMINAL-TYPE,,6`) | two empty lines, then MON 0 | empty lines, then `@` |

So what section 18 saw in the shell (two empty lines) is what SINTRAN does with terminal type 6.
`@SET-TERMINAL-TYPE 6` is refused with ILLEGAL PARAMETER; the form is `,,6` (Reference Manual
ND-60.128.5, @SET-TERMINAL-TYPE).

Data word 021627B: with type 0 every call has the same input registers on both lanes (76B to the
last 2B, compared call by call), and the output is the same, yet the word is still 147410B in the
shell and 147411B on lane 2. Dumps at each call (ND100X_GUEST_MON_DUMP) show it is 0 up to the
first 117B, 021620B at the first 117B and the first 120B on both lanes, and different from the
312B on. So it is written during the reads and writes on file 100B (three 117B, five 120B, each
2000B words; the shell gives 022B for each 117B). The dump fires only at the first call at a P,
so the later 117B and 120B could not be told apart; what writes the word was not found. Nothing
seen depends on it.

### COB-GEN-C00: the same as lane 2

Lane 2, terminal type 6, COB-GEN-C00 with UE-ERMSG-EN-B00:ERR and DDBTABLES-E00:VTM from the COBOL
floppy put on SYSTEM as UE-ERMSG-EN-B:ERR and DDBTABLES-E:VTM. (Under their floppy names it stops
with `Error in accessing DDBTABLES-E:VTM` / `AMBIGUOUS FILE NAME`: the pack has more than one
DDBTABLES-E... file.) Typed MYPROG, MYPROGL, MYPROGR, then two empty lines:

- each name gives `No such file name` and is shown again in the Input file field (row 5, column
  20); the escape sequences in the console log are the same as the shell prints;
- ESC does not leave it (it rings the bell).

So the field shown again on every RETURN (section 18) is COB-GEN asking for the input file again,
because MYPROG does not exist. Not a shell fault. The next step is a real COBOL source.

### 117B on a file opened for sequential write: 126B (PICASSO-COMPILER)

PICASSO-COMPILER, given `HELP` and then `COMPILE FSRC,1,"FOBJE"` at `COMMAND:`, opens its work file
PICASSO-01:WORK with 50B access 0 (sequential write, file 102B) and reads it with 117B. The shell
stopped there by name.

Probe tools/image/nd100-probes/MONRC.MAC (lane 2, one run): a new file opened with access 0 and
written with MON 2 (445B bytes), then the same file opened again with access 0; 117B block 0 and
block -1, 20B words. Every case: P+1, A 126B, the buffer not written, the count word 20B as it was,
T and X 0, D as before the call. (The case number prints as 000000 on both lanes, a fault in the
probe text; the three lines come in case order.)

Built in ndmonlib 086e99e: the ND-100 work part of 117B gives 126B there. Other access codes that
are not random read give 126B too; that is an inference from the ND-500 check, not measured.
Test test_mon_handlers (MONRC 01 to 03), watched failing first. 117B_ReadFromFile.yaml in ndmonlib
and NDInsight: the measurement and the change.

After that change PICASSO goes on. Given `HELP` and then `COMPILE FSRC,1,"FOBJE"`, it writes the
25-byte help text (CR LF `COMPILE <inp,list,obj.>`) into FSRC:SYMB and returns to `=>`. Lane 2 does
the same, and FSRC:SYMB is byte-equal (`cmp`).

### FMAC-1408D past IMAGE-FILE

The copy holding the whole last page: the ndtool -x copy (28791 bytes) and the rest of disc page
18607 of ND5000.IMG, the page whose first 119 bytes equal the end of the copy (30720 bytes; the word
at byte 28790 is 125377B). In the shell, answered as lane2-nd100.sh does:
`"M5MACIMG:DATA"`, `)9ASSM MONRC:MAC,,"MONRC:BRF"`, `)9TSS` (source wrapped as section 17):
`**** 000000 DIAGNOSTICS ****`, MON 0, and MONRC.BRF of 1884 bytes, byte-equal (`cmp`) with the
MONRC:BRF FMAC-1408D wrote on lane 2 in the MONRC run above. MONQL:MAC also assembles (1240 bytes,
000000 DIAGNOSTICS).

### QED-1644L: W wrote nothing; IOT 161xxxB is a monitor call

The session from the QED manual (ND-60.031.04 section 1.1): `A`, three lines, CTRL-L, `L 1,3`,
`L/HERE/`, `W "QTEST"`, `W"QTEST"`, `W QTEST`, `W TEL`, `EX`. On lane 2 (as SYSTEM): 20 WORDS
WRITTEN; an empty line, FILE ALREADY EXISTS, `?`; 20 WORDS WRITTEN; an empty line, NO SUCH FILE
NAME, `?`. QTEST:SYMB is 41 bytes, even parity in every byte. In the shell every W printed `?`, with
no monitor call at all.

- The call trace on lane 2 shows only 120B and 73B on file 101B for the first W, and no open call.
- QED's code has `IOT 1042` at 011451B, `IOT 1064` at 011475B and `IOT 1043` at 011477B. A
  temporary print of every IOT at 011440B-011510B, the same nd100x build on both lanes: both run
  them, with the same registers (A 011376B, T 2 for 161042B). On lane 2, for `W"QTEST"`, A is 76B
  after 161042B and SINTRAN prints FILE ALREADY EXISTS on 161064B; in the shell A is unchanged.
- The SINTRAN source for this: the level-14 handler for a privileged instruction, IIC06, `IF
  177600/\D=161000 THEN T:=177/\D; GO FAR MONCALL FI % IF 161XXX THEN MONCALL` (NDInsight
  SINTRAN/OS/13-INT14-HANDLER-DETAILED.md section 7.7). An IOT from ring 0 is a privileged
  instruction, so IOT 161000B-161177B from a program is monitor call 0-177B: here 42B
  (OpenFromBuffer, A the name, T 2), 64B (the error message for A) and 43B (CloseFile, T 177777B).
- Fixed in nd100x 2d5712a: in shell mode, with paging on and ring 0 or 1, IOT 161000B-161177B goes
  to the shell's monitor calls with the low seven bits. Test test_iot_mon (four numbers in the
  range, one outside), watched failing first. ctest 114 of 114, in a plain and a sanitizer build.
- After the fix the shell gives the lane-2 text for all four W commands, and QTEST:SYMB is the same
  41 bytes without bit 7, flagged `ndfs.parity` in its .xat (how ndmonlib keeps a file with parity
  on the host), so the program reads it back the same.
- NDInsight 13-INT14-HANDLER-DETAILED.md section 7.7 also says "User programs execute `MON n`
  (octal `161000` + n)". That sentence is wrong: MON is 153000B-153377B; 161xxxB is the IOT form.
  Not changed here.


## 20. Round of 2026-12-02: FTN, GPM, BASIC and NPL-1896D rerun; 50B abbreviations and the empty name; 27B in PLANC-100-A; PED word 021627B

The nd-lang session ran these. Lane 2 is SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh`, one boot
for all four, user SYSTEM; `lane2-nd100.sh` for the probe); "the shell" is nd100x `--shell` at da89bd5,
then 580861a (external/ndmonlib 060a532, then 5827146). No real ND hardware is used.

### The four programs, the same files in both lanes

Programs taken off the images with ndtool 0.0.9 `-x`: FTN-2090I from `c3/Tingo-HDD/raw/tingo_raw_debug.img`,
GPM-2365B and NPL-1896D from `SI1.img`, BASIC from `HDD/BIGDISK0-L.IMG`. Sources with CR LF line ends and
even parity in bit 7, the same bytes in both lanes: FSRC:SYMB (a five-line FORTRAN program), GSRC:SYMB (two
lines of text), NSRC:NPL (`SUBR S`, `A:=A+1`, `IF A=0 THEN EXIT FI`, `A SHR 2`, `RBUS`, `@EOF`).

| Program | Input | Shell against lane 2 |
|---|---|---|
| FTN-2090I | `COMPILE FSRC,1,"FOBJ"`, `EXIT` | listing and `5 LINES COMPILED . OCTAL SIZE= 46` the same; FOBJ.BRF (142 bytes) byte-equal |
| NPL-1896D | `@DEV NSRC:NPL,"NSRC:LIST","NSRC:MAC"` | `- END OF COMPILATION`, `0 ERRORS DETECTED` the same; NSRC:LIST byte-equal; NSRC:MAC (122 bytes) equal once the parity bit is put back: the shell keeps it without bit 7 and flags `ndfs.parity` in the .xat (section 19), lane 2 stores bit 7 |
| BASIC | `10 PRINT "HELLO"`, a FOR loop printing `I*I` for 1 to 3, `LIST`, `RUN`, `BYE` | LIST the same. RUN: shell `1 4 9`, lane 2 `0 0 0`. Not a shell fault: lane 2's machine is an ND-120/CX with 32-bit floating point (`fpp = 32`, needed for the ND-5000 nucleus), the shell's ini had `cpu = 100` (48-bit). The shell with `cpu = ND120CX`, `fpp = 32` prints `0 0 0` as lane 2. So this BASIC needs 48-bit floating point; byte-equal terminal text when both machines are the same |
| GPM-2365B | `Y`, `"GPMOUT"`, `GSRC`, an empty line | both lanes take the CR after `Y` as an empty output file name. Lane 2: AMBIGUOUS FILE NAME; shell: NO SUCH FILE NAME. Fixed below; now AMBIGUOUS FILE NAME in both |

The section 7 GPM run (GPMOUT written) is not what either lane does with this input now; the output file
run is below.

### 50B with access 0 and a name that is not a whole file name (probe MONSA)

GPM opens its output file with 50B, access 0, X the name (the terminator `'` alone for an empty line),
A the default type SYMB. Probe tools/image/nd100-probes/MONSA.MAC, lane 2, one run (the case numbers of
cases 1 to 4 print as 000000, a fault in the probe text; the lines come in case order):

| Case | Name, type, access | Lane 2 | Shell before |
|---|---|---|---|
| 01 | MSA-AB, DATA, 0 (abbreviates MSA-ABCD:DATA) | S, A 101B | 056B |
| 02 | empty, DATA, 0 (many DATA files) | P+1, 057B | 056B |
| 03 | empty, ZQZQ, 0 (one file, MSB-X, has the type) | 057B | 056B |
| 04 | empty, QZQZ, 0 (no file has the type) | 057B | 056B |
| 05 | MSA-AB, DATA, 1 | S, A 101B | S, A 101B |
| 06 | empty, ZQZQ, 1 | 057B | S (opened MSB-X) |

D came back 003777B on lane 2 in every case: the probe never loads D, and 3777B is the D SINTRAN starts a
program with (section 3). Built in ndmonlib 5827146: an abbreviation is looked up for every open of a
file that must exist (not only a read open), and an empty name with no user named gives 057B before any
lookup. Where SINTRAN's scan refuses the empty name was not carved. Test test_mon_handlers MONSA 01 to 06,
five checks watched failing first. ctest: ndmonlib 13 of 13 (terminal_types skipped, as before), nd100x
114 of 114, nd500x 70 of 70. YAML 50B in ndmonlib and NDInsight.

GPM with an output file, after the fix: input `Y"GPMOUT"` (the name on the same line as Y), `GSRC`,
an empty line. Both lanes print `OUTPUT FILE NAME: "GPMOUT"`, `INPUT FILE NAME:` twice, then AMBIGUOUS FILE
NAME for the empty line; GPMOUT:SYMB (37 bytes) is byte-equal (`cmp`).

### 27B in PLANC-100-A-I01: what the program uses

PLANC-100-A-I01 (from `c3/1325.img`) stops at its first 27B, 145 instructions in, P 000045B. Its code
there (Bank 1 from file byte 512, byte-swapped for nd100-dis):

    000040 STA I 51 / SAA 26 / STA I 50 / STZ I 40 / SAA 3
    000045 MON 27          A = 3: the parameter list, the description buffer at 26B
    000046 JAZ 2           A must be 0, else
    000047 MON 0           the program ends
    000050 SAX 26 / LDA ,X 24    reads word 24 of the buffer (data word 52B)

So it needs A = 0 (no devices connected) and reads word 24B, that is word 20 (RSEGM), which SINTRAN's
27B writes (corrected 2026-12-02: "word 24" first read here was the octal displacement; section 16
has the measured table). None of the words SINTRAN writes (0 to 22) is read in this
part of the code; whether later code reads them was not checked. The per-program and per-user records
(ndmonlib mon_session.h: MonRtDescription holds the terminal, the RT address, the name and an unsaved
register block) still hold no source for words 1 to 3, 6 to 22 or A. 27B stays a stop by name; the
choice of what the shell may write there is the owner's (section 16). PLANC-100-B-I01 not run.

### PED-ENG-J data word 021627B

From the shell trace (ND100X_MON_TRACE=2), the 117B and 120B parameter lists are built in the stack frame
of PED's wrappers at 153072B and 153130B (B-163B): the first 117B list is at 021626B, so 021627B is its
word 1, the pointer 021620B that section 19 saw. The later frames move to 021635B/021644B. Between the
last 120B and the 312B the only calls are 71B/72B pairs (A 1, T 1, X 021606B, the same on both lanes),
which write no memory. So the word is written by PED's own code in that stretch, from state that is not
in the memory dumps (equal in both lanes); which instruction was not found: a data breakpoint through
nd100x's DAP server could not be attached in the time (the attach request failed). Open.

**Found (2026-12-02).** The nd-lang session ran PED in the shell (nd100x 86019b3) with `--watch=021627:w` and
`--watch-skip` 0 to 5 (a watch hit used to end the run with no message; fixed in 86019b3, together
with DAP data watches that name a level, `dspace:0x16@1`). The writes to 021627B:

| Hit | P | Written |
|---|---|---|
| 1 | 153104B | 021620B, the 117B list's buffer pointer (the wrapper at 153072B) |
| 2, 4 | 153717B `STX I ,B -176` | 147411B, before each 117B on file 100B |
| 3, 5 | 153750B `STX ,B -200` after `AAX -1` | 147410B |

The 117B wrapper at 153116B returns through 153123B (A not 0, an error) or 153124B (A 0). Only the
error path reaches 153746B, which takes 1 off the word. In the shell each 117B on file 100B (the
scratch file, blocks 0, 1, 2) gives 022B No such page, because ndmonlib opens an empty scratch file for
each program and deletes it at the end; so the word ends 147410B. With a 5-page SCRATCH64.DATA kept
(ND500X_KEEP_SCRATCH) the word ends 147411B, as on lane 2 (dump at the 2B, `2@152320`). Lane 2's pack
(ND5000.IMG) holds (SCRATCH)SCRATCH01:DATA 34 pages, SCRATCH02 8, SCRATCH03 and 04 5 pages each, 05 and
up 0 (ndtool -t): SINTRAN keeps a terminal's scratch file and its pages between programs. Which of
them the lane-2 terminal uses was not measured; that its reads of blocks 0 to 2 gave A 0 is inferred
from the word, not seen.

So the word differs because the scratch file differs, not because of an instruction. The root is in
ndmonlib's scratch file (a fresh empty file per program, deleted at its end); keeping it per user and
terminal between programs, as SINTRAN does, is a change to ndmonlib not made in this round.

### MONSA and MONRC case numbers (probe text fault, fixed)

Cases 1 to 4 printed their number as 000000 because `STA CN` was more than 177B words before `CN`:
the P-relative displacement went negative and the store went elsewhere, and the real FMAC-1408D gives
no diagnostic for it (000000 DIAGNOSTICS; read from the real PMONSA:PROG: `004226` at 21B). Cases 5
and 6 were near enough. `CN` now sits in each probe's data next to the case code. Rerun with
lane2-nd100.sh, lane 2:

    MONSA                                   MONRC
    000001: S 000101 003777 000000 000113   000001: N 000126 003777 000000 000000 000000 000000 000020 000000 007777 007777 007777 007777 007777 007777 007777
    000002: N 000057 003777 000000 000120   000002: N 000126 003777 000000 000000 000000 000000 000020 000000 007777 007777 007777 007777 007777 007777 007777
    000003: N 000057 003777 000000 000120   000003: N 000126 003777 000000 000000 000000 177777 000020 000000 007777 007777 007777 007777 007777 007777 007777
    000004: N 000057 003777 000000 000120
    000005: S 000101 003777 000001 000113
    000006: N 000057 003777 000001 000120

The results are the same as before; only X moved (the name addresses moved by one word).
Seen on the way: for the MONSA name strings (ending in three apostrophes) the real MAC emits one word more than nd-lang's src/mac (two
`023400` words at the end, ours one); not followed up here.

## 21. Round of 2026-12-02: 27B copies from the core's RT description; the terminal's scratch file

The nd-lang session ran these. Lane 2 is SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-nd100.sh`,
`lane2-commands.sh`); "the shell" is nd100x `--shell` at a09b1c2 (external/ndmonlib e1fd11f). No real
ND hardware is used.

### 27B (owner decision 2026-12-02)

The owner's decision: the structure 27B copies is SINTRAN state that the central SINTRAN core in
ndmonlib keeps, and 27B copies from it. The structure is the internal RT description (26B words, SYMBOL-1-LIST
offsets) of the terminal's background RT program BAK01 (section 16 carve, RDSC 037404B). ndmonlib 4a761bd
keeps it in MonSystem (`w[]`, a `kept` bit per word, `connected_devices`) and 27B copies each word whose source
the core keeps, by the carved rules; the other words of the caller's buffer are left as they were.

| Word or register | Source in the core | Value |
|---|---|---|
| 20 RSEGM | RT word 21B, set by the loader (mon_program_load): the shells load no reentrant segment | 0 (lane 2 gave 0 to MONRA and PLANC-100-A-I01; that 0 means "none" is inference) |
| 21 | a constant in RDSC (`STZ ,X 25` at 037657B) | 0 |
| A | `connected_devices`: devices connected with 106B StartOnInterrupt (manual; CNCNT 037350B counts datafields owned by the RT description). 106B is not built, so none | 0 |
| 0..7, 16..19, 22 | not kept: queue links, status bits, times, BAK01's start address and segments (042105B and 000403B for two different programs, so not the loader's), SINTRAN memory addresses | left as they were (ndmonlib BUGS.md M43) |
| 8..15 | the register block: written only when SINTRAN takes BAK01 off the CPU, never in the shell (not the registers at the call) | left |
| D | 116B on lane 2, source not carved | left (M43) |

No SINTRAN code that zeroes the words that are not kept at a program start was found, so none of them is given 0.
Tests test_nd100_27B (failed first) and test_getrtdescr_27B_copies_kept_words; YAML 27B in ndmonlib and
NDInsight (726b50c).

PLANC-100-A-I01 and -B-I01 (from `ND/c3/1325.img`) in the shell now pass their 27B (A 0, word 20 0) and stop
167 instructions in at the next call, **323B SegmentOverlay** (P 000303B, A 3 the list), which has no ND-100
form. So the byte-for-byte comparison with lane 2 could not be run. 323B maps a reentrant segment; measuring
it on lane 2 and building it is the next step.

### The terminal's scratch file (owner chose: one per user and terminal, lasting)

Probe tools/image/nd100-probes/MONSC.MAC: 62B on 100B, 117B block 0 (prints word 0), 120B block 0 with
word n := that word + 1 + n, 120B block 50B, 62B. Lane 2, one boot, the files of a fresh pack copy:

| Step | Seen |
|---|---|
| LANE2: @LIST-OPEN-FILES | `FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1` |
| LANE2: PMONSC | 62B A 1 D 010000B (69632 bytes, 34 pages = SCRATCH01 on the pack); block 0 word 046105B, the pack's |
| LANE2: PMONSC again | the same size; block 0 word 046106B: the word the run before wrote |
| LOGOUT, SYSTEM log-in: @LIST-OPEN-FILES | the same file, SCRATCH01 |
| SYSTEM: PMONSC | 62B A 1 D 014000B (71680 bytes, 35 pages); block 0 word 000000B |
| LOGOUT, LANE2 log-in: PMONSC | 71680 bytes; block 0 word 000000B (not the 000001B SYSTEM's run wrote) |

The boot's own SYSTEM log-in (ND and START-SWAPPER only, nothing written to 100B) left the word 046105B.
A pack taken off after another run (lane2-nd100.sh: FMAC, BRF-LINKER, PMONSC) held SCRATCH01 at 71680 bytes,
all 0.

Rules taken from this:
- 100B is SCRATCHnn of the terminal (01 for terminal 1), the same file whichever user logs in there.
  That terminal n uses SCRATCHnn is inference from the names on the pack.
- Its content and length last between the programs of one log-in.
- At the log-out of a log-in that wrote it, the content goes (reads give 0) and the length stays. That
  "wrote it" is the condition is inference from two log-ins.
- The page more after the first log-out (69632 to 71680 bytes) is not explained.

Built in ndmonlib e1fd11f: the session record holds `scratch_file` "(SCRATCH)SCRATCHnn". 100B is opened
as it is and never deleted. `mon_session_logout` (shell exit; nd500x LOGOUT) sets the file to 0, length
kept, when the log-in wrote it. The page more and the other open points are in ndmonlib BUGS.md M44.
Test test_terminal_scratch_file_lasts: its checks within one log-in failed first; the log-out checks test a
new function. nd500x e7bb1cd opens 100B through mon_ensure_scratch_file.

PED-ENG-J in the shell (files of section 19, terminal type 0), word 021627B at the 2B at 152320B
(ND100X_GUEST_MON_DUMP), each run a new shell process:

| Shell | Word 021627B |
|---|---|
| ndmonlib 4a761bd (SCRATCH64 made new and deleted) | 147410B, 147410B |
| e1fd11f, empty root | run 1 147410B (no pages yet); runs 2 and 3 147411B (PED wrote 3 pages, the log-out cleared them and kept the length) |
| e1fd11f, SCRATCH01 taken off the lane-2 pack (34 pages) | 147411B at the first run, as on lane 2 |

Terminal text the same as lane 2 in every run. ctest: ndmonlib 13 of 13, nd100x 114 of 114,
nd500x 70 of 70.

## 22. Round of 2026-12-02: 323B SegmentOverlay; PLANC-100-A-I01 and -B-I01 loop on lane 2 too

The nd-lang session ran these. Lane 2 is SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh` for the
compilers, as LANE2; `lane2-nd100.sh` for the probe, as SYSTEM; `ND100X_GUEST_MON_TRACE` on); "the shell"
is nd100x `--shell` at 4838b33 (external/ndmonlib a797b0b). No real ND hardware is used.

### What 323B does (NPL source)

323B is SPLRE 071066B in NDInsight `SINTRAN/NPL-SOURCE/NPL/RP-P2-SEGADM.NPL` (the L07 index gives the same
address, `MON-CALL-INDEX.md`; there is no carve folder). Parameters (GET6): D0 SegmentNo, D1/D2 first page
and count of area 1, D3/D4 the same of area 2, D5 the clear flag. In order:

1. escape is turned off for the length of the call (5IESC in DFLAG), and put back at the end (ESPLRE);
2. the background segment (SEGM2+1) is checked; RSEGM and the page-owner table (POT) entry of the program
   are found;
3. SegmentNo 0 and RSEGM 0: the program's swap copy is written back (WSEGX);
4. SegmentNo not 0: it must be a legal, demand, ring-0 segment on page table 1 or 2, else ERROR 15;
5. each area is checked by CCHLIMS: end = first + count; carry, first above 200B, or end above T gives
   ERROR 15 ILLEGAL SEGMENT NUMBER (where T comes from is not carved);
6. clear flag not 0: the POT entry is filled with the background segment; else, when RSEGM is not 0, the
   pages of the old areas are given back;
7. the bitmap is set to all ones; with SegmentNo not 0 the bits of the new areas are cleared, and pages of
   the background segment inside the new areas are moved to a dummy segment;
8. RSEGM := SegmentNo; back to the program.

### The probe MONSO (lane 2)

tools/image/nd100-probes/MONSO.MAC: seven cases, D T X loaded 1111B 2222B 3333B, then case number, N or S,
A D T X after the call.

| Case | SegmentNo, Page1A1, NoPageA1, Page1A2, NoPageA2, ClearFlag | Lane 2 |
|---|---|---|
| 1 | 0, 0, 100B, 104B, 23B, 1 (the PLANC-100-A-I01 call) | N 000140 000116 002222 003333 |
| 2 | 0, 0, 100B, 104B, 23B, 0 | the same |
| 3 | 0, 0, 0, 0, 0, 0 | the same |
| 4 | 0, 177B, 1, 0, 0, 0 | the same |
| 5 | 0, 0, 101B, 0, 0, 0 | the same |
| 6 | 0, 201B, 0, 0, 0, 0 | `ERROR 15 AT 57; ILLEGAL SEGMENT NUMBER`, `SEGMENT NO.: 0`, program stopped |
| 7 | 5, 0, 1, 0, 0, 0 | not reached |

D came back 000116B in the probe; in PLANC-100-A-I01 it came back as it was (000023B). Not carved.

### PLANC-100-A-I01 and -B-I01 on lane 2

(Section 24: these copies, off c3/1325.img, are damaged; the undamaged ones compile.)

Both, started by name as LANE2 with AS1:PLNC on the pack, print nothing in 60 s and never take the
COMPILE line. The trace shows them going round 27B (P 000045B, A 0 back), 323B (P 000303B, the list above,
back at P+1 with A D T X as they were), 34B (A 2000B), 33B (A 240B), and 27B again: 621 rounds for A and
8578 for B before the run was stopped. So the compile of a small source cannot be compared: the real
programs, run as :PROG files, do not compile on lane 2 either. How they are meant to be started is not
found (inference: with a reentrant segment, so that RSEGM is not 0).

### In the shell

ndmonlib a797b0b: 323B from an ND-100 program with SegmentNo 0, RSEGM 0 and both areas inside pages 0..200B
sets RSEGM 0 and comes back at P+1 with A T X as loaded. Stopped by name (ndmonlib BUGS.md M45): a segment
other than 0, RSEGM not 0, an area ending above 200B, a first page above 200B (ERROR 15 on lane 2), and D is
left. Test test_nd100_323B (one check failed before the change). YAML 323B in ndmonlib and NDInsight.

PLANC-100-A-I01 and -B-I01 in the shell now go round 27B, 323B (and 34B, 33B, done inside nd100x) with no
output, the same as on lane 2. There is no next stopping call.

## 23. Round of 2026-12-02: QED-1644L, PARITY ERROR AT LINE n from a console without the parity bit

sintranx BUGS S12: after `A` every typed line gives PARITY ERROR AT LINE 1; its window gives the bytes with
bit 7 clear. Same program file (17468 bytes) in all runs, nd100x 0342132 source, ndmonlib 5b7c657.

| Lane | 1B at 020213B, T 1, for `A` CR `HELLO FROM QED` CR | QED |
|---|---|---|
| lane 2 (SINTRAN III VSX/500 L on nd100x, user LANE2; A at 020215B after the call, from the debugger's trace ring) | 101 215 110 305 314 314 317 240 306 322 317 115 240 321 305 104 215 | takes the text |
| nd100x shell, keys on a pseudo terminal (ND100X_MON_TRACE) | the same | takes the text |
| nd100_run_program, a session console giving even parity in bit 7 | the same | takes the text |
| nd100_run_program, a session console giving bit 7 clear (as sintranx) | 101 015 110 105 114 114 117 040 106 122 117 115 040 121 105 104 015 | PARITY ERROR AT LINE 1 at each byte with an odd number of ones: 015 105 114 117 040 106 122 121; none at 101 110 115 104 |

What QED tests (007244B, every character read; the same code for the terminal and a file was not checked):
X = the byte AND 177B, T = word X of the table at 007027B (all 128 words are the character with even parity,
read from the file), `SKP IF DT EQL SA`. Equal: A AND 177B and back. Not equal: the word at 002373B (1 in the
file) is 0, or the byte is 377B: taken without a message; else the text at 007227B, `$PARITY ERROR AT LINE \`.
Manual ND-60.031.04: PARITY ERROR AT LINE n, "a character with wrong parity was read"; MODE operand PI checks
parity on input. That 002373B is PI is an inference. Not its work file: the message comes in the 1B path.

Cause: the parity bit is the terminal's. In nd100x the terminal card sets it on what comes in
(device_terminal.c, 8 data bits), so SINTRAN III on lane 2 and the shell, which reads through the same card,
both get it. A session console is the terminal and ndmonlib hands its bytes on as they are. Nothing was
changed in ndmonlib or nd100x: sintranx's read_char, peek_char and peek_waiting must give even parity
(mon_even_parity). No real ND hardware was used: what a real terminal line gives was not measured.

`1,$P` typed at the `*`, after CTRL-L has ended the text, gives `?` on lane 2 and in the shell alike.

### The text ends at CTRL-L, not at "."

Typed: `QED`, `A`, `HELLO FROM QED`, `.`, `1,$P`, each with RETURN; then CTRL-L, `L 1,$`, `1,$P`. Lane 2, the
nd100x shell and a run-library session console with even parity gave the same screen: after `1,$P` RETURN no
`?` and no `*`; `*` at CTRL-L; `L 1,$` lists three lines, `HELLO FROM QED`, `.` and `1,$P`; `1,$P` at the `*`
gives `?`. 1B gave the same bytes on the three for `.` RETURN `1,$P` RETURN CTRL-L: 056 215 261 254 044 120
215 014 (056B has four one bits, so its parity bit is 0). Lane 2 also shows 215 after 014: its script types
RETURN after CTRL-L, and QED prints a second `*`. On lane 2 the bytes were read up to `L 1,$` RETURN, the last
`1,$P` from the screen only. Manual ND-60.031.04 (APPEND, INSERT, CHANGE): the text is ended by (CTRL)L. The
place in QED's code that tests 014B was not looked up.

## 24. Round of 2026-12-02: PLANC-100-I01 compiles on lane 2 and in the shell; 321B function 7

Lane 2 is SINTRAN III VSX/500 L on nd100x, user SYSTEM, a private copy of ND5000.IMG; the shell is nd100x
`--shell`. No real ND hardware.

### How PLANC-100-A-I01 and -B-I01 are installed and started

They are one program on two segments, not two compilers: A holds the main program (start 0, restart 1), B the
second segment. The lines that install them stand as text (HENT-MODE) on the disk, pages 16070 and 24848 of
c3/1325.img, and on c3/2024/c3-recovered.img:

    @DUMP-PROGRAM-REENTRANT PLANC-100-I01 (SYSTEM)PLANC-100-A-I01,XPLANC1
    @LOAD-REENTRANT-SEGMENT (SYSTEM)PLANC-100-B-I01,XPLANC2

and the program is started by name, `PLANC-100-I01`. The same pair of commands is in ND-60158-5 (Symbolic
Debugger, 2.2.1); the commands are in ND-30.003.7 pages 115 to 117. 1325.img also has PLANC-100-I01 in its
reentrant table. PLANC-100-C is one :PROG, installed as PLANC-100:PROG and started by name.

### The cause of the loop: damaged files

The copies measured in section 22 came off c3/1325.img, a read of the disk that lost pages (the 2024 reads of
the same disk are c3-recovered.img and c3_2024_1, _2, _5, _6, _7). Compared page by page (2048 bytes): A
differs in 29 pages, 11 of them all zero on 1325.img only; B in 1 page. The six 2024 reads give one and the
same A (MD5 5545a832eefcbd58d05580e8dbdec68c, 397312 bytes) and B (b5cd8969289f7c54a7027f5f5819888a, 395264
bytes). The reentrant install does not cure the 1325.img copies: dumped as above they loop 27B, 323B, 34B,
33B as before (16840 rounds).

### Lane 2

tools/image/lane2-planc100-i.sh with the c3-recovered.img copies. LIST-REENTRANT: `0B 1B 132B PLANC-100-I01`.
`- ND-100 Planc Compiler - July 22, 1988   Version I`, the prompt `*`, then nine sources of tests/oracle100
compiled, no diagnostics: CHATLIB PQ1 LVP PKN6 PKN4 LS EL8 EL5 AS1. One compile makes one 323B and no 322B,
so XPLANC2 was not asked for. What asks for it is not known.

### 321B function 7 (probes MONTA, MONTB, MONTC)

A 7, X a 40B-word area of 7777B, T 0 and T 1: skip, A D T X unchanged.

| Before the call | Words at X (the rest left) |
|---|---|
| log in, nothing else (MONTA) | 0 0 |
| 64B with 46B (MONTA) | 46B 3 0 |
| 50B OpenFile of a file that is not there (MONTB) | 0 0 |
| 64B 52B, 64B 56B (MONTB) | 56B 3 0 |
| 64B with 1046B (MONTB) | 1046B 2 0 |
| read again | 0 0 |
| the program before ended with 64B 56B, 0B | 0 0 |
| the program before ended with 65B 46B (MONTC) | 46B 3 0 |
| `NOSUCHCMD` at the @ prompt | 56B 3 0 |
| the program before stopped with ESCAPE (`USER BREAK AT`) | 0 5 |

So it is the terminal's last error, cleared by the read and by 0B, not by the end through 65B. The worker
(065747B in 003-S3CP): word 0 RERNU, word 2 RERPR, word 1 from UEFLG bits or RERNU; the full reading is in
the 321B YAML. Not measured: a program that ended in another way, and the FLQER arm.

### In the shell

`RUN-PROGRAM PLANC-100-A-I01` stopped by name at 321B function 7. Built in ndmonlib 95bcdca (tests in
test_mon_handlers, seven checks failed first; BUGS.md M42); pins in nd100x 8c62731 and nd500x 7b8b55e. With
that nd100x (ctest 115 of 115) the nine sources compile and the nine LIST and nine BRF files are byte-equal
to lane 2 (`cmp`). PLANC-100-B-I01 is not loaded; a compile that asks for a segment with 322B stops by name,
as does 323B with a segment other than 0 (M45). HELP, LIST ON, DEBUG-MODE ON and six more sources (EK100,
EM00, EO1, HN5, PE2, LVM) also ran in the shell without 322B; those were not compared with lane 2.

## 25. Round of 2026-12-02: a second program in one run of the nd100x shell; lines typed ahead

A scripted run (commands on standard input) with two programs started only the first, with any program: nd100x
left its shell for good when a program was started and ended with it (nd100x 763a4f4, 2026-07-23; it never
worked later). Not from 0342132, 772fd42 or fa871e5, not the program, not the script.

Lane 2 (SINTRAN III VSX/500 L on nd100x, user SYSTEM; lane2-nd100.sh with RUN_ARGS=$'\rDATCL\rTIME-USED', so the
three lines come at once):

| Program | Typed | After it |
|---|---|---|
| TWOA: counts, writes A, 0B | PTWOA, DATCL, TIME-USED | `A`, `@DATCL` and the date, `@TIME-USED` and the times |
| TWOB: reads one byte with 1B, writes it, 0B | the same | `DD`, `@ATCL`: NO SUCH FILE NAME, then `@TIME-USED` runs |
| TWOD: loops; DATCL typed, then ESCAPE | | `USER BREAK AT 0B`, `@`; DATCL is not run |

So the lines typed ahead stay in the terminal's input buffer, a program reads them as its own input, what it
leaves is the next command. Not measured: what stays after a program that SINTRAN III stopped by an error.

In the shell since nd100x b1af591 (test shell_two_programs, 5 of 5 failed before): back at the prompt after 0B and
after a stop by name, with the keys not read; a `--script` file goes on. Two PLANC-100-A-I01 compiles (LS, PQ1) in
one run, no diagnostics. Files that a program stopped by name left open are not closed (inference from the code:
0B closes them, the stop does not). tools/moncall/run-nd100.sh reads the program's output up to the prompt now:
18 of 18 probes equal (all 18 differed by the prompt lines with the old script).

## 26. Round of 2026-12-02: what PLANC-100-B-I01 does when it is started by name

Lane 2 (SINTRAN III VSX/500 L on nd100x, user SYSTEM, a private copy of ND5000.IMG), the undamaged file (MD5
b5cd8969289f7c54a7027f5f5819888a), nd100x's debugger: breakpoints at 000045B (27B) and 000303B (323B) and the
trace ring. Stops in order: 000045B, 000303B, 000045B, 000303B, 000045B: the program goes round. The way back, read
from the ring: the copy loop 000311B to 000320B ends, `EXIT` at 000312B, `JMP I *-55` at 000057B, which goes through word
000002B, then `JMP 12` at 000000B, the start, and 34B and 33B again. Word 000002B is the main program address: 000000B
in B, 002075B in A (read from the two files; the code of 000000B to 000057B is otherwise the same, words 6 to 11B too
differ). So B has no main program. In the shell the same: 27B, 323B, 27B, 323B with no end (`ND100X_MON_TRACE`).

It is so in the file, so older than any script. B is the second segment of the reentrant PLANC-100-I01 (section 24), and
is started by nobody. Why ESCAPE is often not answered: section 27.

## 27. Round of 2026-12-02: ESCAPE while PLANC-100-B-I01 goes round

Lane 2 (SINTRAN III VSX/500 L on nd100x c5f197b, user SYSTEM, `ND100X_INPUT_TRACE`, nd100x's debugger). Every ESCAPE that was
sent while the machine ran has K, Q and C in the trace: the key came in, was queued and was read by the CPU. So the terminal interrupt is not lost.

SINTRAN drops it. The routine ESCAP (007050B in the L07 symbols) loads DFLAG at 007064B (`LDA ,B -12`) and tests bit 15B (5IESC)
at 007065B (`BSKP ONE 150 DA`); with the bit set it returns at 007067B. Breakpoint at 007065B, level 12: nine ESCAPEs in one
session, all nine with DFLAG 020000B, so bit 15B set, and none answered. The branch with the bit clear is read from the code, not seen in the debugger.

323B (SegmentOverlay) sets the bit: SPLRE, `X.TTIFIELD.DFLAG=:SVDFLAG BONE 5IESC` (NDInsight, RP-P2-SEGADM.NPL, 071072B), and
ESPLRE (071043B) clears it at the end if it was clear before. DFLAG was 0 when 323B was entered in the two stops where it was
read (071074B), and a breakpoint there with the condition A > 0 did not stop in the runs below; so the bit is
set only for the length of a call. The program calls 323B without end and the calls contain page reads, so most ESCAPEs fall inside one.

Measured, ESCAPE once a second until `USER BREAK AT`: answered at ESCAPE number 5, 12, 7, 8, 16 (14 and 2 in two goes), 15, 49, 10, 14, 3, 5, 9, 14, 15, 13, 15
(sixteen runs); no answer in 60 ESCAPEs in two further sessions (a third one was stopped by the debugger and does not count). The addresses in the answers: 304B (the word after 323B),
13B to 22B and 37246B to 37377B, the copy loop and other places outside a call.

So it is SINTRAN III's own behaviour, not a fault of nd100x. Not shown: that the two sessions without an answer
had the same cause and not something more; DFLAG was not read in the long ones.
