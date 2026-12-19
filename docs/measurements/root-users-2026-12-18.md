# Which user each file of the test root's SYSTEM belongs to (2026-12-18)

Why: Ronny (2026-12-18): "Do #1 (record 4 blocks for SYSTEM), and please create multiple users and don't keep ALL files in SYSTEM. Move them to logically other users. Follow the install documents, and our own test files can have their own users." Background: `user-file-limit-2026-12-18.md` (a real user holds 256 files per object block; the root's SYSTEM held 350).

Made by an AI session from three kinds of evidence, read only:

1. **Documents**: every `(USER)NAME` naming one of SYSTEM's 350 files in NDInsight (all .md, mode, symbol, log and json files) and in the root's own mode, batch, symbol, job and log files.
2. **Real discs** (`ndtool -t`, read only): lane 2 (nd100x `ND5000.IMG`), the D100 (`BIGDISK0-K-100.IMG`), and from the ND image archive `HDD/BIGDISK0-L.IMG`, `110.2/HD00_imaged.img`, `HDD/1325.img`, `c3/1325.img`, `cv/BIGDISK0-L.IMG`. First by the same name and type, then by the name without its version part (another version of the same program).
3. **Rules of the layout page** (`test-system-layout-2026-12-13.md`, "How the real discs are laid out" and "How one version is chosen"): :BPUN programs sit in BPUN-FILES (discs 2, 3 and 6); games go to GAMES.

Order of the rules, first match wins: a document names it under SYSTEM; a real disc holds the same name (SYSTEM, or one other user); a document names it only under a user this root has no product for (stays, NOT VALIDATED); a real disc holds another version under one user; the Norwegian User Environment programs go with their product; games by name; :BPUN to BPUN-FILES; else it stays in SYSTEM.

**Our own test files**: none of SYSTEM's files could be told apart as ours. The layout page gives "root copy of 2026-12-09 (archived)" as the source of nearly every one, and that copy did not record where each file came from. The nd-lang probes are put on lane 2 packs, not into this root. So no "own test files" user was made. NOT VALIDATED that none of the 212 that stay is ours.

**Result**: SYSTEM 212, BPUN-FILES 74, OTS-CRS-SOURC-1 16, USER-ENVIRONMENT 15, GAMES 10, CVS 7, ND-OPERATIONS 5, RONNY 3, RT 3, N500-USER-TEST 2, ND5000-SEMICS 1, NT-NETADM 1, NT-START 1. SYSTEM keeps 212 files (under the 256 of one object block; it has 4 recorded). 138 move; nothing in the root names any of them by a (SYSTEM) path (all text, JSON and SINTRANX files searched).

New users (not in the root before): CVS, N500-USER-TEST, ND5000-SEMICS, NT-NETADM, NT-START, OTS-CRS-SOURC-1 - each the name a real disc keeps those files under.

## The table

| File | User | Source | Checked |
|---|---|---|---|
| 210636C00-IN-EN:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| 210733C00-IN:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| ACC-CONV-203904A:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| ACC-S-32-203900A:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| ACC-S-48-203899B:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| ACCOUN-SERV-PROG:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:ACCOUN-SERV-PROG,HDD-1325:ACCOUN-SERV-PROG] | VALIDATED |
| AD-PROD-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| ADA-INST-DD-A00:PROG | SYSTEM | named only under users this root has no product for (ADA-COMMON) | NOT VALIDATED |
| AIM:PROG | SYSTEM | named only under users this root has no product for (IB) | NOT VALIDATED |
| AIP-CONFIG:SYMB | SYSTEM | document names (SYSTEM)AIP-CONFIG | VALIDATED |
| AIP-HOSTS:SYMB | SYSTEM | document names (SYSTEM)AIP-HOSTS | VALIDATED |
| AIP-NETWORKS:SYMB | SYSTEM | document names (SYSTEM)AIP-NETWORKS | VALIDATED |
| AIP-PROTOCOL:SYMB | SYSTEM | document names (SYSTEM)AIP-PROTOCOL | VALIDATED |
| AIP-RESOLVER:SYMB | SYSTEM | document names (SYSTEM)AIP-RESOLVER | VALIDATED |
| AIP-SERVICES:SYMB | SYSTEM | document names (SYSTEM)AIP-SERVICES | VALIDATED |
| ASSEMBLER-500:PROG | SYSTEM | named only under users this root has no product for (BPUN-FILES) | NOT VALIDATED |
| AUTOMAKE-500-C00:DOM | SYSTEM | document names (SYSTEM)AUTOMAKE-500-C00 | VALIDATED |
| BACKUP-SYSTEM-B:BPUN | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[D100-K:BACKUP-SYSTEM-B,HDD-L:BACKUP-SYSTEM-B] | VALIDATED |
| BASIC:PROG | SYSTEM | document names (SYSTEM)BASIC | VALIDATED |
| BEREGNING:PROG | SYSTEM | real discs disagree (BRF,PILOT): BRF[110.2:BEREGNING];PILOT[110.2:BEREGNING] | NOT VALIDATED |
| BRF-EDITOR:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:BRF-EDITOR-1858F,HDD-1325:BRF-EDITOR-1858F] | VALIDATED |
| BRF-LINKER-C01:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:BRF-LINKER-C01,D100-K:BRF-LINKER-C01] | VALIDATED |
| CAT-CAT5-B06:DOM | SYSTEM | document names (SYSTEM)CAT-CAT5-B06 | VALIDATED |
| CAT-LIB:NRF | SYSTEM | document names (SYSTEM)CAT-LIB | VALIDATED |
| CC-100-A:PROG | SYSTEM | document names (SYSTEM)CC-100-A | VALIDATED |
| CC-1BANK-A:BRF | SYSTEM | document names (SYSTEM)CC-1BANK-A | VALIDATED |
| CC-1HEADER-A:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-L:CC-1HEADER-A] | VALIDATED |
| CC-1TRAILER-A:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-L:CC-1TRAILER-A] | VALIDATED |
| CC-2BANK-A:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-L:CC-2BANK-A] | VALIDATED |
| CC-2HEADER-A:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-L:CC-2HEADER-A] | VALIDATED |
| CC-2TRAILER-A:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-L:CC-2TRAILER-A] | VALIDATED |
| CC-BRF-100:PROG | SYSTEM | document names (SYSTEM)CC-BRF-100 | VALIDATED |
| CC-COM-100:PROG | SYSTEM | document names (SYSTEM)CC-COM-100 | VALIDATED |
| CLEAR-DEVICE:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| COB-GEN-C00:PROG | SYSTEM | document names (SYSTEM)COB-GEN-C00 | VALIDATED |
| CODE-COVERAGE:DOM | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[lane2:CODE-COVERAGE] | VALIDATED |
| CONO:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| COS-TADADM:BPUN | SYSTEM | document names (SYSTEM)COS-TADADM | VALIDATED |
| CPU-TYPE:PROG | SYSTEM | document names (SYSTEM)CPU-TYPE | VALIDATED |
| CVS:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-1325:CVS,c3-1325:CVS] | VALIDATED |
| DATABASE-GENERAT:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| DCON:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| DDBTABLES-E:VTM | SYSTEM | document names (SYSTEM)DDBTABLES-E | VALIDATED |
| DDBTABLES-G06:VTM | SYSTEM | document names (SYSTEM)DDBTABLES-G06 | VALIDATED |
| DEBUGGER:PROG | SYSTEM | document names (SYSTEM)DEBUGGER | VALIDATED |
| DESCRIBE-PG-K03:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| DITAP:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:DITAP-1880D,D100-K:DITAP] | VALIDATED |
| DMAC-1915E:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| DRAW-PDRIVER-B04:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| E-FORT-1BANK:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-1325:E-FORT-1BANK,c3-1325:E-FORT-1BANK] | VALIDATED |
| E-FORT-2BANK:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-1325:E-FORT-2BANK,c3-1325:E-FORT-2BANK] | VALIDATED |
| E-FORTRAN-100:PROG | SYSTEM | document names (SYSTEM)E-FORTRAN-100 | VALIDATED |
| ECHOMA:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| ECHOPL:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| ECHOUD:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| ER-S3WD-LOG-D01:PROG | SYSTEM | real disc keeps another version in SYSTEM: SYSTEM[HDD-1325:ER-S3WD-LOG-C03,c3-1325:ER-S3WD-LOG-C03] | VALIDATED (other version) |
| ER-S3WD-MANA-D01:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| F32-FMAC-1920C:PROG | SYSTEM | named only under users this root has no product for (BPUN-FILES) | NOT VALIDATED |
| F48-FMAC-1408D:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| FIL-EXTR-2232B:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:FIL-EXTR-2232B] | VALIDATED |
| FILE-COMPARE:DOM | SYSTEM | document names (SYSTEM)FILE-COMPARE | VALIDATED |
| FILE-HANDLER-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| FILE-MAN-EN-C00:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-L:FILE-MAN-EN-C00] | VALIDATED |
| FILE-PATCHER:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| FILE-TEST-32:PROG | SYSTEM | document names (SYSTEM)FILE-TEST-32 | VALIDATED |
| FILE-TEST-48:PROG | SYSTEM | document names (SYSTEM)FILE-TEST-48 | VALIDATED |
| FILE-TEST-H:PROG | SYSTEM | document names (SYSTEM)FILE-TEST-H | VALIDATED |
| FIND-FILE:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| FINGER:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| FLOTE:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| FM-SIN-EN-C01:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| FMAC-1408D:PROG | SYSTEM | document names (SYSTEM)FMAC-1408D | VALIDATED |
| FMAC-1920C:PROG | SYSTEM | document names (SYSTEM)FMAC-1920C | VALIDATED |
| FONTLOAD:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| FORT32-1BANK-G02:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-1325:FORT32-1BANK-G02,c3-1325:FORT32-1BANK-G02] | VALIDATED |
| FORT32-2BANK-G02:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[HDD-1325:FORT32-2BANK-G02,c3-1325:FORT32-2BANK-G02] | VALIDATED |
| FORTRAN-100-F02:PROG | SYSTEM | document names (SYSTEM)FORTRAN-100-F02 | VALIDATED |
| FTN-2090I:PROG | SYSTEM | document names (SYSTEM)FTN-2090I | VALIDATED |
| FTNRTLIBR-2092F:BRF | SYSTEM | no document or disc names a user | NOT VALIDATED |
| GPM-2365B:PROG | SYSTEM | document names (SYSTEM)GPM-2365B | VALIDATED |
| GREP:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| IDB-XREF:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| IN-CONV-XX-A03:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| IN-HUFFMAN-D00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| IN-LINK-XX-B01:PROG | SYSTEM | named only under users this root has no product for (FLOPPY-USER) | NOT VALIDATED |
| IN-NLL-XX-H02:PROG | SYSTEM | document names (SYSTEM)IN-NLL-XX-H02 | VALIDATED |
| INDX:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| INIT-DATA:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| INST-BASY-I05:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| INST-BG-500-C02:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| INST-ENCRYPT-A01:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| INSTALL-ADA-A00:PROG | SYSTEM | named only under users this root has no product for (FLOPPY-USER) | NOT VALIDATED |
| INSTALL-DS-D:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| INSTALL-FH-C01:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| INSTALL-GAMES-NO:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| INSTALL-TLX-B01:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| INSTALL-UNIQ:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| JEC-B00:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:JEC-B00,HDD-1325:JEC-B00] | VALIDATED |
| K2:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| LED-FORTRAN-A01:DOM | SYSTEM | document names (SYSTEM)LED-FORTRAN-A01 | VALIDATED |
| LED-NEW:DOM | SYSTEM | no document or disc names a user | NOT VALIDATED |
| LINKAGE-LOAD-H02:DOM | SYSTEM | named only under users this root has no product for (DOMAIN-USER,FLOPPY-USER,UTILITY) | NOT VALIDATED |
| LINKER-AUTO-C:JOB | SYSTEM | document names (SYSTEM)LINKER-AUTO-C | VALIDATED |
| LINKER-AUTO-FORT:JOB | SYSTEM | document names (SYSTEM)LINKER-AUTO-FORT | VALIDATED |
| LINKER-AUTO-PLNC:JOB | SYSTEM | document names (SYSTEM)LINKER-AUTO-PLNC | VALIDATED |
| LINKER-AUTO:JOB | SYSTEM | document names (SYSTEM)LINKER-AUTO | VALIDATED |
| LINKER-B01:DOM | SYSTEM | document names (SYSTEM)LINKER-B01 | VALIDATED |
| LINKER-B01:HELP | SYSTEM | document names (SYSTEM)LINKER-B01 | VALIDATED |
| LINKER-B01:INIT | SYSTEM | document names (SYSTEM)LINKER-B01 | VALIDATED |
| LOAD-MODE:BATC | SYSTEM | document names (SYSTEM)LOAD-MODE | VALIDATED |
| LOOK-AT-IDB:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| LOOK-FILE-2244E:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:LOOK-FILE-2244E] | VALIDATED |
| MAC-1415C:PROG | SYSTEM | document names (SYSTEM)MAC-1415C | VALIDATED |
| MAC-1628C:PROG | SYSTEM | document names (SYSTEM)MAC-1628C | VALIDATED |
| MACM-1718L:BPUN | SYSTEM | document names (SYSTEM)MACM-1718L | VALIDATED |
| MAKEDRL-F02:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| MATCH-IDB:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| MELD-LINKER:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| MEMTOF:BPUN | SYSTEM | named only under users this root has no product for (ADVANCED,AVANSERT) | NOT VALIDATED |
| MERO:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| MON-CALL-LIB-A00:NRF | SYSTEM | document names (SYSTEM)MON-CALL-LIB-A00 | VALIDATED |
| MTXT:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| MULTI-FUNCTION:PROG | SYSTEM | document names (SYSTEM)MULTI-FUNCTION | VALIDATED |
| NC-A06:DOM | SYSTEM | document names (SYSTEM)NC-A06 | VALIDATED |
| NC-LIB:NRF | SYSTEM | document names (SYSTEM)NC-LIB | VALIDATED |
| NCALC-SW-D03:NDPF | SYSTEM | no document or disc names a user | NOT VALIDATED |
| ND-500-MON-J:PROG | SYSTEM | document names (SYSTEM)ND-500-MON-J | VALIDATED |
| NEW-SYSTEM:PROG | SYSTEM | document names (SYSTEM)NEW-SYSTEM | VALIDATED |
| NEW-USER-F05:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:NEW-USER-F05] | VALIDATED |
| NEW:PROG | SYSTEM | named only under users this root has no product for (SYDNEY,NO,SW,CONSOLIDATED) | NOT VALIDATED |
| NFS-FSTAD-A00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| NFS-PLACE-FS-A00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| NFS-PLACE-PC-A00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| NFS-PLACE-PM-A00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| NMN-INSTALL:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| NORA-07:NORA | SYSTEM | no document or disc names a user | NOT VALIDATED |
| NORA-08:NORA | SYSTEM | no document or disc names a user | NOT VALIDATED |
| NORA-09:NORA | SYSTEM | no document or disc names a user | NOT VALIDATED |
| NORA-FRANZ-LINK:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| NORA-LINKER:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| NPL-1896D:PROG | SYSTEM | document names (SYSTEM)NPL-1896D | VALIDATED |
| NRL-1935L:PROG | SYSTEM | real disc keeps another version in SYSTEM: SYSTEM[110.2:NRL-1935J] | VALIDATED (other version) |
| OR-ADUTILITY-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| OR-COMMAND-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| OR-DISPLAY-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| OR-DUMP-EN-C00:MODE | SYSTEM | no document or disc names a user | NOT VALIDATED |
| OR-EDITOR-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| OR-INVEDIT-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| OR-JULIE-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| OR-MAIN-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| OR-MAIN-EN-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| OR-UTILITY-C00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| P-BACKUP-25I:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| P-BACKUP-SERV-I:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| PC-LINK:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| PED-ENG-J:BPUN | SYSTEM | document names (SYSTEM)PED-ENG-J | VALIDATED |
| PED-ENG-J:HELP | SYSTEM | document names (SYSTEM)PED-ENG-J | VALIDATED |
| PED-ENG-J:PROG | SYSTEM | document names (SYSTEM)PED-ENG-J | VALIDATED |
| PG-BATCH-1-K66:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| PG-BATCH-2-K66:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| PG-BATCH-3-K66:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| PG-EDITOR-K66:PROG | SYSTEM | named only under users this root has no product for (RELEASE-NTX) | NOT VALIDATED |
| PG-JULIE-K66:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| PG-MAIN-NO-K66:PROG | SYSTEM | named only under users this root has no product for (RELEASE-NTX) | NOT VALIDATED |
| PG-PAGINATE-K66:PROG | SYSTEM | named only under users this root has no product for (RELEASE-NTX) | NOT VALIDATED |
| PG-UTILITY-K66:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| PICASSO-COMPILER:PROG | SYSTEM | named only under users this root has no product for (OTS-PICASSO) | NOT VALIDATED |
| PICASSO-LINKER:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| PLANC-100-A-I01:PROG | SYSTEM | document names (SYSTEM)PLANC-100-A-I01 | VALIDATED |
| PLANC-100-B-I01:PROG | SYSTEM | document names (SYSTEM)PLANC-100-B-I01 | VALIDATED |
| PLANC-100-C:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[D100-K:PLANC-100-F00,HDD-1325:PLANC-100-A-I01] | VALIDATED |
| PLANC-1BANK-I01:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[D100-K:PLANC-1BANK-F00,HDD-1325:PLANC-1BANK-I01];SIB2-SYS-F[110.2:PLANC-1BANK-E00] | VALIDATED |
| PLANC-2BANK-I01:BRF | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[D100-K:PLANC-2BANK-F00,HDD-1325:PLANC-2BANK-I01] | VALIDATED |
| PLANC-500-G00:DOM | SYSTEM | document names (SYSTEM)PLANC-500-G00 | VALIDATED |
| PLANC-GEN-A00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| PLANC-LIB:NRF | SYSTEM | document names (SYSTEM)PLANC-LIB | VALIDATED |
| QED-1644L:PROG | SYSTEM | document names (SYSTEM)QED-1644L | VALIDATED |
| REGISTER-PG-K01:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| RONNY:BPUN | SYSTEM | document names (SYSTEM)RONNY | VALIDATED |
| S3-CONFIG-E01:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:S3-CONFIG-D00,D100-K:S3-CONFIG-E01] | VALIDATED |
| S3CFG-COPY:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[D100-K:S3CFG-COPY] | VALIDATED |
| SERVER-ADM:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| SERVICE-PICDISP:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| SIMPLE-MAIN:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| SINTRAN:DATA | SYSTEM | document names (SYSTEM)SINTRAN | VALIDATED |
| SNPCAL:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| SORT-MERGE:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| STOP-OSEBERG:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| SYSTEM-OUTPUT-1:SYMB | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:SYSTEM-OUTPUT-1,D100-K:SYSTEM-OUTPUT-1] | VALIDATED |
| TCCOM:PROG | SYSTEM | named only under users this root has no product for (TCP-COMM) | NOT VALIDATED |
| TELEFIX-A-RECE-C:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:TELEFIX-A-RECE-C,HDD-1325:TELEFIX-A-RECE-C] | VALIDATED |
| TELEFIX-A-TRAN-C:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:TELEFIX-A-TRAN-C,HDD-1325:TELEFIX-A-TRAN-C] | VALIDATED |
| TELEX-EN-LOC-B01:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| TEST-REAL:DOM | SYSTEM | no document or disc names a user | NOT VALIDATED |
| TLX-RP0-B00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| TLX-RP1-B00:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| TLX-SERVICE-B01:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| TRAP2:DOM | SYSTEM | no document or disc names a user | NOT VALIDATED |
| UE-ERMSG-EN-B00:ERR | SYSTEM | document names (SYSTEM)UE-ERMSG-EN-B00 | VALIDATED |
| UE-ERMSG-EN-C09:ERR | SYSTEM | document names (SYSTEM)UE-ERMSG-EN-C09 | VALIDATED |
| UE-ERMSG-SW-C09:ERR | SYSTEM | no document or disc names a user | NOT VALIDATED |
| UE-ERMSG-SW-D00:ERR | SYSTEM | no document or disc names a user | NOT VALIDATED |
| UE-ERRORS-ENG-A:ERR | SYSTEM | document names (SYSTEM)UE-ERRORS-ENG-A | VALIDATED |
| UE-INST-C07:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| UE-INSTALL-C:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| UE-RENAME-A01:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| UEER-RENAME-D00:PROG | SYSTEM | real disc keeps it in SYSTEM: SYSTEM[110.2:UEER-RENAME-D00] | VALIDATED |
| USLIB3:NRF | SYSTEM | document names (SYSTEM)USLIB3 | VALIDATED |
| UTBILDNING:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| XCOM-L02:PROG | SYSTEM | real disc keeps another version in SYSTEM: SYSTEM[cv-L:XCOM] | VALIDATED (other version) |
| XMSG-COMMAND:PROG | SYSTEM | document names (SYSTEM)XMSG-COMMAND | VALIDATED |
| Z:PROG | SYSTEM | no document or disc names a user | NOT VALIDATED |
| 100-ERRCOR-2339B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| 1158-SIMPL-2219A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| BIG-RAND-1876C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| BIGFUNC-1824I:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| BIMS-1871C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| CACHE-2063D:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| CARDR-1642A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| CHATA-1832A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| CONFI-INV-1672N:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| DB-GRAFS:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| DB-SEGMENT-D:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| DIMS-1453F:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| DISC-TEMA-E:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| DRUMS-1297A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| DS1172-2282C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| DSERV-1395A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| ECCTEST-2224B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| ERRCOR-2112A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| ES-PICT-2216A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| EXTEN-ONE-1519B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| FL-LOOPS-1996A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| FLOATING-1529D:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| FOUR-CH-1418E:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| GRAFS:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| GREMS-2231G:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| HDLC-2-2370A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| HDLC-MEGALINK-B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| HPMAG-1523C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| INSTRUCTION-B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| INTER-T-2233A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| LP-TEST-1878D:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| MAIN-GRAFS:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| MAIN-SEGMENT-D:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| MEMORY-C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| MEMTOF-2326A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| MINI-LOAD-H00:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| MOVER-1863C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| MULTI-1820P:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| ND500-MONITOR:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| ONE-CHECK-1192A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| PAGING-B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| PARAL-BYTE-1942C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| PASCAN-2226A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| PFAIL-12-1940B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| PFAIL-1355G:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| PROCES-PAN-1865A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| RGCHK-1543D:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| RTC-12-1902B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| RTC:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| S1172-2235C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| SCREEN-COPY-K:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| SMALL-RAND-2448A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| STC-RUNNER-2410B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| STC-TEST-2411E:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| SUPER-RAND-2222C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| SYNC-MODEM-A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| T-32B-FLOA-1860B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TANB-MAG-1559H:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TCODR-1299A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TECOD-1451E:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TERMBUF-1751A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TERMINAL-ASYNC-C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TESTMONO-1534A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TET2200-A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| THREE-CH-1528D:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TLINE-1541B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TNCT-2039B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TREAL-1399B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TREPU-1269C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TSTAD-1870B:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TTEST-1206A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| TWO-CHECK-1190A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| VERSATEST-2297A:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| VERSATEST-C:BPUN | BPUN-FILES | layout rule: discs 2, 3 and 6 keep :BPUN programs in BPUN-FILES | NOT VALIDATED (no disc holds this one) |
| DACBM:PROG | CVS | real disc, same name: CVS[HDD-1325:DACBM,c3-1325:DACBM] | VALIDATED |
| FILE-EXTRACT:PROG | CVS | real disc, same name: CVS[HDD-1325:FILE-EXTRACT,c3-1325:FILE-EXTRACT] | VALIDATED |
| FTNLIBR-2091F:BRF | CVS | real disc, another version: CVS[HDD-1325:FTNLIBR,c3-1325:FTNLIBR] | VALIDATED (other version) |
| J:PROG | CVS | real disc, same name: CVS[HDD-1325:J,c3-1325:J] | VALIDATED |
| MON321:PROG | CVS | real disc, same name: CVS[HDD-1325:MON321,c3-1325:MON321] | VALIDATED |
| PREP2B:PROG | CVS | real disc, same name: CVS[HDD-1325:PREP2B,c3-1325:PREP2B] | VALIDATED |
| UUU:BPUN | CVS | real disc, same name: CVS[HDD-1325:UUU,c3-1325:UUU] | VALIDATED |
| INVADERS:PROG | GAMES | a game by its name; layout rule 4: games go to GAMES | NOT VALIDATED (no disc holds it) |
| LIMERICKS:PROG | GAMES | a game by its name; layout rule 4: games go to GAMES | NOT VALIDATED (no disc holds it) |
| MAKE-DUNGEON:PROG | GAMES | a game by its name; layout rule 4: games go to GAMES | NOT VALIDATED (no disc holds it) |
| PASCAL-ERR:SYMB | GAMES | real disc, another version: GAMES[110.2:PASCAL-ERR-J] | VALIDATED (other version) |
| SPILL-48:PROG | GAMES | real disc, another version: GAMES[110.2:SPILL-32] | VALIDATED (other version) |
| STAR-TREK:PROG | GAMES | a game by its name; layout rule 4: games go to GAMES | NOT VALIDATED (no disc holds it) |
| TERRANOVA-48-NO:PROG | GAMES | a game by its name; layout rule 4: games go to GAMES | NOT VALIDATED (no disc holds it) |
| TRON-48-NO:PROG | GAMES | a game by its name; layout rule 4: games go to GAMES | NOT VALIDATED (no disc holds it) |
| VALLEY:PROG | GAMES | a game by its name; layout rule 4: games go to GAMES | NOT VALIDATED (no disc holds it) |
| YATZY:PROG | GAMES | a game by its name; layout rule 4: games go to GAMES | NOT VALIDATED (no disc holds it) |
| SYSTEM-CONFIG:PROG | N500-USER-TEST | real disc, same name: N500-USER-TEST[110.2:SYSTEM-CONFIG] | VALIDATED |
| X-TEST:PROG | N500-USER-TEST | real disc, same name: N500-USER-TEST[110.2:X-TEST] | VALIDATED |
| SSY-MAIN-A05:PROG | ND-OPERATIONS | real disc, another version: ND-OPERATIONS[110.2:SSY-MAIN-A04] | VALIDATED (other version) |
| SSY-PSHA-A05:PROG | ND-OPERATIONS | real disc, another version: ND-OPERATIONS[110.2:SSY-PSHA-A04] | VALIDATED (other version) |
| SSY-SECO-A05:PROG | ND-OPERATIONS | real disc, another version: ND-OPERATIONS[110.2:SSY-SECO-A04] | VALIDATED (other version) |
| SSY-SERVER-A05:PROG | ND-OPERATIONS | real disc, another version: ND-OPERATIONS[110.2:SSY-SERVER-A04] | VALIDATED (other version) |
| VISI-SERVER-A05:PROG | ND-OPERATIONS | real disc, another version: ND-OPERATIONS[110.2:VISI-SERVER-A04] | VALIDATED (other version) |
| TPE-MON-100-B00:PROG | ND5000-SEMICS | real disc, same name: ND5000-SEMICS[110.2:TPE-MON-100-B00,D100-K:TPE-MON-100-B00] | VALIDATED |
| DEVTEST:PROG | NT-NETADM | real disc, same name: NT-NETADM[HDD-1325:DEVTEST,c3-1325:DEVTEST] | VALIDATED |
| STIN-CONFIG:PROG | NT-START | real disc, same name: NT-START[HDD-1325:STIN-CONFIG,c3-1325:STIN-CONFIG] | VALIDATED |
| CODPRO:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:CODPRO,c3-1325:CODPRO] | VALIDATED |
| IDB-SIMULATOR:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:IDB-SIMULATOR,c3-1325:IDB-SIMULATOR] | VALIDATED |
| MELD-CONF-BITMSK:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:MELD-CONF-BITMSK,c3-1325:MELD-CONF-BITMSK] | VALIDATED |
| PICDISP-01:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-02:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-03:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-04:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-05:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-06:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-07:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-08:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-09:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-11:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-12:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| PICDISP-22:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:PICDISP-01,HDD-1325:PICDISP-02] | VALIDATED |
| WERRA-TEXT-PROC:PROG | OTS-CRS-SOURC-1 | real disc, same name: OTS-CRS-SOURC-1[HDD-1325:WERRA-TEXT-PROC,c3-1325:WERRA-TEXT-PROC] | VALIDATED |
| CAT:PROG | RONNY | real disc, same name: RONNY[HDD-L:CAT] | VALIDATED |
| CONFIGURATIO-C08:BPUN | RONNY | real disc, same name: RONNY[HDD-L:CONFIGURATIO-C08] | VALIDATED |
| FS:BPUN | RONNY | real disc, same name: RONNY[HDD-L:FS] | VALIDATED |
| TAG-NAMES-07:TAGN | RT | real disc, same name: RT[HDD-1325:TAG-NAMES-07,HDD-1325:TAG-NAMES-08] | VALIDATED |
| TAG-NAMES-08:TAGN | RT | real disc, same name: RT[HDD-1325:TAG-NAMES-07,HDD-1325:TAG-NAMES-08] | VALIDATED |
| TAG-NAMES-09:TAGN | RT | real disc, same name: RT[HDD-1325:TAG-NAMES-07,HDD-1325:TAG-NAMES-08] | VALIDATED |
| UE-FUNC-C03:PROG | USER-ENVIRONMENT | real disc, another version: USER-ENVIRONMENT[110.2:UE-FUNC-C02] | VALIDATED (other version) |
| UE-FUNC-NO-B01:PROG | USER-ENVIRONMENT | same product as UE-*-C03, which disc 110.2 keeps in USER-ENVIRONMENT | NOT VALIDATED (Norwegian version on no disc) |
| UE-LOGIN-C03:PROG | USER-ENVIRONMENT | real disc, another version: USER-ENVIRONMENT[110.2:UE-LOGIN-C02] | VALIDATED (other version) |
| UE-LOGIN-NO-B00:PROG | USER-ENVIRONMENT | same product as UE-*-C03, which disc 110.2 keeps in USER-ENVIRONMENT | NOT VALIDATED (Norwegian version on no disc) |
| UE-MCONV-NO-B00:PROG | USER-ENVIRONMENT | same product as UE-*-C03, which disc 110.2 keeps in USER-ENVIRONMENT | NOT VALIDATED (Norwegian version on no disc) |
| UE-MEMAIN-C03:PROG | USER-ENVIRONMENT | real disc, another version: USER-ENVIRONMENT[110.2:UE-MEMAIN-C02] | VALIDATED (other version) |
| UE-MEMAIN-NO-B01:PROG | USER-ENVIRONMENT | same product as UE-*-C03, which disc 110.2 keeps in USER-ENVIRONMENT | NOT VALIDATED (Norwegian version on no disc) |
| UE-MEUTIL-C03:PROG | USER-ENVIRONMENT | real disc, another version: USER-ENVIRONMENT[110.2:UE-MEUTIL-C02] | VALIDATED (other version) |
| UE-MEUTIL-NO-B01:PROG | USER-ENVIRONMENT | same product as UE-*-C03, which disc 110.2 keeps in USER-ENVIRONMENT | NOT VALIDATED (Norwegian version on no disc) |
| UE-PMAN-EXT-C03:PROG | USER-ENVIRONMENT | real disc, another version: USER-ENVIRONMENT[110.2:UE-PMAN-EXT-C02] | VALIDATED (other version) |
| UE-PMAN-MAIN-C03:PROG | USER-ENVIRONMENT | real disc, another version: USER-ENVIRONMENT[110.2:UE-PMAN-MAIN-C02] | VALIDATED (other version) |
| UE-PMAN-NO-B00:PROG | USER-ENVIRONMENT | same product as UE-*-C03, which disc 110.2 keeps in USER-ENVIRONMENT | NOT VALIDATED (Norwegian version on no disc) |
| UE-PSERVER-C03:PROG | USER-ENVIRONMENT | real disc, another version: USER-ENVIRONMENT[110.2:UE-PSERVER-C02] | VALIDATED (other version) |
| UE-RUN-C03:PROG | USER-ENVIRONMENT | real disc, another version: USER-ENVIRONMENT[110.2:UE-RUN-C02] | VALIDATED (other version) |
| UE-RUN-NO-B02:PROG | USER-ENVIRONMENT | same product as UE-*-C03, which disc 110.2 keeps in USER-ENVIRONMENT | NOT VALIDATED (Norwegian version on no disc) |


## The move, and round 26 after it

Done 2026-12-18 on `~/sintranx-test/root`, with no sintranx running on it (pgrep). Backup first: the whole root as
`~/sintranx-test/ARCHIVE/root-before-user-move-2026-12-18.tar.gz` and the row list as
`ARCHIVE/rows.tsv-before-user-move-2026-12-18`. 138 files moved with their `.xat` side files. The 6 new users went into
the lowest free user indexes (7, 21, 22, 23, 29, 30), with their pages used and 100 more reserved. A target that
already counted pages had the moved pages added. SYSTEM had no pinned object numbers for any moved file.
`ndfs.object_blocks` 4 for SYSTEM was recorded before this (ndmonlib a516c9f reads it). 46 rows of
`~/ts14-evidence/rows.tsv` now run as the new user. SYSTEM now holds 212 files.

Round 26 (`~/ts26-work`), all 253 rows. The binary is `~/repos/sintranx/build/sintranx` as built at 16:36 by another
session, which is newer than round 25's. So a change below is the root move only where the row's user changed or its
answer depends on SYSTEM's files. Counts, round 25 -> round 26: phase 1 to 4 the same; phase 5 starts 53 -> 57, stops on
a file 22 -> 20, prints nothing 52 -> 49, a part not built 8 -> 11, SINTRAN error 3 -> 1.

| Row | User now | Round 25 | Round 26 | Why |
|---|---|---|---|---|
| SPILL-48 | GAMES | SINTRAN error | starts | moved: GAMES holds the files it opens |
| STAR-TREK | GAMES | prints nothing | starts (asks the terminal type) | moved |
| SYSTEM-CONFIG | N500-USER-TEST | N500M 60B function 23B stop | starts ("You must logg into user SYSTEM to verify ND500") | moved: as a user other than SYSTEM it does not ask the ND-500 |
| UE-INSTALL-C | SYSTEM | starts ("You must delete 4 file(s) from the Sintran user SYSTEM") | stop by name: 215B of SYSTEM's object 312B, a file open with an access code other than 1 or 2 | SYSTEM now has free entries, so the installer goes on to the next unmeasured case |
| UE-RENAME-A01, UEER-RENAME-D00 | SYSTEM | prints nothing | stop by name: 215B of SYSTEM's object 312B, a file another terminal has open | SYSTEM's numbering changed; which file 312B was is NOT VALIDATED (each group's root copy is deleted after its group) |
| SSY-SERVER-A05 | ND-OPERATIONS | starts | stop by name: 215B from a user other than SYSTEM | moved: 215B as another user was never measured |
| UE-PSERVER-C03 | USER-ENVIRONMENT | SINTRAN error | stop by name: 105B from a program that is not an RT program | moved: the user it runs as changed |
| IDB-XREF | SYSTEM | XRMTL stop | starts | the newer binary (XRMTL built), not the move |
| IN-CONV-XX-A03, IN-NLL-XX-H02 | SYSTEM | stops on a file | starts (the same NO SUCH FILE NAME text) | classification; not looked at |

No row went from an answer to a wrong answer. Five rows now stop by name at a case that was never measured, where
they printed something before: 215B as another user, 215B of an open file (two kinds), and 105B. Those are the next
measurements on lane 2.

## Round 27

Round 27 (`~/ts27-work`), all 253 rows, on sintranx d244a98 as built at 18:32 (ndmonlib ee106f6, nd100x 5b26c4a). That
binary has none of the 215B and 105B work (ndmonlib 0208e03 and 8047edb came after it). The runner now keeps each
group's root copy. Counts, round 26 -> round 27: phase 1 to 4 the same; phase 5 starts 57 -> 55, stops on a file
20 -> 19, prints nothing 49 -> 49, a part not built 11 -> 14, SINTRAN error 1 -> 1.

| Row | Round 26 | Round 27 | Why |
|---|---|---|---|
| IN-CONV-XX-A03, IN-NLL-XX-H02 | starts | stop by name: 50B of `(2111229:F)IN-:INIT` ("a file name with / or \, a user of dots only, or a name whose host path does not fit") | round 26 answered 56B there and the program went on; a regression in the newer build, which the core lane is fixing |
| IN-LINK-XX-B01 | stops on a file | the same 50B stop | the same |

The five rows of round 26's new stops stop the same way (the binary does not have their fix).

**Object 312B** (kept roots `g5897-07`, `g5898-07`): SYSTEM's X-COM-050:MODE. UE-INST-C07 on terminal 50 opened it
with access code 0 and stopped by name later with it still open; UE-INSTALL-C on the same terminal and UE-RENAME-A01,
UEER-RENAME-D00 on other terminals then met it in their 215B walk. 215b-access-2026-12-18.md measures 215B of such an
open; ndmonlib 8047edb builds it.

The group root copies were deleted after this write-up (6.8 GB); the results, logs and MON logs are kept.

## Round 28

Round 28 (`~/ts28-work`), all 253 rows, on sintranx fe524fb as built at 20:52 (ndmonlib c866050, with 0208e03 and
8047edb in it; nd100x 9a0c0ee). Counts, round 27 -> round 28: phase 1 to 4 the same; phase 5 starts 55 -> 57, stops on a
file 19 -> 19, prints nothing 49 -> 51, a part not built 14 -> 9, SINTRAN error 1 -> 2.

| Row | Round 27 | Round 28 |
|---|---|---|
| SSY-SERVER-A05 (ND-OPERATIONS) | 215B from a user other than SYSTEM | starts: "SPRINT server error: 56 (octal)" |
| UE-INSTALL-C | 215B of a file open with code 0 | starts: "starting the installation procedure", FILE ALREADY EXISTS, then DIRECTORY NOT ENTERED for "(210518:FL-US)UE-INSTALL:PROG" and "(210518:FL-US)UE-INSTAL:COM" |
| UE-PSERVER-C03 (USER-ENVIRONMENT) | 105B stop | SINTRAN error: "Cannot open the error message file: UE-ERMSG-EN-D:ERR", status 56, then ERROR 00 AT 146252 ILLEGAL MONITOR CALL 105, as lane 2 answers |
| UE-RENAME-A01, UEER-RENAME-D00 | 215B of another terminal's open | print nothing (the runner's USER BREAK) |
| IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02 | 50B stop | 50B stop, now named: directory 211229 (211224, 210319) not entered (026B), its answer not measured |
| ND-500-MON-J | 60B function 170B stop | the same call, the stop text changed |

The group root copies were deleted after this write-up; results, logs and MON logs are kept.

## Round 29

sintranx 71feb91 (ndmonlib 8530406, nd100x a09bf63), build 22:39. Every phase count is the same as round 28. This build
does NOT hold the 50B directory answer (ndmonlib 530e297 is not in 8530406): IN-CONV-XX-A03, IN-LINK-XX-B01 and
IN-NLL-XX-H02 still stop at 50B with "directory not entered (026B)". The first sintranx with it is 24b6347 (ndmonlib
f2b00b0); that round has not been run.

## Round 30

sintranx 18de008 built 2026-12-19 04:53 (ndmonlib 349d216, pin and checkout the same; nd100x a2b6673): the first build
with the 50B directory answer (ndmonlib 530e297). Against round 29:

| Phase | starts | stops on a file | a part not built |
|---|---|---|---|
| 2 | 8 -> 9 | | 1 -> 0 |
| 5 | 57 -> 59 | 19 -> 20 | 9 -> 6 |

- IN-CONV-XX-A03, IN-LINK-XX-B01, IN-NLL-XX-H02: 50B of `(211229:F)IN-` (211224, 210319) now answers 026B, and each
  prints `SINTRAN file-error when calling file!`, `^callfile (211229:f)in-:init`, `DIRECTORY NOT ENTERED` and ends
  with MON 0. IN-LINK-XX-B01 then goes on to its HELP prompt (counted as "stops on a file").
- ND-500-MON-J starts: `ND-500/5000 MONITOR Version J04 88. 6.16`, `Command:` (the 60B function 170B answer of
  ndmonlib 23480fc).
- Every other row the same. This build does not hold the 50B block-full answer (ndmonlib e51c428).

The group root copies were deleted after this write-up; results, logs and MON logs are kept.

## Round 31

sintranx 440e670 built 2026-12-19 05:59 (ndmonlib dc0628d, pin and checkout the same, holding the 50B block-full
answer of e51c428; nd100x dc8d1be). Counts:

| Phase | starts | stops on a file | prints nothing | a part not built | SINTRAN error |
|---|---|---|---|---|---|
| 1 | 26 | 1 | 10 | 0 | 14 |
| 2 | 9 (9) | | 3 | 0 (0) | 4 |
| 3 | 20 | | 22 | 0 | 2 |
| 4 | 4 | | | | |
| 5 | 61 (59) | 19 (20) | 51 | 5 (6) | 2 |

Numbers in brackets are round 30's, where its write-up gave them.

- IN-CONV-XX-A03, IN-LINK-XX-B01 and IN-NLL-XX-H02 print the same as in round 30 (`DIRECTORY NOT ENTERED`, then
  MON 0). This round's sorting counts all three as "starts"; round 30's write-up counted IN-LINK-XX-B01 as "stops
  on a file". So part of the phase-5 change may be sorting, not the build.
- ND-500-MON-J starts as in round 30.
- Phase 5 rows that do not start: stops on a file - ACC-S-32-203900A, ACC-S-48-203899B, DATABASE-GENERAT,
  IDB-SIMULATOR, MELD-LINKER, NORA-FRANZ-LINK, NORA-LINKER, PICASSO-LINKER, PICDISP-01/02/03/05/06/07/08/09/11/12/22;
  a part not built - ERFAR-S, INST-BASY-I05, INSTALL-FH-C01, TO-B06, UE-INST-C07; SINTRAN error - TEST-REAL:DOM,
  UE-PSERVER-C03.
- A row-by-row comparison with round 30 cannot be made: round 30's result files were deleted with its work folder.
  This round's result files, logs and MON logs are kept until the next round has been compared with them.
