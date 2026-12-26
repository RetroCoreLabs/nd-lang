# Programs that start but do no work yet

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

These programs were started in sintranx as SYSTEM, one at a time, each in a new window. None of them
did a real task. The list says what each prints when started and, where it is plain from that
text, what it needs first. Only the programs in the section "Compared with real SINTRAN III" were also run on real SINTRAN III. A program that gets a
real task done gets its own page instead.

**Needs NOTIS or the User Environment running.** Neither runs in sintranx today.

| Program | What it prints when started |
|---|---|
| `(USER-ENVIRONMENT)UE-PSERVER-C03` | `UE P.SERVER: ISAM error in: UP Isopf: Open User Profile Database`, `Error string: 99`, `000056B: No such file name`, then `ERROR 00 AT 146252; ILLEGAL MONITOR CALL` and `105`: it calls MON 105B (stop an RT program), which a program started from a terminal may not use |
| `(NOTIS)WP-MAIN-N09` | `You must log in via USER-ENVIRONMENT` |
| `(NOTIS)WP-PRINT-N09` | `SPRINT not started.` |
| `(NOTIS)ID-SERVICE-B03` | `NOTIS-ID Service Program. Version B03 JUNE 17, 1987`, then a note that the User Environment error messages do not work |
| `(NOTIS)DS-SERVICE-D04` | `Unknown name (of server or system)`, then `NOTIS-DS Service Program   Version D04` and the prompt `DS(ds) :` |
| `(NOTIS)NOTIS-ID-B06N` | a full-screen NOTIS-ID information page (in Norwegian) |
| `(USER-ENVIRONMENT)UE-LOGIN-C03` | `Security check ...`, then `User Environment is not running  -  Contact your System Supervisor.` and the user is logged out |
| `(USER-ENVIRONMENT)UE-RUN-C03` | `*****  UE runtime error in: Profile server not available`, `*****  Status: Unknown name (of server or system)` |
| `(NOTIS)DS-SUPPORT-D04` | `Unknown name (of server or system)`, then `NOTIS-DS Support program   -  Version D04` and the question `Database directory                // :` |
| `(NOTIS)IR-UPDATE-SW-G03` | `- UPPDATERING AV TEXTDATABASEN -`, then asks for the database name and a scratch user |
| `(USER-ENVIRONMENT)UE-MEMAIN-C03` | `*****  UE Menu Editor. Error in: Open NDPF file`, `Status code:  46D` |
| `(NOTIS)NOTIS-DS-SW-D04` | `Error occured when trying to communicate with UE server: 16962` |
| `(NOTIS)DS-BACKUP-SW-D04` | `041102B: Unknown name (of server or system)`, then `Type one character to continue:` |
| `(NOTIS)NCALC-S1-SW-D03` | `UE-ERRORMESSAGES not available - Contact System Supervisor  ERRCODE = 56B` |
| `(NOTIS)IR-MAIN-SW-G03` | the `NOTIS-IR-100 - Ver. G03 - 1987-11-01` screen |

**Needs a file or user that the test root does not have.**

| Program | What it prints when started |
|---|---|
| `(SYSTEM)FILE-TEST-48` | `-- PATCH-FILE   TEST PROGRAM     VER.H 171182 --` and `MODE TO USE (CONSISTENS/OUTPUT):`; to `CONSISTENS` it asks `SYMBOL-1-LIST FILE : ?`, and an empty answer repeats `?`. Which file it wants is not known; to `?` as the mode it prints `ILLEGAL INPUT :  ?` and ends |
| `(SYSTEM)ACC-CONV-203904A` | asks `WAS PREVIOUS VERSION USED A-,B- OR C(81.11.13)-VERSION? (A/B/C)`; to `C` it prints `NO SUCH FILE NAME` and `ISAM ERROR AT POINT : 2.1.1  ERRORCODE 99`, then `@`. Which file it opens was not logged |
| `(SYSTEM)AD-PROD-C00` | `NO ROUTINEERROR HANDLER, ERRETURN=000056B`. It opens `AD-SETUP:DATA` and then `PROD-` (default type `ERR`); both give 56B (NO SUCH FILE NAME) |
| `(GAMES)MAKE-DUNGEON` | `Klarte ikke } }pne TEKST-FIL:DUN` ("could not open TEKST-FIL:DUN") |
| `(OTS-CRS-SOURC-1)IDB-SIMULATOR` | `Error when opening PICASSO database`, `File = PICASSO-DABAS:DATA`, `NO SUCH FILE NAME`, then it ends. With an empty `PICASSO-DABAS:DATA` made by `DATABASE-GENERAT` (manual test 32) it asks `Select new tag:`; a name that is not in the database gives `*** Tag not in database ***`, and `EXIT` gives `---- Exit from IDB service program ----` and `@`. A database with tags in it was not tried. |
| `(OTS-CRS-SOURC-1)CODPRO` | asks for a description source file (default `(OTS-CRS-SOURC-1)PD-COND-TAB:SYMB`) and a description data file (default `(OTS-CRS-SOURC-1)COMPO-DESC-DATA:DATA`) |
| `(NOTIS)IR-SPADOK-SW-G03` | `- L[SNING OCH LAGRING AV TEXTFIL SOM DOKUMENT I DATABASEN -` and the question `Textfil:` |
| `(OTS-CRS-SOURC-1)PICDISP-01` .. `PICDISP-22` (01 to 09, 11, 12, 22) | `PICDnn:  Open error of TAG-NAMES-nn:TAGN` and `NO SUCH FILE NAME`; PICDISP-04 printed nothing |
| `(UTILITY)XIN0001U-A00` | `Fel     39 i ReadFile : No such user name in main directory` |
| `(UTILITY)OEB-FIRE1-A00` | `NO SUCH SEGMENT NAME` |
| `(SYSTEM)PG-BATCH-1-K66` | `NO SUCH SEGMENT NAME` |
| `(NT-START)STIN-CONFIG` | `SINTRAN III EXCEPTION: (56B) NO SUCH FILE NAME`, `IN LINE 177 RETURN ADDRESS 26261B UNIT 30 DEVICE 36B`, `*** JOB ABORTED ***` |
| `(ND-OPERATIONS)OEC-SERVER-A00` | `OE - SERVER: Error in: Make free(IS75B)-pool on user ND-OPERATIONS`, `No space in default directories`, then `Does not find System Name`, an ISAM error on database `ISTRT` (`Error string: 95`) and `OEC - Server is stopped` |
| `(NOTIS)BG-UI0-EN-C04` | `Cannot find the BG-PRINTERS file on your user or on user SYSTEM` |
| `(NOTIS)NOTIS-BG-SW-B02` | `< NOTIS-BG VERSION B02 85-12-15 >` and the question `DIAGRAM FILE NAME :` |
| `(ND-OPERATIONS)FILE-MAN-NO-C00` | `Errorcode:   59`, `Error in texts` |
| `(ND-OPERATIONS)SSY-MAIN-A05` | `000073B: No space in default directories`. Whether sintranx causes this was not checked. |
| `(UTILITY)PC-FT-B00` | `NO ROUTINEERROR HANDLER, ERRETURN=041677B`. Just before it, the program makes two XMSG calls (MON 200B), so it needs the XMSG network. |
| `(UTILITY)XCL001FD` | a dated line ending `132B`, `NO FILE OPEN WITH THIS NUMBER` and `1757B`. It opens its file `XCL001FD:CONF`, but reading from it fails. |
| `(SYSTEM)ER-S3WD-LOG-D01` | `ERS/SINTRAN III Error Log Lister Version D01 March 22, 1990` and the question `Log file name /ER-S3WD-LOG:DATA/ :`; there is no log file, so any answer gives `NO SUCH FILE NAME` |
| `(SYSTEM)FONTLOAD` | `NO SUCH FILE NAME`, then a Swedish note that starting the Xerox printer has begun, and `Sl} p} RETURN f|r att forts{tta.` ("press RETURN to go on") |
| `(SYSTEM)XCOM-L02` | `** Interactive Command Processor, D4 **` and the question `Command file (default extension :COM)?`; it needs a command file |
| `(SYSTEM)ACC-S-32-203900A`, `(SYSTEM)ACC-S-48-203899B` | `NO SUCH FILE NAME` |
| `(SYSTEM)IDB-XREF` | `--- IDB cross reference preparation program ---`, then `Error when connecting to DBSERV input port " A-DBSERV-IN "` and `--- PROGRAM TERMINATES ----`. It needs the SCOPS database server. |
| `(SYSTEM)IN-CONV-XX-A03`, `IN-LINK-XX-B01`, `IN-NLL-XX-H02` | `SINTRAN file-error when calling file!`, `^callfile (2112nn:f)in-:init ^` and `DIRECTORY NOT ENTERED`: each wants its own floppy entered |
| `(SYSTEM)MELD-LINKER`, `(SYSTEM)NORA-LINKER` | the linker banner, then `Error when opening the data base file "PICASSO-DABAS:DATA"` and `NO SUCH FILE NAME` |
| `(SYSTEM)NORA-FRANZ-LINK` | `NORA + FRANZ-MELD linker program , version 14/10-87` and a drawing of the files it joins (`NORA:NORA`, `FRANZ-MELD:MELD` and others); what it does without those files was not seen |
| `(SYSTEM)NFS-PLACE-FS-A00`, `NFS-PLACE-PC-A00`, `NFS-PLACE-PM-A00` | `NO SUCH USER NAME IN MAIN DIRECTORY` |
| `(SYSTEM)OR-MAIN-EN-C00` | `NTX:Initializing`, `NTX-EN-J:INIT- No such file name`, `Problems with (WORKFILES-NTX)TABFIL-EDITOR`, `Error initializing hyphenation tables in LAMU` |
| `(BACKUP-MANAGER)BM-FILERE-B02` | `BACKUP MANAGER - FILE RESTORE Version 890421` and the menu `Restore-file File-statistics User-statistics BM Exit`. Restoring a file needs an image copy on a backup volume, which was not there. |
| `(BPUN-FILES)DUMPFL-2327A` (with `LOAD-BINARY`) | `-- DUMPFL V0.0 --`, the bootstrap load and start address `002000` and checksum `146476`, then `** ERROR ** 000056 OCCURED WHEN TRYING TO OPEN: FLOPPY-1` and `STOP 99`. It needs a floppy. |
| `(SYSTEM)PICASSO-LINKER` | `-- PICASSO linker Version 4.4 June 1990 --`, `Error when opening database file: NO SUCH FILE NAME`, `File name = PICASSO-DABAS:DATA`, then the prompt `=>` |
| `(RONNY)CONFIGURATIO-C08`, `(RONNY)FS`, `(EMULATOR)FLOPPY-FU-1986F`, `(BPUN)MCOPY-HP-1650G` (all with `LOAD-BINARY`, logged in as SYSTEM) | `NOT READ ACCESS`. Whether real SINTRAN gives SYSTEM read access to these files was not checked. |
| `(BPUN-FILES)DMAC-1915G`, `INSTRUCTION-B`, `MEMTOF-2326A`; `(SYSTEM)RONNY` (all with `LOAD-BINARY`) | `END OF FILE` |
| `(GAMES)SPILL-48`, `(GAMES)SPILL-32` | `Du m} vente mens jeg }pner filene.` ("wait while I open the files"), then `FORTRAN RUN-TIME ERROR 000056 AT ADDRESS 063301`, `NO SUCH FILE NAME`, `***JOB ABORTED***` |
| `(BPUN-FILES)TNCT-2039B` (with `LOAD-BINARY`) | `*** NORD COLOUR-TERMINAL TEST-PROGRAM ***` and the question `SPECIFY FILE-NAME FOR NCT:` |
| `(SYSTEM)INDX` | the `N O V A * S T A T U S` `TEXT RETRIEVAL SYSTEM` banner and `COMMAND:`; `HELP` lists NEW, UPDATE, INPUT, OUTPUT, INDEX, SAVE and END. `NEW,APPDB` then `END` gives `FORTRAN RUN-TIME ERROR 000056 AT ADDRESS 024474`, `NO SUCH FILE NAME`, `***JOB ABORTED***`. It needs a STATUS database, which the test root does not have. |
| `(SYSTEM)MTXT` | the same banner with `M T X T` and `COMMAND:`; `HELP` lists DATABASE, TEREF, OUTTEXT, PRINT, MOVE, DELETE, LOGDEL, RESTORE, LIST, REORG, TEXT, INITIALIZE and END. It also needs a STATUS database. |
| `(SYSTEM)SORT-MERGE` | `--- NORD-100 SORT/MERGE SYSTEM (203079) D-VERSION ---` and `*`; `HELP` lists EXIT to MERGE. A sort was not tried in this check. |
| `(SYSTEM)FILE-TEST-H` | `PATCH-FILE TEST PROGRAM V.3.0 FOR SINTRAN III VER.H JANUARY 17, 1984`, then `Mode to use (CONSISTENCY/OUTPUT) :`, `SYMBOL-1-LIST file :` and `SYMBOL-2-LIST file :`. It needs symbol list files of SINTRAN III version H. |
| `(SYSTEM)LED-NEW` (with `ND`) | the ND-500 editor's `LED:` screen dated `August 24, 1988`; `HELP` lists its commands from `Bind-to-key` to `Sort-lines`. Reading a file was not tried in this check. |
| `(USER-ENVIRONMENT)UE-MENU-C00` | `"UE-RUN" AMBIGUOUS FILE NAME` |
| `(ND-OPERATIONS)SSY-SERVER-A05` | a dated line `SPRINT Spooling System`, `000073B: No space in default directories` and `SPRINT server error in routine Fetch_backup.` Whether sintranx causes this was not checked (it is the same message as `SSY-MAIN-A05`). |
| `(UTILITY)ZSB0001` | `END OF FILE`, then waits; `USER BREAK AT    3616B` |

**Full-screen programs.** They draw a form for a screen terminal; they were not driven further.

| Program | What it prints when started |
|---|---|
| `(SYSTEM)BEREGNING` | screen codes for a screen terminal, then the form `PROGRAM BEREGNING` with the field `OPPGI INNSATT-NR:` |
| `(SYSTEM)COB-GEN-C00`, `(SYSTEM)PLANC-GEN-A00` | screen codes for a screen terminal, then a form drawn with line characters |
| `(ND-OPERATIONS)OE-REGIST-A00` | an `OE-REGIS` banner and a list of the operations it can do |
| `(ND-OPERATIONS)OEF-FUNCT-A00` | a menu: `Velg den funksjonen du |nsker. Trykk SLUTT for } g} ut av programmet.` ("Choose the function you want. Press SLUTT to leave.") |
| `(USER-ENVIRONMENT)UE-FUNC-C03`, `UE-PMAN-MAIN-C03` | start drawing a screen form, then go back to `@` |
| `(ND-OPERATIONS)OEB-BCKUP-A00` | a screen form with `Trykk en tast for } fortsette` ("press a key to go on") |
| `(GAMES)TRON-48-NO` | a Norwegian title screen and `Hva |nsker du ? ( Svar H for hjelp eller S for spill )`. `H` prints the rules (a light-cycle game steered with the arrow keys); `S` asks `Hvor mange skal spille ? (2-4)` ("how many players?"). Not played further. |

**Stops with an error.**

| Program | What it prints when started |
|---|---|
| `(NO-GA)KALENDER` | `ERROR 24 AT 140351; PRIVILEGED INSTRUCTION`. Real SINTRAN III (boot 168, base8) printed the same line |
| `(SYSTEM)CPU-TYPE` | `NOT OPEN FOR SEQUENTIAL WRITE`. Real SINTRAN III (boot 168, base8) printed the same line |
| `(OTS-CRS-SOURC-1)MELD-CONF-BITMSK` | `SINTRAN III EXCEPTION: (47B) NO SUCH USER NAME IN MAIN DIRECTORY`, `IN LINE 53 RETURN ADDRESS 24B UNIT 10 DEVICE 12B`, `*** JOB ABORTED ***` |
| `(SYSTEM)P-BACKUP-SERV-I` | `*E* ... DMA-SERVER (050011) Illegal execution mode`, then `(050103) Stopping, Prerelease : 08C JUNE 9, 1987` |
| `(USER-ENVIRONMENT)UE-ST-LAMU-C01` | `ERROR 00 AT     15; ILLEGAL MONITOR CALL` and `342`. The cause is not known yet. |
| `(SYSTEM)ACCOUN-SERV-PROG` | `ERROR 24 AT  67402; PRIVILEGED INSTRUCTION` |
| `(SYSTEM)FILE-MAN-EN-C00` | `ERROR 24 AT   1404; PRIVILEGED INSTRUCTION` |
| `(SYSTEM)DEBUGGER` | `ERROR 14 AT      7; OUTSIDE SEGMENT BOUNDS` `PAGE NO.: 100` |
| `(SYSTEM)NC-A06` |
 sintranx stops it at MON 114B (time used): it has no instructions-a-second figure for this CPU |
| `(ND-OPERATIONS)OEP-PERFO-A00` | `> Loading Control Store`, `> Loading Swapper`, then `The Performance Monitor (OEP) has been stopped:`, `Status : No space in default directories` and `Press any key to continue`. Whether sintranx causes this was not checked (it is the same message as `SSY-MAIN-A05`). |
| `COBOL` (a program of your own that writes a file and reads it back) | A COBOL program that writes five records to `APPKO:SYMB` (made first with `CREATE-FILE APPKO:SYMB,0`), closes it and opens it again for reading. It compiles (`*** NO ERROR MESSAGES ***`) and links with `COBLIB`. The run stops with `[STOP] DeviceFunction (144B) function 0 from an ND-100 program past the end of the file: SINTRAN gives the page's bytes after the end, which this host does not keep` at `P=017044`, and `@`. Without `CREATE-FILE` first, it ends with `** COBOL RUN ERROR ** IN LINE 21: I/O-ERR` and `NO SUCH FILE NAME`. |
| `(FLOPPY-USER)COP-VERIFY-H00` (with `LOAD-BINARY`) | `ERROR 24 AT  11512; PRIVILEGED INSTRUCTION` |
| `(FLOPPY-USER)FLOPP-TO-WIN-E00` (with `LOAD-BINARY`) | `ERROR 24 AT  60037; PRIVILEGED INSTRUCTION` |
| `(FLOPPY-USER)FLOPPY-MON-H01` (with `LOAD-BINARY`) | `ERROR 24 AT      3; PRIVILEGED INSTRUCTION` |
| `(NOTIS)DS-BDSEG-D04` (with `LOAD-BINARY`) | `ERROR 24 AT  17505; PRIVILEGED INSTRUCTION` |
| `(NOTIS)DS-DDSEG-D04` (with `LOAD-BINARY`) | `ERROR 24 AT  72235; PRIVILEGED INSTRUCTION` |
| `(BPUN-FILES)F32-MAC-1628C` (with `LOAD-BINARY`) | `ERROR 24 AT 145316; PRIVILEGED INSTRUCTION` |
| `(BPUN-FILES)DEBUGGER-F01` (with `LOAD-BINARY`) | `ERROR 14 AT      7; OUTSIDE SEGMENT BOUNDS` `PAGE NO.: 100` |
| `(BPUN-FILES)GRAFS` (with `LOAD-BINARY`) | `- STACK OVERFLOW - L=057327B` |
| `(SYSTEM)MACM-1718L` (with `LOAD-BINARY`) | `ERROR 24 AT 132444; PRIVILEGED INSTRUCTION`. It is a stand-alone assembler, not a program to run under SINTRAN, so this is expected. |
| `(NOTIS)ID-TSSERVER-B03`, `(NOTIS)ID-USSERVER-B03` | `NO ROUTINEERROR HANDLER, ERRETURN=000123B` |
| `(NO-GA)CASTLE` | `NO TERMINATION DEFINED!`, then an endless stream of screen-control text |
| `(UTILITY)BACKUP-SERV-I05` | `*E* ... DMA-SERVER (050011) Illegal execution mode`, then `*I* ... DMA-SERVER (050102) Stopping, Version : C01` |
| `(BPUN-FILES)TPE-MON-100-B01` (with `LOAD-BINARY`) | starts with `TPE Monitor, ND-100 series - Version: B01 - 1988-10-07` and `TPE>`. `EXIT` stops it: `[STOP] ReleaseResource (123B) from an ND-100 program: a bad device number or IOFlag was not measured`, `at P=054563`. This is the same stop as [TPE-MON-100-B00](TPE-MON-100-B00.md). |

**Asks a question that was not answered.** These print a question and wait; no answer was tried.

| Program | What it prints when started |
|---|---|
| `(UTILITY)REMOTE2-B02` | `Vilken maskin ska du till ?` ("which machine are you going to?") |
| `(MAG-TAPE)MINTAN` | the box `MAG-TAPE VERIFICATION PROGRAM FOR PERTEC,TANDBERG AND STC TAPE-DRIVES`, `ISSUED AUG. 1982`, then `MAG-TAPE CONTROLLER           (1 OR 2):` |
| `(SYSTEM)DITAP` | `DESTINATION FILE:` |
| `(SYSTEM)INIT-DATA` | `FILENAVN ?` ("file name?") |
| `(CVS)DACBM` | `INPUT ?` |
| `(SYSTEM)FILE-TEST-32` | `-- PATCH-FILE   TEST PROGRAM     VER.H 171182 --` and `MODE TO USE (CONSISTENS/OUTPUT):`, the same as FILE-TEST-48 |
| `(SYSTEM)LOOK-AT-IDB` | `IDB service program`, then asks for the machine name (`Default name = C1`, list KARK, MC, C1 to C5) |
| `(SYSTEM)MATCH-IDB` | `--IDB cross reference preparation program V-18/04-90`, says it needs the SCOPS database system running on the main computer (`@RT DBADM`), then asks for the machine name (`Default name = C4`) |
| `(N500-USER-TEST)X-TEST` | `Give no. of b.t.u. delay between XMSG-calls:` (an XMSG test; XMSG is parked) |

**Prints nothing, or ends at once.** These print nothing for 8 seconds, or go straight back to `@`.
ESCAPE gives `USER BREAK AT` with the address shown, where there is one.

| Program | What happens |
|---|---|
| `(GAMES)YATZY` | nothing |
| `(SYSTEM)FLOTE`, `(SYSTEM)K2`, `(SYSTEM)SNPCAL` | `WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK`, then nothing |
| `(CVS)MON321` | goes straight back to `@` |
| `(ND-OPERATIONS)VISI-SERVER-A05` | nothing; it waits in MON 267B (a time-out wait) |
| `(OTS-CRS-SOURC-1)WERRA-TEXT-PROC` | nothing; one monitor call (34B) and then no more in 8 seconds |
| `(UTILITY)ZST0001B` | nothing; it waits for input (MON 1B) with no prompt |
| `(NOTIS)WP-EDITOR-N09` | waits; `USER BREAK AT      54B` |
| `(NOTIS)WP-CMD-N09` | waits; `USER BREAK AT      22B` |
| `(NOTIS)DRAW2-B04` | waits; `USER BREAK AT      23B` |
| `(NOTIS)WP-IO-N09`, `(NOTIS)ID-UTIL-B04N`, `(NOTIS)DRAW1-B04`, `(NOTIS)DRAW3-B04`, `(NOTIS)BG-RAST-C04` | nothing |
| `(USER-ENVIRONMENT)UE-FUNC-NO-B01` | waits; `USER BREAK AT  113566B` |
| `(USER-ENVIRONMENT)UE-MCONV-NO-B00` | waits; `USER BREAK AT  111470B` |
| `(USER-ENVIRONMENT)FILE-MAN-PRI-B00`, `UE-MEUTIL-NO-B01`, `UE-LOGIN-NO-B00`, `UE-MEMAIN-NO-B01` | nothing |
| `(USER-ENVIRONMENT)UE-PMAN-NO-B00`, `UE-RUN-NO-B02` | back to `@` at once |
| `(UTILITY)ZX-ALL` | waits; `USER BREAK AT    2176B` |
| `(UTILITY)OWS-UTIL-B00` | waits; `USER BREAK AT      54B` |
| `(ND-OPERATIONS)SSY-PSHA-A05` | waits; `USER BREAK AT      56B` |
| `(NOTIS)BG-PR1-EN-C04` | waits; `USER BREAK AT      23B` |
| `(NOTIS)BG-PR2-EN-C04`, `BG-PR3-EN-C04`, `BA-SEG1-D04`; `(ND-OPERATIONS)OES-NEXT-A00`; `(UTILITY)OWS-MAIN-B00` | nothing |
| `(NOTIS)BG-PR0-EN-C04` | prints screen-control text (`5;1h 7;1h ...`), then `@` |
| `(UTILITY)OEB-FIRE2-EN-A00`, `(NOTIS)DS-SEG1-D04`, `(ND-OPERATIONS)OEC-EDIT-A00` | waits; `USER BREAK AT      23B` |
| `(ND-OPERATIONS)SSY-SECO-A05` | waits; `USER BREAK AT      55B` |
| `(USER-ENVIRONMENT)UE-PMAN-EXT-C03` | waits; `USER BREAK AT      22B` |
| `(NOTIS)BG-UI1-EN-C04` | waits; `USER BREAK AT      21B` |
| `(NOTIS)IR-SERO-SW-G03`, `IR-DB-SW-G03`, `DS-SEG2-D04`, `IR-START-SW-G03`, `NCALC-S2-SW-D03`, `BG-UI2-EN-C04`, `IR-EDIT-SW-G03`; `(ND-OPERATIONS)FM-SIN-NO-C00`; `(USER-ENVIRONMENT)UE-MEUTIL-C03` | nothing |
| `(SYSTEM)FMAC-1920C` | waits; `USER BREAK AT 52416B` |
| `(SYSTEM)TCCOM` | waits; `USER BREAK AT 23273B` |
| `(SYSTEM)PLANC-100-B-I01` | prints nothing; ESCAPE gives `USER BREAK AT 317B`. Meanwhile it repeats the monitor calls 34B, 33B, 27B and 323B over and over (7347 times each in about 20 seconds). |
| `(SYSTEM)FM-SIN-EN-C01` | `WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK`, then waits and prints nothing more |
| `(SYSTEM)MAKEDRL-F02`, `(SYSTEM)Z` | print nothing and go back to `@` at once |
| `(SYSTEM)NFS-FSTAD-A00` | back to `@` at once |
| `(SYSTEM)OR-DISPLAY-C00`, `OR-EDITOR-C00`, `OR-INVEDIT-C00` | waits; `USER BREAK AT 303B`, `275B`, `27B` |
| `(SYSTEM)OR-ADUTILITY-C00`, `OR-COMMAND-C00`, `OR-JULIE-C00`, `OR-UTILITY-C00`, `PG-BATCH-2-K66`, `PG-BATCH-3-K66`, `PG-EDITOR-K66`, `PG-JULIE-K66`, `PG-PAGINATE-K66` | nothing, not even after ESCAPE |
| `(SYSTEM)PG-UTILITY-K66` | nothing, not even after ESCAPE |
| `(BPUN-FILES)ACCRT-F00`, `DB-GRAFS`, `DB-SEGMENT-D`; `(NOTIS)DS-BSSEG-D04`, `DS-DSSEG-D04` (all with `LOAD-BINARY`) | waits; `USER BREAK AT 110150B`, `0B`, `13B`, `101122B`, `20436B` |
| `(NOTIS)DS-SUBSTITUTE`, `(CVS)FILE-EXTRACT` | waits; `USER BREAK AT 24562B`, `77240B` |

## Compared with real SINTRAN III

These programs print nothing in sintranx. Each was also run on real SINTRAN III (VSX/500 L, on
the nd100x emulator) as SYSTEM, with its program file put on SYSTEM, left 25 seconds, then ended
with ESCAPE. The command file is `tools/image/lane2-commands/DOCQ1B.cmds`. Whether running them from
SYSTEM instead of their own user changes what they do is not validated.

| Program | Real SINTRAN III | sintranx | Not validated |
|---|---|---|---|
| `UE-RENAME-A01` | prints nothing; ESCAPE gives `@`. `(SYSTEM)DDBTABLES-E:VTM` is gone from LIST-FILES afterwards. | prints nothing; walks the objects with MON 215B, deletes `(SYSTEM)DDBTABLES-E:VTM`, then ends with MON 0B. The NOTIS lane saw it still walking after 8 seconds (ESCAPE then gave `USER BREAK AT 41746B` and the file stayed); give it the full 25 seconds before ESCAPE (not checked by this lane). | whether real SINTRAN deleted the file or renamed it; the new name was not listed |
| `UEER-RENAME-D00` | prints nothing; ESCAPE gives `@`. On the console: `ERROR * 1010B:25B * PROMAN.113127B Nucleus / Nucleus not started`, `FATAL * 1050B:16B ... Error in Nucleus initialisation`, `INFO * 1050B:46B ... Server stopped` | prints nothing; walks the objects with MON 215B, deletes `(SYSTEM)DDBTABLES-E:VTM` (in a root where it is still there), and ends with MON 0B; no console lines | whether the console lines come from this program or from the one run before it |
| `XBU0001R` | after ESCAPE: `SYSTEM UNAVAILABLE`, then `USER BREAK AT 33247B` and `@` | stops at MON 315B function 12B at P=027526 | what the program asked for before `SYSTEM UNAVAILABLE`. On real SINTRAN the same MON 315B call (the same registers, logged one word on at return address 027527B) answers skip with A=0, and the program goes on with 345B; checked in the boot's trace. Whether `SYSTEM UNAVAILABLE` is printed before the ESCAPE or because of it is not checked. In the test root the file is under UTILITY: start it as `(UTILITY)XBU0001R`. |
| `WP-RES-N09`, `WP-SPOL-N09`, `TF-UTIL-N09` | each run alone after a fresh login (command files `DOCQ3A` to `DOCQ3C`): the typed name is echoed, then nothing is printed. After ESCAPE no `@` comes back within 20 seconds, and a WHO-IS-ON typed after that gets no answer. The PROMAN `Nucleus not started` / `Server stopped` lines also appear on the console. | print nothing and repeat MON 34B, 33B, 27B and 323B over and over | whether these programs cause the PROMAN lines. In all three boots and in boot 142 they appear at the same clock time of the machine (09:35 to 09:36), which looks like a server failing on its own at that point after start-up; not checked. Why ESCAPE does not bring `@` back is not known. |

## Not run

These were not started on purpose.

| Program | Why |
|---|---|
| `(SYSTEM)NEW-SYSTEM`, `INSTALL-ADA-A00`, `ADA-INST-DD-A00`, `INSTALL-DS-D`, `INSTALL-FH-C01`, `INSTALL-GAMES-NO`, `INSTALL-TLX-B01`, `INSTALL-UNIQ`, `INST-BASY-I05`, `INST-BG-500-C02`, `UE-INST-C07`, `UE-INSTALL-C` | install programs: they change the SINTRAN folders |
| `(SYSTEM)ECHOMA`, `ECHOPL`, `ECHOUD`, `FINGER`, `TELEFIX-A-RECE-C`, `TELEFIX-A-TRAN-C`, `TLX-RP1-B00`, `STOP-OSEBERG`, `UTBILDNING` | network, telex or COSMOS programs: not tested yet |
| `(TCP-IP)FTP-CLIEN-D01`, `TELNET-CLIEN-D01`, `PO-PWRFAIL-D02`, `PO-STOP-D02`; `(UTILITY)ERFAR-S`, `TO-B06`, `SNA-3270-SW-C032`, `COS-FAU-VSX-E03` | network or COSMOS programs: not tested yet |
