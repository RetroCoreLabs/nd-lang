# ND-PLANC.IMG - what is on it

First built and measured 2026-10-12; rebuilt 2026-12-11 on the base of that day (which runs a
start-up job at every boot) with the ND-500 domains moved to DOMAIN-USER (`ndtool 0.0.9`).
The image is not in this repository: the script builds it
into a directory you name, `~/nd-planc-image/` by default. It is one SMD pack of 78 643 200
bytes (38 400 pages): 18 400 pages used, 20 000 free, 10 users, 176 files (`ndtool -i`, 2026-12-11).
`verify-nd-planc-img.sh` passed all 8 steps on it on 2026-12-11.

Every row below is a line of `manifest.txt`, the list the build script writes. The script
checks the MD5 sum of each source file against the sum written in the script before it puts
the file on the pack, and afterwards takes every file off the pack again and compares it with
what was put. So "MD5" in the last column means: that sum was checked twice by the build that
made the image. "Ran" means the file was used in the run kept in `verification.md`.

Sources, as they are named in the table:

- **base** - the pack the image starts as: `ND5000.IMG` of the nd100x repository.
- **K-100** - user SYSTEM of `BIGDISK0-K-100.IMG` of the nd100x repository (the pack the ND-100
  oracle boots).
- **500 root** - `SYSTEM` in the standalone nd500x root, `~/ND500USERS`.
- **NDInsight** - the NDInsight repository, `Installation/Software/ND-10609/files`.
- **corpus** - `tests/corpus/include` of this repository.
- **screen floppy** - the floppy image with the volume name `PLANC-SCREEN-H` in the
  norskdata-software-archive repository (`images/3a0a2e81.../8_nd_f17b_planc-screen-h.img.gz`).
- **I01 files** - the loose PLANC-100 I01 files in the D: tree under ND (`c3/2024/x`, the files
  taken off a recovered pack). The same five files, with the same sums, lie in `x2/system` and
  `x5/system` beside it.
- **ours** - `tools/image/files` of this repository. Not Norsk Data software.

## 1. SINTRAN III and the ND-500 system (all from the base, untouched)

| SINTRAN name | user | bytes | how we know |
|---|---|---|---|
| `SINTRAN:DATA`, `SEGFIL0:DATA` and the rest of the system | SYSTEM | - | The pack boots under nd100x and prints `SINTRAN III - VSX/500 L` and `SINTRAN III RUNNING` (verification, step 1) |
| `ND-500-MON-J:PROG` | SYSTEM | 253 356 | `@ND` answers `ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17` (step 5) |
| `SWAPPER-K:PSEG`, `SWAPPER-K:DSEG` | SYSTEM | 38 161, 218 117 | `START-SWAPPER` prints `Loading Swapper` and `Allocating memory - 7342B pages` (step 5, 2026-10-12). Since 2026-12-11 the start-up job gives it at every boot; its output in `SYSTEM-OUTPUT-1:SYMB` shows `Allocating memory - 6502B pages` |
| `CONTROL-STORE:DATA` | SYSTEM | 262 144 | `START-SWAPPER` prints `Loading Control Store` with no error (step 5). The base also holds `CONT-STORE-5000:DATA` and `CONT-STORE-500:DATA` and the two mode files that copy one of them here |
| `SWAP-FILE:DATA` | SYSTEM | 2000 pages | `LIST-SWAP-FILE-INFO 0` names it and shows one free part of 3720B pages (step 5) |

## 2. ND-100 side

| SINTRAN name | user | bytes | from | how we know |
|---|---|---|---|---|
| `PLANC-100-F00:PROG` | SYSTEM | 169 984 | K-100 | MD5 `4794f724...`. Ran: banner `- ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F` (step 2) |
| `PLANC-1BANK-F00:BRF` | SYSTEM | 26 349 | K-100 | MD5 `c4ac7231...`. Ran: loaded into both ND-100 programs, no undefined entry (steps 2, 3) |
| `PLANC-2BANK-F00:BRF` | SYSTEM | 28 506 | K-100 | MD5 `11de4f18...`. Not used in a run |
| `BRF-LINKER-C01:PROG` | SYSTEM | 155 648 | base | MD5 `d21a1e85...`, the same sum as the file on K-100. Ran: banner `- BRF Linker -  210721C01` (step 2) |
| `MON-CALL-1B-A00:BRF` | SYSTEM | 6 120 | K-100 | MD5 `11859876...`. Ran: the MONITOR_CALL program loads with it and prints `MC` (step 3) |
| `MON-CALL-2B-A00:BRF` | SYSTEM | 6 159 | K-100 | MD5 `c34ba346...`. Not used in a run |
| `MON-CALL-NAMES-A:DATA` | SYSTEM | 7 379 | K-100 | MD5 `2723b940...`, the same sum as `tests/corpus/include/MON-CALL-NAMES.DATA` (which its README calls the floppy file byte for byte). Ran: `MONITOR_CALL('OutByte', ...)` compiles with 0 diagnostics on both compilers (steps 3, 8) |
| `XMP-100-1-B02:BRF` | SYSTEM | 8 281 | NDInsight | MD5 `4b47b070...`, the same sum as the file on K-100. Not used in a run |
| `XMP-100-2-B02:BRF` | SYSTEM | 8 616 | NDInsight | MD5 `37f83adc...`, the same sum as the file on K-100. Not used in a run |
| `XMP-B02:DEFS` | SYSTEM | 28 407 | corpus | Put with even parity. The file on the pack has MD5 `d7e635da...`, the same sum as `(SYSTEM)XMP-B02:DEFS` on K-100: the repaired copy with parity set IS the pack's copy. Not used in a run |
| `XMP-B02:IMPT` | SYSTEM | 8 751 | corpus | The same: on the pack MD5 `233aedad...`, equal to the K-100 file. Not used in a run |
| `INTRF1B:BRF` | SYSTEM | 34 666 | K-100 | MD5 `c9f6c580...`, the same sum as `INTERF-1B:BRF` on the screen floppy: the PLANC-SCREEN-H library for one bank, under the name the chat build's `LOAD INTRF1B` uses. Not used in a run |
| `VTMR:BRF` | SYSTEM | 28 052 | K-100 | MD5 `428303cf...`, the same sum as `VTM-R-D:BRF` on the floppy `ND-10188E-PART3` (FOCUS) in the norskdata-software-archive repository. Not used in a run |
| `VTMDATA:BRF` | SYSTEM | 3 416 | K-100 | MD5 `acb9719e...`, the same sum as `VTM-DATA-D:BRF` on that floppy. Not used in a run |
| `VTMARR:BRF` | SYSTEM | 9 585 | K-100 | MD5 `f6df5a61...`, the same sum as `VTM-1B-ARRAY-D-C:BRF` on that floppy. Not used in a run |
| `SCREEN:SYMB` | SYSTEM | 926 | K-100 | MD5 `40ef0326...`, the same sum as `SCREEN:SYMB` on the screen floppy: the include file of PLANC-SCREEN-H. Not used in a run |
| `PLANC-100-A-I01:PROG` | SYSTEM | 397 312 | I01 files | MD5 `5545a832...`. Ran: banner `- ND-100 Planc Compiler - July 22, 1988   Version I`, compiles the hello program (step 4) |
| `PLANC-1BANK-I01:BRF` | SYSTEM | 28 028 | I01 files | MD5 `a1d5d2be...`. Ran: the program compiled by I01 loads with it and runs (step 4) |
| `PLANC-2BANK-I01:BRF` | SYSTEM | 30 236 | I01 files | MD5 `853fb417...`. Not used in a run |
| `PLANC-I:HELP` | SYSTEM | 14 892 | I01 files | MD5 `20e148d3...`. Its text is the list of what is new in version I. Not used in a run |
| `PLANC-100-B-I01:PROG` | SYSTEM | 395 264 | I01 files | MD5 `b5cd8969...`. Second segment of PLANC-100-I01 (section 5) |

The VTM names: the vendor's names on the FOCUS floppy are `VTM-R-D`, `VTM-DATA-D` and
`VTM-1B-ARRAY-D-C`. The files are carried under the short names because that is what the
source pack holds and what the chat build files (`CHATCC:MODE`, `CHATUI:MODE` in the NDInsight
repository) name in their `LOAD` lines. The bytes are the vendor's.

## 3. ND-500 side

| SINTRAN name | user | bytes | from | how we know |
|---|---|---|---|---|
| `PLANC-500-G00:DOM` | DOMAIN-USER | 1 050 031 | base, moved from SYSTEM | Access public R, friend RWA, own RWAD (the SYSTEM copy's). MD5 `b55b3134...`, the same sum as `nd500/planc-500-g00.dom` of this repository and as the file in the 500 root. Ran: banner `- ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G` (steps 6, 8) |
| `LINKER-B01:DOM` | DOMAIN-USER | 724 992 | base, moved from SYSTEM | Access as above. MD5 `a01e3fd3...`, the same sum as the file in the 500 root. Ran: banner `- ND LINKER, Version B01            10. January   1989` (steps 6, 8) |
| `LINKER-B01:HELP` | SYSTEM | 191 618 | base | MD5 `c171183f...`, equal to the 500 root. Not used in a run |
| `LINKER-B01:INIT` | SYSTEM | 25 | base | MD5 `3d2c4df1...`, equal to the 500 root. Ran: its line `SET-ADVANCED-MODE` shows when the linker starts (step 6) |
| `LINKER-AUTO:JOB`, `LINKER-AUTO-PLNC:JOB`, `LINKER-AUTO-C:JOB`, `LINKER-AUTO-FORT:JOB` | SYSTEM | 878, 1 431, 1 613, 1 613 | base | MD5 equal to the files in the 500 root, each |
| `LINKER-AUTO-5ASM:JOB`, `-ADA`, `-BASC`, `-COB`, `-COR`, `-PASC`, `-SIMU` | SYSTEM | 1 382 to 1 416 | 500 root | MD5 checked, each. Not used in a run |
| `PLANC-LIB:NRF` | SYSTEM | 16 350 | base | MD5 `df9daeb9...`. Ran: both ND-500 programs link against it and run (steps 6, 8) |
| `PLANC-LIB-F00:NRF` | SYSTEM | 16 350 | 500 root | MD5 `df9daeb9...` - the same bytes as `PLANC-LIB:NRF`, under the name with the version |
| `MON-CALL-LIB-A00:NRF` | SYSTEM | 7 923 | K-100 | MD5 `4ce5407f...`, the same sum as the file in `~/npc-oracle-root/SYSTEM`. Ran: the MONITOR_CALL program links and prints `MC` (step 8) |
| `XMP-500-B02:NRF` | SYSTEM | 9 619 | NDInsight | MD5 `9d5679a9...`, the same sum as the file on K-100. Not used in a run |
| `INTERF:NRF` | SYSTEM | 34 679 | screen floppy | MD5 `c2f324b0...`. PLANC-SCREEN-H for the ND-500 (`docs/be-nd500/vtm-library-search.md`, 3.1). Not used in a run on this image |
| `COBOL-85-LIB:NRF` | SYSTEM | 289 308 | 500 root | MD5 `c3a8c2b0...`. Holds the VTM library for the ND-500 (`docs/be-nd500/vtm-library-search.md`, 3.1). Not used in a run on this image |
| `DDBTABLES-C11:VTM`, `-D11`, `-E11`, `-G06` | SYSTEM | 28 562, 28 562, 30 610, 72 186 | base | MD5 equal to the four files on K-100. One table of each letter (the nd500-apps install notes say two tables of one letter break the programs that open them). The ND Linker started and listed its terminal types (step 6); those notes say it needs the G table for that, which was not tested here by taking the table away |

## 4. The work user

| SINTRAN name | user | bytes | from | what it is |
|---|---|---|---|---|
| (the user itself) | PLANC | 3000 pages | `ndtool --useradd` | No password. 2995 pages free after the build |
| `LINKER-AUTO-PLNC:JOB` | PLANC | 106 | ours | The ND Linker reads the job file of the user who runs it before the one on SYSTEM. This one loads `(SYSTEM)MON-CALL-LIB-A00` and `(SYSTEM)PLANC-LIB`, both as libraries. Ran: step 8 links only because of it |
| `HELLO100:PLNC` | PLANC | 169 | ours | hello program, even parity, for PLANC-100 |
| `HELLO500:PLNC` | PLANC | 169 | ours | hello program, no parity, for PLANC-500 |
| `MCALL100:PLNC`, `MCALL500:PLNC` | PLANC | 209 | ours | a program with two `MONITOR_CALL`s, with and without parity |

## 5. What was set up inside SINTRAN

Two things, by step 7 of the build script, as user SYSTEM, after the base's start-up job has
ended (section 6). In the ND-500 monitor:

```
DEFINE-STANDARD-DOMAIN PLANC-500,(DOMAIN-USER)PLANC-500-G00
DEFINE-STANDARD-DOMAIN LINKER,(DOMAIN-USER)LINKER-B01
```

After that `@ND PLANC-500` and `@ND LINKER` work for every user. The bare file name does not:
`ND PLANC-500-G00` as user PLANC answers `NO SUCH DOMAIN` (a bare name is looked up on the
user and on SYSTEM); `ND (DOMAIN-USER)PLANC-500-G00` starts the compiler (measured 2026-12-11).
Without public read on the file, `PLACE-DOMAIN (DOMAIN-USER)PLANC-500-G00` answers
`NOT READ ACCESS`. The monitor's own list after
the two commands is kept in `standard-domains.txt` beside the image. The definition is still
there after the emulator is stopped and the pack is booted again (verification, step 5: the
list is read from a fresh boot of a copy of the finished image).

With the I01 files, at the `@` prompt, PLANC-100-I01 as a reentrant program of two segments:
`DUMP-PROGRAM-REENTRANT` with `PLANC-100-A-I01`, `LOAD-REENTRANT-SEGMENT` with `PLANC-100-B-I01`
(the exact answers are in the build script). `LIST-REENTRANT` then shows `0B 1B 132B PLANC-100-I01`
(kept in `reentrant.txt`) and shows it after a new boot too (verification, step 4). Users type `PLANC-100-I01`.

Nothing else was needed, and each of these was measured, not taken from a note:

- **No row in `DESCRIPTION-FILE:DESC`.** `PLANC-500-G00:DOM` and `LINKER-B01:DOM` are new-format
  `:DOM` files. They run from the file alone; so do the domains the linker writes on user PLANC,
  which has no description file at all (`LIST-DOMAIN (PLANC)HELLO500` answers `DESCRIPTION FILE
  ERROR: (PLANC)DESCRIPTION-FILE NO SUCH FILE NAME` and the domain still places and runs).
- **No `DEFINE-SWAP-FILE`.** The pack's swap file is already defined (section 1).
- **No user to make inside SINTRAN.** `ndtool --useradd` made user PLANC; SINTRAN logs it in.

## 6. What is not there, or does not work

| what | why |
|---|---|
| `PLANC-100-B-I01:PROG` is not started by name | It is not a program of its own but the second segment of PLANC-100-I01 (`docs/measurements/nd100-compilers-shell-2026-11-30.md` section 24). Its main program address (word 2) is 0: started by name it goes round its own start code for ever and prints nothing (the same file, section 26). ESCAPE stops it only when it comes outside 323B (section 27). Start `PLANC-100-I01` instead |
| The ND-500 side is not up at once after a boot | It comes up by itself, but not at once. At every boot the base runs `(SYSTEM)LOAD-MODE:BATC` on batch 1 (`BATCH NUMBER = 1` on the console; its output is appended to `(SYSTEM)SYSTEM-OUTPUT-1:SYMB`, one run per boot with `Allocating memory - 6502B pages`). The job starts XMSG, the servers, then `LOAD-CONTROL-STORE` and `START-SWAPPER` in the ND-500 monitor (that order, ND-895061-1A). Nobody types `START-SWAPPER`. The job takes about 35 s after `SINTRAN III RUNNING`. Until it has ended no user may start an ND-500 program: a first try by another user before the swapper is up ended with `Error when loading Control Store. NOT READ ACCESS`, and after that even SYSTEM got `SWAPPING SPACE NOT AVAILABLE` until the next boot (verification, "The wrong order", measured on the older base without the job). `LIST-BATCH-PROCESS` answers `1 ACTIVE, USER SYSTEM LOGGED IN` while the job runs and `1 IDLE, NO USER LOGGED IN` after; the scripts wait for that (`nd-session.sh startup`) |
| Only the two `:DOM` files moved to `DOMAIN-USER` | NDInsight `Installation/ND500-PROGRAM-INSTALL-LINKAGE-LOADER-210319.md`: "Domains on SYSTEM are found automatically for every user, so SYSTEM avoids needing a standard domain at all; the installer's own convention is DOMAIN-USER." The base's user DOMAIN-USER (2000 pages, SYSTEM a friend with RWACD) holds `CONVERT-DOM-A03:DOM` with its `:HELP` and `:INIT` on SYSTEM; the same split is used here. Libraries (`:NRF`), linker job files and the base's other domains (`NC-A06`, `CAT-CAT5-B06`, `LED-*` and more) stay on SYSTEM |
| `UNIQ-DIV-A00:NRF` | The other ND-500 library that holds the VTM modules (`docs/be-nd500/vtm-library-search.md`, 3.2). Not installed: `COBOL-85-LIB:NRF` holds the same modules and is the one the link in that document was proved with |
| `VTMCPOS:BRF`, `VTMCPAR:BRF` | On the source pack, not installed: the chat build files say `VTMR` already defines both and that they are not loaded |
| A separate VTM routine library for the ND-500 | None was found as a product of its own; the modules are inside `COBOL-85-LIB:NRF` (see the search document). The NRF files with VTM in their names in the archive catalogue are terminal-type arrays (`VTM-ARRAYS-G06:NRF` and others), not the routines |
| Screen and XMSG libraries used in a run | `XMP-*`, `INTRF1B`, `VTMR`, `VTMDATA`, `VTMARR`, `INTERF`, `COBOL-85-LIB` and the two-bank libraries are on the pack with the right sums, and no program was linked with them on this image. The chat programs are the test for that |
| PLANC-100 I01 when `PLANC_I01_DIR` is not given | The I01 files exist only as loose files outside every repository, so there is no default place for them. Without the variable the script says so and builds the image with version F only |
