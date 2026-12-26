# Manual test plan for the programs that run in sintranx

[Program index](index.md)

Each test says what to type and what you should see. A test **fails** when what you see is not
what the test says, or when the program prints `[STOP]`, hangs (no prompt for 30 seconds), or
ends at `@` before the test says it should. Dates, clock times and device numbers may differ from
the text here; that is not a fail.

Each step here was run through sintranx's MCP terminal tools on a copy of the test root, with no
window. Typing the steps in a real window, on the PC keyboard, has not been tried; a difference
there is worth reporting too.

**Type one line at a time, and wait for the prompt before the next line.** SINTRAN keeps at most
72 typed characters while no program is reading; more than that is lost. This is how real
SINTRAN III works too.

## Before the tests

0.1. Make a copy of the test root, so the tests do not change the original:
`cp -a ~/sintranx-test/root ~/sx-check-root`

0.1b. Put in the files the compiler tests need (the test root does not have them). All go into
`~/sx-check-root/SYSTEM/`, named `NAME.TYPE` (for example `COBOL.PROG`).

From floppies in the floppy catalogue (copy each file out of the floppy image with ndtool):

| File | Floppy (volume name) | For tests |
|---|---|---|
| `FORTRAN-100-E00:PROG` | `10191E00-1S` | 12, 13 |
| `PLANC-100-F00:PROG`, `PLANC-1BANK-F00:BRF` | `10309F00-1S` | 17 |
| `BASIC-H00:BPUN` | `REENT-2` | 18 |
| `FTN-2090H:BPUN`, `FTNLIBR-2091F:BRF` | `REE-1` | 19 |
| `COBOL:PROG` | `ND-10176A-PART1` | 20, 21 |
| `COBLIB:BRF` | `ND-10176A-PART3` | 21 |
| `FORTRAN-100-A:PROG` | `ND-10191A-PART1` | 22 |
| `F32FORT-1BANK-A:BRF` | `ND-10191A-PART3` | 22 |

Source files, which must be SINTRAN text files (every line ends with CR, with the parity side
file). From this repository:

| Source in this repository | Name in SYSTEM | For tests |
|---|---|---|
| `tools/image/nd100-probes/APPF2.FTN` | `APPF2.SYMB` | 12, 22 |
| `tools/image/files/HELLO500.PLNC` | `HELLO500.PLNC` | 14 |
| `tools/image/nd100-probes/APPP3.PLNC` | `APPP3.PLNC` | 17 |
| the 13 lines on the [COBOL-A page](COBOL-A.md) | `HELLOCB.SYMB` | 20, 23 |

and from the NDInsight repository, `Developer/ND500/examples/assembler-500/HELLO.SYMB` as
`HELLOA.SYMB` (test 24). To turn one host text file into a SINTRAN text file:

```
tr -d '\r' < SOURCE | sed 's/$/\r/' > ~/sx-check-root/SYSTEM/NAME.TYPE
printf '{"ndfs.parity": true}\n' > ~/sx-check-root/SYSTEM/NAME.TYPE.xat
```

0.2. Start sintranx on the copy, logged in as SYSTEM:
`<build>/sintranx --root ~/sx-check-root --user SYSTEM`

0.3. A console window at the `@` prompt should be open. All tests run in a console window, one
after the other. (This plan does not cover how the desktop looks.) Afterwards delete `~/sx-check-root`.

## PED-ENG-J (editor) - [page](PED-ENG-J.md)

**Test 1. PED starts.** Type `LOAD-BINARY PED-ENG-J` and RETURN.
You should see `PED: - ND Program Editor - Version J - 1983-06-30` on the top line, then
`Line: 1-21  Column: 1-80  Region: MAIN` and the ruler line, and the cursor after `PED:`.
Type `E`. You should see `EXIT ND Program Editor` and the `@` prompt.

**Test 2. Write a file.** Type `PED-ENG-J` and RETURN. Press RETURN, type `FIRST LINE`, RETURN,
`SECOND LINE`. Press Home: the cursor should go to the `PED:` line. Type `W "DOC-PED-2"` and
RETURN. You should see `2 lines written (25 bytes)`. Type `E`: you are back at `@`.

**Test 3. Read the file back.** Type `PED-ENG-J` and RETURN, then `R DOC-PED-2` and RETURN.
You should see `2 lines read (25 bytes)` and the two lines in the text area. Type `E`.

**Test 4. The file is there.** Type `LIST-FILES DOC-PED-2`, RETURN, and RETURN again at
`OUTPUT FILE:`. You should see one line, `FILE nnn : (PACK-ONE:SYSTEM)DOC-PED-2:SYMB;1`, and `@`.

## LOOK-FILE-2244E - [page](LOOK-FILE-2244E.md)

**Test 5. LOOK-FILE starts and lists its commands.** Type
`LOAD-BINARY (BPUN-FILES)LOOK-FILE-2244E` and RETURN. You should see
` LOOK-FILE-2244E         Created: 16.12.1983` and the prompt `>>`. Type `HELP`, RETURN, and
RETURN again at `COMMAND:`. You should see 21 command names, the first `HELP` and the last
`EXPLAIN-COMMAND`, then `>>`.

**Test 6. Calculate.** Type `CALCULATE 12,+,30` and RETURN. You should see
`- DECIMAL:     42   OCTAL: 000052`.

**Test 7. Dump a file.** Type `OPEN PED-ENG-J:HELP,,R` and RETURN, then `DUMP 0,1,10` and RETURN.
You should see a header naming `PED-ENG-J:HELP` and `FORMAT: OCT`, then
`000001 (   1):  000004 177777 177777 177777 177777 177777 177777` and a second line with three
more `177777`. Type `SET-PRINT-FORMAT D`, RETURN, `DUMP 0,1,3`, RETURN: you should see
`4     -1     -1`.

**Test 8. Status and exit.** Type `PROGRAM-STATUS` and RETURN. You should see the open file
`PED-ENG-J:HELP`, `Blocksize:  512`, `File access: R`. Type `EXIT` and RETURN. You should see
` - EXIT LOOK-FILE -` and `@`.

## PLANC-100-C (compiler) - [page](PLANC-100-C.md)

**Test 9. The compiler starts.** Type `PLANC-100-C` and RETURN. You should see
`- ND-100 PLANC COMPILER - JANUARY 20, 1984   VERSION E` and the prompt `*`. Type `HELP` and
RETURN: a list of commands from `HELP` to `SEPARATE-DATA <ON/OFF>`. Type `EXIT`: back at `@`.

**Test 10. Compile a program.** Write the 7 lines on the [PLANC-100-C page](PLANC-100-C.md) into
a new file with PED (as in test 2, but `W "APPP3:SYMB"`). Then type `PLANC-100-C`, RETURN, and
`COMPILE APPP3:SYMB,"APPP3:LIST","APPP3:BRF"`, RETURN. You should see
`      8 LINES COMPILED.       0 DIAGNOSTICS.` and `*`. Type `EXIT`: the same line again, then `@`.

**Test 11. Link and run it.** Type `BRF-LINKER-C01` and RETURN: `- BRF Linker -  210721C01`
and `Brl:`. Type, one line at a time: `PROGRAM-FILE "PAPPP3"`; `LOAD APPP3:BRF` (you should see
`FREE: P 000220-177777`); `LOAD PLANC-1BANK-I01` (you should see `PLANC-1BANK-I01` and
`FREE: P 001562-177777`); `EXIT`. Then type `PAPPP3`. You should see `HELLO, WORLD` and `@`.

## E-FORTRAN-100 and BRF-LINKER-C01 - [FORTRAN page](E-FORTRAN-100.md), [linker page](BRF-LINKER-C01.md)

**Test 12. Compile FORTRAN.** (Needs step 0.1b.) Type `E-FORTRAN-100`: you should see
`ND-100/NORD-10 ANSI 77 FORTRAN COMPILER - 203053E` and `FTN:`. Type
`COMPILE APPF2:SYMB,1,"APPF2G:BRF"`. You should see the listing of 26 lines, then
`- CPU TIME USED: ... SECONDS.  26 LINES COMPILED.`, `- NO MESSAGES`,
`- PROGRAM SIZE=321 COMMON SIZE=0` and `FTN:`. Type `EXIT`. A fail also: `NO SUCH FILE NAME` after
the listing (then FORTRAN-100-E00 is missing, step 0.1b).

**Test 13. Link and run FORTRAN.** Type `BRF-LINKER-C01`, then `PROGRAM-FILE "PAPPF2G"`,
`LOAD APPF2G` (`FREE: P 000501-177777`), `LOAD FORT32-1BANK-G02` (you should see
`FORTRAN-1BANK-G02 32-BIT FLOATING`, `Brl message: Chechsum error  5MCLS....22643`,
`PLANC-1BANK-H00`, `FREE: P 044464-177777`), `EXIT`. Type `PAPPF2G`: you should see `NAME?`.
Type `ABC` (it is written over `NAME?`) and RETURN. You should see
`I=  12 J=  34 S=   46 K=   415 X=     .5667`, `L=[ABC                 ]`, `STOP 0` and `@`.

## PLANC-500-G00 and LINKER-B01 - [compiler page](PLANC-500-G00.md), [linker page](LINKER-B01.md)

**Test 14. Compile for the ND-500.** (Needs step 0.1b.) Type `ND-500-MONITOR`, then
`DEFINE-STANDARD-DOMAIN PLANC-500 (SYSTEM)PLANC-500-G00`, then `EXIT`. Type `ND PLANC-500`: you
should see `- ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G` and `*`. Type
`COMPILE HELLO500:PLNC,"HELLO500:LIST","HELLO500-O:NRF"`: `9 LINES COMPILED.  0 DIAGNOSTICS.`.
Type `EXIT`.

**Test 15. Link and run on the ND-500.** Type `ND LINKER-B01`: the linker's two head lines,
`NDL: LINKER:INIT`, `NDL: SET-ADVANCED-MODE` and `NDL(ADV):`. Type, one line at a time:
`OPEN-DOMAIN "HELLO-L"`; `LOAD HELLO500-O` (`Program:.........64B P01   Data:..........2354B D01`);
`LOAD (SYSTEM)PLANC-LIB` (`PLANC-LIB-F00` and `Program:.......1326B P01 ...`); `LIST-ENTRIES`
and `Undefined` at the question (`Undefined entries: None`); `EXIT` (the linker runs its auto
jobs and ends at `@`). Type `ND HELLO-L`. You should see `HELLO FROM PLANC-500 ...` and `@`.

## CC-100-A and NRL-1935L - [C page](CC-100-A.md), [loader page](NRL-1935L.md)

**Test 16. C compile, link and run.** Write the 7 lines on the [C page](CC-100-A.md) with PED
into a new file, `W "HELLOC:C"`. Type `CC-100-A HELLOC:C`. You should see
`ND-100 C-Compiler Version A`, `Errors:   none`, `Code:      26w`, `Data:      11w` and `@`.
Type `NRL-1935L` (`RELOCATING LOADER LDR-1935J`, `*`), then `PROG-FILE "HELLOC"`, then
`LOAD CC-2HEADER-A,HELLOC,CC-2BANK-A,CC-2TRAILER-A`
(`FREE: 011737-177777 .... FREE DATA AREA: 005056-177777`), then `EXIT`. Type `HELLOC`. You
should see `S=46 P=408` and `@`.

## The floppy compilers - [PLANC-100-F00](PLANC-100-F00.md), [BASIC-H00](BASIC-H00.md), [FTN-2090H](FTN-2090H.md), [COBOL-A](COBOL-A.md), [FORTRAN-100-A](FORTRAN-100-A.md), [COBOL-100-H00](COBOL-100-H00.md)

All need step 0.1b. Open a **new** console window for this group (see the FTN-2090H page).

**Test 17. PLANC-100-F00.** Type `PLANC-100-F00`: you should see
`- ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F` and `*`. Type
`COMPILE APPP3:PLNC,"APPP3:LIST","APPP3"`: you should see
`9 LINES COMPILED.       0 DIAGNOSTICS.` Type `EXIT`. Type `NRL-1935L`, `PROG-FILE "PAPPF"`,
`LOAD APPP3,PLANC-1BANK-F00` (`FREE: 001572-177777`), `EXIT`. Type `PAPPF`: you should see
`HELLO, WORLD` and `@`. If test 10 already made `APPP3:BRF` or `APPP3:LIST`, the compile answers
`FILE ALREADY EXISTS`: delete those two files first.

**Test 18. BASIC-H00.** Type `LOAD-BINARY BASIC-H00`: you should see
`- BASIC COMPILER, JANUARY 85.` and `READY`. Type `10 PRINT 3*7`, `20 PRINT 12+34`, `30 END`,
`RUN`: you should see ` 21`, ` 46` and `READY`. Type `EXIT`: back to `@`.

**Test 19. FTN-2090H.** In PED, write the 4-line program from the FTN-2090H page as `SUMF:SYMB`.
In a new console window type `LOAD-BINARY FTN-2090H`: you should see
`NORD 10/100 FORTRAN COMPILER FTN-2090H` and `$`. Type `COMPILE SUMF:SYMB,0,"SUMF:BRF"`: you
should see `4 LINES COMPILED . OCTAL SIZE=     75`. Type `EXIT`. Type `BRF-LINKER-C01`,
`PROGRAM-FILE "PSUMF"`, `LOAD SUMF` (`FREE: P 000074-177777`), `LOAD FTNLIBR-2091F`
(`FREE: P 012540-177777`), `EXIT`. Type `PSUMF`: you should see `S=  46` and `000026 STOP    0`.
A fail also: rows of control characters in place of the `$` prompt.

**Test 20. COBOL version A.** Type `COBOL`: you should see
`NORD-10/100 COBOL COMPILER - 203075A` and `*`. Type `COMPILE HELLOCB:SYMB,0,"HELLOCB:BRF"`: you
should see `*** NO ERROR MESSAGES ***`. Type `EXIT`.

**Test 21. Link and run COBOL.** Type `BRF-LINKER-C01`, `PROGRAM-FILE "PHELLOCB"`,
`LOAD HELLOCB` (`FREE: P 000540-177777`), `LOAD COBLIB` (`FREE: P 006001-177777`), `EXIT`. Type
`PHELLOCB`: you should see `HELLO FROM COBOL C=0046`.

**Test 22. FORTRAN-100-A.** Type `FORTRAN-100-A`: you should see
`ND-100 ANSI 77 FORTRAN COMPILER - 203053A` and `FTN:`. Type
`COMPILE APPF2:SYMB,0,"APPF2A:BRF"`: you should see `26 LINES COMPILED.`, `- NO MESSAGES` and
`- PROGRAM SIZE=301 COMMON SIZE=0`. Type `EXIT`. Type `BRF-LINKER-C01`, `PROGRAM-FILE "PAPPF2A"`,
`LOAD APPF2A` (`FREE: P 000455-177777`), `LOAD F32FORT-1BANK-A` (`FREE: P 033242-177777`),
`EXIT`. Type `PAPPF2A`, then at `NAME?` type `RONNY HELLO`: you should see
`I=  12 J=  34 S=   46 K=   415 X=     .5667`, `L=[RONNY HELLO         ]` and `STOP 0`.

**Test 23. COBOL-100-H00 stops (expected).** Type `COBOL-100-H00`: you should see
`ND-100 COBOL Compiler  -  ND-10176H` and `*`. Type `COMPILE HELLOCB:SYMB,1,"HELLOCB2:BRF"`. You
should see the heading and source lines 1 to 6, then nothing more and no prompt. That is the
same as real SINTRAN III, so it is a pass. Press ESCAPE.

**Test 24. ASSEMBLER-500 and LINKER-B01.** (Needs step 0.1b.) Type `ASSEMBLER-500`: you should
see `ND-500 ASSEMBLER 2.15, 13 JANUARY 1982.` and `$`. Type `ASSEMBLE HELLOA,"HELLOA","HELLOA"`:
you should see `NO ERRORS DETECTED`. Type `EXIT`. Type `ND LINKER-B01`, then
`OPEN-DOMAIN "HELLOA-D"`, `LOAD HELLOA` (you should see
`Program:.........35B P01   Data:...........104B D01`), `LIST-ENTRIES`, `Undefined` (you should
see `Undefined entries: None`), `CLOSE`. At CLOSE you should see
`*** WARNING - "LINKER-AUTO-5ASM:JOB"` and `No such file name`, then `LINKER-AUTO:JOB`; this
warning is expected (see the page). Type `EXIT`. Type `ND HELLOA-D`: you should see
`HELLO FROM THE ND-500 ASSEMBLER` and `@`.

## NOTIS and User Environment programs - [TLX-RP](TLX-RP.md), [FILE-MAN-EN-B](FILE-MAN-EN-B.md), [TF-MAIN-N09](TF-MAIN-N09.md), [ID-SETLNG-1-B03](ID-SETLNG-1-B03.md), [IR-SERVICE-SW-G3](IR-SERVICE-SW-G3.md), [NOTIS-BG](NOTIS-BG.md)

Tests 25 and 26 install from floppies and change the root: run them only on `~/sx-check-root`.
The floppy images are in the floppy catalogue: `10732B01-EN-01D` and `211089B01-EN-01D`. Put one
at a time in FLOPPY-DISC-1 unit 0; before the second, type `RELEASE-DIRECTORY 10732B01-EN-01D`
and take the first one out.

**Test 25. TLX-RP.** As SYSTEM, with `10732B01-EN-01D` in the drive, type
`ENTER-DIRECTORY ,FLOPPY-DISC-1,0`, then `MODE (10732B01-EN-01D:FLOPPY-USER)DUMP-RP-TLX-B00:MODE,,,`.
You should see `INSTALL REPORT PRODUCTION PROGRAM FOR TELEX SYSTEM.`, five lines answering
`NO SUCH USER NAME IN MAIN DIRECTORY` (expected, see the page), and at the end
`@LOAD-REENTRANT-SEGMENT        (10732:FL-US)TLX-RP1 TLXRP1` and `@`. Type `TLX-RP`: you should
see `NOTIS-RP Report Production  --  ND-100 version B02 -- 1985-06-20` and `Report library :`.
Type `(10732B01-EN-01D:FLOPPY-USER)TELEX--B00`: you should see `Report name    :`. Press RETURN:
back to `@`.

**Test 26. FILE-MAN-EN-B.** As SYSTEM, with `211089B01-EN-01D` in the drive, type
`ENTER-DIRECTORY ,FLOPPY-DISC-1,0`, then `MODE (211089B01-EN-01D:FLOPPY-USER)FILE-MAN-INSTALL:MODE,,,`.
The install ends with
`@dump-program-reentrant file-man-EN-b (user-environment)file-man-EN-b fmEN` and `@`. Type
`LIST-REENTRANT`: the last line should be `FILE-MAN-EN-B` on segment `214B`. Type `FILE-MAN-EN-B`:
today you see `The error message file:           UE-ERMSG-EN-B             is not available.` and
`@`. That is the known fault on the page; any other answer is a change to report. If an ND-500
standard domain was defined earlier in the same root (test 14), `LIST-REENTRANT` answers
`LIST-REENTRANT: not done: LIST-REENTRANT with no name while ND-500 standard domains are defined`
today; run this test before test 14, or in a fresh copy of the root.

**Test 27. TF-MAIN-N09.** Log out, press ESCAPE, log in as `NOTIS` with an empty password. Type
`TF-MAIN-N09`: you should see `Failed to read Conversation Language from User Environment`,
`NOTIS-TF version N09 ND-210079  1988-12-06` and `Drawer name:`. Type `HELP`: you should see
`Folder name:`. Press ESCAPE: `USER BREAK AT    2176B`.

**Test 28. ID-SETLNG-1-B03.** As NOTIS, type `ID-SETLNG-1-B03`: you should see
`Binary file (:D100):`. Type `HELP`: you should see `:PROG file name (:PROG):`. Press ESCAPE.

**Test 29. IR-SERVICE-SW-G3.** As NOTIS, type `IR-SERVICE-SW-G3`: you should see
`IR-SERVICE - Ver. G03 - 1987-11-01`, the menu of 11 lines ending in `SLUT`, and
`Ange funktion:`. Type `HELP`: you should see `Otill}ten funktion.`, the menu again and `Funktion:`.
Type `SLUT`: you should see `IR-SERVICE avslutas` and `@`.

**Test 30. NOTIS-BG stores a chart.** First set NOTIS's `ndfs.pages_reserved` to 20000 in
`~/sx-check-root/USERS.JSON` (before starting sintranx) and copy
`BG-PRINTERS-C01:SYMB` from the floppy `210793C01-EN-02D` to `~/sx-check-root/SYSTEM/BG-PRINTERS.SYMB`. As NOTIS,
type `SET-TERMINAL-TYPE ,93`, then `NOTIS-BG`: you should see `NOTIS-BG version C04` and the menu
`Create  Work-area  Archive  Services`. Press `C`, `C`, `L` (no RETURN): the form with
`Chart type: Line` comes. Press `A`, `S`. Type `SINTRAN` RETURN, RETURN, `"APPCH"` RETURN, RETURN.
You should see `Chart description stored in archive`, and `(NOTIS)APPCH:CDBG` should exist.
(Fetching it back fails today, see the page.)

## PICASSO-COMPILER - [page](PICASSO-COMPILER.md)

**Test 31. PICASSO starts.** Type `PICASSO-COMPILER`. You should see
`** PICASSO picture compiler V.2 **` and `=>`. Type `HELP`, RETURN, and RETURN at `COMMAND:`:
13 commands from `CC` to `SET-BASE <x,y>`. Type `EXIT`: back at `@`.

## DATABASE-GENERAT, STAR-TREK, GREP, GPM-2365B, SYSTEM-CONFIG and BACKGAMMON - [DATABASE-GENERAT page](DATABASE-GENERAT.md), [STAR-TREK page](STAR-TREK.md), [GREP page](GREP.md), [GPM-2365B page](GPM-2365B.md), [SYSTEM-CONFIG page](SYSTEM-CONFIG.md), [BACKGAMMON page](BACKGAMMON.md)

**Test 32. DATABASE-GENERAT.** As SYSTEM, type `CREATE-FILE PICASSO-DABAS:DATA,0`, then
`DATABASE-GENERAT`. You should see `PICASSO standard database service program`,
`Database file not previously initialized`, `--Initializing--`,
`Database file successfully opened`, three count lines with no number after the dots, and `=>`.
Type `EXIT`: back to `@`.

**Test 33. STAR-TREK.** First copy `DDB006:VTM` from the floppy `GRAFS-2` to
`~/sx-check-root/GAMES/DDB006.VTM`. Log in as GAMES (empty password) and type `STAR-TREK`. You
should see `NO SUCH FILE NAME` (expected, see the page), a list of terminal types and
`What is your terminal type?`. Type `6` and RETURN: `Page-STAR-TREK Version No 2.0 -- 17 MAY 81.`
and `Do you want to load your battle record?`. Press `N` (no RETURN): `Your rank is Ensign` and the
galaxy question. Press `1`, then RETURN: the orders. Press RETURN again: the map and `COMMAND :`. Press `P`: you should
see `Phasers locked on target(s).` and `Number of units to fire?`. Type `500` and RETURN: you
should see `Hits on Klingon:`. Repeat `P`, `500` until you see `*** NO KLINGONS LEFT! ***`.

**Test 34. GREP.** First make `~/sx-check-root/SYSTEM/APPT.SYMB` with three lines,
`HELLO WORLD`, `SECOND LINE`, `HELLO AGAIN`, as a SINTRAN text file (step 0.1b). As SYSTEM, type
`GREP` (nothing is printed), then `APPT:SYMB`. At `Ge str{ng ?` type `HELLO`, at
`Ge utfil ( *=Terminal ) ?` type `*`, at `Ge Option ( <L(ist)>/S(hort) ) ?` type `L`. You should
see `Searching in (PACK-ONE:SYSTEM)APPT:SYMB;1`, then `HELLO WORLD` and `HELLO AGAIN`, and `@`.
Run it again with `S`: you should see `Number of matches in (PACK-ONE:SYSTEM)APPT:SYMB;1 is     2`.

**Test 35. GPM-2365B.** Make `~/sx-check-root/SYSTEM/APPT.SYMB` holding the one line
`HELLO WORLD`, as a SINTRAN text file (step 0.1b). As SYSTEM, type `GPM-2365B`: you should see
`CR/LF TO BE IGNORED ON INPUT?`. Press `Y` (no RETURN): `OUTPUT FILE NAME:`. Type `"APPO"`:
`INPUT FILE NAME:`. Type `APPT`: `INPUT FILE NAME:` again. Press ESCAPE: `USER BREAK AT     232B`.
The file `APPO:SYMB` should be 11 bytes, `HELLO WORLD` with no line end.

**Test 36. SYSTEM-CONFIG.** As SYSTEM, type `(N500-USER-TEST)SYSTEM-CONFIG`. You should see
`SYSTEM CONFIGURATION A00`, `Status on system 100. 100:`, `No ND500 family !`,
`Operating syst.:  SINTRAN III VSX/500 -`, `Revision.......: 000000`, a `Local CPU......:` line and
`@`. Today the CPU line is `ND-100/CX - 48 bit`; real SINTRAN III prints `Illigal !!` (see the
page). Note which one you see.

**Test 37. BACKGAMMON.** As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then `(NO-GA)BACKGAMMON`. You
should see a throw of the dice, the board with points `A` to `X` and `BAR`, the pieces `H` and
`S`, and either `Trykk RETURN?` or `Ditt trekk ?`. Today each board line starts with `#6` (see
the page). Press ESCAPE: you should see `USER BREAK AT` and `@`.

## Bigger examples - [CC-100-A](CC-100-A.md), [FORTRAN-100-A](FORTRAN-100-A.md), [FTN-2090H](FTN-2090H.md), [BASIC-H00](BASIC-H00.md), [E-FORTRAN-100](E-FORTRAN-100.md), [PLANC-100-C](PLANC-100-C.md), [PLANC-500-G00](PLANC-500-G00.md), [ASSEMBLER-500](ASSEMBLER-500.md)

(Needs step 0.1b. The sources are in the "A bigger example" section of each page.)

**Test 38. C with a file.** Put the C program in `APPBC:C`. Compile, load and run it as the
CC-100-A page shows. You should see `Errors:   none`, then `N=1 SQ=1` to `N=5 SQ=25`, `SUM=385`
and `@`.

**Test 39. FORTRAN-100-A with a file.** Put the program in `APPBF:SYMB`, compile and link as
the page shows, and type `PAPPBA`. You should see `N=   1 SQ=     1` to `N=   5 SQ=    25`,
`SUM=   385` and `STOP 0`.

**Test 40. FTN-2090H with a file.** Type `DELETE-FILE APPFO:SYMB` (test 39 made it). Put the
program in `APPB4:SYMB`, compile and link as the page shows, and type `PAPPB4`. You should see
the same five lines, `SUM=   385` and `000165 STOP    0`. Type `PAPPB4` again: today it stops with
`NOT OPEN FOR SEQUENTIAL WRITE`, because the file is there now.

**Test 41. BASIC subroutine.** Type `LOAD-BINARY BASIC-H00` and the 11 lines from the page, then
`RUN`. You should see ` 1  1` to ` 10  100`, ` SUM= 385` and `STOP IN LINE 70`.

**Test 42. PLANC-100-C routines.** Put the program in `APPP4:SYMB`, compile and link as the
PLANC-100-C page shows, and type `PAPPP4`. You should see `29 LINES COMPILED.  0 DIAGNOSTICS.`,
then `N=1 SQ=1` to `N=5 SQ=25` and `SUM=385`.

**Test 43. PLANC-500 routines.** Put the same program, first line `MODULE appq5`, in
`APPQ5:PLNC`. Compile and link as the PLANC-500-G00 page shows (`Undefined entries: None`), then
type `ND APPQ5-L`. You should see the same six lines.

**Test 44. ND-500 assembler loop.** Put `COUNT.SYMB` in `APPAC:SYMB`, assemble and link as the
ASSEMBLER-500 page shows (`NO ERRORS DETECTED`), then type `ND APPAC-D`. You should see `1` to
`5` on separate lines and `@`.

**Test 45. E-FORTRAN-100 with a file.** Compile `APPBF:SYMB` with `E-FORTRAN-100` and link it
as the E-FORTRAN-100 page shows, then type `PAPPBE`. You should see `PROGRAM SIZE=337`, then
`N=   1 SQ=     1` to `N=   5 SQ=    25`, `SUM=   385` and `STOP 0`.

## DRAW-PDRIVER-B04 and CONVERT-DOM-A03 - [DRAW-PDRIVER-B04 page](DRAW-PDRIVER-B04.md), [CONVERT-DOM-A03 page](CONVERT-DOM-A03.md)

**Test 46. DRAW-PDRIVER-B04 starts.** As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then
`(SYSTEM)DRAW-PDRIVER-B04`. You should see `Plotting program for Computer Graphics Metafiles` and
`Input file name:`. Press RETURN: you should see `AMBIGUOUS FILE NAME`, `CPU time used: 0 seconds`
and `@`.

**Test 47. CONVERT-DOM-A03 starts.** As SYSTEM, type `ND (DOMAIN-USER)CONVERT-DOM-A03`: you should
see `NOT READ ACCESS`. Log out, press ESCAPE, log in as `DOMAIN-USER` (empty password), type
`SET-TERMINAL-TYPE ,93` and `ND CONVERT-DOM-A03`. You should see
`- Convert Domain, Version A03`, the text about `:PSEG/:DSEG/:LINK`, and `CONV:`. Type `EXIT`:
you should see `@`.

**Test 117. CONVERT-DOM-A03 converts a domain.** As DOMAIN-USER (as in test 47), type
`SET-TERMINAL-TYPE ,93` and `ND CONVERT-DOM-A03`. At `CONV:` type `CONVERT-DOMAIN`, at
`Destination domain:` type `"LL-NEW"`, and at `Source domain:` type
`(DOMAIN-USER)LINKAGE-LOAD-H02`. You should see `(PACK-ONE:DOMAIN-USER)LINKAGE-LOAD-H02`, four lines
`>> Converting ... segment 22` and `>> Finished`, then `CONV:`. Type `EXIT`. Type `LIST-FILES LL-NEW`
and RETURN at `OUTPUT FILE:`: you should see `(PACK-ONE:DOMAIN-USER)LL-NEW:DOM;1`. Type `ND LL-NEW`:
you should see `ND-Linkage-Loader - H.02` and `Nll:`; type `EXIT`. To run the same as SYSTEM, the
root needs the real access words on DOMAIN-USER's files and a copy of the program in SYSTEM, as the
[page](CONVERT-DOM-A03.md) shows; the test root as it is has neither.

## MASTERMIND-48-NO, LIMERICKS and VALLEY - [MASTERMIND-48-NO page](MASTERMIND-48-NO.md), [LIMERICKS page](LIMERICKS.md), [VALLEY page](VALLEY.md)

**Test 48. MASTERMIND-48-NO.** As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then
`(GAMES)MASTERMIND-48-NO`. You should see `Velkommen til    M A S T E R M I N D` and
`Lest ferdig ? Trykk CR-tasten`. Press RETURN: you should see
`Hvem skal sette en kode, maskinen eller du selv ? Skriv M eller S`. Press ESCAPE: `USER BREAK AT`
and `@`.

**Test 49. MASTERMIND-32-NO.** As SYSTEM, type `SET-TERMINAL-TYPE ,93`, `(GAMES)MASTERMIND-32-NO`,
RETURN after the rules, then `M`. Press `L`, `O`, `R`, `G` and RETURN: the board shows line `1.` with
the four colours and two numbers. Press `?`: the code shows on the `Kode:` line and
`Vil du spille mer ?` comes; the numbers should be the right black and white pegs for that code.
Press ESCAPE: `USER BREAK AT` and `@`.

**Test 50. LIMERICKS.** Type `(GAMES)LIMERICKS`. You should see a title, five lines of verse
and `@`.

**Test 51. VALLEY.** Log in as `GAMES`, type `SET-TERMINAL-TYPE ,93` and `(GAMES)VALLEY`. Answer
one question at a time: `N`, a name, `1`, `N`. You should see the map and
`Safe on path ..... Which way?`. Press ESCAPE: `USER BREAK AT` and `@`.

## More games and NOTIS-DRAW - [DIGGER](DIGGER.md), [FIDO](FIDO.md), [MACMAN](MACMAN.md), [TERRANOVA](TERRANOVA.md), [TRON](TRON.md), [SKATTEJAKT](SKATTEJAKT.md), [INVADERS](INVADERS.md), [BONDESJAKK](BONDESJAKK.md), [LIST-RANKING](LIST-RANKING.md), [DRAW0-B04](DRAW0-B04.md)

As SYSTEM, type `SET-TERMINAL-TYPE ,93` first. After each game, press ESCAPE: you should see
`USER BREAK AT` and `@`.

**Test 52. DIGGER.** Type `(GAMES)DIGGER-48-NO`: you should see `Skriv navnet ditt , avslutt ved`.
Do the same with `(GAMES)DIGGER-32-NO`.

**Test 53. FIDO.** Type `(GAMES)FIDO-48-NO`, then `(GAMES)FIDO-32-NO`: you should see `FIDO` in
large letters, `(C) Jan Bech 83` and `instruksjoner (J/N)`.

**Test 54. MACMAN.** Type `(GAMES)MACMAN-48-NO`, then `(GAMES)MACMAN-32-NO`: you should see
`MAC:MAN` in large letters and `Skriv navnet ditt`.

**Test 55. TERRANOVA.** Type `(GAMES)TERRANOVA-48-NO`, then `(GAMES)TERRANOVA-32-NO`: you should
see `ADVARSEL`, the big title and `Kan du reglene...?  (J/N)`.

**Test 56. TRON.** Type `(GAMES)TRON-32-NO`: you should see `S T U D I O - 5 4`, `TRON` in large
letters and `Svar H for hjelp eller S for spill`.

**Test 57. SKATTEJAKT.** Type `(GAMES)SKATTEJAKT`: you should see `* * N Y H E T * *` and
`Velkommen til Skattejakt!!`.

**Test 58. INVADERS.** Type `(GAMES)INVADERS`. Today you see only ` @ @ @ @ @ @` on the top line.

**Test 59. BONDESJAKK.** Type `(NO-GA)BONDESJAKK`: you should see
`Velkommen til bondesjakk! Kan du reglene?`.

**Test 60. LIST-RANKING.** Type `(NO-GA)LIST-RANKING`: you should see `File name:`. Press RETURN:
you should see `(NO-GA)LABYRINT (J/N)?`.

**Test 61. NOTIS-DRAW.** Type `(NOTIS)DRAW0-B04` and wait some seconds: you should see the menu
line starting `DRAW: Draw  Library` and `ND-211016 B04   NOTIS-DRAW`. Today ESCAPE does not leave
it, and no exit of its own is known. Close the window, then type `LOGOUT`, press ESCAPE and log in
again as SYSTEM (or run this test last): DRAW0-B04 turns ESCAPE off, and it stays off on that
terminal until a log-out, so the ESCAPE steps of the next tests would fail.

## QED, RSH, CLEAR-DEVICE, DMAC and BACKUP-SYSTEM - [QED-1644L](QED-1644L.md), [RSH-CLIEN-D01](RSH-CLIEN-D01.md), [CLEAR-DEVICE](CLEAR-DEVICE.md), [DMAC-1915E](DMAC-1915E.md), [BACKUP-SYSTEM-B](BACKUP-SYSTEM-B.md)

**Test 62. QED.** Put `APPQ:SYMB` with two lines ending CR LF (see the page). Type `QED-1644L`,
`R APPQ:SYMB` (`10 WORDS READ`), `L 1,$` (the two lines), `A$`, `LINE THREE`, CTRL+L, `L 1,$`
(three lines), `W APPQ:SYMB` (`16 WORDS WRITTEN`), `EX`. You should be back at `@`.

**Test 63. RSH client.** Type `(TCP-IP)RSH-CLIEN-D01`: you should see `RSH CLIENT  ND-211154D01`
and `Rsh>`. Type `help`: you should see `Usage 1:` and `Usage 2:`, then `@`.

**Test 64. CLEAR-DEVICE.** As SYSTEM, type `CLEAR-DEVICE`: you should see
`LOGICAL UNIT NUMBER (OCT):`. Press ESCAPE (do not type a unit): you should see `@`.

**Test 65. DMAC.** Type `DMAC-1915E`: you should see `* DMAC-1915E *`. Press ESCAPE: you should see
`USER BREAK AT` and `@`.

**Test 66. BACKUP-SYSTEM.** Type `LOAD-BINARY BACKUP-SYSTEM-B` and wait for `BA-SY:`. Type `HELP`,
then RETURN at `COMMAND:`: you should see the list from `DESCRIBE-ALL-COMMANDS` to `EXIT`. Type
`EXIT`: you should see `@`.

## ND operator tools - [OEA-AREAS-A00](OEA-AREAS-A00.md), [OEV-VERIF-A00](OEV-VERIF-A00.md), [OES-MAIN-A00](OES-MAIN-A00.md), [OEC-MAIN-A00](OEC-MAIN-A00.md)

As SYSTEM, type `SET-TERMINAL-TYPE ,93` first. Start each in a new terminal window, and wait for the
screen before pressing a key. Today ESCAPE does not leave them; close the window instead.

**Test 67. OEA.** Type `(ND-OPERATIONS)OEA-AREAS-A00`: you should see
`OEA:    Rediger     Statistikk     Slutt`, the column names and `Bruksomr}de : SYSTEM`. Today the
list is empty.

**Test 68. OEV.** Type `(ND-OPERATIONS)OEV-VERIF-A00`: you should see `OEV:  Velg   Slutt` and
`VERIFIKASJON AV FILSYSTEMET`.

**Test 69. OES.** Type `(ND-OPERATIONS)OES-MAIN-A00`: you should see
`OES :  Oversikt   Terminaler` and `SYSTEMSTATUS`.

**Test 70. OEC.** Type `(ND-OPERATIONS)OEC-MAIN-A00`: you should see `OEC:  Maskinvare    Kjerne`
with the date and time, `KONFIGURASJONSOVERSIKT` and `Bruker:`.

## Using a floppy - [FLOPPY page](FLOPPY.md)

**Test 71. Floppy in and out.** Make a floppy image file (for example the `REE-1` floppy from the
floppy catalogue, unpacked). Open **Disc drives**, choose `FLOPPY-DISC-1 UNIT 0`, type the image
path in Image and press **Put in**: the list should show `FLOPPY-DISC-1 UNIT 0 : <path> : REE-1`. In a terminal type
`ENTER-DIRECTORY ,FLOPPY-DISC-1,0`: you should get `@` and no message. Choose unit 0 and press **Take out**: the bottom line
should say `the directory REE-1 is entered: RELEASE-DIRECTORY first`. Type `RELEASE-DIRECTORY REE-1`, then press **Take out**:
the bottom line should say `the image is taken out` and the unit `empty`.

## LINKAGE-LOADER and FMAC-1408D - [LINKAGE-LOADER page](LINKAGE-LOADER.md), [FMAC-1408D page](FMAC-1408D.md)

**Test 72. Linkage-Loader.** Before starting sintranx, put the `LINKAGE-LOADER` entry from the page
into `SINTRANX/STANDARD-DOMAINS.json` of your root copy. Type `ND LINKAGE-LOADER`: you should see
`ND-Linkage-Loader -  H.02` and `Nll:`. Type `EXIT`: you should see `@`.

**Test 73. MAC assembler.** Put `MSCL:MAC` as the FMAC-1408D page says. Type `FMAC-1408D`: you
should see `- MACF -` and `IMAGE-FILE :`. Type `"M10MACIMG:DATA"`, then `)9ASSM MSCL:MAC,,"MSCL:BRF"`:
you should see ` **** 000000 DIAGNOSTICS ****`. Type `)9TSS`: you should see `@`, and `MSCL:BRF`
should exist.

## BASIC and NPL-1896D - [BASIC page](BASIC.md), [NPL-1896D page](NPL-1896D.md)

**Test 74. BASIC.** Type `BASIC`: you should see `- BASIC COMPILER, JANUARY 85.` and `READY`. Type
the 11 lines from the page, then `RUN`: you should see ` 1  1` to ` 10  100`, `SUM= 385` and
`STOP IN LINE 70`. Type `EXIT`: you should see `@`.

**Test 75. NORD PL.** Put `APPN1:NPL` as the NPL-1896D page says. Type `NPL-1896D`: you should see
`NORD PL NOVEMBER 1979`. Type `@DEV APPN1:NPL,"APPN1:LIST","APPN1:MAC"`: you should see
`- END OF COMPILATION`, `0 ERRORS DETECTED` and `@`. Then type `FMAC-1408D`, at `IMAGE-FILE :` type `"APPN1IMG:DATA"`
(its own image file: test 73 already made `M10MACIMG:DATA`, and a quoted name that exists gives
`NO SUCH FILE NAME`), then `)9ASSM APPN1:MAC,,"APPN1:BRF"`: you should see
` **** 000000 DIAGNOSTICS ****`. Type `)9TSS`: you should see `@`.

## NODAL-ND - [page](NODAL-ND.md)

**Test 76. NODAL starts.** Put in and enter the MIKAEL-5 floppy as the FLOPPY page says. Type
`(MIKAEL-5:DNF)NODAL-ND`: you should see `WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS
1-BANK`, `NODAL-TSS 3.4` and `>`.

**Test 77. NODAL sums.** Type `SET A=5`, then `TYPE A`: you should see `5`. Type `TYPE 2+3*A`: you
should see `17`. Press ESCAPE: you should see `USER BREAK AT   60322B` and `@`. Then
`RELEASE-DIRECTORY MIKAEL-5`.

## XKATTEJAKT - [page](XKATTEJAKT.md)

**Test 78. XKATTEJAKT as a guest.** Type `(GAMES)XKATTEJAKT`: you should see `Er du en trollmann?`.
Type `JA`, then `11111`: you should see `Bl{h, du er bare en l|gner og bedrager.` and
`Har du lyst til } gj|re det.`. Type `JA`: you should see `Velkommen til Skattejakt!!`.

**Test 79. XKATTEJAKT moves.** Type `NEI`: you should see `Du st}r ved enden av en vei foran et
lite hus bygget i r|d mursten.`. Type `NORD`: you should see `Du er i en }pen skog med en dyp dal
p} ene siden.`. Press ESCAPE: you should see `USER BREAK AT` and `@`.

## F32-EXTR-2232B and ACCOUNTS-2183A - [F32-EXTR page](F32-EXTR-2232B.md), [ACCOUNTS page](ACCOUNTS-2183A.md)

**Test 80. File extract.** Type `LOAD-BINARY (BPUN-FILES)F32-EXTR-2232B`: you should see
`- NORD FILE EXTRACT UTILITY COMMAND,   VER. 25 OCT 78 -` and `INPUT FILE:`. Type
`(SYSTEM)AIP-HOSTS:SYMB`, then `"ZZEXT:SYMB"`, then RETURN twice: you should see
`INPUT RECORDS:    19,  OUTPUT RECORDS:    19`, `*** JOB COMPLETED ***` and `@`. Type
`FILE-STATISTICS ZZEXT:SYMB` and RETURN at `OUTPUT FILE:`: you should see `1 PAGE , 1 BYTE IN FILE`.
Then `DELETE-FILE ZZEXT:SYMB`.

**Test 81. Accounting program.** Type `LOAD-BINARY (BPUN-FILES)ACCOUNTS-2183A`: you should see
`SINTRAN III ACCOUNTING PROGRAM` and `DO YOU WANT TO RESET THE ACCOUNTS FILE ? :`. Type `NO`: you
should see `ACCOUNTING FILE NAME (DEFAULT IS ACCOUNTS:DATA)`. Press RETURN: the same question comes
again. Press ESCAPE: you should see `USER BREAK AT   23752B` and `@`.

## MOVER-1863C - [page](MOVER-1863C.md)

**Test 82. Memory test.** Type `LOAD-BINARY (BPUN-FILES)MOVER-1863C`: you should see
`MOVING MEMORY TEST PROGRAM` and `DO YOU KNOW THIS PROGRAM (Y OR N) ?`. Press `Y` (no RETURN). Answer
`0`, `100000`, `177777`, `100000` and `TERMINAL`: you should see `ERROR MESSAGES WILL APPEAR AS 4
NUMBERS:` and nothing more for 30 seconds. Press ESCAPE: you should see `USER BREAK AT` and `@`.

## F32-FMAC-1920C, MAC-1415C and MAC-1628C - [F32-FMAC page](F32-FMAC-1920C.md), [MAC-1415C page](MAC-1415C.md), [MAC-1628C page](MAC-1628C.md)

**Test 83. F32-FMAC.** Put `MSCL:MAC` as the FMAC-1408D page says. Type `F32-FMAC-1920C`: you should
see `- MACF -` and `IMAGE-FILE :`. Type `"F32IMG:DATA"`, then `)9ASSM MSCL:MAC,,"MSCLF:BRF"`: you
should see ` **** 000000 DIAGNOSTICS ****`. Type `)9TSS`: you should see `@`.

**Test 84. MAC.** Type `MAC-1415C`: you should see `- MAC -`. Type `)9ASSM MSCL:MAC,,"MSCLM:BRF"`:
you should see ` **** 000000 DIAGNOSTICS ****`. Type `)9TSS`: you should see `@`. Do the same with
`MAC-1628C` and `"MSCLN:BRF"`. All three BRF files, and the one from test 72, should be 1643 bytes.

## F48-FMAC-1408D - [page](F48-FMAC-1408D.md)

**Test 85. F48-FMAC.** Put `MSCL:MAC` as the FMAC-1408D page says. Type `F48-FMAC-1408D`: you should
see `- MACF -` and `IMAGE-FILE :`. Type `"F48IMG:DATA"`, then `)9ASSM MSCL:MAC,,"MSCLG:BRF"`: you
should see ` **** 000000 DIAGNOSTICS ****`. Type `)9TSS`: you should see `@`. `MSCLG:BRF` should be
1643 bytes.

**Test 86. FTN-2090I.** Write the 4-line program from the FTN-2090I page as `SUMF:SYMB`. Type
`FTN-2090I`: you should see `NORD-10/ND-100 FORTRAN COMPILER FTN-2090I` and `$`. Type
`COMPILE SUMF:SYMB,0,"SUMF:BRF"`: you should see `4 LINES COMPILED . OCTAL SIZE=     75`. Type `EXIT`.
Link it with `BRF-LINKER-C01` as the page shows, loading `SUMF` and `(CVS)FTNLIBR-2091F`. Type
`PSUMF`: you should see `S=  46` and `000026 STOP    0`.

**Test 87. FORTRAN-100-F02.** Put the program from the FORTRAN-100-F02 page in `APPF1:SYMB`. Type
`FORTRAN-100-F02`, then `COMPILE APPF1,0,"APPF1"`: you should see `34 LINES COMPILED.` and
`- NO MESSAGES`. Type `EXIT`. Type `NRL-1935L`, then `PROG-FILE "PAPPF1"`, `LOAD APPF1`,
`LOAD FORT48-2BANK-F02`, `EXIT`. Type `PAPPF1`: you should see `N=` lines with SQ 1, 4, 9, 16, 25,
then `SUM=   385` and `STOP 0`. Type `DELETE-FILE APPFO:SYMB` afterwards.

**Test 88. PLANC-100-A-I01.** Put the program from the PLANC-100-A-I01 page in `APPP5:SYMB`. Type
`PLANC-100-A-I01`, then `COMPILE APPP5:SYMB,1,"APPP5:BRF"`: you should see the 28 lines listed and
`28 Lines compiled.  No diagnostics.`. Type `EXIT`. Type `BRF-LINKER-C01`, then
`PROGRAM-FILE "PAPPP5"`, `LOAD APPP5:BRF`, `LOAD PLANC-1BANK-I01`, `EXIT`. Type `PAPPP5`: you should
see `N=1 SQ=1` to `N=5 SQ=25`, then `SUM=385`.

**Test 89. SVHA-ADVENTURE.** Type `(GAMES)SVHA-ADVENTURE`: you should see the introduction and
`Would you like instructions?`. Type `NO`: you should see `You are standing at the end of a road before
a small brick building.` Type `EAST`: you should see `You are inside a building` and `There is a shiny
brass lamp nearby.` Press ESCAPE to leave.

**Test 90. DUNGEON.** Type `(GAMES)DUNGEON`: you should see the introduction and `>`. Type
`OPEN MAILBOX`, `READ LEAFLET`, then `INVENTORY`: you should see `You are carrying:` and `A leaflet.`
Press ESCAPE to leave.
**This test fails in most runs today**, as SYSTEM and as GAMES: after the introduction the game prints
`"You shall not pass."` and `As he grabs you by the neck all grows dim about you.` and ends at
`@` (as SYSTEM it also prints `Some error with (GAMES)DUNGEON:LOG...` and `NOT WRITE AND APPEND ACCESS`).
In two runs the game instead went on to wait for input; what it showed then was not kept. **Do not count a fail here as a sintranx fail: the result depends on the
minute of the clock.** Reading the program says this is the game's own check: it looks up its hour
table `(GAMES)TIDER:DUN` by the minutes word of MON 113B, not the hours word, so from minute 24 on it
reads past the end of a row. A run on real SINTRAN III (`DOCDUN1`) is still needed to confirm it
behaves the same there. See `../measurements/dungeon-opening-hours-check.md`. What the
monitor-call log shows in a failing run: the game opens `(GAMES)TIDER:DUN` (the first open answers
error 113B, the second works), reads it, asks for the time of day (MON 113B), and then prints the
figure. The four hour rows in this copy of the table hold NUL bytes, not the digits 0 and 1. As
SYSTEM it then opens `(GAMES)DUNGEON:LOG` (rights 6077B, owner GAMES: the side file stores 3135 as a decimal number; public R and W, no A) for write and append, and gets
error 110B. What real SINTRAN III answers to these calls, and whether it lets the game start, has
not been measured yet; a command file for a run on real SINTRAN III is written for it (`tools/image/lane2-commands/DOCDUN1.cmds`).

**Test 91. IN-HUFFMAN-D00.** Put a short text file in `HTEST:SYMB`. Type
`(SYSTEM)IN-HUFFMAN-D00 PACK HTEST:SYMB "HPACK:DATA"`: you should see `patterns` and `Reduction=`.
Type `(SYSTEM)IN-HUFFMAN-D00 UNPACK HPACK:DATA "HBACK:SYMB"`. `HBACK:SYMB` should hold the same text
as `HTEST:SYMB`.

**Test 92. FYR-LAUS.** Type `(NO-GA)FYR-LAUS` and answer `J`: you should see the list of game
commands. Press RETURN, then answer `50` to `Antall punkter (1-100):`: you should see `K`s over the
screen and `Vinkel:45.0, Fart:28.0`. Press RETURN to fire: a shot should go off. Press ESCAPE to leave.

**Test 93. NEW-USER-F05.** Type `(SYSTEM)NEW-USER-F05`: you should see `New-User :`. Type `HELP`,
RETURN at `COMMAND :` and `TERMINAL` at `OUTPUT FILE :`: you should see the list from EXIT to
LIST-USERS-FILES. Type `LIST-TEMPORARY-FILES`, RETURN, `TERMINAL`: you should see the
`Temporary files on user  SYSTEM` table. Type `EXIT`: you should see `--- EXIT---` and `@`.
**Fails** when run after the other tests in this plan (in one root, tests 21 to 92 first): the
table stops with `[STOP] GetObjectEntry (215B) ... (SYSTEM)AUTOMAKE-500-C00:DOM: the walk entry's open
count: the placed domain's file (SYSTEM)DESCRIPTION-FILE:DESC is not there`. In a fresh root it passes.

**Test 94. MULTI-FUNCTION.** Type `(SYSTEM)MULTI-FUNCTION`: you should see `Computer         : ND-100`
and `--- Not Sintran III J-version ---`, then `@`.

**Test 95. P-BACKUP-25I.** Type `(SYSTEM)P-BACKUP-25I`: you should see `BACKUP-SYSTEM / 25I` and
`Ba-sy:`. Type `HELP` and RETURN, and RETURN again at `Command name:`: you should see the list
from DESCRIBE-ALL-COMMANDS to EXIT, then `Ba-sy:`. Type `EXIT`: you should see `@`.

**Test 96. LABYRINT.** Type `(NO-GA)LABYRINT` and answer `N`: you should see the maze frame with `*`
and `+`. Press CTRL-X three times: the `*` should move right. Press `S` to give
up: the whole maze is drawn. Press ESCAPE to leave.

## BRF-EDITOR and FILE-PATCHER - [BRF-EDITOR page](BRF-EDITOR.md), [FILE-PATCHER page](FILE-PATCHER.md)

**Test 97. BRF-EDITOR.** Type `BRF-EDITOR`: you should see `BRF-EDITOR 83.12.01` and `*`. Type
`LIST-ENTRIES PLANC-1BANK-I01:BRF` and RETURN at `OUTPUT FILE:`: you should see lines from
`2  5BLACK  LIB` to `120  FREE_P  ENTR`, then `*`. Type `EXIT`: back at `@`.

**Test 98. FILE-PATCHER.** Make `SORTIN:SYMB` holding the lines `PEAR`, `APPLE`, `FIG`, `BANANA`,
each ending with CR only (`printf 'PEAR\rAPPLE\rFIG\rBANANA\r'`; the step 0.1b recipe ends lines
with CR LF, which shows two dots between the words). The bottom line names the file `SORTIN:PROG`
(see the page). After `SET-TERMINAL-TYPE ,2` the program answers `This terminal can not be used.`
Type `FILE-PATCHER`: you should see `F I L E - P A T C H E R` and `FP:`. Type `R` (no RETURN),
`SORTIN:SYMB` and RETURN, and RETURN at `Block size (in words, octal) :`. The block is shown as
characters at once: the first line should read `0000:  PEAR.APPLE.FIG.BANANA` and the bottom line
`Block no. 0`, then `FP:`. Type `C` (`File closed.`) and `E` (`Exit.`): back at `@`.
In sintranx, `A` typed after the dump prints `Ascii of` and nothing more, and ESCAPE at `FP:` does
nothing; leave with `E`. Whether real SINTRAN III shows the dump at the RETURN or only after `A`, and
whether ESCAPE ends the program there, has not been measured yet; command files for runs on real SINTRAN III are written for
both (`tools/image/lane2-commands/MLB102.cmds` and `DOCFP1.cmds`).

## BACKUP-SYS-I05 and BACKUP-H06 - [I05 page](BACKUP-SYS-I05.md), [H06 page](BACKUP-H06.md)

**Test 99. BACKUP-SYSTEM I05.** Type `(UTILITY)BACKUP-SYS-I05` and RETURN. You should see
`BACKUP-SYSTEM ver I05 881107` and `Ba-sy:`. Type `HELP`, RETURN, and RETURN again at
`Command name:`. You should see the commands from `DESCRIBE-ALL-COMMANDS <Output file>` to
`EXIT`, then `Ba-sy:`. Type `EXIT`: back at `@`.

**Test 100. BACKUP-SYSTEM H06.** The same with `(UTILITY)BACKUP-H06`. The first line should be
`BACKUP-SYSTEM / H06  87.01.17`, and the same list of commands should come.
BACKUP-H06 first opens its English message file by the short name `UE-ERMSG-EN-B`, type `ERR`. The
test root has `(SYSTEM)UE-ERMSG-EN-B00:ERR`, so the open works. On a real SINTRAN III pack that has
only `UE-ERMSG-EN-C05:ERR`, the program prints `NO SUCH FILE NAME` and no banner, and waits until
ESCAPE. That difference comes from the files on the disc, not from sintranx.

## ND-500-MON-J - [page](ND-500-MON-J.md)

**Test 101. The ND-500 Monitor starts.** Type `ND-500-MON-J` and RETURN. You should see
`ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17` and `ND-5000:`.

**Test 102. HELP with part of a name.** Type `HELP`, RETURN, then `LIST-D` and RETURN at
`Command:`. You should see `LIST-DOMAIN  <Domain name: >` and `ND-5000:`. Type `EXIT`: back at
`@`.

## TPE-MON-100-B00 - [page](TPE-MON-100-B00.md)

**Test 103. TPE starts.** Type `(ND5000-SEMICS)TPE-MON-100-B00` and RETURN. You should see
`TPE Monitor, ND-100 series - Version: B00 - 1988-02-18`, the line about HELP, and `TPE>`.
Type `PROGRAM-STATUS` and RETURN: you should see `TPE PROGRAM STATUS:` and
`Test Program file name.......: No test program`.

**Test 104. TPE ends.** Type `EXIT` and RETURN. You should see `@` and nothing else.
**This test fails today:** sintranx prints `[STOP] ReleaseResource (123B) from an ND-100 program: a bad
device number or IOFlag was not measured` and `[STOP] at P=054527: ...` before the `@`.

## KERMIT - [page](KERMIT.md)

**Test 105. Kermit starts.** Type `(KERMIT)KERMIT` and RETURN. You should see
`NTH Kermit for ND-10/100 Version 3.1e` and `Kermit-ND>`. Type `?`: you should see
`Use one of the following:` and the seven commands EXIT, HELP, QUIT, RECEIVE, SEND, SET,
STATISTICS.

**Test 106. Kermit statistics and exit.** Type `STATISTICS` and RETURN. You should see
`No transaction has been made yet.` and six lines of zeros. Type `EXIT` and RETURN: back at `@`.

## JEC-B00 - [page](JEC-B00.md)

**Test 107. Completion codes.** Type `(SYSTEM)JEC-B00`: you should see
`== Jec ==   The value of completion code is:     0       0B` and
`== Jec ==   The value of SSI code is       :     0       0B`, then `@`.

## CC-BRF-100 - [page](CC-BRF-100.md)

**Test 108. BRF modules.** Type `CC-BRF-100 -H CC-1TRAILER-A:BRF`: you should see
`CC-BRF-100 V1.20 (c) Copyright IAR Systems 1984`, `FILE = CC-1TRAILER-A:BRF`, `MODULE = 1` and
`MODULE = 2`, then `@`. Type `CC-BRF-100 -H NOFILE:BRF`: you should see `Cannot open NOFILE:BRF`.

## PREP2B - [page](PREP2B.md)

**Test 109. Pad a program file.** Type `CREATE-FILE ZZP:PROG,0`, then `(CVS)PREP2B`. At
`Enter input file name:` type `(SYSTEM)MULTI-FUNCTION:PROG`, at `Enter output file name:` type `ZZP:PROG`.
You should see `Bytes in input file:            36864`, `Total pages to write:               19`,
`Success on block:` for blocks 0 to 17, `No data found bl.no :               18 ..write data to fill
missing page` and `PROGRAM END`. Type `ZZP`: you should see `--- Not Sintran III J-version ---`. Then
`DELETE-FILE ZZP:PROG`.

## TF-LIB-COMPRESS - [page](TF-LIB-COMPRESS.md)

**Test 114. Compress the TF library.** Type `CREATE-FILE ZZTF:LIB,0`, then
`(NOTIS)TF-LIB-COMPRESS`. At `Input file (default type :LIB):` type `(NOTIS)NOTIS-TF-SW-N05:LIB`,
at `Output file (default type :LIB):` type `ZZTF:LIB`, and at `Suppress IR-directives ("N" if no) ?`
press RETURN. You should be back at `@`. `FILE-STATISTICS ZZTF:LIB` should show a file smaller than
the input. Then `DELETE-FILE ZZTF:LIB`.

## CC-COM-100 - [page](CC-COM-100.md)

**Test 115. The C compiler pass.** Type `CC-COM-100`: nothing is printed. Press ESCAPE: you should
see `USER BREAK AT 154020B` and `@`. The compile through `CC-100-A` is test 16.

## PLANC-500 monitor calls - [page](PLANC-500-G00.md)

**Test 116. PLANC-500 monitor calls.** Copy `MON-CALL-NAMES-A:DATA` from the floppy
`210913A00-XX-01D` into SYSTEM and put the program from the page in `MCALL500:PLNC`. Compile and link it
as the page shows. Type `ND MCALL500`: you should see `MC` and `@`.

## 210733C00-IN and 210636C00-IN-EN - [210733C00-IN page](210733C00-IN.md), [210636C00-IN-EN page](210636C00-IN-EN.md)

**Test 118. The AD ORDER installer starts.** Type `210733C00-IN`. You should see
`SINTRAN Version and SYSTEM Information OK ...`, a box with `Installation of AD ORDER  Version C00`,
`USER-BREAK TERMINATION ENABLED`, `FATAL-ERROR TERMINATION ENABLED` and the question
`User to hold :PROG-files (Def: ADSYSTEM) @:`. Press ESCAPE: you should see the
`I N S T A L L   A D - O R D E R   A B O R T S` box with `ESCAPE   was pressed !`,
`Ignore the two following messages ...`, `USER-BREAK TERMINATION DISABLED`,
`FATAL-ERROR TERMINATION DISABLED` and `@`.

**Test 119. The English AD ORDER installer starts.** Start sintranx again first (see the note).
Type `210636C00-IN-EN`. You should see the same lines as in test 118, up to the question
`User to hold :PROG-files (Def: ADSYSTEM) @:`; ESCAPE there gives the same box and `@`.

Note: when test 119 is run in the same start of sintranx right after test 118, it fails. After
`Installation of AD ORDER  Version C00` it stops with
`[STOP] ExecuteCommand (317B) from an ND-100 program: the command LIST-TERMINATION-HANDLING
(line LIST-TERMINATION-HANDLING,B,(SYSTEM)TEMP-FILE-37D:TEMP) is not built here` at P=071324.
Run on its own, it passes.

## Programs that start but do no work yet - [list](STARTED-NOT-WORKING.md)

**Test 110. Needs NOTIS or the User Environment.** Type `(NOTIS)WP-MAIN-N09`: you should see
`You must log in via USER-ENVIRONMENT`. Type `(NOTIS)WP-PRINT-N09`: you should see
`SPRINT not started.`. These two change when NOTIS runs in sintranx.

**Test 111. Missing files.** Type `(GAMES)MAKE-DUNGEON`: you should see
`Klarte ikke } }pne TEKST-FIL:DUN`. Type `(OTS-CRS-SOURC-1)IDB-SIMULATOR`: you should see
`File = PICASSO-DABAS:DATA`, `NO SUCH FILE NAME` and `Program terminates !!`. After test 32 the
database file is there, and IDB-SIMULATOR asks `Select new tag:` instead; type `EXIT` to get
`---- Exit from IDB service program ----` and `@`.

**Test 112. Illegal monitor call.** Type `(USER-ENVIRONMENT)UE-ST-LAMU-C01`: today you see
`ERROR 00 AT     15; ILLEGAL MONITOR CALL` and `342`. This test fails until the cause is found;
then this text changes to what the program should print.

**Test 113. Stops with an error.** Type `(ND-OPERATIONS)OEP-PERFO-A00`: you should see
`> Loading Control Store` and `> Loading Swapper`, then `The Performance Monitor (OEP) has been stopped:`,
`Status : No space in default directories` and `Press any key to continue`.


## MERO - [page](MERO.md)

**Test 120. MERO starts and HELP works.** As SYSTEM, type `MERO`: you should see the NOVA*STATUS box
and ` COMMAND: `. Type `HELP`: you should see `THIS PROGRAM MERGES DICTIONARY PARTS.` and the list that
ends with `END`. Type `EXIT`: you should see `ILLEGAL COMMAND`. Press ESCAPE: back at `@`.

## PC-LINK - [page](PC-LINK.md)

**Test 121. PC-LINK menu, help and exit.** As SYSTEM, type `PC-LINK`: you should see
`This is ND-100 PC-LINK` and `Enter option number:`. Press `1`: you should see the help text and
`Press any key to exit help`. Press a key: the menu again. Press `0`: `Goodbye from ND-100 PC-LINK` and `@`.

## S3CFG-COPY - [page](S3CFG-COPY.md)

**Test 122. S3CFG-COPY shows the background figures.** As SYSTEM, type `SET-TERMINAL-TYPE ,93`, then
`S3CFG-COPY`: you should see the `SINTRAN III configuration` box with `BACKGROUND ... EXIT` and `CONFIG:`.
Press RETURN: you should see the table that starts `Number of TADs`. Leaving the program has no known way yet.

## NDP-COMPILER-E - [page](NDP-COMPILER-E.md)

**Test 123. NDP compiler HELP and EXIT.** As SYSTEM, type `(USER-ENVIRONMENT)NDP-COMPILER-E`: you should see
`NDP Table Compiler - Version 5.3 AUGUST 1, 1986` and `NDP:`. Type `HELP`: the list from `COMPILE` to `EXIT`.
Type `EXIT`: `Exit NDP Compiler`, a `Time used` line, then `@`.

## ER-S3WD-MANA-D01 - [page](ER-S3WD-MANA-D01.md)

**Test 124. Watchdog Manager HELP and EXIT.** As SYSTEM, type `ER-S3WD-MANA-D01`: you should see
`ERS/SINTRAN III Watchdog Manager  Version D01 March 22, 1990` and `WD-MAN:`. Type `HELP`, then RETURN at
`Command name /All/:`: the list from `CC` to `STOP-SINTRAN-WATCHDOG`. Type `EXIT`: back at `@`.

## FIL-EXTR-2232B - [page](FIL-EXTR-2232B.md)

**Test 125. File extract to the terminal.** As SYSTEM, type `FIL-EXTR-2232B`: you should see
`- NORD FILE EXTRACT UTILITY COMMAND,   VER. 25 OCT 78 -` and `INPUT FILE:`. Type `AIP-RESOLVER:SYMB`,
then press RETURN at `OUTPUT FILE:`, `EXTRACT SPECIFICATIONS:` and `OUTPUT RECORD LAYOUT SPECIFICATIONS:`.
You should see the 15 lines of the file, `INPUT RECORDS:    15,  OUTPUT RECORDS:    15`,
`*** JOB COMPLETED ***` and `@`.

## SERVICE-PICDISP - [page](SERVICE-PICDISP.md)

**Test 126. PICDISP service program HELP and EXIT.** As SYSTEM, type `SERVICE-PICDISP`: you should see the
box `PICDISP SERVICE PROGRAM` and `Enter machine name:`. Type `C4`: you should see `=>`. Type `HELP`: the
list from `SET-DELAY-TIME <n*20 mS.>` to `ALARM-PRINTOUT <on/off>`, then `=>`. Type `EXIT`: back at `@`.

## ADVENTURE-RAW - [page](ADVENTURE-RAW.md)

**Test 127. Adventure database build.** As SYSTEM, type `(ADV-ENG)ADVENTURE-RAW`: you should see `?`.
Type `(ADV-ENG)ADV-DATA:SYMB`, then `KEY`, `WIZARD` and `1` (the last three are not echoed). You should see
`Table space used:` with ten lines from `11607 of 11700 words of messages` to `37 of    50 magic messages`,
then `Initialization finished!`, `Be sure to save your core image...` and `@`.

## TERMINAL-MODE: stop on a full page (no page)

**Test 128. Output stops after 20 lines.** As SYSTEM, type `TERMINAL-MODE,,,YES` (the third answer is
STOP ON FULL PAGE). Then type `LIST-FILES ,,TERMINAL`: after 20 lines (`FILE 0` to `FILE 18` and the
command line) the terminal beeps and the output stops. Press the space bar, or send a NUL: the next 20
lines come, then a beep and a stop again. `HELP` (press RETURN at `COMMAND:` and type `TERMINAL` at `OUTPUT FILE:`) stops in the same way, the first page ending at `RT:       SET`. Do the same with a program: `FIL-EXTR-2232B`, input file
`(ADV-ENG)ADV-HOVED:SYMB`, then RETURN three times; the file stops every 20 lines in the same way, and
ESCAPE at a stop ends it with `USER BREAK AT` and `@`. Type `TERMINAL-MODE,,,NO` and run
`LIST-FILES ,,TERMINAL` again: the whole list comes without a stop.

## TERMINAL-STATUS (command, no page)

Each step says what real SINTRAN III printed (base8, two terminals logged in as SYSTEM: logical
numbers 1 and 670), so the sintranx screen can be compared line by line. The numbers in the CPU-MIN and
OUT OF columns and the terminal numbers depend on the machine.

**Test 129. TERMINAL-STATUS at the @ prompt.** As SYSTEM:
1. `TERMINAL-STATUS` with no parameters. Real: `TERMINAL NUMBER:`; RETURN; `INTERVAL(SEC.):`; RETURN;
   an empty line, the header ` LOG.NO  USER            MODE    CPU-MIN OUT OF  LAST COMMAND`, one line
   per logged-in terminal (`      1 SYSTEM           COMMAND      0     1  ` and
   `    670 SYSTEM           COMMAND      0     2  `), an empty line and `@`.
2. `TERMINAL-STATUS 1,`. Real: the header and only terminal 1, whose LAST COMMAND is
   `TERMINAL-STATUS 1,`.
3. `TERMINAL-STATUS 46,` (a terminal with nobody on it). Real: the header only, then `@`.
4. `TERMINAL-STATUS ,`. Real: the header and both terminals; terminal 1's LAST COMMAND is
   `TERMINAL-STATUS ,`.
5. `TERMINAL-STATUS X,`. Real: an empty line, `ILLEGAL PARAMETER`, an empty line and `@`.
6. `TERMINAL-STATUS ,5`, wait 12 seconds, press ESCAPE. Real: the same list printed again every 5
   seconds (three lists in 12 seconds), then `@` after ESCAPE.

What sintranx a5404df printed (three terminals and the console logged in as SYSTEM, numbers 36, 37, 38 and
670; the test typed on 37):
1. The same: `TERMINAL NUMBER:`, `INTERVAL(SEC.):`, the header, one line per terminal with LAST COMMAND empty
   for all, an empty line and `@`. OUT OF is 0 for all.
2. `TERMINAL-STATUS 1,`: the header only, as there is no terminal 1. Not compared; use the number of the
   terminal typed on.
3. The same: the header only, then `@`.
4. The same: all terminals; the typing terminal's LAST COMMAND is `TERMINAL-STATUS ,`.
5. The same: an empty line, `ILLEGAL PARAMETER`, an empty line and `@`.
6. The same: three lists in 12 seconds, then `@` after ESCAPE.

## DIRECTORY-STATISTICS (command, no page)

What real SINTRAN III printed (base8; directory PACK-ONE on DISC-75MB-1 unit 0; floppies
210691D04-XX-01D on FLOPPY-DISC-1 unit 0 and 211093A00-EN-01D on unit 1). The page numbers depend on the
disc; sintranx's test root has other numbers.

**Test 130. DIRECTORY-STATISTICS at the @ prompt.** As SYSTEM:
1. `DIRECTORY-STATISTICS` with no parameters. Real: `DIRECTORY NAME:`; type `PACK-ONE`;
   `OUTPUT FILE:`; type `TERMINAL`; two empty lines, then
   `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE`, `      (MAIN AND DEFAULT DIRECTORY)`,
   `      4986 PAGES UNRESERVED AND 19273 PAGES UNUSED OUT OF 36945 PAGES`,
   `      MAXIMUM UNUSED CONTIGUOUS AREA ON DIRECTORY 11756 PAGES` and `@`.
2. `DIRECTORY-STATISTICS PACK-ONE,TERM`. Real: the same as step 1 (TERM is taken as TERMINAL).
3. `DIRECTORY-STATISTICS PACK-ONE,LINE-PRINTER`. Real: an empty line, `NO SUCH LOGICAL UNIT` and `@`.
4. `DIRECTORY-STATISTICS ,TERMINAL` (no directory name). Real: every directory entered, PACK-ONE first
   and then each floppy (`DIR INDEX 40 : FLOPPY-DISC-1 UNIT 0 : 210691D04-XX-01D`).
5. `DIRECTORY-STATISTICS QQNONE,TERMINAL` (a name that matches nothing). Real: two empty lines and `@`.
6. With two floppies entered, `DIRECTORY-STATISTICS 2,TERMINAL` and `DIRECTORY-STATISTICS 21,TERMINAL`.
   Real: both floppies (INDEX 40 and 41); `DIRECTORY-STATISTICS 211093,TERMINAL` gives only INDEX 41
   (`1 PAGES UNRESERVED AND 2 PAGES UNUSED OUT OF 616 PAGES`, `MAXIMUM ... 2 PAGES`). A part of the name
   is enough.
7. A name that is too long: `DIRECTORY-STATISTICS 210691D04-XX-01DX,TERMINAL`. Real: an empty line,
   `TOO LONG PARAMETER` and `@`.
8. Output to a file: `CREATE-FILE (SYSTEM)MHDS-A:TEMP,0`, then `DIRECTORY-STATISTICS ,(SYSTEM)MHDS-A:TEMP`.
   Real: only `@` on the screen. The file holds the same text as the terminal output, starting with two
   empty lines, every byte stored with even parity. For `QQNONE` the file holds only the two empty lines.
   (On real SINTRAN III `COPY-FILE TERMINAL,<file>` answers `NOT MASS STORAGE FILE`, so the file was
   read off the disc pack afterwards.)

What sintranx printed (a5404df, and step 5 and the QQNONE file on the next build with ndmonlib a33bd92; its
PACK-ONE is 100000 pages, no floppy entered):
1. The same form: `DIRECTORY NAME:`, `OUTPUT FILE:`, two empty lines, the four lines
   (`59723 PAGES UNRESERVED AND 74717 PAGES UNUSED OUT OF 100000 PAGES`, maximum area 74717) and `@`.
2. The same as step 1.
3. The same: an empty line, `NO SUCH LOGICAL UNIT` and `@`.
4. PACK-ONE only, as no floppy was entered.
5. The same: two empty lines and `@` (a5404df gave `@` straight away; fixed in ndmonlib a33bd92).
6. Not run: no floppies in the test root.
7. The same: an empty line, `TOO LONG PARAMETER` and `@`.
8. The screen is the same (only `@`). The file holds the same text, starting with two empty lines. sintranx
   keeps the file as plain bytes on the host (carriage return stored as 0Dh) with `"ndfs.parity": true` in
   its side file, so the parity is added when SINTRAN reads it; the parity itself was not read back through
   SINTRAN. For `QQNONE` the file holds only the two empty lines (`0d0a 0d0a`), as on real SINTRAN III.

## LOAD-REENTRANT-SEGMENT and DUMP-REENTRANT (commands, no page)

What real SINTRAN III printed comes from lane 2 (SINTRAN III VSX/500 L on nd100x, the base pack ND5000.IMG):
nd-lang `docs/measurements/reentrant-segments-2026-12-04.md` (LOAD-REENTRANT-SEGMENT) and
`docs/measurements/dump-reentrant-bpun-lane2-2026-12-13.md` (DUMP-REENTRANT from a :BPUN). Segment
numbers depend on the machine.

**Test 131. Make subsystems and segments from files.** As SYSTEM:
1. `DUMP-REENTRANT BSB 0 0 (SYSTEM)BACKUP-SYSTEM-B` (a :BPUN). Real (the same file, named
   BACKUP-SYSTEM-B there): an empty line and `@`; LIST-REENTRANT then has a new line with start `0B`,
   restart `0B`, a new segment number and the name; the segment is 64 pages. sintranx m19: `@`, and
   LIST-REENTRANT shows `              0B      0B    213B   BSB`. The listing agrees; whether sintranx prints the empty line before `@` and whether its segment is 64 pages were not checked.
2. `DUMP-REENTRANT DRQ` (no other parameters). Real: `START ADDRESS (OCT): `, `RESTART ADDRESS (OCT): `,
   `FILE NAME:` (no question for a segment name), then `@`; LIST-REENTRANT shows `0B 0B` and the name.
   sintranx m19: `DUMP-REENTRANT: not done: DUMP-REENTRANT with a parameter missing (its questions are not
   built)` and `@`. Different.
3. `DUMP-REENTRANT DR2 5 6 (SYSTEM)RONNY DRS2` (with a segment name). Real (with the probe file DRA):
   `@`, listed `5B 6B` and the name. sintranx m19 with `(SYSTEM)RONNY:BPUN` from the test root:
   `DUMP-REENTRANT: not done: a :BPUN that ends inside its block or before its checksum (not measured)`.
   Real with the same RONNY:BPUN (md5 937f5109c16c6550de14f7f48db5c376, boot 196): `END OF FILE`, then
   `ERROR DETECTED BY RT-LOADER IN BUILDING SEGMENT`; LIST-REENTRANT before and after is the same, and `DR2`
   then gives `NO SUCH FILE NAME`. Different in the words: both refuse the file, but sintranx does not say
   END OF FILE.
4. `LOAD-REENTRANT-SEGMENT (SYSTEM)DS-SEG1-D04 DS1D`. Real (on a pack where DS1D did not exist): an empty
   line and `@`; `ndtool --segments` afterwards lists `132 DS1D` (56 pages). sintranx m19 with the test
   root's `(NOTIS)DS-SEG1-D04`: `LOAD-REENTRANT-SEGMENT: not done: LOAD-REENTRANT-SEGMENT to segment name
   DS1D, which a segment has (not measured)`: the test root already has a segment DS1D.
5. A name already used: real SINTRAN III (boot 189) answers `SEGMENT NAME ALREADY DEFINED` and
   `ERROR DETECTED BY RT-LOADER IN BUILDING SEGMENT`. sintranx m19 stops by name (step 4). Different. The other
   cases of boots 189 and 190 are on the page [LOAD-REENTRANT-SEGMENT](LOAD-REENTRANT-SEGMENT.md).

## LIST- commands (commands, no page)

Each step quotes what real SINTRAN III printed on lane 2 (SINTRAN III VSX/500 L on nd100x, the base pack
ND5000.IMG, as SYSTEM), with the measurement page in brackets, then what sintranx m19 printed on its test
root, and whether they differ. The lists hold what is on each machine, so only the form can be compared
where the contents differ.

**Test 132. LIST- commands at the @ prompt.** As SYSTEM:
1. `LIST-USERS ,TERMINAL`. Real: `USER 0 : PACK-ONE:SYSTEM` to `USER 9 : PACK-ONE:UETEST`, one a line, no
   empty line before (ue-installer-commands-lane2-2026-12-21.md). sintranx: `USER 0 : PACK-ONE:SYSTEM`,
   `USER 1 : PACK-ONE:FLOPPY-USER` and on, the same form.
2. `LIST-DIRECTORIES-ENTERED,,TERMINAL`. Real: two empty lines, `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE`,
   one line for each entered floppy (`DIR INDEX 40 : FLOPPY-DISC-1 UNIT 0 : 210691D04-XX-01D`), `@` (boots
   129 and 161). sintranx: two empty lines, `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE`, `@` (no floppy
   entered). The same form.
3. `LIST-OPEN-FILES,,`. Real: an empty line and `FILE NUMBER 000100 : (PACK-ONE:SCRATCH)SCRATCH01:DATA;1`
   (215b-lane2-2026-12-17.md). sintranx: two empty lines and `@`, no file. Different: on lane 2 the scratch
   file was open; real SINTRAN III lists the same file as the first command after log-in, before any program has run
   (boot 197), so it is open from log-in; ndmonlib BUGS M231.
4. `LIST-RTOPEN-FILES TERMINAL`. Real: either `FILE NUMBER 000100 : (PACK-ONE:SYSTEM)PMA-ERS-BUFFER:DATA;1`
   (PROMAN's file, shortly after the start) or two empty lines and no file line, later in the session
   (ue-installer-commands-lane2-2026-12-21.md). sintranx: two empty lines and `@`. The same as the later case.
5. `LIST-BATCH-PROCESS`. Real: an empty line, `      1 IDLE,    NO USER LOGGED IN`, then `      2 PASSIVE`,
   `      3 PASSIVE` ... (batch-and-initial-commands-lane2-2026-12-09.md). sintranx: the same lines for
   processes 1 to 5, an empty line and `@`. The same form; the number of processes was not compared.
6. `LIST-BATCH-QUEUE 1`. Real: `EMPTY` (ue-installer-commands-lane2-2026-12-21.md). sintranx: `EMPTY`, `@`.
   The same.
7. `LIST-INITIAL-COMMANDS`, then `TERMINAL` at `OUTPUT FILE:`. Real: an empty line and the pack's four
   initial commands, one a line (batch-and-initial-commands-lane2-2026-12-09.md). sintranx: an empty line,
   `BATCH`, `APPEND-BATCH 1 (SYSTEM)LOAD-MODE:BATC SYSTEM-OUTPUT-1`, `@`: the test root has two. The same form.
8. `LIST-RT-ACCOUNT`. Real: an empty line, `ACCOUNTING ERROR: FILE SYSTEM ERROR:`, `NO SUCH FILE NAME`, an
   empty line (same page). sintranx: the same, then `@`.
9. `LIST-SERVERS`, then `TERMINAL`. Real: the heading `    INDEX   START-CODE    PROGRAM    VERSION` and
   the servers NKSERV, NKNAME, PROMAN, EVMESG, BOPCOM, MTSERV (same page). sintranx: the heading, an empty
   line and `@`, no server. Different, but these are XMSG servers, and XMSG is parked in sintranx: no bug.
10. `LIST-TERMINATION-HANDLING B`, then RETURN at `OUTPUT FILE:`. Real, with nothing defined: CR LF CR LF
    `NO TERMINATION DEFINED!` CR LF CR LF (termination-handling-lane2-2026-12-20.md). sintranx: the echo of the
    RETURN, two empty lines, `NO TERMINATION DEFINED!`, an empty line and `@`. The same.
11. `LIST-FRIENDS ,,`. Real, on a pack where SYSTEM has a friend: `FRIEND 0 : RT`, `ACCESS : READ, WRITE,
    APPEND, COMMON` (create-file-friend-access-lane2-2026-12-20.md). sintranx: `@` only; the test root's
    SYSTEM has no friend recorded, so this is not compared.
12. `LIST-RT-DESCRIPTION`: (to be filled in from boot 191, row LRTD1).

Not in this test: LIST-FILES (test 128), LIST-REENTRANT (test 131), and LIST-TIME-QUEUE and LIST-RT-PROGRAMS.
On real SINTRAN III (boot 197) LIST-TIME-QUEUE lists nine RT programs, one per line (RTSLI, TIMRT, MTSERV,
BPTMP, PROMAN, XMFIDO, BOPCOM, NKNAME, NKSERV), then an empty line and `@`; LIST-RT-PROGRAMS asks
`OUTPUT FILE:`. `LIST-RT-PROGRAMS TERMINAL` (boot 231) prints a header line
(`NAME  RT-DESC  PRIOR STATUS    P-REG  T.LEFT  INTERV   ACTUAL SEGM`), an empty line, 110 lines, one per RT
program with its state (READY, PASSIVE, IO-WAIT, RTWAIT), an empty line and `@`. The 110 are 71 built-in programs
(DUMMY to DMASL, with TIMRT, XROUT, PROMAN and the rest), BAK01 to BAK34 and BCH01 to BCH05. sintranx prints the
same header, empty lines and layout, but a different list: 103 lines, BAK01 to BAK99 and DSDS, DSBS, IDMS, IDTS, all
with P-REG 0B; no built-in programs and no BCH. Different; the choice is plan question Q126. In sintranx, LIST-TIME-QUEUE prints two empty lines and `@`, and
LIST-RT-PROGRAMS asks `OUTPUT FILE:`.

## Five programs that start and end at once (programs, no page)

Real SINTRAN III is lane 2 (SINTRAN III VSX/500 L on nd100x). The records:
- ZSB0001, PC-FT-B00 and XIN0001U-A00: `docs/measurements/ue-installer-commands-lane2-2026-12-21.md` section 5.34,
  one boot each, as SYSTEM, typed as `(UTILITY)NAME`: the name, 15 s, HELP, 4 s, ESCAPE, 20 s.
- FONTLOAD: `docs/measurements/escape-user-break-lane2-2026-12-20.md`, as SYSTEM: the name, 25 s, ESCAPE, 20 s,
  ESCAPE.
- BM-FILERE-B02: the same page as ZSB0001, the round 46 table, one boot, as the row's user, typed as `ND NAME`.

Each step below gives what that record shows and what sintranx printed with the same typing. Anything seen on only
one of the two is marked NOT VALIDATED.

**Test 133. ZSB0001.** As SYSTEM, type `(UTILITY)ZSB0001`, wait 15 s.
- Real: ` ZSB0001> Error in read`, `END OF FILE`, `USER BREAK AT    3616B`, `@`. HELP then gets `COMMAND:`.
- sintranx (as SYSTEM and as UTILITY): an empty line, `END OF FILE`, an empty line, `USER BREAK AT    3616B`, an
  empty line and `@`. HELP gets `COMMAND:`. The line ` ZSB0001> Error in read` is not on the typing terminal. In
  the round 66 run it went to another terminal. Where it goes on real SINTRAN, and whether real SINTRAN has the same
  empty lines, is NOT VALIDATED: the record keeps the screen without empty lines.
- The program opens `ZSB0001:DATA` (MON 50B) before it ends. Whether real SINTRAN opens the same file is NOT
  VALIDATED: lane 2 has no MON log.

**Test 134. PC-FT-B00.** As SYSTEM, type `(UTILITY)PC-FT-B00`.
- Real: `NO ROUTINEERROR HANDLER, ERRETURN=041677B`, `@`. HELP gets `COMMAND:`.
- sintranx (as SYSTEM and as UTILITY): the same two lines. HELP gets `COMMAND:`. The same.

**Test 135. FONTLOAD.** As SYSTEM, type `FONTLOAD`, wait 25 s, press ESCAPE.
- Real: nothing after the name; at ESCAPE `USER BREAK AT    2176B` and `@`. A second ESCAPE gives `@`.
- sintranx: nothing after the name, and the program waits for a line. In this run HELP was typed before ESCAPE: the
  program took it as its line and printed `NO SUCH FILE NAME`, then the Swedish note on starting the Xerox printer
  and `Sl} p} RETURN f|r att forts{tta.` ("press RETURN to go on"). ESCAPE then gave `USER BREAK AT   32100B` and
  `@`.
- Different: the address after USER BREAK AT (2176B on real SINTRAN, 32100B on sintranx). The address is the
  subject of `docs/measurements/escape-user-break-lane2-2026-12-20.md`. What real SINTRAN prints after a typed line
  is NOT VALIDATED: the record types no line.

**Test 136. XIN0001U-A00.** As SYSTEM, type `(UTILITY)XIN0001U-A00`, wait 15 s.
- Real: `Available terminal types are:` and the list (`2: Teletype ASR 33`, `3: Tandberg TDV 2115`, `6: DEC VT100 (80
  columns)`, `53: Tandberg TDV 2...`); HELP gets the same list again; ESCAPE gives `USER BREAK AT   72477B` and `@`.
- sintranx (as SYSTEM and as UTILITY): terminal set-up bytes, then ` Fel     39 i ReadFile : No such user name in
  main directory` and `@`. HELP gets `COMMAND:`. ESCAPE gets nothing.
- Different: real SINTRAN shows the terminal-type list, sintranx stops on a ReadFile error ("Fel" is Swedish for
  "error").
- Why, from the sintranx MON log: the program first opens `DDBTABLES-E:VTM`, which the test root holds as
  `(SYSTEM)DDBTABLES-E:VTM`, so it takes the terminal type from it. It then opens `(SUPERVISOR)XIN0001L:DATA` and
  gets error 47B (39), "No such user name in main directory". User SUPERVISOR is on neither base8 (`ndtool -u`: nine
  users) nor the test root. base8 has `DDBTABLES-C11`, `-D11`, `-E11` and `-G06`, not `DDBTABLES-E`, which would
  explain why real SINTRAN asks for the terminal type instead and never reaches the SUPERVISOR open. That reason is
  NOT VALIDATED: lane 2 has no MON log of this run.

**Test 137. BM-FILERE-B02.** Type `ND (BACKUP-MANAGER)BM-FILERE-B02` as SYSTEM, and `BM-FILERE-B02` as
BACKUP-MANAGER.
- Real (round 46 record): `FREE SEGMENT NOT FOUND` for its segment file. The record keeps no more of the screen;
  it was typed as the row's user, BACKUP-MANAGER (the table's heading).
- sintranx as SYSTEM with `ND (BACKUP-MANAGER)BM-FILERE-B02`: two empty lines, `NOT READ ACCESS`, an empty line and
  `@`.
- sintranx as BACKUP-MANAGER with `BM-FILERE-B02`: screen set-up, `You have to be logged in as user SYSTEM on the
  local computer to run this program.`, `EXIT Backup Manager FileRestore` and `@`.
- Different: real SINTRAN stops at loading (FREE SEGMENT NOT FOUND); sintranx loads it and the program refuses the
  user. Whether real SINTRAN still says FREE SEGMENT NOT FOUND on today's base pack is NOT VALIDATED: the record is
  from round 46.
  A fresh lane-2 run is row `tools/image/lane2-commands/DOCBM1.cmds` (as BACKUP-MANAGER, with the :DOM and its
  :SEG put).

## PLANC-500 with a file and a typed line - [page](PLANC-500-G00.md)

**Test 138. PLANC-500-G00, LINKER-B01 and a run of APPQ5.** As SYSTEM, put `APPQ5:PLNC`
(`tools/image/nd500-probes/APPQ5.PLNC`; the run below used the copy with CR LF and even parity, md5
4323385236be5cff419c87e3385b898e). Type, waiting for each prompt:
1. `ND-500-MONITOR`, `LOAD-CONTROL-STORE,,,,`, `START-SWAPPER`, `EXIT`. sintranx: `ND-500/5000 MONITOR  Version J04
   88. 6.16 / 88. 8.17`, the `ND-5000:` prompt after each, then `@`.
2. `CREATE-FILE APPQ5D:DATA,0`: `@`.
3. `PLANC-500-G00`, `COMPILE APPQ5:PLNC,"APPQ5:LIST","APPQ5:NRF"`, `EXIT`. sintranx: `- ND-500 PLANC COMPILER - JUNE
   9, 1986   VERSION G`, `31 LINES COMPILED.       0 DIAGNOSTICS.` (after COMPILE and again after EXIT), `@`.
4. `SET-TERMINAL-TYPE ,2`, `LINKER-B01`, `OPEN-DOMAIN "APPQ5"`, `LOAD APPQ5`, `CLOSE`, `EXIT`. sintranx: the linker
   banner, `Program:.......1424B P01   Data:..........3414B D01` after LOAD; after CLOSE `PLANC Auto Job  -  Link/load
   part.`, `SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY`, `PLANC-LIB-F00`, `Program:.......6736B P01
   Data:..........3714B D01`; `@` after EXIT.
5. `APPQ5`, then at `NAME?` type `RONNY HELLO`. Real (plan page, Phase 3 table, 2026-12-22): `A=  12 B=  34 S=   46
   C=   415 Q=   138`, `N=[RONNY HELLO         ]`. sintranx: the same two lines, an empty line and `@`. The same.
   Different: the echo of the typed line. sintranx sends back `RONNY HELLO`, then a CR with no LF, so `A=` is written
   over the start of that line. The plan page says real SINTRAN echoes the line; the exact bytes it sends at the end
   are NOT VALIDATED: the 22 December transcript is gone, and lane-2 row MLA-Q5ECHO (boot 279) records them.
- Steps 1 to 4 were not compared with real SINTRAN for this program: the real record keeps only the run's output.

## LOAD-REENTRANT-SEGMENT and LIST-SEGMENT dialogue - [LOAD-REENTRANT-SEGMENT](LOAD-REENTRANT-SEGMENT.md), [LIST-SEGMENT](LIST-SEGMENT.md)

**Test 139. Load two segments by dialogue and list them. Waits on Q127.** As SYSTEM, copy `(SYSTEM)CLEAR-DEVICE:PROG`
to `(SYSTEM)LRP:PROG`. Real results from boot 209 (base8).
1. `LOAD-REENTRANT-SEGMENT (SYSTEM)LRP`. Real: `SEGMENT NAME: `; type `LRSI`: an empty line and `@`.
2. `LOAD-REENTRANT-SEGMENT`. Real: `FILE NAME:`; type `(SYSTEM)LRP`: `SEGMENT NAME: `; type `LRSJ`: an empty line, `@`.
3. `LIST-SEGMENT LRSI`. Real: an empty line, `FIRST PAGE:       110B LENGTH:          7B`, `SEGMENT FILE:       0B
   MASS. ADR:   17763B`, `WPM RPM FPM `, `DEMAND REE-SUB OK`, an empty line, `@`.
4. `LIST-SEGMENT LRSJ`. Real: the same, with `MASS. ADR:   17772B`.
5. `LIST-REENTRANT`. Real: the same lines as before the test; LRSI and LRSJ are not listed.
- sintranx m23: steps 1 and 2 stop by name (`LOAD-REENTRANT-SEGMENT: not done: ... without its file or segment
  name`), so the answers become new commands; steps 3 and 4 stop by name (`LIST-SEGMENT: not done: ... SINTRAN's own
  segment table, not kept here`). Different. The test is rerun when Q127 is decided.

**Test 140. INST-BASY-I05 with no floppy, both answers.** As SYSTEM, no floppy entered. The install page is
[Backup-System I05 from floppy](https://retrocorelabs.github.io/NDInsight/Installation/Software/ND-210337/ND-210337I05/INSTALL-FROM-FLOPPY/). Real results from boots 98 and 136 (base8).
1. `INST-BASY-I05`. Real: `<< Installation of Backup-System  version I >>`, `Wait.....`, three `Undefined variable
   referenced` lines (floppy_2S, floppy_3S, mode_file), `Checking resources on user SYSTEM....`, `OK!`, and the
   question `>> User SYSTEM, UTILITY and BPUN will be checked (Y/N): `.
2. Type `N`. Real: two more `Undefined variable referenced` lines, then `>> BACKUP-SERV-:PROG copied to (default:
   UTILITY) : `.
3. Press ESC. Real: `>> You have typed ESCAPE, and the program will be aborted.`, three more lines, two `Undefined
   variable referenced` lines, `>> with the command: @(210337:FLOPPY-USER)INST-BASY-`, an empty line, `@`.
4. Run it again and type `Y` at the first question. Real: `--> Wait approx. 1 - 2 min.`, then the question of step 2;
   ESC gives the text of step 3.
5. `SET-FIL-ACC (BPUN)BACKUP-E:BPUN RWD,RWD,RWD`, then `LIST-FILES (BPUN)BACKUP,TERMINAL`. Real: `NO SUCH FILE NAME`,
   then nothing before `@`.
- sintranx m23: steps 1 to 4 the same, every byte. Step 5 gives `NO SPACE IN DEFAULT DIRECTORIES` twice. Different.
  The test root has a user BPUN with 0 pages and base8 has none; whether that is the cause is not validated.

**Test 141. INSTALL-ADA-A00 up to its user check.** As SYSTEM, no user ADA-COMMON. The install page is
[ND-Ada A00 from floppy](https://retrocorelabs.github.io/NDInsight/Installation/Software/ND-10745/ND-10745A00/INSTALL-FROM-FLOPPY/). Real text from boot 214 (base8, started from
the floppy by its full name, ADA-COMMON made first).
1. `INSTALL-ADA-A00`. Real: `IMPORTANT NOTE:` and its ten lines, then `Type "CR" to continue, or "ABORT" to abort
   the installation : `.
2. Press RETURN. Real: `*    INSTALLATION OF ND-ADA VERSION A00  ` with the date and time, then `Checking ADA-COMMON
   is correctly set up`. With no ADA-COMMON the install page records `There is no user ADA-COMMON` and `@`.
- sintranx m23: step 1 the same, every byte; step 2 the banner, the check line, `There is no user ADA-COMMON`, `@`.
  Same.

**Test 142. INSTALL-UNIQ with no floppy.** As SYSTEM, no floppy entered. The page is
[INSTALL-UNIQ](https://retrocorelabs.github.io/NDInsight/Installation/Software/ND-210729/ND-210729C06/INSTALL-UNIQ/). Real results from boot 98 (base8).
1. `INSTALL-UNIQ`. Real: `Illegal user name`, four more error lines from the installer's command language, the
   DIALOG-SYS box, the list of entered directories (`DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE`), and
   `Directory name /Main directory/ : `.
2. Press ESC. Real: `>> ESCAPE <<`, `Exit from INSTALL before ending`, `You will need to run INSTALL:PROG again to
   complete process`, `@`.
- sintranx m23: the same, every byte. Same.

**Test 143. UE-INST-C07 with no floppy.** As SYSTEM. The install page is
[NOTIS-WP N08 UE error messages](https://retrocorelabs.github.io/NDInsight/Installation/Software/ND-10079/ND-210079N08/INSTALL-FROM-FLOPPY/). Real results from boots 161,
178 and 222 (base8, floppy 210079N08-SW-02D entered); real SINTRAN without the floppy is not measured.
1. `UE-INST-C07`, then RETURN. Real (floppy entered): the banner `Installation of UE-ERMSG files from floppy` with
   the date, the warning text, two `Undefined variable referenced` lines, `Copying the UE-ERMSG-SW-C file.....`, the
   closing text, `@`.
- sintranx m23, no floppy: the banner and warning text the same, every byte, then `The correct directory is not
  entered.`, an `Undefined variable referenced` line for `@RELEASE-DIRECTORY <cpu>`, `DIRECTORY NAME: `, `@`. Not like
  for like; run it again with the floppy when sintranx can enter one.

Tests 129, 130 and 132 on build m23 (md5 4aa52e02b386bc2d3c48e92b182f4761), as SYSTEM, one session:
- Test 129: steps 1 and 3 to 5 the same as before. The OUT OF column is the minutes since log-in: on m24 (md5
  d79212d75e6279ec9f38460a4e2f3e46) it is 0 for every terminal 3 seconds after log-in and 2 after 156 seconds. So
  test 129 is SAME; wait about 2.5 minutes after log-in before step 1 if the column is to be compared.
- Test 130: steps 1 to 5 and 7 the same as before; step 6 not run (no floppy).
- Test 132: steps 1 to 11 the same as before. One change: `LIST-TIME-QUEUE` now stops by name (`LIST-TIME-QUEUE: not
  done: LIST-TIME-QUEUE with no program in the time queue (SINTRAN's own programs are not run here)`); before m23 it
  printed two empty lines. Different from real (nine RT programs).
- Test 132 step 12, `LIST-RT-DESCRIPTION`. Real (boot 191): `LIST-RT-DESCRIPTION XMFIDO` prints an empty line, the
  time-queue line (`IN TIME QUEUE, TIME LEFT:    58 SECS`), the state line, the SEGMENTS / INITIAL / ACTUAL block,
  `START ADDRESS:`, `ND-100 CPU TIME USED:`, the eight registers, two empty lines, `@`. `LIST-RT-DESCRIPTION XMF` (a
  part of a name) gives `ILLEGAL PARAMETER`; the bare command asks `RT-PROGRAM (NAME OR ADDRESS (OCT)): `. m23: every
  name (XMFIDO, DUMMY, BAK01) gives an empty line, `ILLEGAL PARAMETER`, an empty line, `@`; the bare command asks the
  same question, then `ILLEGAL PARAMETER` for BAK01. Different, even for BAK01, which m23's LIST-RT-PROGRAMS lists.

**Test 144. The other LIST- commands.** As SYSTEM. Real results from boots 192 and 211 (base8).
1. `LIST-TITLE`. Real: an empty line, ` SINTRAN III - VSX/500 L`, the title line, an empty line, `STANDARD
   CONFIGURATION:    B`, the generation, revision, CPU type, CPU number and GENERATED lines, `@`. `LIST-TITLE X`
   prints the same.
2. `LIST-EXECUTION-QUEUE`. Real: RTRFA, XROUT, 5SWAP, BAK01, ERS3WD, BCH01, DUMMY, one a line, an empty line, `@`.
3. `LIST-SPOOLING-QUEUE`, RETURN. Real: `PERIPHERAL FILE NAME: `, then two empty lines, `AMBIGUOUS FILE NAME`, `@`.
4. `LIST-SPOOLING-FORM`, RETURN. Real: the same as step 3.
5. `LIST-REMOTE-QUEUE`, RETURN. Real: `REMOTE COMPUTER: `, two empty lines, `AMBIGUOUS FILE NAME`, an empty line, `@`.
6. `LIST-DEVICE TERMINAL`. Real: an empty line, `ILLEGAL PARAMETER`, an empty line, `@`. `LIST-DEVICE 1,1` and
   `LIST-DEVICE 1,0`: `RESERVED BY: BAK01`, an empty line, `@`. The bare command asks `LOGICAL UNIT NUMBER: ` and
   `INPUT/OUTPUT(0 OR 1): `; with 1 and 1 it prints `RESERVED BY: BAK01`.
7. `LIST-ALL-OPEN-FILES`, RETURN at `DIRECTORY NAME: `, `TERMINAL` at `OUTPUT FILE: `. Real: an empty line, `Term no
   1:     (PACK-ONE:SCRATCH)SCRATCH01:DATA;1`, two empty lines, `@`. `LIST-ALL-OPEN-FILES SYSTEM,TERMINAL`: two empty
   lines, `@`.
8. `LIST-DEFAULT-SUBSYSTEM`, `LIST-DEVICE-FUNCTIONS` and `LIST-MASS-STORAGE-UNITS`: each asks `OUTPUT FILE: `
   (LIST-DEVICE-FUNCTIONS asks `COMMAND: ` first). Their answers are not recorded cleanly yet: lane-2 row DOCLS1.
- sintranx m23: steps 3, 4 and 5 the same, byte for byte. Steps 1 and 2 stop by name (`LIST-TITLE: not done: ... the
  system's title block is not kept here`, `LIST-EXECUTION-QUEUE: not done: ... SINTRAN's execution queue is not kept
  here`). Steps 6, 7 and 8 print `<NAME>: not in sintranx yet`. Different.
