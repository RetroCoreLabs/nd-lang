# The sintranx test root against base8, user by user

Lane 7, 26 December. Read only: neither side was changed.

## What was compared

- **base8:** the lane-2 base pack (`/home/ronny/mlow-bA/base8.img` in WSL, md5 76b596e9e24c9029ed741b1387aa7eae,
  unchanged after the run).
  - Users and pages from `ndtool -u`; files from `ndtool -t` (name, type, bytes, pages).
- **Test root:** the sintranx test root (`~/sintranx-test/root` in WSL).
  - Users and pages from `USERS.JSON` (`ndfs.pages_reserved`, `ndfs.pages_used`, `user_index`).
  - Files are the files in each user folder; the `.xat` side files and `MON-LOG` are left out.
- **Matching:** files are matched by NAME:TYPE, without the version number.
- **"Pages by size":** for the test root, the bytes of each file rounded up to 2048-byte pages, at least 1 page each.
  - A page is 2048 bytes [V]: ndtool lists a 12288-byte file as 6 pages.
  - This is a lower bound for an indexed file, which also needs index pages [I].

All numbers below are [V], read by one script from these sources.

## Users

base8 has 9 users. The test root's USERS.JSON has 33, and the root has 35 user folders.

| User | base8 reserved / used / files | root reserved / used (USERS.JSON) | root files | root pages by size | Files only in base8 | Files only in root |
|---|---|---|---|---|---|---|
| SYSTEM | 24750 / 17194 / 132 | 24750 / 11587 | 220 | 21655 | 101 | 189 |
| FLOPPY-USER | 0 / 0 / 0 | 0 / 0 | 5 | 82 | 0 | 5 |
| UTILITY | 1002 / 184 / 3 | 1002 / 184 | 48 | 3221 | 1 (`LINKAGE-LOAD-H02:UTIL`) | 46 |
| BPUN-FILES | 1000 / 0 / 0 | 1000 / 0 | 98 | 1288 | 0 | 98 |
| SCRATCH | 2500 / 58 / 40 | 2500 / 58 | 7 | 13 | 33 (`SCRATCH07`-`SCRATCH40:DATA`, not 35) | 0 |
| RT | 0 / 0 / 0 | 0 / 0 | 4 | 57 | 0 | 4 |
| DOMAIN-USER | 2000 / 168 / 1 | 2000 / 168 | 10 | 1318 | 0 | 9 |
| RONNY | 500 / 5 / 1 | 500 / 76 | 3 | 71 | 1 (`TEST:SYMB`) | 3 |
| TEST | 200 / 0 / 0 | not there | not there | - | 0 | - |

**Users only in the test root (25 in USERS.JSON):**

| User | reserved / used | files | pages by size |
|---|---|---|---|
| ADV-ENG | 0 / 0 | 32 | 406 |
| BACKUP-MANAGER | 440 / 440 | 5 | 952 |
| BPUN | 0 / 0 | 1 | 4 |
| C-INCLUDE | 7 / 7 | 7 | 7 |
| CAT-NC-500 | 50 / 50 | 1 | 50 |
| COSMOS-BASIC | 1500 / 539 | 2 | 100 |
| CVS | 220 / 120 | 7 | 120 |
| EMULATOR | 0 / 0 | 1 | 4 |
| GAMES | 955 / 855 | 69 | 1219 |
| GUEST | 0 / 0 | 0 | 0 |
| KERMIT | 0 / 0 | 1 | 23 |
| MAG-TAPE | 0 / 0 | 1 | 22 |
| N500-USER-TEST | 148 / 48 | 2 | 48 |
| ND-OPERATIONS | 0 / 0 | 18 | 2853 |
| ND5000-SEMICS | 128 / 28 | 1 | 28 |
| NO-GA | 0 / 0 | 29 | 520 |
| NOTIS | 0 / 7236 | 101 | 7238 |
| NOTIS-DS | 0 / 0 | 7 | 4801 |
| NT-NETADM | 117 / 17 | 1 | 17 |
| NT-START | 119 / 19 | 1 | 19 |
| OTS-CRS-SOURC-1 | 1901 / 1801 | 16 | 1801 |
| TCP-IP | 0 / 0 | 39 | 1680 |
| TPE-USER | 0 / 0 | 0 | 0 |
| USER-ENVIRONMENT | 2933 / 2043 | 19 | 2043 |
| X25-NETWORK | 0 / 0 | 8 | 542 |

**Folders with no user in USERS.JSON:** `SEGMENTS` (49 files, 3953 pages by size) and `SINTRANX` (`INITIAL-COMMANDS:TXT`,
`RT-LOADER:JSON`). These look like sintranx's own folders, not SINTRAN users [I].

No two USERS.JSON entries share a `user_index` [V].

## Files present on one side only

### SYSTEM: on base8, not in the root (101)

`BACKUP-LOAD-I:MODE`, `:OUT`; `BM-FILERE-B02:DOM`; `CONT-STORE-5000:DATA`, `CONT-STORE-500:DATA`, `CONTROL-STORE:DATA`;
`CONVERT-DOM-A03:HELP`, `:INIT`; `CPDLB:BRF`, `:MAC`; `CPU-STAT:DOM`; `DESCRIPTION-FILE:DESC`; `DMAC-1915G:BPUN`;
`DUMP-LOG:TXT`; `FILSYS-SYMBOLS:SYMB`; `FLOPPY-1`; `HELLO:C`, `:CAT`, `:DOM`, `:LIST`, `:NRF`; `IN-CONV-XX-A03:INST`,
`:LOGG`; `IN-NLL-XX-H02:INIT`, `:INST`, `:LOGG`; `LED-B03:DSEG`, `:PSEG`; `LED-CONV:DOM`; `LIBRARY-MARKS:SYMB`;
`LINE-PRINTER`; `LOAD-MODE:OUT`; the lane-2 probes `M222A`, `M2CP`, `M2HI`, `M44C`, `MDEC`, `MLF1`, `MONUS`, `MR22U`,
`MR50Z`, `REGSA`, `UE44` (`:BRF`, `:MAC`) and their programs `PM222A`, `PM2CP`, `PM2HI`, `PM44C`, `PMDEC`, `PMLF1`,
`PMONUS`, `PMR22U`, `PMR50Z`, `PREGSA`, `PUE44`, `PCPDLB` (`:PROG`); `MACM-AREA:DATA`; `MAILBOX:DATA`;
`MLAMACIMG:DATA`; `N500-SYMBOLS:SYMB`; `NOTS-SERVICE-C01:PROG`; `PATCH-FILE:OUT`; `PATCHES:OUT`; `PHELLO:DOM`,
`:LIST`, `:NRF`, `:PLNC`; `PMA-ERS-BUFFER:DATA`; `REFERENCE:FADM`; `RESERVE-SYSTEM:BATC`, `:MODE`; `RTFIL:DATA`;
`RTLO-SYMBOLS:SYMB`; `SCRATCH-SEG-01:DSEG`, `:PSEG`; `SEGFIL0:DATA`; `SELECT-5000:MODE`, `SELECT-500:MODE`;
`SWAP-FILE:DATA`; `SWAPPER-K:DSEG`, `:PSEG`; `SYMBOL-1-LIST:SYMB`, `SYMBOL-2-LIST:SYMB`; `SYMBOLS:FADM`;
`TEMP-FILE-1D:TEMP`; `TERMINAL`; `UE-ERMSG-EN-C05:ERR`; `UPK-IF:DEFS`; `XMSG-STARTEX:BATC`, `:MODE`;
`XMSG-SYMBOL-LIST:SYMB`.

Some of these the root holds under another user:
- `CONVERT-DOM-A03:HELP` and `:INIT`, `DESCRIPTION-FILE:DESC`, and `SCRATCH-SEG-01:DSEG`/`:PSEG` are in the root's
  DOMAIN-USER.
- `BM-FILERE-B02:DOM` is in the root's BACKUP-MANAGER.

So part of the "extra DOMAIN-USER files" are base8's SYSTEM files placed under DOMAIN-USER [V by name; their bytes
were not compared].

### SYSTEM: in the root, not on base8 (189)

These are the programs and data files of the test rows, for example `ACC-S-32-203900A:PROG`, `ACCOUN-SERV-PROG:PROG`,
`AIP-*:SYMB`, `BACKUP-SYSTEM-B:BPUN`, `CC-*`, `COBOL-100-H00:PROG`, `DATABASE-GENERAT:PROG` and `DDBTABLES-E:VTM`. The
full list comes from the same script (`ndtool -t` against the folder listing).

### SYSTEM: same name, different size (5)

| File | base8 bytes | root bytes |
|---|---|---|
| `LOAD-MODE:BATC` | 537 | 79 |
| `FMAC-1408D:PROG` | 28791 | 30720 |
| `SINTRAN:DATA` | 0 | 129024 |
| `SYSTEM-OUTPUT-1:SYMB` | 2106 | 13643 |
| `COS-TADADM:BPUN` | 7469 | 8192 |

SCRATCH also differs in size: `SCRATCH01` (69632 / 6144), `SCRATCH02` (16384 / 10240), `SCRATCH03` (10240 / 0) and
`SCRATCH04` (10240 / 0).

### BACKUP-SYSTEM

base8 has no `BACKUP-SYSTEM` file under SYSTEM. Its only backup-system file is `(UTILITY)BACKUP-SYS-I05:PROG`, and the
root has that too. The root has one more, `(SYSTEM)BACKUP-SYSTEM-B:BPUN`. So "BACKUP-SYSTEM missing in the root" is not
what the two listings show [V]. If a particular BACKUP-SYSTEM file was meant, it is on neither side by that name.

### DOMAIN-USER

- base8 has one file: `CONVERT-DOM-A03:DOM` (339968 bytes, 166 pages).
- The root has that file plus 9 more: `CONVERT-DOM-A03:HELP`, `:INIT`, `DESCRIPTION-FILE:DESC`,
  `LINKAGE-LOAD-H02:DSEG`, `:LINK`, `:PSEG`, and `SCRATCH-SEG-01:DSEG`, `:LINK`, `:PSEG`.
- The root keeps base8's 168 pages used, while its 10 files need at least 1318 pages by size.

## States real SINTRAN may not allow

Each of these is marked [I]: what SINTRAN allows was read in no code or manual for this page. MLB-FLU0 (commit
bddfc6542) measures the first case on lane 2.

1. **A user with 0 pages reserved who holds files.** ADV-ENG, BPUN, EMULATOR, FLOPPY-USER, KERMIT, MAG-TAPE,
   ND-OPERATIONS, NO-GA, NOTIS-DS, RT, TCP-IP and X25-NETWORK.
   - ndtool will not make this state: a put into base8's 0-page FLOPPY-USER raised it to Reserved 8, Used 8 (lane 7,
     2026-12-26, on a scratch copy).
   - The sintranx consequence is measured: on this root FLOPPY-USER answers LIST-FILES with NO SPACE IN DEFAULT
     DIRECTORIES.
2. **More pages used than reserved.** NOTIS: 0 reserved, 7236 used.
3. **Pages used lower than the files need.**
   - Used 0 with files: every user in item 1, and BPUN-FILES (0 used, 98 files, 1288 pages by size).
   - Used below pages by size: SYSTEM (11587 against 21655), UTILITY (184 against 3221), DOMAIN-USER (168 against 1318),
     BACKUP-MANAGER (440 against 952) and GAMES (855 against 1219).
4. **Files needing more pages than are reserved:** BACKUP-MANAGER, BPUN-FILES, GAMES, UTILITY, NOTIS, NOTIS-DS, and
   every user in item 1.
5. **Pages used higher than the files need:** COSMOS-BASIC (539 against 100), SCRATCH (58 against 13) and RONNY (76
   against 71).
   - SCRATCH keeps base8's 58 used, but base8's 40 SCRATCH files are 7 in the root.
6. **Folders that are not SINTRAN users:** SEGMENTS and SINTRANX. sintranx may treat them as its own; how is not read.

In short: USERS.JSON's page numbers do not follow the files in most users. They look like values copied from base8
(SYSTEM, UTILITY, DOMAIN-USER, SCRATCH, BPUN-FILES and FLOPPY-USER have base8's reserved figures) or set by hand, not
counted from the files [I].
