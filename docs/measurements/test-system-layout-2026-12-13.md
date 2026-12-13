# Test sintranx install plan, 2026-12-13

The owner's test sintranx (`~/sintranx-test/root`) held 829 files in SYSTEM on 2026-12-13: every program copied off the ND disc images on 2026-12-09, many in several versions. This page is the plan to rebuild it as a real SINTRAN disc is laid out, with ONE version of each program, installed and tested phase by phase. The Norsk Data files stay outside every repository; this page only names them.

## What the manuals say

- Standard users (SINTRAN III System Supervisor, ND-30.003.7, table 5 "Standard SINTRAN user areas", manual page 149): BPUN-FILES (ND applications of type :BPUN), FLOPPY-USER, PROGRAM-FILES (applications of type :PROG), RT, SCRATCH, SYSTEM ("SINTRAN and other important system files"), UTILITY ("ordinary ND software applications and software closely integrated with SINTRAN"); on ND-500 also DOMAINS and N502-MICRO-TEST. Large products get their own user, the manual names USER-ENVIRONMENT and NOTIS.
- A file named without a user is looked for under the current user, then under user SYSTEM (SINTRAN III Reference Manual ND-60.128.5, page 441; the same rule for ND-500 domains in ND-60.136.04A). Nothing else is searched. A program kept under UTILITY, BPUN-FILES or a product user is therefore NOT found by its bare name on a real SINTRAN: it is run by its full name, e.g. `@(UTILITY)XMSG-FIDO-L03`, or made a command with DUMP-REENTRANT. sintranx does the same lookup (own user, then SYSTEM); the plan does not add a search path that SINTRAN does not have.
- Installers copy to SYSTEM unless told otherwise ("If the files should be copied to user SYSTEM, type CR, otherwise type user name.", NDInsight Installation/Software/ND-10609/README.md). The subsystem package names BPUN-FILES as the standard user for :BPUN files (NDInsight Installation/OS/SUBSYSTEM/210400B_Subsystem_Package_II.md).

## How the real discs are laid out (read with ndtool, read only)

| # | Disc | Users holding programs |
|---|---|---|
| 1 | lane 2, SINTRAN III VSX/500 L (nd100x repository ND5000.IMG) | SYSTEM 95 files (S3-CONFIG-E01, XMSG-COMMAND, ND-500-MON-J, PLANC-500-G00, the ND-500 domains), UTILITY (BACKUP-SERV-I05, BACKUP-SYS-I05), DOMAIN-USER (CONVERT-DOM-A03) |
| 2 | the D100, SINTRAN K (copy of BIGDISK0-K-100.IMG) | SYSTEM, UTILITY (XMSG-*-L03, ENCOS), BPUN-FILES (QED-1644L, NPL-1896D, MAC, FMAC), COSMOS-BASIC (COS-*-E0x) |
| 3 | ND image archive HDD/BIGDISK0-L.IMG (named L; version not read from the pack) | SYSTEM, UTILITY (XMSG-*-L03), BPUN-FILES (30 files: PED, QED, NOTIS WP-*-K, compilers), COSMOS-BASIC, VTM-COMPOUND, KERMIT, NO-GA (games) |
| 4 | ND image archive 110.2/HD00_imaged.img | SYSTEM, UTILITY (COS-*, XMSG-*-L03), NOTIS, NOTIS-DS, USER-ENVIRONMENT, DIALOG-SYS (SIBAS), SIB2-500, X25-NETWORK, ND-OPERATIONS, GAMES |
| 5 | ND image archive HDD/1325.img | SYSTEM, UTILITY (COS-*-D00, XMSG-*-K), COSMOS-BASIC (COS-*-F03), TCP-IP, FLOPPY-USER |
| 6 | ND image archive Frode2/Studio-54/adventure/nd100x/SMD0.IMG | SYSTEM, UTILITY (XMSG-*-L03, COS-*-E0x), BPUN-FILES, COSMOS-BASIC, GAMES, ADV-ENG |

On every disc SYSTEM holds the programs started by bare name; XMSG and COSMOS packages sit in UTILITY or COSMOS-BASIC with their version in the name; :BPUN copies sit in BPUN-FILES; big products have their own user.

## How one version is chosen

1. Programs are grouped by name without the version (QED-1644L and QED-1644K are one program; FMAC-1408 and FMAC-1920 are two, the product number differs). Names known to be the same product under another name are joined by hand (PED / PED-ENG-J, CONNECT-TO / COS-CONN-TO, the XMSG CX/NX/S variants into XMSG-KERNEL / XMSG-XROUT, and so on).
2. In a group: the copy on the lane-2 L pack wins, taken from that pack with whole pages; else the copy on disc 3 (BIGDISK0-L); else the newest version letter. A :PROG and a :BPUN of the same program are two forms, not two versions: the :BPUN goes to BPUN-FILES as on the real discs.
3. Byte-equal copies under two names (QED.PROG = QED-1644L.PROG) keep one name.
4. Target user: the user the real discs keep it under (standard and product users only); games go to GAMES; else SYSTEM.
5. Empty files and files shorter than the same file on a real disc are left out (list below).
6. Everything not chosen moves to `~/sintranx-test/ARCHIVE/`, nothing is deleted.

Dependencies: only what is known now is written (side files of the same name: .MODE, .HELP, .INIT, .VTM, .ERR). Libraries and data a program opens are found at its test and added to the row.

Test: on `~/sintranx-test/build-20261213-1130/sintranx`, on a copy of the root, headless, own MCP port, no D100 link. A crash or MON stop is sent to its owner and the row turns red with the exact text.

## Phase 1 state, 2026-12-13 round 2

Round 2 tested the 62 untested phase-1 rows on the same build, on a headless copy of the root with the XMSG link taken out (no D100). Each program was started as SYSTEM by its full name (`(USER)NAME:TYPE`, bare name in SYSTEM), then HELP typed. Every red row was run on lane 2 (SINTRAN III VSX/500 L on nd100x, nd-lang tools/image/lane2-commands.sh, user LANE2) where the run reached it: on lane 2 FM-SIN-EN-C01 and FM-SIN-NO-C00 left the machine silent and FILSYS-INV-2135H did not leave with ESCAPE, so the rows after them in those runs say "lane 2 not measured yet". Measured on lane 2: a :BPUN with no :PROG beside it is NOT found by its bare name (NO SUCH FILE NAME); LOAD-BINARY NAME:BPUN starts it.

sintranx BUGS (sintranx 180c17b): S95 ACCOUN-SERV-PROG, S96 ENNS0-LNK, S97 FILE-MAN-NO-C00, S98 the :BPUN files sintranx refuses. MON stop (321B, COS-FILE-TRA-E02) sent to the MON lane, 200B XFSND (COS-XFTRA-E02) to the XMSG lane, 70B PRLS (PO-STOP-D02) to the sintranx lane.

Changes to the root in round 2 (backup `root-backup-20261213-p1r2`): DDBTABLES-D:VTM moved to `ARCHIVE/SYSTEM-2026-12-13-round2` (S3-CONFIG-E01 names only `DDBTABLES-E :VTM` in its own text); the 804 USERS.JSON file numbers under SYSTEM for files no longer in root/SYSTEM taken out (ndmonlib uses them for 217B and the LIST-FILES order; list kept in the same ARCHIVE folder); `ARCHIVE/README.txt` written.

Phase 1 is NOT green: reds without a lane-2 answer remain (rows say so). Phase 2 has not started. The user each program is installed under is being re-checked against every disc image (owner 2026-12-13): not done in this round.

## Phase 1 - SYSTEM: base SINTRAN programs and system tools (93 programs)

Test: start by name as SYSTEM; works = its prompt or banner, then its HELP/main command, no MON stop.

| Program | Version | Size | Source | Target user | Dependencies | Result |
|---|---|---|---|---|---|---|
| ACCOUNTS-2183A:BPUN | A | 20988 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | RED (S98): sintranx 'Could not load the :BPUN file'; lane 2 (SINTRAN L, as LANE2) LOAD-BINARY runs it, banner SUT-2183A |
| ACCRT-F00:BPUN | F00 | 8756 | root copy of 2026-12-09 (archived); also on disc 5 | BPUN-FILES | - | RED: sintranx USER BREAK AT 110150B at once; lane 2 (SINTRAN L, as LANE2) LOAD-BINARY: NO SUCH FILE NAME, then waits; not compared further |
| DITAP-1880D:BPUN | D | 1974 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - | GREEN: DESTINATION FILE: (as on lane 2 (SINTRAN L, as LANE2)) |
| DUMPFL-2327A:BPUN | A | 117691 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | RED (S98): sintranx 'does not start by itself'; lane 2 (SINTRAN L, as LANE2) LOAD-BINARY: banner DUMPFL V0.0 |
| F32-EXTR-2232B:BPUN | B | 38912 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | RED (S98): sintranx 'does not start by itself'; lane 2 (SINTRAN L, as LANE2) LOAD-BINARY: banner, INPUT FILE: |
| FIL-EXTR-2221B:BPUN | B | 38029 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | GREEN: banner, INPUT FILE: (same on lane 2 (SINTRAN L, as LANE2)) |
| FILSYS-INV-2135H:BPUN | H | 36544 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | GREEN: banner, > prompt (same on lane 2 (SINTRAN L, as LANE2); there ESCAPE does not leave it) |
| LOOK-FILE-2244E:BPUN | E | 83968 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | RED: prints nothing; lane 2 not measured yet (run blocked by FILSYS-INV) |
| PED-ENG-J:BPUN | J | 131124 | root copy of 2026-12-09 (archived); also on disc 3,3,2 | BPUN-FILES | PED-ENG-J.HELP | RED (S98): 'does not start by itself'; lane 2 (SINTRAN L, as LANE2) typed PED-ENG-J:BPUN: USER BREAK only |
| PERFORM-2412F:BPUN | F | 51200 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - | GREEN start: banner, :MCRO Filename prompt; HELP taken as a file name: FORTRAN RUN-TIME ERROR 56 (no such file) - program behaviour |
| QED-1644L:BPUN | L | 17520 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - | GREEN: run by full name, "QED 4.3" |
| COS-CONN-TO-E02:PROG | E02 | 335872 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | COSMOS-BASIC | - | GREEN: run as (COSMOS-BASIC)COS-CONN-TO-E02, banner E02, C-T: prompt |
| COS-COSP-F03:BPUN | F03 | 37238 | root copy of 2026-12-09 (archived); also on disc 5 | COSMOS-BASIC | - | NOT INSTALLED: another version or variant of an installed program (COS F03 and VSE variants, FTP-CLIENT B05, IN-COS-BAS F03), or cut short |
| COS-COSP-VSX-E02:BPUN | E02 | 37238 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | COS-COSP-VSX-E02.MODE | RED (S98): 'Could not load the :BPUN file'; lane 2 not measured yet |
| COS-FA-SERV-E04:PROG | E04 | 231424 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | COS-FA-SERV-E04.MODE | prints nothing (a server); lane 2 (SINTRAN L, as LANE2) also prints nothing (USER BREAK at ESCAPE): NOT A FAULT |
| COS-FAU-F03:BPUN | F03 | 102774 | root copy of 2026-12-09 (archived); also on disc 5 | COSMOS-BASIC | - | NOT INSTALLED: another version or variant of an installed program (COS F03 and VSE variants, FTP-CLIENT B05, IN-COS-BAS F03), or cut short |
| COS-FAU-VSE1-E03:BPUN | E03 | 45430 | root copy of 2026-12-09 (archived); also on disc 6 | COSMOS-BASIC | - | NOT INSTALLED: another version or variant of an installed program (COS F03 and VSE variants, FTP-CLIENT B05, IN-COS-BAS F03), or cut short |
| COS-FAU-VSE2-E03:BPUN | E03 | 45430 | root copy of 2026-12-09 (archived); also on disc 6 | COSMOS-BASIC | - | NOT INSTALLED: another version or variant of an installed program (COS F03 and VSE variants, FTP-CLIENT B05, IN-COS-BAS F03), or cut short |
| COS-FAU-VSX-E03:BPUN | E03 | 90486 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | COS-FAU-VSX-E03.MODE | RED (S98): 'does not start by itself'; lane 2 not measured yet |
| COS-FILE-TRA-E02:PROG | E02 | 74752 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | - | RED: banner E02, F-T:, then HELP stops at [STOP] 321B UEAdministrator T other than 0/1; sent to MON lane. lane 2 (SINTRAN L, as LANE2): 'Error: No local system name defined.' (no XMSG name there) |
| COS-FS-ADMIN-E02:PROG | E02 | 77824 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | - | GREEN: banner E02, FSA:, HELP answered COMMAND: |
| COS-FSART-E02:BPUN | E02 | 66074 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | COS-FSART-E02.MODE | RED: prints nothing; lane 2 not measured yet |
| COS-SPOO-SER-E02:PROG | E02 | 20992 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | - | GREEN: banner E02, C-S-S:, HELP answered |
| COS-XFTRA-E02:PROG | E02 | 65026 | root copy of 2026-12-09 (archived); also on disc 3,6,6,2,4 | COSMOS-BASIC | COS-XFTRA-E02.MODE | RED: [STOP] 200B XFSND not built; sent to XMSG lane. lane 2 (SINTRAN L, as LANE2): runs silent until ESCAPE |
| COP-VERIFY-H00:BPUN | H00 | 22726 | root copy of 2026-12-09 (archived); also on disc 5 | FLOPPY-USER | - | ERROR 24 PRIVILEGED INSTRUCTION (floppy tool); lane 2 not measured yet |
| FILE-MAN-NO-C00:PROG | C00 | 401408 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | RED (S97): 'Errorcode: 46 Error in texts'; lane 2 (SINTRAN L, as LANE2): asks the terminal type |
| FM-SIN-NO-C00:PROG | C00 | 403456 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - | RED: prints nothing; lane 2 (SINTRAN L, as LANE2) ran it and the machine gave no more output (run lost): not compared |
| ACCOUN-SERV-PROG:PROG | - | 481280 | root copy of 2026-12-09 (archived); also on disc 4,5 | SYSTEM | - | RED (S95): sintranx prints nothing; lane 2 (SINTRAN L, as LANE2): ERROR 24 PRIVILEGED INSTRUCTION |
| BACKUP-H06:PROG | H06 | 239354 | root copy of 2026-12-09 (archived) | SYSTEM | - | NO SUCH FILE NAME, then waits - the same on lane 2 (SINTRAN L, as LANE2): NOT A FAULT |
| BACKUP-SYSTEM-B:BPUN | B | 131096 | root copy of 2026-12-09 (archived); also on disc 3,2 | SYSTEM | - | RED (S98): 'gives no start address'; lane 2 not measured yet |
| BM-FILERE-B02:DOM | B02 | 1040384 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - | RED: "FREE SEGMENT NOT FOUND" for BM-FILERE-XX-B02:SEG; sent to sintranx lane |
| COS-LIB-IN-B02:PROG | B02 | 184754 | root copy of 2026-12-09 (archived); also on disc 2 | SYSTEM | - | RED: prints nothing; lane 2 (SINTRAN L, as LANE2): installation banner, then 'Log in as user SYSTEM' (not yet run as SYSTEM on lane 2) |
| COS-TADADM:BPUN | - | 8035 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,3,6,2,4,5 (root copy 8035 bytes differs: lane-2 copy taken) | SYSTEM | - | RED (S98): 'gives no start address'; lane 2 not measured yet |
| CPU-STAT:DOM | - | 38912 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - | GREEN: CPU 100, SINTRAN III VSX-500 version L |
| DIR-BACKUP-D01:BPUN | D01 | 117168 | root copy of 2026-12-09 (archived) | SYSTEM | - | RED (S98): 'does not start by itself'; lane 2 not measured yet |
| DITAP:PROG | - | 2088 | root copy of 2026-12-09 (archived); also on disc 3,2 | SYSTEM | - | GREEN: asks DESTINATION FILE: |
| ENCOSE0-DUMP:BPUN | - | 41093 | root copy of 2026-12-09 (archived) | SYSTEM | - | RED (S98): 'gives no start address'; lane 2 not measured yet |
| ENNS0-LNK:PROG | - | 40960 | root copy of 2026-12-09 (archived); also on disc 2 | SYSTEM | - | RED (S96): sintranx prints nothing; lane 2 (SINTRAN L, as LANE2): ILLEGAL MONITOR CALL 124 |
| FIL-EXTR-2232B:PROG | B | 38532 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - | GREEN: banner, INPUT FILE: |
| FILE-MAN-EN-C00:PROG | C00 | 401408 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - | ERROR 24 AT 1404; PRIVILEGED INSTRUCTION - the same on lane 2 (SINTRAN L, as LANE2): NOT A FAULT |
| FILE-MAN-PRI-B00:PROG | B00 | 137216 | root copy of 2026-12-09 (archived) | SYSTEM | - | RED: prints nothing; lane 2 not measured yet |
| FLOPP-FORM-1990B:BPUN | B | 5754 | root copy of 2026-12-09 (archived) | SYSTEM | - | ERROR 24 PRIVILEGED INSTRUCTION (floppy tool); lane 2 not measured yet |
| FLOPP-TO-WIN-E00:BPUN | E00 | 51796 | root copy of 2026-12-09 (archived) | SYSTEM | - | ERROR 24 PRIVILEGED INSTRUCTION (floppy tool); lane 2 not measured yet |
| FLOPPY-FU-1986F:BPUN | F | 6908 | root copy of 2026-12-09 (archived) | SYSTEM | - | ERROR 24 PRIVILEGED INSTRUCTION (floppy tool); lane 2 not measured yet |
| FLOPPY-MON-H01:BPUN | H01 | 4332 | root copy of 2026-12-09 (archived) | SYSTEM | - | ERROR 24 PRIVILEGED INSTRUCTION; lane 2 (SINTRAN L, as LANE2): bare name NO SUCH FILE NAME (a :BPUN), LOAD-BINARY not measured yet |
| FLOPPY-RAN-1988B:BPUN | B | 9526 | root copy of 2026-12-09 (archived) | SYSTEM | - | ERROR 24 PRIVILEGED INSTRUCTION (floppy tool); lane 2 not measured yet |
| FM-SIN-EN-C01:PROG | C01 | 131072 | root copy of 2026-12-09 (archived) | SYSTEM | - | RED: prints nothing; lane 2 (SINTRAN L, as LANE2): 'NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK', then the machine gave no more output (run lost) |
| FTP-CLIENT-B05:PROG | B05 | 372736 | root copy of 2026-12-09 (archived) | SYSTEM | - | NOT INSTALLED: another version or variant of an installed program (COS F03 and VSE variants, FTP-CLIENT B05, IN-COS-BAS F03), or cut short |
| IN-COS-BAS-F03:PROG | F03 | 203570 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - | NOT INSTALLED: another version or variant of an installed program (COS F03 and VSE variants, FTP-CLIENT B05, IN-COS-BAS F03), or cut short |
| LOOK-FILE-2244E:PROG | E | 82434 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - | GREEN: banner, >> prompt, HELP answered |
| MCOPY-HP-1650G:BPUN | G | 6716 | root copy of 2026-12-09 (archived) | SYSTEM | - | ERROR 24 PRIVILEGED INSTRUCTION; lane 2 not measured yet |
| MCOPY-TANB-P03:BPUN | P03 | 36678 | root copy of 2026-12-09 (archived) | SYSTEM | - | GREEN: banner P03, > prompt |
| PED-ENG-J:PROG | J | 131072 | root copy of 2026-12-09 (archived); also on disc 6,4 | SYSTEM | PED-ENG-J.HELP | needs UE-ERRORS-ENG-A:ERR (added to SYSTEM); then prints nothing in 25 s - RED, sent to sintranx lane |
| PERFORM-G00:PROG | G00 | 61440 | root copy of 2026-12-09 (archived); also on disc 4 (CUT SHORT: 61440 bytes, ND image archive 110.2/HD00_imaged.img has 270336) | SYSTEM | - | NOT INSTALLED: another version or variant of an installed program (COS F03 and VSE variants, FTP-CLIENT B05, IN-COS-BAS F03), or cut short |
| QED-1644L:PROG | L | 17468 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - | GREEN: "QED 4.3", * prompt, H answered |
| S3-CONFIG-E01:PROG | E01 | 112640 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,6,2 (root copy 112640 bytes differs: lane-2 copy taken) | SYSTEM | - | GREEN after DDBTABLES-D/E:VTM were added: configuration menu, HELP answered |
| TELNET-SERV-B05:PROG | B05 | 356352 | root copy of 2026-12-09 (archived) | SYSTEM | - | RED: "[STOP] LAMUFunction (315B) ... function 12B", sent to MON lane |
| WINCH-TO-FLO-E00:BPUN | E00 | 46082 | root copy of 2026-12-09 (archived) | SYSTEM | - | ERROR 24 PRIVILEGED INSTRUCTION; lane 2 not measured yet |
| XMSG-COMMAND:PROG | - | 111103 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,3,6 | SYSTEM | - | GREEN: banner, HELP and EXIT answered. Note: it reports itself as 210373M, Release M, although it is the copy on the lane-2 L pack |
| FTP-CLIEN-D01:PROG | D01 | 178176 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | RED: STACK OVERFLOW AT 103731B; lane 2 not measured yet |
| FTP-SERVER-C07:PROG | C07 | 299008 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | back to @ with no text; lane 2 not measured yet |
| FTPRT-D02:PROG | D02 | 276480 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | ERROR 12 ILLEGAL TIME PARAMETER; lane 2 not measured yet |
| PO-PWRFAIL-D02:PROG | D02 | 276480 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | prints nothing; lane 2 not measured yet |
| PO-STOP-D02:PROG | D02 | 264192 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | RED: [STOP] 70B command PRLS not built; sent to sintranx lane |
| RSH-CLIEN-D01:PROG | D01 | 147456 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | prints nothing; lane 2 not measured yet |
| TCP-SER-B0-D02:BPUN | D02 | 131205 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | RED (S98): 'does not start by itself' |
| TCP-SER-B1-D02:BPUN | D02 | 131205 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | RED (S98): 'does not start by itself' |
| TCP-SER-B2-D02:BPUN | D02 | 131205 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | RED (S98): 'gives no start address' |
| TCP-SER-B3-D02:BPUN | D02 | 131205 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | RED (S98): 'gives no start address' |
| TCPIP-MONITOR:PROG | - | 206848 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | starts (banner D00), then "Could NOT Connect to TCP": needs the TCP-IP RT programs - not installed |
| TCPP-D02:PROG | D02 | 299008 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | prints nothing; lane 2 not measured yet |
| TELNET-CLIEN-D01:PROG | D01 | 169984 | root copy of 2026-12-09 (archived); also on disc 5 | TCP-IP | - | RED: STACK OVERFLOW AT 000002B; lane 2 not measured yet |
| BACKUP-SERV-I05:PROG | I05 | 118574 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | UTILITY | - | DMA-SERVER 'Illegal execution mode', stopping; lane 2 not measured yet |
| BACKUP-SYS-I05:PROG | I05 | 245156 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | UTILITY | - | RED: NO SUCH FILE NAME when run as (UTILITY)BACKUP-SYS-I05; sent to sintranx lane |
| COS-COSP-VSE-D00:BPUN | D00 | 37238 | root copy of 2026-12-09 (archived); also on disc 5 | UTILITY | - | NOT INSTALLED: another version or variant of an installed program (COS F03 and VSE variants, FTP-CLIENT B05, IN-COS-BAS F03), or cut short |
| ENCOS-MON-II-B01:PROG | B01 | 40960 | root copy of 2026-12-09 (archived); also on disc 6,2 | UTILITY | - | GREEN: banner B01, HELP lists commands |
| ENCOS-SER-B0-B01:BPUN | B01 | 131205 | root copy of 2026-12-09 (archived); also on disc 6,2 | UTILITY | - | RED (S98): 'gives no start address' |
| ENCOS-SER-B1-B01:BPUN | B01 | 131205 | root copy of 2026-12-09 (archived); also on disc 6,2 | UTILITY | - | RED (S98): 'gives no start address' |
| ENCOS-SER-B2-B01:BPUN | B01 | 131205 | root copy of 2026-12-09 (archived); also on disc 6,2 | UTILITY | - | RED (S98): 'gives no start address' |
| ENCOS-SER-B3-B01:BPUN | B01 | 131205 | root copy of 2026-12-09 (archived); also on disc 6,2 | UTILITY | - | RED (S98): 'gives no start address' |
| XMSG-FIDO-L03:PROG | L03 | 290816 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | UTILITY | - | RED: prints nothing in 25 s; sent to sintranx lane |
| XMSG-HDLC-TEST-L:PROG | L | 13312 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | UTILITY | - | GREEN: banner 1.13, HELP answered |
| XMSG-IN-L03:PROG | L03 | 180372 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | UTILITY | - | GREEN: asks for the X-MESSAGE user, HELP taken as a user name and refused |
| XMSG-KERNEL-L03:BPUN | L03 | 47668 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | UTILITY | - | prints nothing; lane 2 not measured yet |
| XMSG-XROUT-L03:BPUN | L03 | 80450 | root copy of 2026-12-09 (archived); also on disc 3,6,2,4 | UTILITY | - | RED (S98): 'does not start by itself' |
| X25-CLEAR-C00:PROG | C00 | 133120 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | back to @ with no text; lane 2 not measured yet |
| X25-COMMAND-C00:PROG | C00 | 53248 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | starts (banner C00), then "The RT program X25SUPV (SUPERVISOR) is not present": needs the X.25 RT programs - not installed |
| X25-DIAG-C00:PROG | C00 | 57344 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | starts (banner), then 'ReadDTEs: 46 NO SUCH FILE NAME': needs the X.25 files |
| X25-LTEST-C00:PROG | C00 | 133120 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | starts (banner C00), 'No link level test processes are present': needs the X.25 RT programs |
| X25-PRINTLOG-C00:PROG | C00 | 63488 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | GREEN: banner C00, asks for the log file |
| X25-PTEST-C00:PROG | C00 | 133120 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | starts (banner C00), 'No packet level test processes': needs the X.25 RT programs |
| X25P-DEMO-I-C00:PROG | C00 | 268288 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | 'Error from Open 16993 (265/33)': needs the X.25 RT programs |
| X25P-DEMO-L-C00:PROG | C00 | 268288 | root copy of 2026-12-09 (archived); also on disc 4 | X25-NETWORK | - | 'Error from Open 16993 (265/33)': needs the X.25 RT programs |

## Phase 2 - compilers, assemblers, linkers (52 programs)

Test: start by name; works = compiles/assembles/links a small known source to the end.

| Program | Version | Size | Source | Target user | Dependencies | Result |
|---|---|---|---|---|---|---|
| ASSEMBLER-500:BPUN | 500 | 39327 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| BRF-EDITOR-1858F:BPUN | F | 18432 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| DEBUGGER-F01:BPUN | F01 | 107060 | root copy of 2026-12-09 (archived); also on disc 5 | BPUN-FILES | - |  |
| DMAC-1915G:BPUN | G | 57476 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,3,6,5 | BPUN-FILES | - |  |
| F32-FMAC-1920C:BPUN | C | 28844 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - |  |
| F32-MAC-1628C:BPUN | C | 29001 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - |  |
| FMAC-1408D:BPUN | D | 28844 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - |  |
| FTN:BPUN | - | 64550 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| GPM-2365B:BPUN | B | 3852 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| MAC-1415C:BPUN | C | 28389 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - |  |
| NPL-1896D:BPUN | D | 62288 | root copy of 2026-12-09 (archived); also on disc 3,6,2 | BPUN-FILES | - |  |
| NRL-1935I:BPUN | I | 20790 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| PLANC-100-A:BPUN | A | 128597 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| CONVERT-DOM-A03:DOM | A03 | 339968 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | DOMAIN-USER | CONVERT-DOM-A03.HELP, CONVERT-DOM-A03.INIT |  |
| ADA-INST-DD-A00:PROG | A00 | 219856 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ASSEMBLER-500:PROG | 500 | 41472 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| AUTOMAKE-500-C00:DOM | C00 | 108544 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - |  |
| BASIC:PROG | - | 56834 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - |  |
| BRF-EDITOR:PROG | - | 16696 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - |  |
| BRF-LINKER-C01:PROG | C01 | 155648 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,6,2,4 | SYSTEM | - |  |
| CAT-CAT5-B06:DOM | B06 | 280957 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - |  |
| CC-100-A:PROG | A | 205824 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - |  |
| CC-BRF-100:PROG | 100 | 143360 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - |  |
| CC-COM-100:PROG | 100 | 243200 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - |  |
| COB-GEN-C00:PROG | C00 | 155648 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| CODE-COVERAGE:DOM | - | 67637 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - |  |
| DEBUGGER:PROG | - | 107010 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - |  |
| DMAC-1915E:PROG | E | 24570 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| E-FORTRAN-100:PROG | 100 | 608256 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| F32-FMAC-1920C:PROG | C | 28792 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| F48-FMAC-1408D:PROG | D | 32768 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FMAC-1408D:PROG | D | 30720 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,6,2 | SYSTEM | - |  |
| FMAC-1920C:PROG | C | 30720 | root copy of 2026-12-09 (archived); also on disc 3,4,5 | SYSTEM | - |  |
| FORTRAN-100-F02:PROG | F02 | 655360 | root copy of 2026-12-09 (archived); also on disc 6,2 | SYSTEM | - |  |
| FTN-2090I:PROG | I | 64498 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| GPM-2365B:PROG | B | 3800 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - |  |
| INSTALL-ADA-A00:PROG | A00 | 214788 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| LED-FORTRAN-A01:DOM | A01 | 1302269 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - |  |
| LED-NEW:DOM | - | 625949 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| LINKER-B01:DOM | B01 | 724992 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | LINKER-B01.HELP, LINKER-B01.INIT |  |
| MAC-1415C:PROG | C | 28160 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MAC-1628C:PROG | C | 28160 | root copy of 2026-12-09 (archived); also on disc 6,4,5 | SYSTEM | - |  |
| MACM-1718L:BPUN | L | 35350 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NC-A06:DOM | A06 | 333041 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - |  |
| ND-500-MON-J:PROG | J | 253356 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,6 | SYSTEM | - |  |
| NPL-1896D:PROG | D | 62236 | root copy of 2026-12-09 (archived); also on disc 4,5 | SYSTEM | - |  |
| NRL-1935L:PROG | L | 21812 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PLANC-100-A-I01:PROG | I01 | 399360 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PLANC-100-B-I01:PROG | I01 | 395264 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PLANC-100-C:PROG | C | 169984 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - |  |
| PLANC-500-G00:DOM | G00 | 1050031 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1 | SYSTEM | - |  |
| PLANC-GEN-A00:PROG | A00 | 155648 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |

## Phase 3 - NOTIS and the office programs (one at a time) (112 programs)

Test: start by name; works = its first screen or prompt, then one main command.

| Program | Version | Size | Source | Target user | Dependencies | Result |
|---|---|---|---|---|---|---|
| ISAM-INTER-G:BPUN | G | 99745 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| ISAM-SERVICE-G:BPUN | G | 127393 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| NOTIS-TF-NO-L00:BPUN | L00 | 87037 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| NOTIS-TF-SWE-K:BPUN | K | 98678 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| SIB2-LOOKLOG-D:BPUN | D | 51617 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| WP-EDITOR-K:BPUN | K | 127188 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| WP-MAIN-NO-L00:BPUN | L00 | 32790 | root copy of 2026-12-09 (archived) | BPUN-FILES | - |  |
| WP-MAIN-SWE-K:BPUN | K | 32068 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| WP-PRINT-K:BPUN | K | 129642 | root copy of 2026-12-09 (archived); also on disc 3 | BPUN-FILES | - |  |
| DOC-IN-S5-C05:PROG | C05 | 190982 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIB2-DBCONV-F02:PROG | F02 | 225280 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIB2-DBM-500-F04:PROG | F04 | 11264 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIB2-DPA-F00:PROG | F00 | 83968 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIB2-DRL-500-F02:PROG | F02 | 11264 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIB2-LOOKLOG-F00:PROG | F00 | 92160 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIBAS-SERV-F02:PROG | F02 | 131072 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| SIBINTER-F00:PROG | F00 | 249856 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| UNIQ-CONV-C06:PROG | C06 | 231424 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| UNIQ-IN-S5-C06:PROG | C06 | 192644 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| XTRA-IN-S5-C06:PROG | C06 | 189362 | root copy of 2026-12-09 (archived); also on disc 4 | DIALOG-SYS | - |  |
| ID-MS-500-B03:PROG | B03 | 36864 | root copy of 2026-12-09 (archived); also on disc 4 | DOMAIN-USER | - |  |
| DS-SUBSTITUTE:PROG | - | 28672 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| ID-SERVICE-B03:PROG | B03 | 176128 | root copy of 2026-12-09 (archived); also on disc 4,4 | ND-OPERATIONS | - |  |
| DS-BS-500-D03:PROG | D03 | 36864 | root copy of 2026-12-09 (archived); also on disc 4 | NOTIS | - |  |
| DS-DS-500-D03:PROG | D03 | 36864 | root copy of 2026-12-09 (archived); also on disc 4 | NOTIS | - |  |
| TF-LIB-COMPRESS:PROG | - | 28672 | root copy of 2026-12-09 (archived); also on disc 4 | NOTIS | - |  |
| BG-PR0-EN-C04:PROG | C04 | 399360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-PR1-EN-C04:PROG | C04 | 399360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-PR2-EN-C04:PROG | C04 | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-PR3-EN-C04:PROG | C04 | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-RAST-C04:PROG | C04 | 235520 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-UI0-EN-C04:PROG | C04 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-UI1-EN-C04:PROG | C04 | 411648 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BG-UI2-EN-C04:PROG | C04 | 409600 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-BACKUP-NO-D04:PROG | D04 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-BACKUP-SW-D04:PROG | D04 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-BDSEG-D04:BPUN | D04 | 87467 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-BSSEG-D04:BPUN | D04 | 119285 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-DDSEG-D04:BPUN | D04 | 131163 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-DSSEG-D04:BPUN | D04 | 119993 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-SEG1-D04:PROG | D04 | 409600 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-SEG2-D04:PROG | D04 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-SERVICE-D04:PROG | D04 | 172032 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-SUPPORT-D04:PROG | D04 | 262144 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS-XCOM-A06:PROG | A06 | 151552 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ID-SETLNG-1-B03:PROG | B03 | 266240 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ID-TSSERVER-B03:PROG | B03 | 239616 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ID-USSERVER-B03:PROG | B03 | 221184 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ID-UTIL-B04N:PROG | - | 129024 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INST-TABLES-G02:PROG | G02 | 266240 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INST-WP-100-M04:PROG | M04 | 195144 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INSTALL-WP-100-L:PROG | L | 6144 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-DB-SW-G03:PROG | G03 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-EDIT-SW-G03:PROG | G03 | 417792 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-MAIN-SW-G03:PROG | G03 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-SERO-SW-G03:PROG | G03 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-SERVICE-B:PROG | B | 236544 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-SERVICE-SW-G3:PROG | - | 221184 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-SPADOK-SW-G03:PROG | G03 | 202752 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-START-SW-G03:PROG | G03 | 405504 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-UPDATE-B:PROG | B | 313344 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IR-UPDATE-SW-G03:PROG | G03 | 258048 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ISAM-INTER-K01:PROG | K01 | 120832 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ISAM-SERVICE-K02:PROG | K02 | 211456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-BG-SW-B02:PROG | B02 | 464896 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-CALC-B00:PROG | B00 | 169984 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-DS-NO-D04:PROG | D04 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | NOTIS-DS-NO-D04.CONF, NOTIS-DS-NO-D04.NDPF |  |
| NOTIS-DS-SW-D04:PROG | D04 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-ID-B06N:PROG | - | 233472 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-TF-EN-M05:PROG | M05 | 202752 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-TF-NO-M08:PROG | M08 | 202752 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTIS-TF-NO-MM06:PROG | - | 266240 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NOTS-SERVICE-C01:PROG | C01 | 88064 | lane-2 L pack (nd100x ND5000.IMG); also on disc 1,6,2 | SYSTEM | - |  |
| SIB2-DATA-F02:BPUN | F02 | 115887 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-DBM-100-F02:PROG | F02 | 264192 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-DBM-D:PROG | D | 466944 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-DRL-A-F02:PROG | F02 | 532480 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-DRL-B-F02:PROG | F02 | 729088 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-DRL-D:PROG | D | 520192 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-PROG-F02:BPUN | F02 | 130999 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIB2-SCHEMAS-D:BPUN | D | 34209 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIBAS-SERV-MH-D:BPUN | D | 90529 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIBINTER-MH:BPUN | - | 82327 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIBTEST-MAINT:PROG | - | 38400 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - |  |
| TEXT-CONVERT:PROG | - | 135168 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TEXT-SYS-IN:PROG | - | 166496 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TF-MAIN-N09:PROG | N09 | 200704 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TF-UTIL-N09:PROG | N09 | 45056 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UNIQ-IN-S1-C06:PROG | C06 | 191600 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VTM-COMPOUND-A-C:PROG | C | 76288 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VTM-COMPOUND-D-C:PROG | C | 92160 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VTM-SEGMENT-E-D:BPUN | D | 131326 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VTM-SEGMENT-N-D:BPUN | D | 131326 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VTM-SEGMENT:BPUN | - | 57718 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-CMD-N09:PROG | N09 | 131072 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-EDITOR-N09:PROG | N09 | 118784 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-HYPH-M08:PROG | M08 | 135168 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-INST-100-N08:PROG | N08 | 212796 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-IO-N09:PROG | N09 | 126976 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-MAIN-EN-M05:PROG | M05 | 202752 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-MAIN-N09:PROG | N09 | 213504 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-MAIN-NO-M08:PROG | M08 | 198656 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-N-TO-M-N05:PROG | N05 | 165888 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-OUT-TO-S-N05:PROG | N05 | 212992 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-PRINT-N09:PROG | N09 | 133120 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-PRM-M08:PROG | M08 | 147456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-RES-N09:PROG | N09 | 108544 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-SPOL-N09:PROG | N09 | 98304 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WP-UTIL-M08:PROG | M08 | 135168 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| XTRA-IN-S1-C06:PROG | C06 | 191084 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INSTALL-TABLES:PROG | - | 53248 | root copy of 2026-12-09 (archived); also on disc 3 | VTM-COMPOUND | - |  |
| VTM-COMPOUND-G03:PROG | G03 | 253952 | root copy of 2026-12-09 (archived); also on disc 3 | VTM-COMPOUND | - |  |

## Phase 4 - games, under user GAMES (26 programs)

Test: start by name as user GAMES; works = first screen, one move.

| Program | Version | Size | Source | Target user | Dependencies | Result |
|---|---|---|---|---|---|---|
| ADVENTURE-RAW:PROG | - | 61440 | root copy of 2026-12-09 (archived); also on disc 6 | GAMES | - |  |
| ADVENTURE:PROG | - | 131584 | root copy of 2026-12-09 (archived); also on disc 6 | GAMES | - |  |
| BACKGAMMON:PROG | - | 32768 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| BONDESJAKK:PROG | - | 26624 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| BREAKOUT:PROG | - | 20480 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| CASTLE:PROG | - | 32768 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| DIGGER-32-NO:PROG | - | 30208 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - |  |
| DIGGER-48-NO:PROG | - | 30720 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| DUNGEON:PROG | - | 186368 | root copy of 2026-12-09 (archived) | GAMES | - |  |
| FIDO-32-NO:PROG | - | 27648 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - |  |
| FIDO-48-NO:PROG | - | 28672 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| FYR-LAUS:PROG | - | 268288 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| KALENDER:PROG | - | 77824 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| LABYRINT:PROG | - | 266240 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| LIST-RANKING:PROG | - | 12288 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| MACMAN-32-NO:PROG | - | 22016 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - |  |
| MACMAN-48-NO:PROG | - | 22528 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| MASTERMIND-32-NO:PROG | - | 46592 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - |  |
| MASTERMIND-48-NO:PROG | - | 43008 | root copy of 2026-12-09 (archived); also on disc 3 | GAMES | - |  |
| ORM:PROG | - | 71680 | root copy of 2026-12-09 (archived); also on disc 3,4 | GAMES | - |  |
| SKATTEJAKT:PROG | - | 131584 | root copy of 2026-12-09 (archived); also on disc 6,6 | GAMES | - |  |
| SPILL-32:PROG | - | 79360 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - |  |
| SVHA-ADVENTURE:PROG | - | 87040 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - |  |
| TERRANOVA-32-NO:PROG | - | 25088 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - |  |
| TRON-32-NO:PROG | - | 24064 | root copy of 2026-12-09 (archived); also on disc 4 | GAMES | - |  |
| XKATTEJAKT:PROG | - | 131584 | root copy of 2026-12-09 (archived); also on disc 6 | GAMES | - |  |

## Phase 5 - everything else (293 programs)

Test: start by name; works = prompt or banner, no MON stop.

| Program | Version | Size | Source | Target user | Dependencies | Result |
|---|---|---|---|---|---|---|
| TPE-MON-100-B01:BPUN | B01 | 56182 | root copy of 2026-12-09 (archived); also on disc 5 | BPUN-FILES | - |  |
| KERMIT:PROG | - | 45568 | root copy of 2026-12-09 (archived); also on disc 3 | KERMIT | - |  |
| MINTAN:PROG | - | 44032 | root copy of 2026-12-09 (archived); also on disc 4,4 | MAG-TAPE | - |  |
| OE-REGIST-A00:PROG | A00 | 147456 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| OEA-AREAS-A00:PROG | A00 | 256000 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| OEB-BCKUP-A00:PROG | A00 | 399360 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| OEC-EDIT-A00:PROG | A00 | 409600 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| OEC-MAIN-A00:PROG | A00 | 399360 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| OEC-SERVER-A00:PROG | A00 | 174080 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| OEF-FUNCT-A00:PROG | A00 | 161792 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| OEP-PERFO-A00:PROG | A00 | 245760 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| OES-MAIN-A00:PROG | A00 | 399360 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| OES-NEXT-A00:PROG | A00 | 397312 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| OEV-VERIF-A00:PROG | A00 | 249856 | root copy of 2026-12-09 (archived); also on disc 4 | ND-OPERATIONS | - |  |
| START-OSEBERG:PROG | - | 98314 | root copy of 2026-12-09 (archived); also on disc 5 | RT | - |  |
| 100-ERRCOR-2339B:BPUN | B | 18574 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| 1158-SIMPL-2219A:BPUN | A | 758 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| 210636C00-IN-EN:PROG | - | 176404 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| 210733C00-IN:PROG | - | 173244 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ACC-CONV-203904A:PROG | A | 72192 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ACC-S-32-203900A:PROG | A | 479232 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ACC-S-48-203899B:PROG | B | 479232 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| AD-PROD-C00:PROG | C00 | 176128 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| AIM:PROG | - | 10240 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BA-SEG1-D04:PROG | D04 | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BEREGNING:PROG | - | 155648 | root copy of 2026-12-09 (archived); also on disc 4,4 | SYSTEM | - |  |
| BIG-RAND-1876C:BPUN | C | 4662 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BIGFUNC-1824I:BPUN | I | 16174 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| BIMS-1871C:BPUN | C | 11661 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| CACHE-2063D:BPUN | D | 39314 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| CARDR-1642A:BPUN | A | 3560 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| CAT:PROG | - | 141312 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - |  |
| CHATA-1832A:BPUN | A | 2114 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| CLEAR-DEVICE:PROG | - | 12288 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| CODPRO:PROG | - | 225280 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| CONFI-INV-1672N:BPUN | N | 34100 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| CONFIGURATIO-C08:BPUN | C08 | 1536 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - |  |
| CONO:PROG | - | 119808 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| CPU-TYPE:PROG | - | 133120 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| CVS:PROG | - | 28792 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| DACBM:PROG | - | 110592 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| DATABASE-GENERAT:PROG | - | 154112 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DB-GRAFS:BPUN | - | 57718 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DB-SEGMENT-D:BPUN | D | 112172 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DCON:PROG | - | 119808 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DESCRIBE-PG-K03:PROG | K03 | 337920 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DEVTEST:PROG | - | 34304 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| DIMS-1453F:BPUN | F | 17004 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DISC-TEMA-E:BPUN | E | 48366 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DRAW-PDRIVER-B04:PROG | B04 | 188416 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DRAW0-B04:PROG | B04 | 233472 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DRAW1-B04:PROG | B04 | 131072 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DRAW2-B04:PROG | B04 | 129024 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DRAW3-B04:PROG | B04 | 129024 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DRUMS-1297A:BPUN | A | 4666 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DS1172-2282C:BPUN | C | 15118 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| DSERV-1395A:BPUN | A | 3346 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ECCTEST-2224B:BPUN | B | 14398 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ECHOMA:PROG | - | 301056 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ECHOPL:PROG | - | 301056 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ECHOUD:PROG | - | 301056 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ER-S3WD-LOG-D01:PROG | D01 | 88064 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ER-S3WD-MANA-D01:PROG | D01 | 26624 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ERRCOR-2112A:BPUN | A | 6882 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ES-PICT-2216A:BPUN | A | 1978 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| EXTEN-ONE-1519B:BPUN | B | 4768 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FILE-COMPARE:DOM | - | 2136064 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FILE-EXTRACT:PROG | - | 38912 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| FILE-HANDLER-C00:PROG | C00 | 206848 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FILE-PATCHER:PROG | - | 60510 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FILE-TEST-32:PROG | - | 23552 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FILE-TEST-48:PROG | - | 23552 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FILE-TEST-H:PROG | H | 18432 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FIND-FILE:PROG | - | 16384 | root copy of 2026-12-09 (archived); also on disc 6 | SYSTEM | - |  |
| FINGER:PROG | - | 301056 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FL-LOOPS-1996A:BPUN | A | 1172 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FLOATING-1529D:BPUN | D | 4272 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FLOTE:PROG | - | 34815 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FONTLOAD:PROG | - | 34816 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FOUR-CH-1418E:BPUN | E | 2976 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| FS:BPUN | - | 124 | root copy of 2026-12-09 (archived); also on disc 3 | SYSTEM | - |  |
| GRAFS:BPUN | - | 131446 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| GREMS-2231G:BPUN | G | 15274 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| GREP:PROG | - | 145920 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| HDLC-2-2370A:BPUN | A | 16494 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| HDLC-MEGALINK-B:BPUN | B | 28350 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| HPMAG-1523C:BPUN | C | 9826 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IDB-SIMULATOR:PROG | - | 204288 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| IDB-XREF:PROG | - | 30208 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IN-CONV-XX-A03:PROG | A03 | 195250 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IN-HUFFMAN-D00:PROG | D00 | 145408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IN-LINK-XX-B01:PROG | B01 | 192510 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| IN-NLL-XX-H02:PROG | H02 | 194484 | root copy of 2026-12-09 (archived) | SYSTEM | IN-NLL-XX-H02.INIT |  |
| INDX:PROG | - | 117760 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INIT-DATA:PROG | - | 15360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INST-BASY-I05:PROG | I05 | 181422 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INST-BG-500-C02:PROG | C02 | 194560 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INST-ENCRYPT-A01:PROG | A01 | 149504 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INSTALL-DS-D:PROG | D | 135168 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INSTALL-FH-C01:PROG | C01 | 157562 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INSTALL-GAMES-NO:PROG | - | 16384 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INSTALL-TLX-B01:PROG | B01 | 189086 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INSTALL-UNIQ:PROG | - | 156710 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INSTRUCTION-B:BPUN | B | 46566 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INTER-T-2233A:BPUN | A | 4496 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| INVADERS:PROG | - | 109056 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| J:PROG | - | 12288 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| JEC-B00:PROG | B00 | 88064 | root copy of 2026-12-09 (archived); also on disc 4,5 | SYSTEM | - |  |
| K2:PROG | - | 45568 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| LIMERICKS:PROG | - | 21504 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| LINKAGE-LOAD-H02:DOM | H02 | 2316049 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| LIST-ALL-FILES:PROG | - | 14932 | root copy of 2026-12-09 (archived); also on disc 5 (CUT SHORT: 14932 bytes, ND image archive HDD/1325.img has 16384) | SYSTEM | - | LEFT OUT: cut short |
| LOOK-AT-IDB:PROG | - | 62976 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| LP-TEST-1878D:BPUN | D | 19238 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MAIN-GRAFS:BPUN | - | 57718 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MAIN-SEGMENT-D:BPUN | D | 130028 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MAKE-DUNGEON:PROG | - | 133120 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MAKEDRL-F02:PROG | F02 | 40960 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MATCH-IDB:PROG | - | 33792 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MELD-CONF-BITMSK:PROG | - | 55295 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| MELD-LINKER:PROG | - | 235008 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MEMORY-C:BPUN | C | 35872 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MEMTOF-2326A:BPUN | A | 2612 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MEMTOF:BPUN | - | 2612 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MERO:PROG | - | 119808 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MINI-LOAD-H00:BPUN | H00 | 1492 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MON321:PROG | - | 642 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| MOVER-1863C:BPUN | C | 3572 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MTXT:PROG | - | 119808 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MULTI-1820P:BPUN | P | 22908 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| MULTI-FUNCTION:PROG | - | 36864 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NCALC-S1-SW-D03:PROG | D03 | 405504 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NCALC-S2-SW-D03:PROG | D03 | 407552 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ND500-MONITOR:BPUN | - | 98197 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NEW-SYSTEM:PROG | - | 36864 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NEW-USER-F05:PROG | F05 | 133120 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - |  |
| NEW:PROG | - | 4608 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NFS-FSTAD-A00:PROG | A00 | 274432 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NFS-PLACE-FS-A00:PROG | A00 | 49152 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NFS-PLACE-PC-A00:PROG | A00 | 53248 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NFS-PLACE-PM-A00:PROG | A00 | 53248 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NMN-INSTALL:PROG | - | 45056 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NORA-FRANZ-LINK:PROG | - | 262144 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NORA-LINKER:PROG | - | 245760 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| ONE-CHECK-1192A:BPUN | A | 4524 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| OR-ADUTILITY-C00:PROG | C00 | 145408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| OR-COMMAND-C00:PROG | C00 | 139264 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| OR-DISPLAY-C00:PROG | C00 | 143360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| OR-EDITOR-C00:PROG | C00 | 135168 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| OR-INVEDIT-C00:PROG | C00 | 139264 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| OR-JULIE-C00:PROG | C00 | 143360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| OR-MAIN-C00:PROG | C00 | 184320 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| OR-MAIN-EN-C00:PROG | C00 | 215040 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| OR-UTILITY-C00:PROG | C00 | 135168 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| P-BACKUP-25I:PROG | - | 245248 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| P-BACKUP-SERV-I:PROG | I | 114688 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PAGING-B:BPUN | B | 25740 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PARAL-BYTE-1942C:BPUN | C | 6226 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PASCAN-2226A:BPUN | A | 11940 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PC-LINK:PROG | - | 24576 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PFAIL-12-1940B:BPUN | B | 2316 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PFAIL-1355G:BPUN | G | 3108 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PG-BATCH-1-K66:PROG | K66 | 399360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PG-BATCH-2-K66:PROG | K66 | 413696 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PG-BATCH-3-K66:PROG | K66 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PG-EDITOR-K66:PROG | K66 | 421888 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PG-JULIE-K66:PROG | K66 | 415744 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PG-MAIN-NO-K66:PROG | K66 | 403456 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PG-PAGINATE-K66:PROG | K66 | 413696 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PG-UTILITY-K66:PROG | K66 | 405504 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PICASSO-COMPILER:PROG | - | 206336 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PICASSO-LINKER:PROG | - | 207360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| PICDISP-01:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-02:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-03:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-04:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-05:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-06:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-07:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-08:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-09:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-11:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-12:PROG | - | 262144 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PICDISP-22:PROG | - | 258048 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PREP2B:PROG | - | 43008 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| PROCES-PAN-1865A:BPUN | A | 4740 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| REGISTER-PG-K01:PROG | K01 | 294912 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| RGCHK-1543D:BPUN | D | 1842 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| RONNY:BPUN | - | 88064 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| RTC-12-1902B:BPUN | B | 2342 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| RTC:BPUN | - | 2342 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| S1172-2235C:BPUN | C | 23378 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| S3CFG-COPY:PROG | - | 202752 | root copy of 2026-12-09 (archived); also on disc 2 | SYSTEM | - |  |
| SCREEN-COPY-K:BPUN | K | 33185 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SERVER-ADM:PROG | - | 81920 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SERVICE-PICDISP:PROG | - | 136192 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SIMPLE-MAIN:PROG | - | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SMALL-RAND-2448A:BPUN | A | 16842 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SNPCAL:PROG | - | 61439 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SORT-MERGE:PROG | - | 31952 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SPILL-48:PROG | - | 79360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SSY-MAIN-A05:PROG | A05 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SSY-PSHA-A05:PROG | A05 | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SSY-SECO-A05:PROG | A05 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SSY-SERVER-A05:PROG | A05 | 239616 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| STAR-TREK:PROG | - | 131584 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| STC-RUNNER-2410B:BPUN | B | 24794 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| STC-TEST-2411E:BPUN | E | 30356 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| STIN-CONFIG:PROG | - | 38400 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| STOP-OSEBERG:PROG | - | 82038 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SUPER-RAND-2222C:BPUN | C | 12210 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SYNC-MODEM-A:BPUN | A | 22618 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| SYSTEM-CONFIG:PROG | - | 40448 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - |  |
| T-32B-FLOA-1860B:BPUN | B | 3892 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TANB-MAG-1559H:BPUN | H | 8484 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TCCOM:PROG | - | 311296 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TCODR-1299A:BPUN | A | 4906 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TECOD-1451E:BPUN | E | 7198 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TELEFIX-A-RECE-C:PROG | C | 8192 | root copy of 2026-12-09 (archived); also on disc 4,5 | SYSTEM | - |  |
| TELEFIX-A-TRAN-C:PROG | C | 8192 | root copy of 2026-12-09 (archived); also on disc 4,5 | SYSTEM | - |  |
| TELEX-EN-LOC-B01:PROG | B01 | 206848 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TERMBUF-1751A:BPUN | A | 3221 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TERMINAL-ASYNC-C:BPUN | C | 29756 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TERRANOVA-48-NO:PROG | - | 23552 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TEST-REAL:DOM | - | 6305716 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TESTMONO-1534A:BPUN | A | 15492 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TET2200-A:BPUN | A | 26330 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| THREE-CH-1528D:BPUN | D | 1176 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TLINE-1541B:BPUN | B | 2400 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TLX-RP0-B00:PROG | B00 | 399360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TLX-RP1-B00:PROG | B00 | 397312 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TLX-SERVICE-B01:PROG | B01 | 192512 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TNCT-2039B:BPUN | B | 16552 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TPE-MON-100-B00:PROG | B00 | 56320 | root copy of 2026-12-09 (archived); also on disc 2,4 | SYSTEM | - |  |
| TRAP2:DOM | - | 12288 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TREAL-1399B:BPUN | B | 1884 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TREPU-1269C:BPUN | C | 2598 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TRGEN:PROG | - | 174592 | root copy of 2026-12-09 (archived); also on disc 5,5 (CUT SHORT: 174592 bytes, ND image archive HDD/1325.img has 196608) | SYSTEM | - | LEFT OUT: cut short |
| TRON-48-NO:PROG | - | 23040 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TRUE-TRMH-OE-A00:PROG | A00 | 8192 | root copy of 2026-12-09 (archived); also on disc 4 (CUT SHORT: 8192 bytes, ND image archive 110.2/HD00_imaged.img has 135168) | SYSTEM | - | LEFT OUT: cut short |
| TSTAD-1870B:BPUN | B | 5748 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TTEST-1206A:BPUN | A | 3038 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| TWO-CHECK-1190A:BPUN | A | 1576 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-FUNC-C03:PROG | C03 | 264192 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-FUNC-NO-B01:PROG | B01 | 169936 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-INST-C07:PROG | C07 | 157656 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-INSTALL-C:PROG | C | 303893 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-LOGIN-C03:PROG | C03 | 167936 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-LOGIN-NO-B00:PROG | B00 | 155648 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-MCONV-NO-B00:PROG | B00 | 172032 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-MEMAIN-C03:PROG | C03 | 401408 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-MEMAIN-NO-B01:PROG | B01 | 248776 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-MEUTIL-C03:PROG | C03 | 411648 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-MEUTIL-NO-B01:PROG | B01 | 141312 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-PMAN-EXT-C03:PROG | C03 | 407552 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-PMAN-MAIN-C03:PROG | C03 | 399360 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-PMAN-NO-B00:PROG | B00 | 208896 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-PSERVER-C03:PROG | C03 | 196608 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-RENAME-A01:PROG | A01 | 38912 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-RUN-C03:PROG | C03 | 264192 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UE-RUN-NO-B02:PROG | B02 | 228464 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UEER-RENAME-D00:PROG | D00 | 40960 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - |  |
| UTBILDNING:PROG | - | 97356 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| UUU:BPUN | - | 1825 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| VALLEY:PROG | - | 98816 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VERSATEST-2297A:BPUN | A | 15650 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VERSATEST-C:BPUN | C | 15832 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| VISI-SERVER-A05:PROG | A05 | 358400 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| WERRA-TEXT-PROC:PROG | - | 60928 | root copy of 2026-12-09 (archived); also on disc 5 | SYSTEM | - |  |
| X-TEST:PROG | - | 56832 | root copy of 2026-12-09 (archived); also on disc 4 | SYSTEM | - |  |
| XCOM-L02:PROG | L02 | 182272 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| YATZY:PROG | - | 55296 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| Z:PROG | - | 12288 | root copy of 2026-12-09 (archived) | SYSTEM | - |  |
| NDP-COMPILER-E:PROG | E | 67584 | root copy of 2026-12-09 (archived); also on disc 4 | USER-ENVIRONMENT | - |  |
| UE-MENU-C00:PROG | C00 | 738 | root copy of 2026-12-09 (archived); also on disc 4 | USER-ENVIRONMENT | - |  |
| UE-ST-LAMU-C01:PROG | C01 | 137216 | root copy of 2026-12-09 (archived); also on disc 4 | USER-ENVIRONMENT | - |  |
| ERFAR-S:PROG | S | 97408 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| KBS-PAD-GATE-A00:PROG | A00 | 106052 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| OEB-FIRE1-A00:PROG | A00 | 397312 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| OEB-FIRE2-EN-A00:PROG | A00 | 401408 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| OWS-MAIN-B00:PROG | B00 | 399360 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| OWS-UTIL-B00:PROG | B00 | 397312 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| PC-FT-B00:PROG | B00 | 264192 | root copy of 2026-12-09 (archived); also on disc 6,4 | UTILITY | - |  |
| REMOTE2-B02:PROG | B02 | 264192 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| SNA-3270-SW-C032:PROG | - | 249856 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| TO-B06:PROG | B06 | 104008 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| XBU0001R:PROG | - | 34816 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| XCL001FD:PROG | - | 276480 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| XDA0002:BPUN | - | 82053 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| XIN0001U-A00:PROG | A00 | 305152 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| ZSB0001:PROG | - | 43008 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| ZST0001B:PROG | - | 40960 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |
| ZX-ALL:PROG | - | 264192 | root copy of 2026-12-09 (archived); also on disc 6 | UTILITY | - |  |

## Left out

| File | Why |
|---|---|
| SYSTEM/EEE.PROG | empty file (0 bytes) |
| SYSTEM/ER-S3WD-LOG-D.PROG | empty file (0 bytes) |
| SYSTEM/ER-S3WD-MANA-D.PROG | empty file (0 bytes) |
| SYSTEM/IN-NFS-XX-A00.PROG | empty file (0 bytes) |
| SYSTEM/WP-MAIN-SWE-K.PROG | empty file (0 bytes) |
| SYSTEM/PERFORM-G00.PROG | CUT SHORT: 61440 bytes, ND image archive 110.2/HD00_imaged.img has 270336 |
| SYSTEM/LIST-ALL-FILES.PROG | CUT SHORT: 14932 bytes, ND image archive HDD/1325.img has 16384 |
| SYSTEM/TRGEN.PROG | CUT SHORT: 174592 bytes, ND image archive HDD/1325.img has 196608 |
| SYSTEM/TRUE-TRMH-OE-A00.PROG | CUT SHORT: 8192 bytes, ND image archive 110.2/HD00_imaged.img has 135168 |

## Moved to ARCHIVE (222 other versions and same-byte copies)

| File | Why |
|---|---|
| COSMOS-BASIC/COS-BAS-IN-E04.PROG | other version of IN-COS-BAS-F03.PROG |
| SYSTEM/ACCRT-203074C.BPUN | other version of ACCRT-F00.BPUN |
| SYSTEM/BA-SEG1-D03.PROG | other version of BA-SEG1-D04.PROG |
| SYSTEM/BACKUP-H02.PROG | other version of BACKUP-H06.PROG |
| SYSTEM/BACKUP-SERV-H01.PROG | other version of BACKUP-SERV-I05.PROG |
| SYSTEM/BACKUP-SERV-H04.PROG | other version of BACKUP-SERV-I05.PROG |
| SYSTEM/BACKUP-SERV-I02.PROG | other version of BACKUP-SERV-I05.PROG |
| SYSTEM/BACKUP-SYS-I02.PROG | other version of BACKUP-SYS-I05.PROG |
| SYSTEM/BACKUP-SYSTEM-C.BPUN | other version of BACKUP-SYSTEM-B.BPUN |
| SYSTEM/BRF-EDITOR-1858E.BPUN | other version of BRF-EDITOR-1858F.BPUN |
| SYSTEM/BRF-EDITOR-1858F.PROG | other version of BRF-EDITOR.PROG |
| SYSTEM/BRF-LINKER-B00.PROG | other version of BRF-LINKER-C01.PROG |
| SYSTEM/BRF-LINKER.PROG | other version of BRF-LINKER-C01.PROG |
| SYSTEM/CONFI-INV-1672M.BPUN | other version of CONFI-INV-1672N.BPUN |
| SYSTEM/CONNECT-TO-F03.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/CONNECT-TO.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/COP-VERIFY-2035D.BPUN | other version of COP-VERIFY-H00.BPUN |
| SYSTEM/COP-VERIFY-2035E.BPUN | other version of COP-VERIFY-H00.BPUN |
| SYSTEM/COP-VERIFY-J01.BPUN | other version of COP-VERIFY-H00.BPUN |
| SYSTEM/COS-BAS-IN-E04.PROG | other version of IN-COS-BAS-F03.PROG |
| SYSTEM/COS-CONN-TO-D00.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/COS-CONN-TO-E02.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/COS-CONN-TO-F03.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/COS-CONNECT-TO.PROG | other version of COS-CONN-TO-E02.PROG |
| SYSTEM/COS-COSP-VSX-D00.BPUN | other version of COS-COSP-VSX-E02.BPUN |
| SYSTEM/COS-COSP-VSX-E02.BPUN | other version of COS-COSP-VSX-E02.BPUN |
| SYSTEM/COS-COSPO-C01.BPUN | other version of COS-COSP-VSX-E02.BPUN |
| SYSTEM/COS-FA-SERV-D00.PROG | other version of COS-FA-SERV-E04.PROG |
| SYSTEM/COS-FA-SERV-E04.PROG | other version of COS-FA-SERV-E04.PROG |
| SYSTEM/COS-FA-SERV-F03.PROG | other version of COS-FA-SERV-E04.PROG |
| SYSTEM/COS-FAU-VSE1-D00.BPUN | other version of COS-FAU-VSE1-E03.BPUN |
| SYSTEM/COS-FAU-VSE1-E03.BPUN | other version of COS-FAU-VSE1-E03.BPUN |
| SYSTEM/COS-FAU-VSE2-D00.BPUN | other version of COS-FAU-VSE2-E03.BPUN |
| SYSTEM/COS-FAU-VSE2-E03.BPUN | other version of COS-FAU-VSE2-E03.BPUN |
| SYSTEM/COS-FAU-VSX-D00.BPUN | other version of COS-FAU-VSX-E03.BPUN |
| SYSTEM/COS-FAU-VSX-E03.BPUN | other version of COS-FAU-VSX-E03.BPUN |
| SYSTEM/COS-FILE-TRA-D00.PROG | other version of COS-FILE-TRA-E02.PROG |
| SYSTEM/COS-FILE-TRA-E02.PROG | other version of COS-FILE-TRA-E02.PROG |
| SYSTEM/COS-FILE-TRA-F03.PROG | other version of COS-FILE-TRA-E02.PROG |
| SYSTEM/COS-FILE-TRANS.PROG | other version of COS-FILE-TRA-E02.PROG |
| SYSTEM/COS-FS-ADMIN-D00.PROG | other version of COS-FS-ADMIN-E02.PROG |
| SYSTEM/COS-FS-ADMIN-E02.PROG | other version of COS-FS-ADMIN-E02.PROG |
| SYSTEM/COS-FS-ADMIN-F03.PROG | other version of COS-FS-ADMIN-E02.PROG |
| SYSTEM/COS-FSART-D00.BPUN | other version of COS-FSART-E02.BPUN |
| SYSTEM/COS-FSART-E02.BPUN | other version of COS-FSART-E02.BPUN |
| SYSTEM/COS-FSART-F03.BPUN | other version of COS-FSART-E02.BPUN |
| SYSTEM/COS-SPOO-SER-D00.PROG | other version of COS-SPOO-SER-E02.PROG |
| SYSTEM/COS-SPOO-SER-E02.PROG | other version of COS-SPOO-SER-E02.PROG |
| SYSTEM/COS-SPOO-SER-F03.PROG | other version of COS-SPOO-SER-E02.PROG |
| SYSTEM/COS-SPOOL-SERVIC.PROG | other version of COS-SPOO-SER-E02.PROG |
| SYSTEM/COS-XFTRA-D00.PROG | other version of COS-XFTRA-E02.PROG |
| SYSTEM/COS-XFTRA-E02.PROG | other version of COS-XFTRA-E02.PROG |
| SYSTEM/COS-XFTRA-F03.PROG | other version of COS-XFTRA-E02.PROG |
| SYSTEM/D2.BPUN | same bytes as DMAC-1915G.BPUN |
| SYSTEM/DEBUGGER.BPUN | other version of DEBUGGER-F01.BPUN |
| SYSTEM/DISC-TEMA-D.BPUN | other version of DISC-TEMA-E.BPUN |
| SYSTEM/DITAP-1880D.PROG | other version of DITAP.PROG |
| SYSTEM/DMAC-1915.BPUN | other version of DMAC-1915G.BPUN |
| SYSTEM/DMAC-1915D.BPUN | other version of DMAC-1915G.BPUN |
| SYSTEM/DMAC-1915E.BPUN | other version of DMAC-1915G.BPUN |
| SYSTEM/DMAC-1915F.BPUN | other version of DMAC-1915G.BPUN |
| SYSTEM/DS-BACKUP-NO-D03.PROG | other version of DS-BACKUP-NO-D04.PROG |
| SYSTEM/DS-BDSEG-D03.BPUN | other version of DS-BDSEG-D04.BPUN |
| SYSTEM/DS-BSSEG-D03.BPUN | other version of DS-BSSEG-D04.BPUN |
| SYSTEM/DS-DDSEG-D03.BPUN | other version of DS-DDSEG-D04.BPUN |
| SYSTEM/DS-DSSEG-D03.BPUN | other version of DS-DSSEG-D04.BPUN |
| SYSTEM/DS-SEG1-D03.PROG | other version of DS-SEG1-D04.PROG |
| SYSTEM/DS-SEG2-D03.PROG | other version of DS-SEG2-D04.PROG |
| SYSTEM/DS-SERVICE-C02.PROG | other version of DS-SERVICE-D04.PROG |
| SYSTEM/DS-SERVICE-D03.PROG | other version of DS-SERVICE-D04.PROG |
| SYSTEM/DS-SUPPORT-D03.PROG | other version of DS-SUPPORT-D04.PROG |
| SYSTEM/DUMPFL.BPUN | other version of DUMPFL-2327A.BPUN |
| SYSTEM/DUNGEON.PROG | other version of DUNGEON.PROG |
| SYSTEM/ER-S3WD-LOG-C03.PROG | other version of ER-S3WD-LOG-D01.PROG |
| SYSTEM/ER-S3WD-LOG-D.PROG | other version of ER-S3WD-LOG-D01.PROG |
| SYSTEM/ER-S3WD-MANA-D.PROG | other version of ER-S3WD-MANA-D01.PROG |
| SYSTEM/F32-FMAC-1920B.BPUN | other version of F32-FMAC-1920C.BPUN |
| SYSTEM/F48MAC-1408D.PROG | other version of F48-FMAC-1408D.PROG |
| SYSTEM/FILE-MAN-ENG-A.PROG | other version of FILE-MAN-EN-C00.PROG |
| SYSTEM/FILE-MAN-NO-B00.PROG | other version of FILE-MAN-NO-C00.PROG |
| SYSTEM/FILE-MAN-NO.PROG | other version of FILE-MAN-NO-C00.PROG |
| SYSTEM/FILE-MAN-PRI-A.PROG | other version of FILE-MAN-PRI-B00.PROG |
| SYSTEM/FILE-MANAGER.PROG | other version of FILE-MAN-EN-C00.PROG |
| SYSTEM/FILE-TEST.PROG | other version of FILE-TEST-H.PROG |
| SYSTEM/FILESYS-INV-J.BPUN | other version of FILSYS-INV-2135H.BPUN |
| SYSTEM/FILESYS-INV-K.BPUN | other version of FILSYS-INV-2135H.BPUN |
| SYSTEM/FILSYS-INV-O01.BPUN | other version of FILSYS-INV-2135H.BPUN |
| SYSTEM/FILSYS-INV-Q03.BPUN | other version of FILSYS-INV-2135H.BPUN |
| SYSTEM/FLOPP-TO-WINCH-A.BPUN | other version of FLOPP-TO-WIN-E00.BPUN |
| SYSTEM/FLOPP-TO-WINCH-B.BPUN | other version of FLOPP-TO-WIN-E00.BPUN |
| SYSTEM/FLOPP-TO-WINCH-D.BPUN | other version of FLOPP-TO-WIN-E00.BPUN |
| SYSTEM/FLOPPY-MON-2010F.BPUN | other version of FLOPPY-MON-H01.BPUN |
| SYSTEM/FLOPPY-MON-2010G.BPUN | other version of FLOPPY-MON-H01.BPUN |
| SYSTEM/FLOPPY-MON-G01.BPUN | other version of FLOPPY-MON-H01.BPUN |
| SYSTEM/FLOPPY-MON-H00.BPUN | other version of FLOPPY-MON-H01.BPUN |
| SYSTEM/FM-SIN-EN-C00.PROG | other version of FM-SIN-EN-C01.PROG |
| SYSTEM/FMAC-1408C.BPUN | other version of FMAC-1408D.BPUN |
| SYSTEM/FMAC.PROG | same bytes as F32-FMAC-1920C.PROG |
| SYSTEM/FORTRAN-100-E00.PROG | other version of FORTRAN-100-F02.PROG |
| SYSTEM/FTN-2090H.BPUN | other version of FTN.BPUN |
| SYSTEM/FTN-2090I.BPUN | other version of FTN.BPUN |
| SYSTEM/FTN.PROG | other version of FTN-2090I.PROG |
| SYSTEM/FTP-SERVER-B05.PROG | other version of FTP-SERVER-C07.PROG |
| SYSTEM/FTPRT-B05.PROG | other version of FTPRT-D02.PROG |
| SYSTEM/HDLC-MEGALINK-A.BPUN | other version of HDLC-MEGALINK-B.BPUN |
| SYSTEM/INST-BASY-H00.PROG | other version of INST-BASY-I05.PROG |
| SYSTEM/INST-BASY-I04.PROG | other version of INST-BASY-I05.PROG |
| SYSTEM/INST-WP-100-M02.PROG | other version of INST-WP-100-M04.PROG |
| SYSTEM/INST-WP-100-M03.PROG | other version of INST-WP-100-M04.PROG |
| SYSTEM/ISAM-SERVICE-K.PROG | other version of ISAM-SERVICE-K02.PROG |
| SYSTEM/ISAM-SERVICE-K01.PROG | other version of ISAM-SERVICE-K02.PROG |
| SYSTEM/JEC.PROG | other version of JEC-B00.PROG |
| SYSTEM/LOOK-FILE-2244D.BPUN | other version of LOOK-FILE-2244E.BPUN |
| SYSTEM/LOOK-FILE.PROG | same bytes as LOOK-FILE-2244E.PROG |
| SYSTEM/LP-TEST-1878A.BPUN | other version of LP-TEST-1878D.BPUN |
| SYSTEM/LP-TEST-1878C.BPUN | other version of LP-TEST-1878D.BPUN |
| SYSTEM/MAC.PROG | same bytes as MAC-1628C.PROG |
| SYSTEM/MACM-1718K.BPUN | other version of MACM-1718L.BPUN |
| SYSTEM/MCOPY-TANB-1649I.BPUN | other version of MCOPY-TANB-P03.BPUN |
| SYSTEM/MCOPY-TANB-1649K.BPUN | other version of MCOPY-TANB-P03.BPUN |
| SYSTEM/MCOPY-TANB-1649L.BPUN | other version of MCOPY-TANB-P03.BPUN |
| SYSTEM/MCOPY-TANB-O01.BPUN | other version of MCOPY-TANB-P03.BPUN |
| SYSTEM/MEMORY-B.BPUN | other version of MEMORY-C.BPUN |
| SYSTEM/MINI-LOAD.BPUN | other version of MINI-LOAD-H00.BPUN |
| SYSTEM/ND-500-MON-J04.PROG | other version of ND-500-MON-J.PROG |
| SYSTEM/ND-500-MONITOR.PROG | other version of ND-500-MON-J.PROG |
| SYSTEM/NDP-COMPILER-D.PROG | other version of NDP-COMPILER-E.PROG |
| SYSTEM/NOTIS-DS-NO-D03.PROG | other version of NOTIS-DS-NO-D04.PROG |
| SYSTEM/NOTIS-TF-NO-M05.PROG | other version of NOTIS-TF-NO-M08.PROG |
| SYSTEM/NOTIS-TF-NO-M07.PROG | other version of NOTIS-TF-NO-M08.PROG |
| SYSTEM/NOTS-SERVICE-C00.PROG | other version of NOTS-SERVICE-C01.PROG |
| SYSTEM/NPL.PROG | same bytes as NPL-1896D.PROG |
| SYSTEM/NRL-1935J.BPUN | other version of NRL-1935I.BPUN |
| SYSTEM/NRL-1935J.PROG | other version of NRL-1935L.PROG |
| SYSTEM/NRL.PROG | other version of NRL-1935L.PROG |
| SYSTEM/OWS-MAIN-A01.PROG | other version of OWS-MAIN-B00.PROG |
| SYSTEM/OWS-UTIL-A01.PROG | other version of OWS-UTIL-B00.PROG |
| SYSTEM/PED.PROG | other version of PED-ENG-J.PROG |
| SYSTEM/PERFORM-2412D.BPUN | other version of PERFORM-2412F.BPUN |
| SYSTEM/PERFORM-E.BPUN | other version of PERFORM-2412F.BPUN |
| SYSTEM/PLANC-100-F00.PROG | other version of PLANC-100-C.PROG |
| SYSTEM/PO-PWRFAIL-A00.PROG | other version of PO-PWRFAIL-D02.PROG |
| SYSTEM/PO-PWRFAIL-B05.PROG | other version of PO-PWRFAIL-D02.PROG |
| SYSTEM/PO-STOP-B05.PROG | other version of PO-STOP-D02.PROG |
| SYSTEM/QED.PROG | same bytes as QED-1644L.PROG |
| SYSTEM/S3-CONFIG-C00.PROG | other version of S3-CONFIG-E01.PROG |
| SYSTEM/S3-CONFIG-D00.PROG | other version of S3-CONFIG-E01.PROG |
| SYSTEM/S3-CONFIG.PROG | other version of S3-CONFIG-E01.PROG |
| SYSTEM/S3-CONFIGURATION.PROG | other version of S3-CONFIG-E01.PROG |
| SYSTEM/SSY-MAIN-A04.PROG | other version of SSY-MAIN-A05.PROG |
| SYSTEM/SSY-PSHA-A04.PROG | other version of SSY-PSHA-A05.PROG |
| SYSTEM/SSY-SECO-A04.PROG | other version of SSY-SECO-A05.PROG |
| SYSTEM/SSY-SERVER-A04.PROG | other version of SSY-SERVER-A05.PROG |
| SYSTEM/TANB-MAG-1559G.BPUN | other version of TANB-MAG-1559H.BPUN |
| SYSTEM/TCP-SER-B0-B05.BPUN | other version of TCP-SER-B0-D02.BPUN |
| SYSTEM/TCP-SER-B1-B05.BPUN | other version of TCP-SER-B1-D02.BPUN |
| SYSTEM/TCP-SER-B2-B05.BPUN | other version of TCP-SER-B2-D02.BPUN |
| SYSTEM/TCP-SER-B3-B05.BPUN | other version of TCP-SER-B3-D02.BPUN |
| SYSTEM/TELNET-CLIEN-B05.PROG | other version of TELNET-CLIEN-D01.PROG |
| SYSTEM/TERMINAL-ASYNC-B.BPUN | other version of TERMINAL-ASYNC-C.BPUN |
| SYSTEM/TPE-MON-100-A01.BPUN | other version of TPE-MON-100-B01.BPUN |
| SYSTEM/TPE-MON-100-A02.BPUN | other version of TPE-MON-100-B01.BPUN |
| SYSTEM/TPE-MON-100-B00.BPUN | other version of TPE-MON-100-B01.BPUN |
| SYSTEM/UE-FUNC-C02.PROG | other version of UE-FUNC-C03.PROG |
| SYSTEM/UE-LOGIN-C02.PROG | other version of UE-LOGIN-C03.PROG |
| SYSTEM/UE-MEMAIN-C02.PROG | other version of UE-MEMAIN-C03.PROG |
| SYSTEM/UE-MENU-B00.PROG | other version of UE-MENU-C00.PROG |
| SYSTEM/UE-MEUTIL-C02.PROG | other version of UE-MEUTIL-C03.PROG |
| SYSTEM/UE-PMAN-EXT-C02.PROG | other version of UE-PMAN-EXT-C03.PROG |
| SYSTEM/UE-PMAN-MAIN-C02.PROG | other version of UE-PMAN-MAIN-C03.PROG |
| SYSTEM/UE-PSERVER-B00.PROG | other version of UE-PSERVER-C03.PROG |
| SYSTEM/UE-PSERVER-C02.PROG | other version of UE-PSERVER-C03.PROG |
| SYSTEM/UE-RENAME-A00.PROG | other version of UE-RENAME-A01.PROG |
| SYSTEM/UE-RUN-C02.PROG | other version of UE-RUN-C03.PROG |
| SYSTEM/VISI-SERVER-A04.PROG | other version of VISI-SERVER-A05.PROG |
| SYSTEM/VTM-COMPOUND-E08.PROG | other version of VTM-COMPOUND-G03.PROG |
| SYSTEM/VTM-COMPOUND-G02.PROG | other version of VTM-COMPOUND-G03.PROG |
| SYSTEM/VTM-COMPOUND.PROG | other version of VTM-COMPOUND-G03.PROG |
| SYSTEM/WINCH-TO-FLOPP-A.BPUN | other version of WINCH-TO-FLO-E00.BPUN |
| SYSTEM/WINCH-TO-FLOPP-B.BPUN | other version of WINCH-TO-FLO-E00.BPUN |
| SYSTEM/WINCH-TO-FLOPP-D.BPUN | other version of WINCH-TO-FLO-E00.BPUN |
| SYSTEM/WP-CMD-M05.PROG | other version of WP-CMD-N09.PROG |
| SYSTEM/WP-CMD-M06.PROG | other version of WP-CMD-N09.PROG |
| SYSTEM/WP-CMD-M07.PROG | other version of WP-CMD-N09.PROG |
| SYSTEM/WP-CMD-M08.PROG | other version of WP-CMD-N09.PROG |
| SYSTEM/WP-CMD-N05.PROG | other version of WP-CMD-N09.PROG |
| SYSTEM/WP-EDITOR-L00.BPUN | other version of WP-EDITOR-K.BPUN |
| SYSTEM/WP-EDITOR-M05.PROG | other version of WP-EDITOR-N09.PROG |
| SYSTEM/WP-EDITOR-M06.PROG | other version of WP-EDITOR-N09.PROG |
| SYSTEM/WP-EDITOR-M07.PROG | other version of WP-EDITOR-N09.PROG |
| SYSTEM/WP-EDITOR-M08.PROG | other version of WP-EDITOR-N09.PROG |
| SYSTEM/WP-HYPH-M07.PROG | other version of WP-HYPH-M08.PROG |
| SYSTEM/WP-MAIN-NO-M05.PROG | other version of WP-MAIN-NO-M08.PROG |
| SYSTEM/WP-MAIN-NO-M07.PROG | other version of WP-MAIN-NO-M08.PROG |
| SYSTEM/WP-PRINT-L00.BPUN | other version of WP-PRINT-K.BPUN |
| SYSTEM/WP-PRM-M05.PROG | other version of WP-PRM-M08.PROG |
| SYSTEM/WP-PRM-M06.PROG | other version of WP-PRM-M08.PROG |
| SYSTEM/WP-PRM-M07.PROG | other version of WP-PRM-M08.PROG |
| SYSTEM/WP-UTIL-M05.PROG | other version of WP-UTIL-M08.PROG |
| SYSTEM/WP-UTIL-M06.PROG | other version of WP-UTIL-M08.PROG |
| SYSTEM/WP-UTIL-M07.PROG | other version of WP-UTIL-M08.PROG |
| SYSTEM/XCOM-L01.PROG | other version of XCOM-L02.PROG |
| SYSTEM/XCOM.PROG | other version of XCOM-L02.PROG |
| SYSTEM/XMSG-COMMAND-J00.PROG | other version of XMSG-COMMAND.PROG |
| SYSTEM/XMSG-COMMAND-L03.PROG | other version of XMSG-COMMAND.PROG |
| SYSTEM/XMSG-HDLC-TEST-J.PROG | other version of XMSG-HDLC-TEST-L.PROG |
| SYSTEM/XMSG-HDLC-TEST-K.PROG | other version of XMSG-HDLC-TEST-L.PROG |
| SYSTEM/XMSG-IN-K01.PROG | other version of XMSG-IN-L03.PROG |
| SYSTEM/XMSG-KE-S-CX-J00.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KE-S-NX-J00.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KERN-CX-J00.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KERN-CX-L03.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KERN-NX-J00.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KERN-NX-L03.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-KERNEL-K.BPUN | other version of XMSG-KERNEL-L03.BPUN |
| SYSTEM/XMSG-XR-S-CX-J00.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XR-S-NX-J00.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XROU-CX-J00.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XROU-CX-L03.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XROU-NX-J00.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XROU-NX-L03.BPUN | other version of XMSG-XROUT-L03.BPUN |
| SYSTEM/XMSG-XROUT-K.BPUN | other version of XMSG-XROUT-L03.BPUN |

## Not programs (kept or moved per phase)

USERS.JSON, SEGMENTS.JSON, SEGMENTS/, SINTRANX/ (sintranx settings and services), SCRATCH/ and MON-LOG/ stay where they are: sintranx reads them. In SYSTEM the side files listed with their program (MODE, HELP, INIT, VTM tables, error texts) move with it; the old .DUMP files go to ARCHIVE.
