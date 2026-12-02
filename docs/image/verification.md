# ND-PLANC.IMG - proof that it works

Run 2026-12-02 on the WSL side with `tools/image/verify-nd-planc-img.sh` (nd100x c5f197b), on the image `tools/image/make-nd-planc-img.sh` had just built with the
NDInsight repository and the PLANC-100 I01 files given.

The script copies the image, boots the COPY under nd100x with the machine in `machine.ini`
(an ND-120/CX with shared memory, the octobus card and one ND-5000 CPU), types at the console
through a pipe and writes down everything the machine answers. Section 2 below is that file,
`verify/transcript.txt`, whole and unchanged. A line in square brackets is a note the script
wrote; everything else is console text.

## 1. Result

| step | what | result |
|---|---|---|
| 1 | boot SINTRAN III, log in as user PLANC | works |
| 2 | ND-100: PLANC-100 F banner, compile, load with BRF-LINKER and `PLANC-1BANK-F00`, run | works: `HELLO FROM PLANC-100 ...` |
| 3 | ND-100: a `MONITOR_CALL` program with `MON-CALL-NAMES-A` and `MON-CALL-1B-A00` | works: `MC` |
| 4 | ND-100: `PLANC-100-I01`, the reentrant program: `LIST-REENTRANT`, banner, compile, load with `PLANC-1BANK-I01`, run | works: `HELLO FROM PLANC-100 ...` |
| 5 | ND-500: user SYSTEM gives `START-SWAPPER`; the swap file and the standard domains are listed | works |
| 6 | ND-500: PLANC-500 G banner, compile, link with the ND Linker B01, run with `ND HELLO500` | works: `HELLO FROM PLANC-500 ...` |
| 7 | ND-500: `PLACE-DOMAIN HELLO500` and `RUN` in the ND-500 monitor | works: `HELLO FROM PLANC-500 ...` |
| 8 | ND-500: a `MONITOR_CALL` program; the linker job of user PLANC loads `MON-CALL-LIB-A00` | works: `MC` |

Things to know when reading the transcript:

- The date is 16 December 1988 in every run: it is the pack's own clock.
- `ERS3WD version B00 has started` is the last line the pack prints by itself after a boot.
- The summary line of both compilers comes twice, after `COMPILE` and again at `EXIT`.
- `LIST-ENTRIES-UNDEFINED` in the BRF linker prints nothing when every entry is defined.
- The ND Linker asks for a terminal type the first time after a boot (none is set for the
  console). The script answers `2`, the Teletype: plain lines. With that type the linker does
  not show what is typed, so the script notes each typed line. The second time (step 8) it
  does not ask, and it shows the typed lines.
- `CLOSE` in the ND Linker runs the PLANC job file; step 8 can only link because the job file
  of user PLANC loads `MON-CALL-LIB-A00` (the one on SYSTEM loads `PLANC-LIB` alone).
- The emulator is stopped by the two PIDs written in the first lines of the transcript; its
  last line says both are gone.

## 2. The transcript

```
==== 1. boot SINTRAN III, log in as PLANC ====
started: timeout PID 1815488, nd100x PID 1815494

BATCH NUMBER =      1
1988.12.16 09:34:03 ** XROUT: XMSG version M00 (88.03.25) started **

 09.34.06     16 DECEMBER   1988
 SINTRAN III - VSX/500 L
--- RETROCORE EMULATED L ---

 STANDARD CONFIGURATION:    B
 GENERATION (WORK MODE NO.):      7B
 REVISION (PATCH FILE NO.):       0B
 CPU TYPE:      110
 CPU NUMBER:    100
 GENERATED:   09.34.00     16 DECEMBER   1988
SINTRAN III RUNNING -

PAGES FOR SWAPPING:  13206B

 
INFO    * 1170B:15B * ERS3WD
          ERS3WD version B00 has started

WARNING * 1050B:35B * 1988-12-16 09:34:09 * PROMAN.113127B
          Processor Manager - PROMAN
          No domino controllers found in system

INFO    * 1012B:0B * 1988-12-16 09:34:13 * MTSERV.30212B
          MTAD Server
          MTAD server initiated and started
PLANC
PASSWORD: 
OK
@

==== 2. ND-100: PLANC-100 F - banner, compile, load with PLANC-1BANK-F00, run ====
PLANC-100-F00
- ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F
*
COMPILE HELLO100:PLNC,"HELLO100:LIST","HELLO100"
      9 LINES COMPILED.       0 DIAGNOSTICS.

*
EXIT
      9 LINES COMPILED.       0 DIAGNOSTICS.

@
BRF-LINKER-C01
- BRF Linker -  210721C01
Brl: 
PROGRAM-FILE "HELLO100"
Brl: 
LOAD HELLO100
FREE: P 000536-177777                                     
Brl: 
LIBRARY-MODE ON
Brl: 
LOAD PLANC-1BANK-F00
PLANC-1BANK-F00 
FREE: P 002110-177777                                     
Brl: 
LIST-ENTRIES-UNDEFINED
Brl: 
EXIT

@
HELLO100
HELLO FROM PLANC-100 ...
@

==== 3. ND-100: a MONITOR_CALL program - MON-CALL-NAMES-A, MON-CALL-1B-A00 ====
PLANC-100-F00
- ND-100 PLANC COMPILER - APRIL 18, 1985   VERSION F
*
COMPILE MCALL100:PLNC,"MCALL100:LIST","MCALL100"
     13 LINES COMPILED.       0 DIAGNOSTICS.

*
EXIT
     13 LINES COMPILED.       0 DIAGNOSTICS.

@
BRF-LINKER-C01
- BRF Linker -  210721C01
Brl: 
PROGRAM-FILE "MCALL100"
Brl: 
LOAD MCALL100
FREE: P 000543-177777                                     
Brl: 
LIBRARY-MODE ON
Brl: 
LOAD MON-CALL-1B-A00
FREE: P 004056-177777                                     
Brl: 
LOAD PLANC-1BANK-F00
PLANC-1BANK-F00 
FREE: P 004600-177777                                     
Brl: 
LIST-ENTRIES-UNDEFINED
Brl: 
EXIT

@
MCALL100
MC
@

==== 4. ND-100: PLANC-100-I01 - LIST-REENTRANT, banner, compile, load with PLANC-1BANK-I01, run ====
LIST-REENTRANT
           START RESTART SEGMENT   NAME
        ND-500 STANDARD DOMAIN:    CAT-CAT5-B
        ND-500 STANDARD DOMAIN:    NC-A
              0B      1B    130B   BACKUP-SYSTEM-I
        ND-500 STANDARD DOMAIN:    PLANC-500
        ND-500 STANDARD DOMAIN:    LINKER
              0B      1B    132B   PLANC-100-I01

@
PLANC-100-I01
- ND-100 Planc Compiler - July 22, 1988   Version I
*
COMPILE HELLO100:PLNC,"HELLOI:LIST","HELLOI"
      8 Lines compiled.  No diagnostics.
*
EXIT
      8 Lines compiled.  No diagnostics.
@
BRF-LINKER-C01
- BRF Linker -  210721C01
Brl: 
PROGRAM-FILE "HELLOI"
Brl: 
LOAD HELLOI
FREE: P 000536-177777                                     
Brl: 
LIBRARY-MODE ON
Brl: 
LOAD PLANC-1BANK-I01
PLANC-1BANK-I01 
FREE: P 002100-177777                                     
Brl: 
LIST-ENTRIES-UNDEFINED
Brl: 
EXIT

@
HELLOI
HELLO FROM PLANC-100 ...
@

==== 5. ND-500: user SYSTEM starts the swapper (START-SWAPPER in the ND-500 monitor) ====
LOGOUT
 09.34.54     16 DECEMBER   1988
--EXIT--

SYSTEM
PASSWORD: 
OK
@
ND
ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17
ND-5000: 
START-SWAPPER

ND-5000: 
LIST-SWAP-FILE-INFO 0


Swap file number:............ 0
Swap file name:.............. (PACK-ONE:SYSTEM)SWAP-FILE:DATA;1
Mass storage addr:........... 104044B
Size in pages:............... 3720B
Directory base addr.:........ 0B
Logical device number:....... 1100B
Drive number:................ 0B
No. of swap file parts:...... 1B
Greatest free swap file part: 3720B pages
Swap file parts:

Swap File  Status    Mass storage          Size  Phys.seg
part no.             address                     no.

    1B     free           104044B         3720B

ND-5000: 
LIST-STANDARD-DOMAINS


CAT-CAT5-B          (Standard domain is initialized)
    Program segment   1 : (PACK-ONE:SYSTEM)CAT-CAT5-B06:DOM;1
    Data    segment   1 : (PACK-ONE:SYSTEM)CAT-CAT5-B06:DOM;1

NC-A                (Standard domain is initialized)
    Program segment   1 : (PACK-ONE:SYSTEM)NC-A06:DOM;1
    Data    segment   1 : (PACK-ONE:SYSTEM)NC-A06:DOM;1

PLANC-500           (Standard domain is initialized)
    Program segment   1 : (PACK-ONE:SYSTEM)PLANC-500-G00:DOM;1
    Data    segment   1 : (PACK-ONE:SYSTEM)PLANC-500-G00:DOM;1

LINKER              (Standard domain is initialized)
    Program segment  22 : (PACK-ONE:SYSTEM)LINKER-B01:DOM;1
    Data    segment  22 : (PACK-ONE:SYSTEM)LINKER-B01:DOM;1
ND-5000: 
EXIT

@
LOGOUT
 09.35.00     16 DECEMBER   1988
--EXIT--

PLANC
PASSWORD: 
OK
@

==== 6. ND-500: PLANC-500 G - banner, compile, link with the ND Linker, run (as PLANC) ====
ND PLANC-500
- ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G
*
LIST ON
*
OPTION OBLIST ON
*
COMPILE HELLO500:PLNC,"HELLO500:LIST","HELLO500:NRF"
      9 LINES COMPILED.       0 DIAGNOSTICS.

*
EXIT
      9 LINES COMPILED.       0 DIAGNOSTICS.

@
ND LINKER
Terminal type 000 is unknown.
Available terminal types are:

  2: Teletype ASR 33                     3: Tandberg TDV 2115                 
  6: DEC VT100 (80 columns)             53: Tandberg TDV 2200/9 ND-NOTIS      
 80: Tandberg TDV 2200/9 ND-NET         83: Tandberg TDV 2200/9 V2 ND-NOTIS   
 90: Tandberg TDV 2200/9S ND-NET        93: Tandberg TDV 2200/9S ND-NOTIS     
100: Tandberg TDV 2200/9S 25 ND-NET    103: Tandberg TDV 2200/9S 25 ND-NOTIS  
106: Nokia ND-Display Terminal 301     110: Tandberg TDV 1200/1 ND-NET        
113: Tandberg TDV 1200/1 ND-NOTIS      121: Wordplex 80/90                    
131: DEC VT220 (Multinational mode)    132: DEC VT220 (National mode)         
134: DEC VT100 (132 columns)           135: ANSI Standard Terminal            

What is your terminal type?  
[typed: 2]
2

- ND LINKER, Version B01            10. January   1989  Time:  0:00 -
- NDL entered:                Date: 16. December  1988  Time: 09:35 -
NDL: 
NDL: SET-ADVANCED-MODE
NDL(ADV): 
[typed: OPEN-DOMAIN "HELLO500"]

NDL(ADV): 
[typed: LOAD HELLO500]

Program:.........64B P01   Data:..........2354B D01 
NDL(ADV): 
[typed: CLOSE]

NDL(ADV): 
NDL(ADV): 
[typed: EXIT]


@
ND HELLO500
HELLO FROM PLANC-500 ...
@

==== 7. ND-500: PLACE-DOMAIN and RUN in the ND-500 monitor (as PLANC) ====
ND
ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17
ND-5000: 
PLACE-DOMAIN HELLO500

ND-5000: 
RUN
HELLO FROM PLANC-500 ...
ND-5000: 
EXIT

@

==== 8. ND-500: a MONITOR_CALL program - MON-CALL-NAMES-A, MON-CALL-LIB-A00 through the user's linker job ====
ND PLANC-500
- ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G
*
LIST ON
*
OPTION OBLIST ON
*
COMPILE MCALL500:PLNC,"MCALL500:LIST","MCALL500:NRF"
     13 LINES COMPILED.       0 DIAGNOSTICS.

*
EXIT
     13 LINES COMPILED.       0 DIAGNOSTICS.

@
ND LINKER


- ND LINKER, Version B01            10. January   1989  Time:  0:00 -
- NDL entered:                Date: 16. December  1988  Time: 09:35 -
NDL: 
NDL: SET-ADVANCED-MODE
NDL(ADV): 
[typed: OPEN-DOMAIN "MCALL500"]
OPEN-DOMAIN "MCALL500"
NDL(ADV): 
[typed: LOAD MCALL500]
LOAD MCALL500
Program:........127B P01   Data:..........2300B D01 
NDL(ADV): 
[typed: CLOSE]
CLOSE
NDL(ADV): 
NDL(ADV): 
[typed: EXIT]
EXIT

@
ND MCALL500
MC
@
LIST-FILES (PLANC),,
FILE 0 : (PACK-ONE:PLANC)LINKER-AUTO-PLNC:JOB;1
FILE 1 : (PACK-ONE:PLANC)HELLO100:PLNC;1
FILE 2 : (PACK-ONE:PLANC)HELLO500:PLNC;1
FILE 3 : (PACK-ONE:PLANC)MCALL100:PLNC;1
FILE 4 : (PACK-ONE:PLANC)MCALL500:PLNC;1
FILE 5 : (PACK-ONE:PLANC)HELLO100:LIST;1
FILE 6 : (PACK-ONE:PLANC)HELLO100:BRF;1
FILE 7 : (PACK-ONE:PLANC)HELLO100:PROG;1
FILE 8 : (PACK-ONE:PLANC)MCALL100:LIST;1
FILE 9 : (PACK-ONE:PLANC)MCALL100:BRF;1
FILE 10 : (PACK-ONE:PLANC)MCALL100:PROG;1
FILE 11 : (PACK-ONE:PLANC)HELLOI:LIST;1
FILE 12 : (PACK-ONE:PLANC)HELLOI:BRF;1
FILE 13 : (PACK-ONE:PLANC)HELLOI:PROG;1
FILE 14 : (PACK-ONE:PLANC)HELLO500:LIST;1
FILE 15 : (PACK-ONE:PLANC)HELLO500:NRF;1
FILE 16 : (PACK-ONE:PLANC)HELLO500:DOM;1
FILE 17 : (PACK-ONE:PLANC)MCALL500:LIST;1
FILE 18 : (PACK-ONE:PLANC)MCALL500:NRF;1
FILE 19 : (PACK-ONE:PLANC)MCALL500:DOM;1
@

==== results ====
1 boot and log in as PLANC: ok
2 ND-100 PLANC-100 F: banner, compile, load, run (HELLO FROM PLANC-100 ...): ok
3 ND-100 Monitor Call Package: compile by name, load, run (MC): ok
4 ND-100 PLANC-100-I01: banner, compile, load, run: ok
5 ND-500 swapper started by SYSTEM, swap file listed: ok
6 ND-500 PLANC-500 G: banner, compile, link (ND Linker B01), run (HELLO FROM PLANC-500 ...): ok
7 ND-500 PLACE-DOMAIN and RUN: ok
8 ND-500 Monitor Call Package: compile by name, link, run (MC): ok
stopped PIDs 1815488 1815494: 1815488 gone 1815494 gone
```

## 3. The wrong order: what happens when user PLANC goes first

Measured in a run of its own on a fresh copy of the image, typed by hand through
`tools/image/nd-session.sh` (empty lines taken out). User PLANC starts an ND-500 program
before SYSTEM has started the swapper:

```
PLANC
PASSWORD: 
OK
@ND PLANC-500-G00
> Loading Control Store
Error when loading Control Store.
NOT READ ACCESS
@
```

Then PLANC logs out, SYSTEM logs in on the same boot and starts the same program:

```
SYSTEM
PASSWORD: 
OK
@ND PLANC-500-G00
> Loading Control Store
> Loading Swapper
> Allocating memory - 7342B pages
SWAPPING SPACE NOT AVAILABLE
@
```

In an earlier run of the same order, `LIST-SWAP-FILE-INFO 0` in the monitor then answered
`Swap file not ok`. A new boot cleared it. `ndtool --stat` on the base pack shows why PLANC
is refused: `(SYSTEM)CONTROL-STORE:DATA` and `(SYSTEM)SWAP-FILE:DATA` have `AccessBits PUBLIC :
NONE`. So the rule for this image is: **after every boot user SYSTEM gives `START-SWAPPER` in
the ND-500 monitor first.** In the order of section 2 everything works.

The second run on a fresh copy, SYSTEM first, for comparison:

```
@ND
ND-500/5000 MONITOR  Version J04 88. 6.16 / 88. 8.17
ND-5000: 
START-SWAPPER
> Loading Control Store
> Loading Swapper
> Allocating memory - 7342B pages
ND-5000: 
EXIT
@
ND PLANC-500-G00
- ND-500 PLANC COMPILER - JUNE 9, 1986   VERSION G
*
```

Starting a domain as SYSTEM (`@ND PLANC-500-G00` as the first thing after the boot) brings the
ND-5000 up as well; that was seen on the base pack and on the image before the two runs above.

## 4. A domain needs no description file

Typed by hand as SYSTEM on the copy the verification had used, after a new boot and
`START-SWAPPER`:

```
ND-5000: 
PLACE-DOMAIN (PLANC)HELLO500

ND-5000: 
RUN
HELLO FROM PLANC-500 ...
ND-5000: 
LIST-DOMAIN (PLANC)HELLO500
FILE 11 : (PACK-ONE:PLANC)HELLO500:DOM;1

DESCRIPTION FILE ERROR: (PLANC)DESCRIPTION-FILE
NO SUCH FILE NAME

ND-5000: 
```

User PLANC has no `DESCRIPTION-FILE:DESC`, and the `:DOM` the linker wrote places and runs.

## 5. The standard domains stay over a restart

Step 7 of the build defines `PLANC-500` and `LINKER` and stops the emulator. The verification
then boots a copy of that pack, and `LIST-STANDARD-DOMAINS` in step 5 of the transcript shows
both, beside the two the base pack already had (`CAT-CAT5-B`, `NC-A`). The same was seen once
more after an emulator had been stopped without `LOGOUT`.

## 6. `PLANC-100-B-I01`

Four runs. In each the program printed nothing in the time waited (45 s in three, about two
minutes in the first). ESCAPE afterwards gave no answer in the first two runs and
`USER BREAK AT     304B` with the `@` prompt in the next two. SINTRAN drops an ESCAPE that comes during 323B, and the program
calls 323B without end (`docs/measurements/nd100-compilers-shell-2026-11-30.md` section 27). Why it prints nothing: it has no main program, it is
the second segment of PLANC-100-I01 (the same file, section 26). The image starts the pair as `PLANC-100-I01` now.

## 7. Not run

- No program was linked with the XMSG libraries, the screen libraries, the two-bank
  libraries, `INTERF:NRF` or `COBOL-85-LIB:NRF` on this image. They are on the pack with the
  sums `contents.md` lists.
- Programs that read from the terminal.
- More than one terminal. Everything was typed at the console.
- A CPU setting other than `cpu = ND120CX`. With `cpu = 100` PROMAN prints `Nucleus not started` on the
  console about 90 s after the boot, in the middle of what is typed. One try with `cpu = 110` on a copy ended at log in
  with `NO MAIN DIRECTORY`; it was not followed up.
- `ndtool --fsck` after the pack has been booted. The build runs it before step 7; it reports
  0 errors and the same 6 warnings the untouched base pack gives (2 orphaned blocks and five
  users whose page count is higher than the pages of their files).
- A real ND-5000.

## 8. What was started and stopped

Every emulator in this work was started by `nd-session.sh start`, which writes the PID of the
`timeout` it starts and of the `nd100x` under it into `pids` in the session directory, and
was stopped by `nd-session.sh stop`, which stops those two PIDs and prints whether each is
gone. No process was stopped by name. Other nd100x processes were running on the machine
during the work; none was touched.
