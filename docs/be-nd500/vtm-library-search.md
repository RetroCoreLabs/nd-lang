# The screen library for the ND-500: search and result

Date: 2026-10-12.

## Result in four lines

- **Found.** The chat client links for the ND-500 with two more libraries, both already on
  disk: `INTERF.NRF` (the ND-500 form of PLANC-SCREEN-H, the ND-100 `INTRF1B`) and
  `COBOL-85-LIB.NRF` (the COBOL-85 runtime, which holds the whole VTM library; it is already
  in `~/ND500USERS/SYSTEM`).
- **Proof:** the objects made by the real PLANC-500 compiler link with no undefined
  reference when those two are added (section 5).
- **One thing is still open, and it is in our compiler, not in a library:** objects made by
  `planc` leave 3 references undefined, to `BLANKSCREEN` (2) and `RESETSCREEN` (1). The
  library and the real compiler's object both spell these with 10 letters, `BLANKSCREE` and
  `RESETSCREE`; `planc` writes 11.
- **"36 undefined names" is 36 references to 11 names**, not 36 names (section 1).

Trees named in this document:

- *the NDInsight repository* - the documentation and software repository.
- *the D: tree under ND* - the big tree of extracted ND software and disk images.
- `~/...` - the WSL home directory.
- *scratch* - `~/npc-vtm-search/`, where every script and every result file of this search is.

Every number below came from a command that was run. The scripts are in scratch and are
named where they are used.

---

## 1. What is missing

### 1.1 How the list was made

`CHAT.PLNC`, `CHATARR.PLNC` and `CHATLIB.PLNC` (copies from `SINTRAN/XMSG/SINTRAN-CHAT` in
the NDInsight repository) were compiled with `build/planc -I tests/corpus/include`,
assembled with `nd500-as`, and linked with `build/src/ndtools/ndlink/ndlink -v` against
`XMP-500-B02.NRF`, `MON-CALL-LIB-A00.NRF` and `PLANC-LIB.NRF`. The linker answered:

```
ndlink: 36 undefined references; the first is 'VTDSCR' at 12735B P01
```

`ndlink` has no option that lists every undefined name (its usage text shows `-v`,
`--language`, `-l`, `-o` only), and it stops at the first one. `src/ndtools/ndlink/link.c` shows
that the number is a count of open fixups, that is of **references**. So the names were
worked out another way (scratch: `missing.sh`, `relcount.py`):

1. names the three objects refer to (`nd500-dump -u`): 160;
2. minus names the three objects define (`nd500-dump -s`) and names the three libraries
   define (LIB, DEF and DDF groups, decoded with scratch `nrfsyms.py`): 25 names are left;
3. for each of the 25, count the relocations in the objects that point at it
   (`nd500-dump -r`).

The relocation counts add up to exactly 36, the linker's number.

### 1.2 The 11 names that are referenced (36 references)

All 36 references are in `CHAT.o`. `CHATARR.o` and `CHATLIB.o` have none.

| Name | References | Imported at | Routine heading |
|---|---|---|---|
| `BYTDIS` | 16 | `SCREEN.SYMB` line 1-2 | `ROUTINE VOID,VOID(INTEGER,INTEGER,INTEGER,BYTES,BYTES)` |
| `INTDIS` | 1 | `SCREEN.SYMB` line 5-6 | `ROUTINE VOID,VOID(INTEGER,INTEGER,INTEGER,INTEGER4,BYTES)` |
| `FRAME` | 2 | `SCREEN.SYMB` line 15-16 | `ROUTINE VOID,VOID(INTEGER,INTEGER,INTEGER,INTEGER,BYTES)` |
| `FULLBAR` | 4 | `SCREEN.SYMB` line 17 | `ROUTINE VOID,VOID(INTEGER,INTEGER,INTEGER,INTEGER)` |
| `BLANKSCREEN` | 2 | `SCREEN.SYMB` line 21 | `ROUTINE VOID,VOID` |
| `RESETSCREEN` | 1 | `SCREEN.SYMB` line 24 | `ROUTINE VOID,VOID` |
| `VTPCUR` | 1 | `CHAT.PLNC` line 150 | `ROUTINE VOID, INTEGER (INTEGER, INTEGER)` |
| `VTDSCR` | 2 | `CHAT.PLNC` line 154 | `ROUTINE VOID, INTEGER (INTEGER, INTEGER, INTEGER, INTEGER)` |
| `VTCREC` | 4 | `CHAT.PLNC` line 156 | `ROUTINE VOID, INTEGER (INTEGER, INTEGER, INTEGER, INTEGER)` |
| `VTWBUF` | 2 | `CHAT.PLNC` line 159 | `ROUTINE VOID, INTEGER` |
| `VTINBT` | 1 | `CHAT.PLNC` line 175-176 | `ROUTINE VOID, INTEGER (INTEGER, INTEGER, INTEGER WRITE, INTEGER)` |

`SCREEN.SYMB` is included at `CHAT.PLNC` line 122 (`$INCLUDE screen`). The copy in
`tests/corpus/include` is byte for byte the same as the one in the SINTRAN-CHAT folder
(`cmp`). The comments in `CHAT.PLNC` lines 148-174 say what the VT routines do: `VTPCUR` is
(line, position); `VTDSCR` sets the viewport; `VTCREC` clears a rectangle; `VTWBUF` flushes;
`VTINBT` reads one key decoded by VTM.

### 1.3 The 14 names that are imported and never called (0 references)

These are undefined in the symbol table but no relocation points at them, so they do not
stop a link.

| Name | Imported at | Heading or note |
|---|---|---|
| `BYTACC` | `SCREEN.SYMB` line 3-4 | `ROUTINE VOID,BYTES(INTEGER,INTEGER,INTEGER,BYTES READ WRITE,BYTES)` |
| `INTACC` | `SCREEN.SYMB` line 7-8 | `ROUTINE VOID,BYTES(INTEGER,INTEGER,INTEGER,INTEGER4 READ WRITE,BYTES)` |
| `REALDIS` | `SCREEN.SYMB` line 9-11 | `ROUTINE VOID,VOID(INTEGER,INTEGER,BYTE,INTEGER,INTEGER,REAL8,BYTES)` |
| `REALACC` | `SCREEN.SYMB` line 12-13 | `ROUTINE VOID,BYTES(INTEGER,INTEGER,INTEGER,REAL8 READ WRITE,BYTES)` |
| `SPARSEBAR` | `SCREEN.SYMB` line 19-20 | `ROUTINE VOID,VOID(INTEGER,INTEGER,INTEGER,INTEGER)` |
| `BLANKAREA` | `SCREEN.SYMB` line 22-23 | `ROUTINE VOID,VOID(INTEGER,INTEGER,INTEGER,INTEGER)` |
| `XMPFDUB` `XMPFDBK` `XMPFWDF` `XMPFSIN` `XMPFABR` `XMPFCRD` `XMPFSTD` `XMPFSMC` | `XMP-B02.IMPT` lines 132, 136, 138, 146, 149, 151, 153, 156 (included at `CHAT.PLNC` line 112) | `XMP-100-1-B02.BRF` defines all eight; `XMP-500-B02.NRF` defines none of them (both files decoded) |

---

## 2. The ND-100 libraries

The BRF files were decoded with scratch `brfsyms.py`, written from the BRF format note in
the NDInsight repository (`SINTRAN/File-Formats/BRF-FILE-FORMAT.md`). Every file walks from
its first byte to an EOF group, and every unit checksum is right (see the note at the end
of this section).

Where they are: `SINTRAN/XMSG/sync-testui/` in the NDInsight repository. `INTRF1B.BRF` is
also in `SINTRAN/XMSG/TESTUI/`, and is byte for byte the file `INTERF-1B.BRF` on the
PLANC-SCREEN-H floppy (same md5). The same five names with the same sizes are listed under
user SYSTEM in three disk images of `~/repos/nd100x` (first: `BIGDISK0-K-100.IMG`).

| File | Bytes | Units | Words loaded | Which of the 25 names it defines |
|---|---|---|---|---|
| `INTRF1B.BRF` | 34666 | 34 | 14149 | `BYTDIS` `INTDIS` `FRAME` `FULLBAR` `BLANKSC` `RESETSC` `BYTACC` `INTACC` `REALDIS` `REALACC` `SPARSEB` `BLANKAR` |
| `VTMR.BRF` | 28052 | 78 | 9296 | `VTDSCR` `VTCREC` `VTINBT` `VTPCUR` `VTWBUF` |
| `VTMDATA.BRF` | 3416 | 1 | 1237 | none of the 25 (it defines the data names `VTMR` refers to: `VTDDB`, `VTOUTBU`, `VTVXORG` ...) |
| `VTMARR.BRF` | 9585 | 1 | 4729 | none of the 25 (it defines one name, `VTI4DDB`, the terminal-type array) |
| `XMP-100-1-B02.BRF` | 8281 | 55 | 2450 | the eight `XMPF...` names of section 1.3 |

Notes:

- A BRF name holds 7 letters, so the ND-100 library spells `BLANKSC`, `RESETSC`,
  `SPARSEB`, `BLANKAR`.
- `INTRF1B` itself needs VTM. Names it refers to and does not define: `VTBREAD` `VTCREC`
  `VTDBUF` `VTEXIT` `VTINFO` `VTINIT` `VTPCUR` `VTWBUF` `VTWRIT`, `MON71`, and PLANC
  runtime names (`5BCPC`, `5DADD`, `5ERET`, `5XMOV` ...).
- `VTMR` refers to these monitor call routines: `MON1` `MON2` `MON3` `MON4` `MON13` `MON16`
  `MON17` `MON22` `MON43` `MON50` `MON74` `MN104` `MN143` `MN144` `MN162` `MN262` `MN263`
  `MN310` `MN312`.
- Where the ND-100 VTM files came from is written in the NDInsight repository,
  `Developer/Languages/Application/PLANC-VTM-PROGRAMMING-GUIDE.md` lines 94-113: the FOCUS
  product ND-10188, part 3, files `VTM-R-D:BRF` (28052 bytes), `VTM-DATA-D:BRF` (3416),
  `VTM-1B-ARRAY-D-C:BRF` (9585), renamed `VTMR`, `VTMDATA`, `VTMARR`. The sizes match the
  files decoded here.
- Checksum: the format note says a unit's sum plus its checksum word is 177777 octal. In
  the units that were printed one by one (`VTMCPOS`, `VTMCPAR`, `VTMDATA`, the first eight
  of `VTMR`) the sum is 0. The decoder takes either value, and with that every unit of
  every file in the table passes (34, 78, 1, 1 and 55 units).

---

## 3. The ND-500 form

### 3.1 The two libraries that settle the link

**`INTERF.NRF` - PLANC-SCREEN-H for the ND-500.** 34679 bytes, 34 modules, language PLANC.
In the D: tree under ND at `tingo/extracted/planc-screen-h/INTERF.NRF`; it comes from the
floppy image `tingo/8_nd_f17b_planc-screen-h.img` (volume `PLANC-SCREEN-H`, file
`INTERF:NRF`, dated 1987-01-09, next to `INTERF-1B:BRF`, `INTERF-2B:BRF`, `SCREEN:SYMB`).
It defines `BYTDIS` `INTDIS` `FRAME` `FULLBAR` `BLANKSCREE` `RESETSCREE` `BYTACC` `INTACC`
`REALDIS` `REALACC` `SPARSEBAR` `BLANKAREA`. Names it refers to and does not define:
`VTBREAD` `VTCREC` `VTDBUF` `VTEXIT` `VTINFO` `VTINIT` `VTPCUR` `VTWBUF` `VTWRIT` and
`MON71`. No article number was found for this floppy (NDInsight repository,
`Installation/Software/ND-PLANC-SCREEN-H/README.md`).

**`COBOL-85-LIB.NRF` - holds the whole VTM library.** 289308 bytes, 352 modules; its first
group is the message `COBOL-85-LIB-K01`. 89 of its modules define a name starting `VT` or
`IVT` (420 LIB/DEF/DDF groups), among them `VTDSCR` `VTCREC` `VTINBT` `VTPCUR` `VTWBUF`
`VTBREAD` `VTDBUF` `VTEXIT` `VTINFO` `VTINIT` `VTWRIT` - every VT name the client and
`INTERF.NRF` need. The same file (same md5) is in six places:

- `~/ND500USERS/SYSTEM/COBOL-85-LIB.NRF` and `~/npc-oracle-root/SYSTEM/COBOL-85-LIB.NRF`
- the NDInsight repository, `SINTRAN/ND500-APPS/_shared/files/COBOL-85-LIB.NRF`
- the D: tree under ND: `500/ND500USERS/SYSTEM/COBOL-85-LIB.NRF`,
  `500/cobol-k01/COBOL-85-LIB-K01.NRF`, `500/cobol/cobol-85-lib-k01.nrf` (and inside the
  floppy image `500/cobol/ND-disk-00092.img`)

The NDInsight repository already says this file holds the whole VTM library
(`Developer/Languages/Application/VTM-API-REFERENCE.md` lines 45 and 493-494).

### 3.2 Other ND-500 libraries that hold the same 89 VT modules

All decoded; each defines all eleven VT names above.

| File | Bytes | Where |
|---|---|---|
| `UNIQ-DIV-A00.NRF` | 59802 | D: tree, `tingo/extracted/unique500-2/`; from floppy `tingo/8_nd_f0b_10730a02-en-2s.img` (UNIQUE, ND-10730 A02), dated 1985-08-21. 110 modules: the 89 VT modules, the monitor call routines they need, and little else |
| `COBOL-LIB-J02.NRF` | 284432 | inside disk image `HDD/HD00_imaged.img`, user SYSTEM |
| `DOC-LIB-C05.NRF` | 123020 | inside the same image, user DIALOG-SYS |
| `UNIQ-S-LIB-C06.NRF` | 116231 | inside the same image, user DIALOG-SYS |
| `XTRA-2-C06.NRF` | 120651 | inside the same image, user DIALOG-SYS |

Copies taken out of the image are in scratch under `img-nrf/24/`.

### 3.3 What the named candidate is

`tingo/extracted/unique500-3/UNIQ-SCR-VTM-A02.NRF` (45035 bytes, 41 modules, language
FORTRAN, floppy `8_nd_f0b_10730a02-en-3.img`, dated 1985-07-02) is the screen layer of
UNIQUE. It **uses** VTM and does not hold it: it defines 41 routines named `US...`
(`USINIT`, `USDISP`, `USEDIT`, `USOUTF` ...) and refers to `IVTAINF` `IVTATTR` `IVTBREA`
`IVTCAPS` `IVTCLIN` `IVTCREC` `IVTCSCR` `IVTCSYM` `IVTDBUF` `IVTEXIT` `IVTINFO` `IVTINIT`
`IVTLAMP` `IVTPCUR` `IVTWBUF` `IVTWRIT`. It defines none of the 25 names.

### 3.4 VTM products for the ND-500 named in the manuals

Each line is a statement in a file of the NDInsight repository.

- A VTM library was delivered as its own NRF file on the "ABM for ND-500" diskette:
  `VTM-F | NRF | Virtual terminal manager.` - `Installation/Installation-Description/ND-210718-3-EN.md`
  line 144; the diskette directory gives `VTM-F NRF ... 30 pages 57452 bytes` at line 646,
  and `DDBTABLES-E06 VTM Standard VTM tab.` at line 139.
- The source description of Backup Manager for ND-500/5000 (ND-250351) lists
  `(LIBRARIES-500)VTMLIB-P5-G:NRF`, `(LIBRARIES-500)VTMLIB-D5-G:NRF` and
  `(LIBRARIES-500)VTMIBBUF-D5-G:NRF`, all version G03 -
  `Installation/Installation-Description/ND-250351-3-EN.md` lines 197-199.
- Terminal tables can be linked into an ND-500 program as an NRF file:
  `VTM-ARRRAYS-D:NRF` - `Installation/Installation-Description/ND-10719-1-EN.md` line 126;
  `VTM-ARRAY-D:NRF (ND-500)` - `Installation/Installation-Description/ND-211464-1-EN.md`
  line 72.
- NOTIS-CALC "requires the DDBTABLES-G03:VTM version of Virtual Terminal Manager tables" -
  `Installation/Product-Info/ND-210716-A1-EN.md` line 206.

None of `VTM-F:NRF`, `VTMLIB-P5-G:NRF`, `VTMLIB-D5-G:NRF`, `VTMIBBUF-D5-G:NRF` was found by
file name on disk or in any disk image directory that could be listed (section 6).

Found in listed disk images, and decoded: table files for linking into an ND-500 program -
`VTM-ARRAYS-D-C:NRF` (11837 bytes), `VTM-ARRAYS-E08:NRF` (40732), `VTM-ARRAYS-G02:NRF`
(85884), `VTM-ARRAYS-G03:NRF` (94164), `VTM-500-006-B-A:NRF` (8404). Each defines one or two
VT names and none of the routines; they are tables, not code.

### 3.5 Programs that have VTM linked in

Not libraries, but they show which VTM a known program carries (found by a byte search,
then read with `strings`):

| Program (in `~/ND500USERS/SYSTEM`) | What it carries |
|---|---|
| `LINKER-B01.DOM` | the texts `VTM ver. G03`, `DDBTABLES-G:VTM`, `Format of found DDBTABLES is not supported by this VTM.` |
| `BM-FILERE-B02.DOM` | `VTM ver. G03`, a table name `DDBTABLES-` with the letter filled in at run time, and 228 text lines that are VT names (among them `VTDSCR`, `VTCREC`, `VTPCUR`, `VTWBUF`, `VTINIT`) |
| `LED-FORTRAN-A01.DOM` | the text `DDBTABLES-E :VTM FILE DOES NOT EXIST` and 154 text lines that are VT names (among them `VTINBT`, `VTCREC`, `VTPCUR`, `VTWBUF`, `VTINIT`) |
| `LED-B03.DSEG`, `LED-NEW.DOM`, `LED-DEBUGGER-B03.DSEG` | `DDBTABLES-E :VTM FILE DOES NOT EXIST` and `VTM failes.`; no VT names as text |

The LED editor has run under the nd500x emulator with its own monitor call handlers:
`~/repos/nd500x/docs/CONVERT_DOMAIN_MON_ANALYSIS.md` section 10 ("UPDATE 2026-07-29: LED
RUNS") says `LED-NEW` "now boots its full VT100 UI" after two CPU trap fixes and one added
monitor call (52B). That is a program with VTM linked in, running on the host.

Which library LED was linked from: not found. No installation description or linker job
for LED that names a screen library was found; the `LINKER-AUTO-*.JOB` files in
`~/ND500USERS/SYSTEM` are stored with the parity bit set and were not decoded line by line.

---

## 4. The terminal tables

VTM reads the terminal's control sequences from a table file at run time. Which file each
library asks for was read from the library itself:

| VTM code in | Table file it opens |
|---|---|
| `COBOL-85-LIB.NRF` | `DDBTABLES-E     :VTM` (text at byte 48716 of the file) |
| `UNIQ-DIV-A00.NRF` | `DDBTABLES-E     :VTM` (loaded in four-byte pieces, `DDBT` `ABLE` `S-E ` ... `:VTM`, the last at byte 25183) |
| the LED programs | `DDBTABLES-E` |
| `LINKER-B01.DOM` (VTM ver. G03) | `DDBTABLES-G:VTM` |

Table files in `~/ND500USERS/SYSTEM`:

| File | Bytes | Note |
|---|---|---|
| `DDBTABLES-C11.VTM`, `DDBTABLES-D.VTM`, `DDBTABLES-D11.VTM` | 28562 | one and the same file (same md5) |
| `DDBTABLES-E.VTM`, `DDBTABLES-E11.VTM` | 30610 | one and the same file (same md5) |
| `DDBTABLES-G06.VTM` | 72185 | starts with `00 00 00 01 00 00 00 13`; the C/D/E files start with ten zero bytes and `00 13` - a different layout |

The NDInsight repository holds the same C11, D11 and E11 files in `SINTRAN/XMSG/` (same
md5), and a `DDBTABLES-G06.VTM` there that differs from the one above by one byte in
length (72186).

What uses the tables on the host today, from the ndmonlib sources in `~/repos/ndmonlib`:

- `src/handlers/mon_144B_DeviceFunction.c`, comment at lines 49-59: the ND Linker opens
  `'DDBTABLES-G':VTM`, sets the byte pointer to 0, reads the file with monitor call 144B
  function 0, and needs the first word to be 1; `DDBTABLES-G06:VTM` "begins with 0x00000001
  and carries 0x40-byte records at +0x78".
- `src/handlers/mon_16B_GetTerminalType.c`, comment at lines 19-55: the terminal type is
  SINTRAN state reported by call 16B; type 0 means not set, and a VTM program then asks the
  user; the list of types differs between table versions; the meaning of each type number
  was read from the table's own menu, not from a manual.
- `src/support/mon_file_table.c`, comment at lines 785-793: an open of `DDBTABLES-G:VTM`
  is matched to the stored `DDBTABLES-G06:VTM` in user SYSTEM.

No document was found that states, for a VTM library version, which table version it
expects, beyond the two product lines in section 3.4.

---

## 5. Proof: the link

All with `build/src/ndtools/ndlink/ndlink`. "Step-1 libraries" are `XMP-500-B02.NRF`,
`MON-CALL-LIB-A00.NRF` and `PLANC-LIB.NRF`. The two added libraries were put after
`XMP-500-B02.NRF` and before the other two. No program was run.

| Objects | Libraries | Linker's answer |
|---|---|---|
| `planc` objects | step-1 libraries | `36 undefined references; the first is 'VTDSCR'` (the message of that day; since 2026-10-12 `ndlink` writes such a domain marked "insufficiently loaded", prints `36 undefined entries on current domain.` and the list as the real linker does, and ends with status 2) |
| `planc` objects | + `INTERF.NRF` + `COBOL-85-LIB.NRF` | `3 undefined references; the first is 'BLANKSCREEN' at 47261B P01` |
| `planc` objects | + `INTERF.NRF` + `UNIQ-DIV-A00.NRF` | `3 undefined references; the first is 'BLANKSCREEN' at 47261B P01` |
| real PLANC-500 objects | step-1 libraries | `36 undefined references` |
| real PLANC-500 objects | + `INTERF.NRF` + `COBOL-85-LIB.NRF` | exit 0, `B.DOM written, link information ...H bytes` (on the day of this run, before the area was written, the message ended "without link information") |
| real PLANC-500 objects | + `INTERF.NRF` + `UNIQ-DIV-A00.NRF` | exit 0, `C.DOM written, link information ...H bytes` (as above) |

The real PLANC-500 objects are `CHAT.NRF`, `CHATARR.NRF`, `CHATLIB.NRF` from
`~/npc-oracle-root/GUEST` (copied to scratch `build/real/`).

Why 3 are left with our objects: the relocation count gives `BLANKSCREEN` 2 and
`RESETSCREEN` 1. `INTERF.NRF` defines `BLANKSCREE` and `RESETSCREE`. The real compiler's
`CHAT.NRF` refers to `BLANKSCREE` and `RESETSCREE` (decoded). `planc`'s object refers to
`BLANKSCREEN` and `RESETSCREEN`. This repository already has the measurement "Only 10
characters count" for the real compiler (`docs/measurements/lexer-2026-10-11.md` line 53).

With `COBOL-85-LIB.NRF` in front, the linker also took the PLANC runtime and monitor call
modules from it (`#MON_P`, `#UTBY`, `MON1` ...), because it holds its own copies and came
first in the list. Whether those copies behave like the ones in `PLANC-LIB.NRF` and
`MON-CALL-LIB-A00.NRF` was not looked at.

---

## 6. What was searched

| Search | Size | Result |
|---|---|---|
| File names in the D: tree under ND | 19733 files, 32.9 GB | lists in scratch `dnd.files` |
| File names in the NDInsight repository | 10029 files, 0.9 GB | `ndi.files` |
| File names in `~/repos/nd100x`, `~/repos/nd500x`, `~/repos/ndmonlib`, `~/ND500USERS`, `~/npc-oracle-root` | 51047 files | `home.files` |
| NRF files on disk, decoded group by group | 907 files; 900 walked clean | `all-nrf.syms`; the 7 that did not: three copies of `ISP-1BLIBRARY` (cut short at the end) and four 30-byte test fixtures |
| Disk and floppy images opened with `ndtool -t` | 1645 candidates; 403 listed, 1242 not | `img-ok.list`, `img-fail.list`, `img-dirs.txt` |
| NRF files inside the listed images | 64 images hold some; 755 files taken out, 180 distinct by content; 159 walked clean | `img-nrf/`, `img-nrf.syms`; the 21 that did not are listed below |
| Raw byte search of every file, for where to look | D: tree all 19733 files (0 unreadable); NDInsight all 10029; home trees 10525 files (build and package folders left out) | `scan-dnd.out`, `scan-ndi.out`, `scan-home.out` |

The raw byte search looked for the ASCII spelling of `VTDSCR` `VTINBT` `VTCREC` `VTWBUF`
`VTPCUR` `BYTDIS` `FULLBAR` `BLANKSCREE` `VTINIT`, for `VTDSCR` and `VTINBT` with the
parity bit set, in lower case, and in the six-bit BRF spelling. It was used only to find
files to open; every statement above about what a library defines comes from decoding it.

The 1242 candidates `ndtool` did not list: 1180 are `.bin` files (1021 of them in one
folder of Ethernet controller dumps), which are not disk images. Of the other 62: 42 are
not an ND file system, 12 opened as a volume with no file line (5 are volume `PACK-ONE`,
3 `EMPTY`, 4 others), 8 gave a size warning and no listing - among them the three raw hard
disk dumps under `c3/Tingo-HDD` (3.1 GB, 3.1 GB, 4.3 GB) and one of 500 MB. The byte search
did read those raw dumps in full and found none of the names in them.

The 21 NRF files from images that did not walk clean: `ISP-LIBRARY-500`, `ISP-500-I2LIBR`,
`ISP-1BLIBRARY` (two copies), `OTS-WERRA-500`, `JEC-LIB-500-B`, `VTM-ARRAYS-G02` (one of
two copies), `MON-CALL-LIB-A00` (two copies that are cut at 8192 bytes), `COMP-5`, and ten
`MRC-...-EN-B00` files. One line of the count is the file list itself, not an NRF file.

---

## 7. What a host port would need

Facts only.

**Source code.** No source of VTM (PLANC, NPL or MAC) and no source of PLANC-SCREEN-H was
found. The file-name search for source files with `VT`, `SCREEN`, `INTERF` or `DDB` in the
name, on disk and in the 403 listed images, gave only: callers and demos
(`DEMO-SCREEN:SYMB`, `SCREEN-DEMO-K:SYMB`, `VALLEY-VTM:SYMB`, the chat sources), import
files (`SCREEN:SYMB`, `SCREEN-SYMB-K:SYMB`), and `VTMENT:SYMB`, which is a list of entry
names. Every other place the routine names turned up in the byte search is a compiled file
(BRF, NRF, DOM, PROG, a disk image), a listing, or a document. The lower-case hits that
were opened are message texts inside programs (`uermess: vtdscr-1`, `Print-menu: Vtdscr`).

**Size of the compiled code.** Bytes or words loaded by the load groups; space that is only
reserved is not counted.

| Form | What | Size |
|---|---|---|
| ND-500 NRF | all 89 VT modules in `COBOL-85-LIB.NRF` | 18012 program bytes, 3326 data bytes |
| ND-500 NRF | all 89 VT modules in `UNIQ-DIV-A00.NRF` | 19743 program bytes, 2828 data bytes |
| ND-500 NRF | the 26 VT modules needed for the eleven VT names (`COBOL-85-LIB.NRF`) | 11054 program bytes, 3183 data bytes |
| ND-500 NRF | the 15 `INTERF.NRF` modules the client's six screen routines need | 3847 program bytes, 643 data bytes |
| ND-500 NRF | all 34 modules of `INTERF.NRF` | 18835 bytes, program and data together |
| ND-100 BRF | `VTMR` + `VTMDATA` + `VTMARR` | 9296 + 1237 + 4729 words |
| ND-100 BRF | `INTRF1B` | 14149 words |

(scratch `nrfmods.py`, `brfsyms.py`)

**Monitor calls.** The VT modules of the ND-500 form refer to exactly these monitor call
routines, and to nothing else outside VTM (`nrfmods.py` on both libraries, same answer):

`MON1` `MON3` `MON4` `MON13` `MON16` `MON17` `MON43` `MON50` `MON74` `MN104` `MN143`
`MN144` `MN262` `MN263`.

`INTERF.NRF` adds `MON71`. The ND-100 `VTMR` refers to the same fourteen and also `MON2`
`MON22` `MN162` `MN310` `MN312`.

ndmonlib (`~/repos/ndmonlib/src/handlers`) has a handler file for each of these numbers:
1B InByte, 2B OutByte, 3B SetEcho, 4B SetBreak, 13B ClearInBuffer, 16B GetTerminalType,
17B SetTerminalType, 22B OutUpTo8Bytes, 43B CloseFile, 50B OpenFile, 71B DisableEscape,
74B SetStartByte, 104B SuspendProgram, 143B ExecutionInfo, 144B DeviceFunction,
162B OutString, 262B GetSystemInfo, 263B GetDeviceType, 310B In8AndFlag, 312B CheckMonCall.
Whether each handler does what VTM needs was not tested here.

**Terminal tables.** The VTM code opens a table file by name at run time (section 4), so
the table file for the chosen VTM version has to be there for the program: `DDBTABLES-E`
for the VTM in `COBOL-85-LIB.NRF` and `UNIQ-DIV-A00.NRF`. The E and G files are laid out
differently (section 4).

---

## 8. Not checked

- No program was run. Whether the linked client draws a screen under nd500x or on a real
  ND-500 is not known.
- Whether the VTM in `COBOL-85-LIB.NRF` accepts the `DDBTABLES-E.VTM` file in
  `~/ND500USERS/SYSTEM` (which is the E11 file).
- Whether the PLANC runtime and monitor call modules inside `COBOL-85-LIB.NRF` are the same
  as those in `PLANC-LIB.NRF` and `MON-CALL-LIB-A00.NRF`, and which library order the real
  ND Linker would want.
- The link was done with `ndlink` only, not with the real ND Linker.
- The VTM version of the code in `COBOL-85-LIB.NRF` and `UNIQ-DIV-A00.NRF` (only the table
  letter E was read).
- Linking against `COBOL-LIB-J02`, `DOC-LIB-C05`, `UNIQ-S-LIB-C06`, `XTRA-2-C06`: decoded
  only.
- The 42 image files that are not an ND file system, and the raw hard disk dumps, were not
  opened as file systems; only the byte search read them.
- Archives (`.zip`, `.gz`) were read as raw bytes only, not unpacked.
- BRF files other than the ones in section 2 were not decoded (the D: tree holds about
  700 files with a BRF ending).
- The `LINKER-AUTO-*.JOB` files and any LED installation description: not read for which
  library LED was linked from.
- The parameter meanings of the VT routines beyond what `CHAT.PLNC` says in its comments.
- Whether `planc` cuts other external names at 10 letters; only `BLANKSCREEN` and
  `RESETSCREEN` were seen.
- The one-byte difference between the two `DDBTABLES-G06.VTM` files.

---

## 9. What is in scratch (`~/npc-vtm-search/`)

About 80 MB. Nothing outside it was written except this document.

- Scripts: `nrfsyms.py` (names an NRF file defines and refers to), `nrfmods.py` (per module:
  names, bytes, what a set of names pulls in), `brfsyms.py` (BRF names and checksums),
  `relcount.py`, `missing.sh`, `bytescan.py`, `scan-nrf.sh`, `scan-img.sh`,
  `extract-nrf.sh`, `imgnames.py`.
- `build/`: the three sources, `SCREEN.SYMB`, `CHATCC.MODE`, the `.s` and `.o` files, the
  link logs `link1.log` and `link2.log`, `missing.names` (the 25 names); `build/real/` with
  the real compiler's three NRF objects, the two domains `B.DOM` and `C.DOM`, and
  `linkB.log`.
- `brf/`: copies of the six ND-100 BRF files and `XMP-100-1-B02.BRF`.
- `nrf/`: copies of `INTERF.NRF`, `INTERF-1B.BRF`, `INTERF-2B.BRF`, `UNIQ-SCR-VTM-A02.NRF`.
- `img-nrf/`: every NRF file taken out of the 64 images that hold any, with `index.txt`
  (number to image).
- Result lists: `dnd.files`, `ndi.files`, `home.files`, `nrf.list`, `all-nrf.syms`,
  `img-nrf.syms`, `brf.syms`, `interf.syms`, `xmp100.syms`, `wanted.names`,
  `nrf-define.hits`, `img.list`, `img-ok.list`, `img-fail.list`, `img-dirs.txt`,
  `scan-dnd.out`, `scan-ndi.out`, `scan-home.out`.
