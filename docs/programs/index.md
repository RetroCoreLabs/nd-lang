# Programs that run in sintranx

One page per program: what it is for (from its Norsk Data manual), how to start it, and the
commands that were run on sintranx. The [manual test plan](manual-test-plan.md) checks them by hand.

**Status words:**
- **Start same as SINTRAN** - the program's first screen in sintranx is the same as on a real
  SINTRAN III machine running on the nd100x emulator. The comparison is on
  the comparison page (`docs/measurements/nd100-instruction-diffs-2026-12-23.md`), sections 21, 23
  and 25. It covers the start only: the program name, up to 60 seconds of output, then ESCAPE.
- **Compile, link and run same as SINTRAN** - every line of a whole compile, link and run is the
  same as on real SINTRAN III, apart from clock times and dates. The reference run is named on the program's
  page.
- **Commands not compared** - the commands on the page ran on sintranx, but nobody has run them on
  real SINTRAN yet.
- **Fault** - something on the page does not work in sintranx today.

| Program | What it is for | Status |
|---|---|---|
| [PED-ENG-J](PED-ENG-J.md) | the full-screen text editor PED | Start same as SINTRAN; commands not compared |
| [LOOK-FILE-2244E](LOOK-FILE-2244E.md) | look at and change the words of any file | Start same as SINTRAN; commands not compared |
| [PLANC-100-C](PLANC-100-C.md) | the PLANC compiler for the ND-100 | Compile, link and run same as SINTRAN |
| [PLANC-100-F00](PLANC-100-F00.md) | the PLANC compiler for the ND-100, version F (from floppy) | Compile, link and run work; not compared |
| [BASIC-H00](BASIC-H00.md) | the BASIC compiler: type a program and RUN it (from floppy) | Works; not compared |
| [FTN-2090H](FTN-2090H.md) | the older NORD-10/ND-100 FORTRAN compiler (from floppy) | Compile, link and run work; not compared; **Fault after PED in the same window** |
| [FORTRAN-100-A](FORTRAN-100-A.md) | the ND-100 FORTRAN 77 compiler, version A (from floppy) | Compile, link and run work with the 1-bank library; **Fault with the 2-bank library** |
| [COBOL-A](COBOL-A.md) | the NORD-10/ND-100 COBOL compiler, version A (from floppy) | Compile, link and run work; not compared |
| [COBOL-100-H00](COBOL-100-H00.md) | the ND-100 COBOL compiler, version H | Stops after source line 6, the same as on SINTRAN |
| [E-FORTRAN-100](E-FORTRAN-100.md) | the ND-100 FORTRAN 77 compiler | Compile, link and run same as SINTRAN; **needs a file the test root lacks** |
| [BRF-LINKER-C01](BRF-LINKER-C01.md) | joins ND-100 object files and libraries into a program | Same as SINTRAN for the FORTRAN and PLANC programs |
| [ASSEMBLER-500](ASSEMBLER-500.md) | the ND-500 assembler | Assemble, link and run work; not compared |
| [PLANC-500-G00](PLANC-500-G00.md) | the PLANC compiler for the ND-500 | Compile, link and run same as SINTRAN |
| [LINKER-B01](LINKER-B01.md) | the ND Linker: makes ND-500 programs (domains) | Same as SINTRAN for the PLANC-500 program |
| [CC-100-A](CC-100-A.md) | the ND-100 C compiler | Compile, link and run work; not compared |
| [NRL-1935L](NRL-1935L.md) | the relocating loader for ND-100 programs | Works for the C program; not compared |
| [PICASSO-COMPILER](PICASSO-COMPILER.md) | the PICASSO picture compiler (no manual found) | Starts; nothing compiled; not compared |
| [TLX-RP](TLX-RP.md) | NOTIS-RP Report Production for the telex system (from floppy) | Install runs, starts, asks its questions; no report made; not compared |
| [FILE-MAN-EN-B](FILE-MAN-EN-B.md) | the User Environment File Manager (from floppy) | Install runs; **stops at start: error message file not available** |
| [TF-MAIN-N09](TF-MAIN-N09.md) | NOTIS-TF text filing | Start and first questions same as SINTRAN |
| [ID-SETLNG-1-B03](ID-SETLNG-1-B03.md) | a NOTIS-ID set-up program (no manual found) | Start and first questions same as SINTRAN |
| [IR-SERVICE-SW-G3](IR-SERVICE-SW-G3.md) | the NOTIS-IR database service program | Start and menu same as SINTRAN |
| [NOTIS-BG](NOTIS-BG.md) | NOTIS Business Graphics: make and store charts | Starts, makes and stores a chart; **Fetch fails**; not compared |
| [DATABASE-GENERAT](DATABASE-GENERAT.md) | the PICASSO database service program | Sets up an empty database, gives its prompt; **counts print blank**; not compared |
| [STAR-TREK](STAR-TREK.md) | the Page-STAR-TREK game | Plays and can be won; **needs a terminal file**; not compared |
| [GREP](GREP.md) | search a text file for a string | List and count work; not compared |
| [GPM-2365B](GPM-2365B.md) | the General Purpose Macro processor | Copies a file with no macros; macros not tried; not compared |
| [SYSTEM-CONFIG](SYSTEM-CONFIG.md) | prints the system configuration | Runs; **Local CPU line differs from SINTRAN** |
| [BACKGAMMON](BACKGAMMON.md) | backgammon against the machine (Norwegian) | Starts and draws the board; **stray `#6` on each board line**; not compared |
| [DRAW-PDRIVER-B04](DRAW-PDRIVER-B04.md) | plots graphics metafiles (NOTIS-DRAW) | Starts, asks for the input file; no metafile tried |
| [CONVERT-DOM-A03](CONVERT-DOM-A03.md) | converts old ND-500 domains to the ND Linker format | Starts as DOMAIN-USER, gives `CONV:`; nothing converted |
| [MASTERMIND-48-NO](MASTERMIND-48-NO.md) | Mastermind (Norwegian) | One guess played and scored (32-NO); Norwegian letters show as `}` `\` `]`; not compared |
| [LIMERICKS](LIMERICKS.md) | prints a limerick | Runs and ends |
| [VALLEY](VALLEY.md) | adventure game | New character and map show; not played |
| [DIGGER](DIGGER.md) | a digging game (Norwegian) | Starts (48 and 32), asks for a name; not played |
| [FIDO](FIDO.md) | a game by Jan Bech (Norwegian) | Starts (48 and 32), asks about instructions; not played |
| [MACMAN](MACMAN.md) | Pac-Man style game (Norwegian) | Starts (48 and 32), asks for a name; not played |
| [TERRANOVA](TERRANOVA.md) | battle game (Norwegian) | Starts (48 and 32), asks about the rules; not played |
| [TRON](TRON.md) | game after the film Tron (Norwegian) | TRON-32-NO starts; not played |
| [SKATTEJAKT](SKATTEJAKT.md) | treasure hunt adventure (Norwegian) | Starts, asks about the rules; not played |
| [INVADERS](INVADERS.md) | Space Invaders style game | **Shows only a row of `@`** |
| [BONDESJAKK](BONDESJAKK.md) | noughts and crosses (Norwegian) | Starts, asks about the rules; not played |
| [LIST-RANKING](LIST-RANKING.md) | lists a game score file | Asks its questions; no list printed |
| [DRAW0-B04](DRAW0-B04.md) | NOTIS-DRAW drawing program | Shows its menu; **ESCAPE does not leave** |
| [QED-1644L](QED-1644L.md) | line editor QED | Read, list, append, write and EX work |
| [RSH-CLIEN-D01](RSH-CLIEN-D01.md) | remote shell client (TCP/IP) | Starts, prints help; no network |
| [CLEAR-DEVICE](CLEAR-DEVICE.md) | clear a device (SYSTEM only) | Asks for the unit; nothing cleared |
| [DMAC-1915E](DMAC-1915E.md) | DMAC | Prints its name and waits; input not known |
| [BACKUP-SYSTEM-B](BACKUP-SYSTEM-B.md) | back up users' files | Lists its commands and leaves; no backup tried |
| [OEA-AREAS-A00](OEA-AREAS-A00.md) | operator tool: user areas | Menu shows; **list of areas empty**; ESCAPE does not leave |
| [OEV-VERIF-A00](OEV-VERIF-A00.md) | operator tool: verify the file system | Menu shows; ESCAPE does not leave |
| [OES-MAIN-A00](OES-MAIN-A00.md) | operator tool: system status | Menu shows; ESCAPE does not leave |
| [OEC-MAIN-A00](OEC-MAIN-A00.md) | operator tool: configuration overview | Menu shows; ESCAPE does not leave |
| [FLOPPY](FLOPPY.md) | using a floppy image | Put in, enter, release, take out work; **listing and LOAD-BINARY from the floppy do not; a :PROG file starts** |
| [LINKAGE-LOADER](LINKAGE-LOADER.md) | the old ND-500 Linkage-Loader | Starts with the standard-domain entry, `Nll:`, EXIT works; **the entry cannot be defined from SINTRAN** |
| [FMAC-1408D](FMAC-1408D.md) | MAC assembler for files | Assembles a file into BRF, 0 diagnostics |
| [BASIC](BASIC.md) | BASIC compiler in the test root | A program with a function, loop and subroutine runs |
| [NPL-1896D](NPL-1896D.md) | NORD PL compiler | Compiles to MAC with 0 errors; MAC text same as real SINTRAN |
| [NODAL-ND](NODAL-ND.md) | the NODAL language, from the MIKAEL-5 floppy | Starts, SET and TYPE work; leave command not known |
| [XKATTEJAKT](XKATTEJAKT.md) | treasure hunt adventure with opening hours (Norwegian) | Get in as a guest, walk and look work |
| [F32-EXTR-2232B](F32-EXTR-2232B.md) | NORD file extract utility: copy and pick records | Same as real SINTRAN III; output file holds 1 byte on both |
| [ACCOUNTS-2183A](ACCOUNTS-2183A.md) | SINTRAN III accounting program | Same as real SINTRAN III; no accounting file in the test root |
| [MOVER-1863C](MOVER-1863C.md) | moving memory test of the program's own address space | Asks its questions and runs with no error lines; not compared |
| [F32-FMAC-1920C](F32-FMAC-1920C.md) | MAC assembler for files, version 1920C | Assembles a file; object same as FMAC-1408D |
| [MAC-1415C](MAC-1415C.md) | MAC assembler | Assembles a file; object same as FMAC-1408D |
| [MAC-1628C](MAC-1628C.md) | MAC assembler | Assembles a file; object same as FMAC-1408D; a small program links and runs |
| [F48-FMAC-1408D](F48-FMAC-1408D.md) | MAC assembler for files | Assembles a file; object same as FMAC-1408D |
| [FTN-2090I](FTN-2090I.md) | the NORD-10/ND-100 FORTRAN compiler, version I | Compile, link and run work; not compared |
| [FORTRAN-100-F02](FORTRAN-100-F02.md) | the ND-100 FORTRAN 77 compiler, version F02 | Compile, link (2-bank) and run work; not compared |
| [PLANC-100-A-I01](PLANC-100-A-I01.md) | the ND-100 PLANC compiler, version A-I01 | Compile, link and run work; not compared |
| [SVHA-ADVENTURE](SVHA-ADVENTURE.md) | the cave adventure game, NORD version | Starts and answers moves; not compared |
| [DUNGEON](DUNGEON.md) | the Dungeon adventure game | Fails today: ends after the introduction |
| [IN-HUFFMAN-D00](IN-HUFFMAN-D00.md) | pack and unpack a file | Pack and unpack work; file comes back the same; not compared |
| [FYR-LAUS](FYR-LAUS.md) | a shooting game (Norwegian) | Starts and fires; one shot tried; not compared |
| [NEW-USER-F05](NEW-USER-F05.md) | list a user's files by kind | HELP, LIST-TEMPORARY-FILES and EXIT work; not compared |
| [CC-BRF-100](CC-BRF-100.md) | list and change BRF object files | Opens a BRF file and lists its modules; same as real SINTRAN |
| [PREP2B](PREP2B.md) | pad a program file to whole pages | Copies a program file; the copy runs; not compared |
| [Started, not working](STARTED-NOT-WORKING.md) | programs that start but do no work yet | A list: what each prints and what it needs |
| [TF-LIB-COMPRESS](TF-LIB-COMPRESS.md) | make the NOTIS-TF macro library smaller | Writes a smaller copy of the library; not compared |
| [CC-COM-100](CC-COM-100.md) | the compiler pass of the ND-100 C compiler | Runs through CC-100-A; not compared |
| [JEC-B00](JEC-B00.md) | show the job completion codes | Runs and prints its report; not compared |
| [MULTI-FUNCTION](MULTI-FUNCTION.md) | show the machine and SINTRAN version | Runs and prints its report; not compared |
| [P-BACKUP-25I](P-BACKUP-25I.md) | the backup system, version 25I | Starts; HELP and EXIT work; no backup run |
| [LABYRINT](LABYRINT.md) | a maze game (Norwegian) | Moves with CTRL-X; **Fault: arrow key names from the control link do nothing** |
| [BRF-EDITOR](BRF-EDITOR.md) | list and change BRF object files | Lists a library's entries; not compared |
| [FILE-PATCHER](FILE-PATCHER.md) | look at and patch the blocks of a file | Reads and shows a file; not compared |
| [BACKUP-SYS-I05](BACKUP-SYS-I05.md) | the Backup System, version I05: copy files to and from backup volumes | Start same as SINTRAN; commands not compared |
| [BACKUP-H06](BACKUP-H06.md) | the Backup System, version H06 | Start same as SINTRAN; commands not compared |
| [ND-500-MON-J](ND-500-MON-J.md) | the ND-500/5000 Monitor: start and list ND-500 programs | Start same as SINTRAN; commands not compared |
| [TPE-MON-100-B00](TPE-MON-100-B00.md) | the TPE monitor that runs hardware test programs | Start same as SINTRAN; commands not compared; **Fault: EXIT stops with [STOP]** |
| [KERMIT](KERMIT.md) | Kermit file transfer (no manual found) | Start same as SINTRAN; commands not compared |
| [210733C00-IN](210733C00-IN.md) | installs AD ORDER version C00 | Start same as SINTRAN on an ND-100; **stops on an ND-120** |
| [210636C00-IN-EN](210636C00-IN-EN.md) | installs AD ORDER version C00 (English) | Start same as SINTRAN on an ND-100 |
| [MERO](MERO.md) | merges dictionary parts (NOVA*STATUS text retrieval) | Starts, HELP works; nothing merged; not compared |
| [PC-LINK](PC-LINK.md) | file transfer between the ND-100 and a PC | Menu, HELP and exit work; no transfer (no PC end); not compared |
| [S3CFG-COPY](S3CFG-COPY.md) | SINTRAN III configuration (screen program) | Menu and two tables shown; no way out found; not compared |
| [NDP-COMPILER-E](NDP-COMPILER-E.md) | the NDP Table Compiler (User Environment) | Starts, HELP and EXIT work; nothing compiled; not compared |
| [ER-S3WD-MANA-D01](ER-S3WD-MANA-D01.md) | the SINTRAN III Watchdog Manager (ERS) | Starts, HELP and EXIT work; no watchdog command tried; not compared |
| [FIL-EXTR-2232B](FIL-EXTR-2232B.md) | copies the records of a file to another file or the terminal | Copies a text file to the terminal; specifications not tried; not compared |
| [SERVICE-PICDISP](SERVICE-PICDISP.md) | sends settings to a PICDISP display program | Starts, HELP and EXIT work; no message sent; not compared |
| [ADVENTURE-RAW](ADVENTURE-RAW.md) | builds the cave adventure's tables from its text database | Reads the database and prints the table summary; core image not saved; not compared |
| [TERMINAL-STATUS](TERMINAL-STATUS.md) | command: who is on which terminal | Measured on real SINTRAN; not in sintranx before m21 |
| [DIRECTORY-STATISTICS](DIRECTORY-STATISTICS.md) | command: pages free and used on a directory | Measured on real SINTRAN; not in sintranx before m21 |
| [DUMP-REENTRANT](DUMP-REENTRANT.md) | command: a subsystem from a :BPUN file | Works with all parameters; questions not built |
| [LOAD-REENTRANT-SEGMENT](LOAD-REENTRANT-SEGMENT.md) | command: a :PROG into a named segment | Stops by name (no segment table); waits on Q127 |
| [LIST-SEGMENT](LIST-SEGMENT.md) | command: where a segment lies | Stops by name for a segment; waits on Q127 |
| [TERMINAL-MODE](TERMINAL-MODE.md) | command: terminal modes, stop on a full page | Stop on a full page works; ESCAPE at a stop differs |
| [LIST-COMMANDS](LIST-COMMANDS.md) | the LIST- commands | Most agree in form; LIST-OPEN-FILES differs |
| [INST-BASY-I05](https://retrocorelabs.github.io/NDInsight/Installation/Software/ND-210337/ND-210337I05/INSTALL-FROM-FLOPPY/) | installer: Backup-System I05 | Start and both questions SAME; SET-FIL-ACC on (BPUN) after it differs |
| [INSTALL-ADA-A00](https://retrocorelabs.github.io/NDInsight/Installation/Software/ND-10745/ND-10745A00/INSTALL-FROM-FLOPPY/) | installer: ND-Ada A00 | SAME up to the ADA-COMMON check |
| [INSTALL-UNIQ](https://retrocorelabs.github.io/NDInsight/Installation/Software/ND-210729/ND-210729C06/INSTALL-UNIQ/) | installer: UNIQUE C06 | SAME up to the first question (no floppy) |
| [UE-INST-C07](https://retrocorelabs.github.io/NDInsight/Installation/Software/ND-10079/ND-210079N08/INSTALL-FROM-FLOPPY/) | installer: NOTIS-WP UE error messages | Banner SAME; without the floppy not like for like |
