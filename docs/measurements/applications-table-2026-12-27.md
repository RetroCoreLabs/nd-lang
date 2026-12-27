# Applications tried on sintranx, 2026-12-27 (application lane)

One row per application: its written list of uses, the furthest step on sintranx, the stop, and what it waits on.
m31 = sintranx md5 da072f1b (sintranx cdb38eb, nd100x 87b1a90, ndmonlib 80ab8f2). Where a row was not run on m31,
the build it was last run on is named. "Boot n" = a lane-2 boot not yet compared. Evidence is in WSL `~/app-keep`
(application lane) and `~/notis-lane/sx` (NOTIS lane) under the run names given.

| Application | Uses (written list) | Furthest step, build | Stop | Waits on |
|---|---|---|---|---|
| FORTRAN-100 F02 | compile, compile with errors, two modules, run with terminal I/O and a data file, a file named at run time | all uses work, m27; the run-time file name SAME as real (boot 480); m31 against real: compile with errors SAME (boot 490), two modules SAME (boot 489: K= 42, STOP 0, the same sizes) | none | boot 491 (ESC) |
| COBOL-100 H00 (ND-10176H) | compile APPKB, link with COBLIB, run | m32 (run sys-cob32-m32): `COBOL` starts COBOL-100-H00, banner "ND-100 COBOL Compiler - ND-10176H"; COMPILE APPKB:SYMB,0,"APPKB:BRF" ends with "ERROR 24 AT 16062; PRIVILEGED INSTRUCTION", SAME as real (boot 111, the same line and address). The link then has no APPKB:BRF to load, and the test root has no COBLIB:BRF ("COBLIB" NO SUCH FILE NAME). On m16 `COBOL` started an older COBOL ("NORD-10/100 COBOL COMPILER - 203075A"), which compiled, linked and stopped at 144B | none on sintranx: real stops at the same instruction. Why COBOL-100-H00 runs a privileged instruction there (a missing install step?) is not read | the install of COBOL-100-H00 on real (not looked for) |
| COBOL-100 203075A (ND-10176A, floppies ND-10176A-PART1 and PART3) | compile APPKB, link with its own COBLIB, run PAPPKB with APPKO:SYMB | m32 (run sys-cob32a-m32, own root copy): compile and link match the m16 run (BRF-LINKER-C01 "FREE: P 003304-177777" after APPKB, "FREE: P 017342-177777" after COBLIB). PAPPKB opens APPKO:SYMB (50 bytes), writes 1024 words with 144B function 1, sets the size to 49 bytes (73B), closes, opens it again and reads 1024 words with 144B function 0 at byte 0; that read stops by name at P=017044 ("past the end of the file: SINTRAN gives the page's bytes after the end, which this host does not keep"). This is Q103 (Ronny's decision). Real (boot 569, MLA-PAPPKB1B): the same calls (144B A=002344 D=003777 T=76B, return 017045) return P+1 with A=0, and PAPPKB prints N=0001 SQ=000001 to N=0005 SQ=000025, SUM=000385, then @. Boot 571's dump (first 2B at P=016563): buffer 76B-2075B holds the file's 50 bytes, then 999 words of 0. The program wrote zeros past byte 49 with its first 144B, so this run cannot tell "the page's old bytes" from "zeros" (Q103). Seen, meaning not checked: 62B after the reopen still answers 50 bytes (D=62B), not 49. Without APPKO:SYMB in SYSTEM the program ends with "COBOL RUN ERROR IN LINE 21: I/O-ERR, APPKO:SYMB, NO SUCH FILE NAME". | waits on Q103 |
| PLANC-500 G00 | compile, link, run with terminal I/O and a data file, compile with errors, ESC during a compile | all uses work, m27; m31 (run sys-lnk2-m31): two modules compiled, linked with PLANC-LIB and run print K=    42; compile with errors SAME as real (boot 490); ESC during a compile: real ends the run with a normal return and prints N500 USER BREAK (boot 491), m31 stops at 60B function 12B (MON lane low has it). Set-up note: the test root has no SINTRANX/STANDARD-DOMAINS.json, so `ND LINKAGE-LOADER` answers NO SUCH DOMAIN until DEFINE-STANDARD-DOMAIN LINKAGE-LOADER (DOMAIN-USER)LINKAGE-LOAD-H02 is given; real's NLL pack has the name defined | ESC during a compile (60B function 12B) | boot 530 (ESC, with a dump); the two-module link on real (boot 489's link was spoiled by the row's own EXIT) |
| ND C (NC-A06, CAT-CAT5-B06, LINKER-B01) | `NC-A`, `compile HW,"HW","HW"`, EXIT, `ND LINKER-B01` (terminal type 2), OPEN-DOMAIN "HW", LOAD HW, CLOSE, EXIT, `ND HW` prints HELLO WORLD (lane-2 record nc-hello-2026-11-30.md section 1; source tools/image/nd500-probes/HW.C) | m31 (run sys-nc1-m31): `NC-A` stops at once, before its banner. The link alone, from lane 2's compiled HW:NRF (963 bytes, md5 1a453657, from the p19-2026-12-02 pack, run sys-hwl1-m31): LINKER-B01 starts with no terminal-type question, LOAD HW gives Program 155B P01, Data 204B D01; CLOSE runs the auto job (it opens LINKER-AUTO-FORT:JOB, which prints "C Auto Job") with NC-LIB-A06 and CAT-LIB-B06; with the test root's NC-LIB (A06.FROM.890116, md5 aa7c8c02, the one on FORTRAN500.IMG, NLL.IMG and base8) HW:DOM is 6313428 bytes against lane 2's 6313608. With the p19 pack's NC-LIB (A06.FROM.891117, md5 9b366bc1, taken with ndtool from the lane-2 pack p19-2026-12-02 ND5000.IMG into a private root, run sys-hwl3-m31) NC-LIB loads as 41654B P01 / 24110B D01 as on lane 2, and HW:DOM is equal to lane 2's (md5 08d35baf) byte for byte except bytes 0-1, the link lock: the m31 linker is shown right. `ND HW` stops before HELLO WORLD: the program's first 114B GetTimeUsed halts, and 60B function 12B reports that as "the domain HW stopped other than by its own end" (run sys-hwl2-m31, run.log) | MON 114B GetTimeUsed from the ND-500, for the compiler and for the linked program | question 43, its 114B sub-point (ND-500 CPU time); 60B function 12B with MON lane low (boot 530) |
| FORTRAN-500 K02 | install from floppy 210190K02; compile, link, run HI | m31: stops at DEFINE-STANDARD-DOMAIN FORTRAN-500-K02 (60B 127B with a 15-character name). m32 (run sys-k2m32-m32): past 127B, both standard domains defined and listed (FORTRAN-500-K02 segment 1, LINKAGE-LOADER segment 22), the compiler prints "ND-500 ANSI 77 FORTRAN COMPILER - 210190K02" and FTN:, then COMPILE HI stops: the compiler's first 114B GetTimeUsed (after 50B and 76B on its files) halts, and 60B function 12B reports it as the domain stopping other than by its own end | MON 114B GetTimeUsed from the ND-500 | question 43, its 114B sub-point (ND-500 CPU time) |
| COBOL-500 J02 | install from floppy 210177J02-XX-01D (md5 7ac060f5); compile, link, run HI | m32 (run sys-c5j02-32-m32): COPY-DOMAIN and DEFINE-STANDARD-DOMAIN work, the banner "ND-500 COBOL Compiler - Version J02" prints; COMPILE HI stops after 50B, 76B and 113B at its first 114B (call #88), reported by 60B function 12B | MON 114B GetTimeUsed from the ND-500 | question 43 (114B) |
| COBOL-85 K01 | install from floppy 210177K01-XX-01D (md5 6a774ca2, as boot 458); compile, link, run HI | m32 (run sys-c85-32-m32): the banner "ND COBOL-85 Compiler - Version K01" prints; COMPILE HI stops after 76B, 113B and 504B at its first 114B (call #101), reported by 60B function 12B | MON 114B GetTimeUsed from the ND-500 | question 43 (114B) |
| ADA A00 | library partition, compile HI-SRC, link, run | m32 (run sys-ada-32-m32, private root ~/app-keep/root-ada): LIBRARY, CREATE-LIBRARY-PARTITION HI and EXIT work; OPEN-LIBRARY-PARTITION HI then answers "LIBRARY : THERE IS ALREADY A CURRENTLY OPEN LIBRARY PARTITION" (not compared with real); COMPILE HI-SRC 0 stops after 214B and 113B at its first 114B (call #208), reported by 60B function 12B | MON 114B GetTimeUsed from the ND-500 | question 43 (114B); the OPEN-LIBRARY-PARTITION answer, not compared |
| DMAC-1915E / MAC-1628C | assemble, link, run a program that reads a name and writes a data file | m31: all steps work (A=12 B=34 S=46, the data file 7 bytes); 133B ILLEGAL MONITOR CALL as on real | none | boot 502 (MLA-DMAC2B: 133B after a good assembly; ERROR 24 at )9ASSM or not) |
| BASIC (January 85) | type a program, SAVE, NEW, OLD, LIST, RUN, EXIT | m31: all uses work. Boot 503 (MLA-BAS1): SAME dialogue (OLD gives "4 STATEMENTS COMPILED", LIST the 4 lines, RUN "HELLO" and "A= 42 ", EXIT @). Real APPBS:SYMB is 63 bytes, a lone LF first, each line ended CR LF, "40 END" ended CR then 027: the same layout as m31. Real stores the bytes with even parity ('1' is 261B). m32 rerun (WSL ~/app-keep/sys-bs32p-m32): the host APPBS.SYMB is 63 bytes, 7-bit, with "ndfs.parity": true in its .xat (mon_file_table.c: reads add even parity, writes strip it). The real bytes with bit 7 cleared equal the m32 bytes, and the m32 bytes with even parity added equal the real bytes: SAME. | none | none |
| QED-1644L | append, list, write, start with a file, substitute, write back (W *), X, read back, exit | m31: all uses work; SAME as real (boot 505): the same answer lines (15 WORDS WRITTEN, 15 WORDS READ, 1 SUBSTITUTION, 15 WORDS WRITTEN, 15 WORDS READ) and the same 30 bytes of QEDT2:SYMB. Real's bytes carry even parity in bit 7 (md5 70f7269e); sintranx keeps the file without bit 7 (md5 ef59435c) and flags it "ndfs.parity": true in QEDT2.SYMB.xat, the file layer's rule for a new file whose every byte has even parity (ndmonlib mon_file_table.c, decide_parity_at_close); with bit 7 cleared the two are equal byte for byte (runs sys-qed2-m31, sys-qed3-m31) | none | nothing |
| PED-ENG-J | read a QED file, write a new file, HOME, EXIT, QED reads it back | m31: all uses work (run sys-ped1-m31): "2 lines read (29 bytes)", "2 lines written (29 bytes)", HOME (1DH) then EXIT ends PED, QED reads PEDOUT back (14 words); PEDOUT:SYMB 29 bytes, the same bytes as PEDIN (md5 b1ae7498); start and exit SAME as real (boot 464); read, write and read-back SAME as real (boot 514): real's PEDOUT:SYMB is 29 bytes, the same bytes as its PEDIN, carrying even parity in bit 7 (md5 d450e059); with bit 7 cleared it is md5 b1ae7498, m31's | none | nothing |
| SIBAS II F02 | install from floppies 210166F02-XX-01D/-02D; define a database (SIB2-DRL); a FORTRAN program with OPEN, STORE, FIND, CLOSE (manual ND-60.127.5, 4.2.1, 4.2.10, 4.2.5, 4.2.2) | m31: the installer's mode job (run sys-sib1/sib2) | RT-LOADER `WRITE-SEGMENT 0,,` refused in the mode job; the installer is not started again | question 64 (RT common) |
| User Environment install (UE-INSTALL-C01, floppy 210518C02-EN-01D) | install from floppy 210518C02 | m31 (runs sys-ue3-m31, sys-ue4-m31; answers 53, RETURN, N at "stop and do the reconfiguration", `@GIVE-USER-SPACE PACK-ONE:USER-ENVIRONMENT 340` at the space question): past the questions, the old-file delete and the space question (GIVE-USER-SPACE gave no error, so the root was not changed) | MON 244B on directory 50B (the entered floppy), P=074101, "the host gives no directory record for an entered directory"; a 244B on another directory earlier in the run answers P+2. Real (boot 515, MLA-UEC02): the same call (244B, A=667, T=50, return to 074102B) answers skip with A=3; the words it writes are not yet read; real then copies the EN-01D files and asks for floppy 210518C02-XX-01. Boot 529 (MLA-UEC02B): the same 244B again answers skip A=3 (log line 48797); the 244B calls on other directories (A=716) answer skip A=1. The 241B NewUser at P=074014 (T=263) answers skip A=2. After the floppy change real copies 6 files from XX-01D up to UE-MEUTIL-C02:PROG (411648 bytes in the file list), then prints nothing for 600 s, and the closing line's recovery gives "Do you really want to escape the installation procedure?". The copied UE-MEUTIL-C02:PROG and the next file UE-MEMAIN-C02:PROG (not shown on the screen) have the same md5s as the floppy's (783561167639abe7180537c43ed53ceb, b93e9e9988e1351fe1557ec48ac39ebe). The only XX-01D file missing from the pack is UE-ST-LAMU-C01:PROG, so real stopped after MEMAIN. The MON 347B/267B loop runs from boot (line 4940) and is not the installer's. | question 67; boot MLA-UEC02C (RETURN every 30 s after the floppy change) |
| BACKUP-SYSTEM I05 install (INST-BASY-I05) | install from floppy 210337I05-XX-01D, started as (210337I05-XX-01D:FLOPPY-USER)INST-BASY-I05 | m31 (runs sys-basy1-m31, sys-basy2-m31; boot 244's answers): every step to `@MODE (SYSTEM)BACKUP-LOAD-I:MODE "BACKUP-LOAD-I:OUT"`; the installer comes back twice through its termination handler (`?/CONT`) as planned. Set-up differences, not defects: base8 already holds RESERVE-SYSTEM:MODE/:BATC and an earlier DMASEG with DMASRV, DMAFR, DMATO, DMASL, so on m31 the installer copies the two RESERVE-SYSTEM files, `@abort` of the four answers ILLEGAL PARAMETER and CLEAR-SEGMENT answers SEGMENT NAME NOT DEFINED, where real prints nothing and lists the four programs | in the mode job, `@LOOK-AT SEGMENT DMASEG` is not built ("BATCH JOB ABORTED"); real prints READY:, `10/ 000000 1`, ` 000503 .`, -END, and the installer goes on to "Installation finished" | question 125 |
| NOTIS-DS D04 install | install, FILE-STATISTICS of the installed files | m31: completes, the same as boot 389 (run sds32) | none | nothing |
| INSTALL-DS-C C02 | install | m31: stops after the segment-file space check (run sdc3) | RT-LOADER DUMP-SEGFILE-BITMAP not built | question 70 |
| IN-DS-ID-EN-A00 | install | m31: "The subsystem BACKUP-SYSTEM is not found." (run sia3) | set-up: the root's SEGMENTS come from the test root, which has no BACKUP-SYSTEM; next is DUMP-SEGFILE-BITMAP | root set-up (NOTIS lane), then question 70 |
| NOTIS-RP C02 install | install from floppy 211065C02-EN-01D | m31: `INST-RP-100-C02` at @ gives NO SUCH FILE NAME (run srp3) | the command processor's program lookup does not find a FLOPPY-USER file on an entered floppy, as real does | the rule is not carved yet (NOTIS lane) |
| NOTIS-TF N09 | open a document by drawer, folder, document | m30: banner and "Drawer name:" (run stf2) | needs NOTIS-DS's server over XMSG ("RR: Unknown system", m19) | lane-2 row NOTIS-TF1 |
| NOTIS-BG-SW-B02 | open a new diagram | m19: `"BGT1":PLOT` answered 56B (run sbg2) | how real treats a quoted name before the type is not measured | MON lane low (lane-2 measurement) |
| DRAW0-B04 | make an item, store it | m19: menu and Draw/Lines (runs sdr1, sdr2) | the TDV arrow and END key codes are not known here | the key codes |
| NOTIS-WP N09, NCALC D03 | start through User Environment | m19: "You must log in via USER-ENVIRONMENT" | needs the UE install | question 67 (UE install), question 68 |

Rows that wait on nothing: QED-1644L and PED-ENG-J (both SAME as real, boots 505 and 514) and NOTIS-DS D04 (done;
matches boot 389).

## Question 43, the 114B part: what real SINTRAN gives an ND-500 program (facts only, 2026-12-27)

MON 114B GetTimeUsed is now the first stop of the FORTRAN-500 K02 compile, the NC-A06 compile, the linked ND C
program HW and the COBOL-85 compile on sintranx m32. This section gathers what is known about the call on real
SINTRAN. It decides nothing.

**1. The question on the plan.** `test-system-layout-2026-12-13.md`, question 43, sub-point "the ND-500 CPU time a
program asks for", and questions 130 and 137 there. Their options are: (a) count 20 ms ticks of the emulated ND-100
clock while the ND-500 program runs (recommended there); (b) count host time; (c) keep the named stop. Question 130
asks for an instructions-a-second figure instead.

**2. What real's 114B returns to an ND-500 program (lane 2, measured).**
- **The unit and the count.** It returns basic time units of 1/50 s. In boot 467 it gave the running program's own
  count, not the user's total (see below).
  The GTPC probe looped on 114B until it read 7246B (3750 units). TIME-USED then printed "ND-500 CPU TIME USED IS 1 MINS
  15 SECS", which is 75 s = 3750 x 20 ms. Source: `terminal-numbers-2026-12-02.md`, the TIME-USED table.
- **Where the value comes back.** The value is a double word, as returned at the level-12 answer at L07 137262B: A is
  the high word and D the low word. Source: boot 467, WSL `~/mlow-keep/b467-dbg.txt`, the stops at 137262B, A=0, then D=1,
  D=566B, D=1344B.
- **How it grows between calls (boot 467, probe tools/image/nd500-probes/GTPD.PLNC).** GTPD makes three 114B calls, each
  after a busy loop of 2,000,000 turns with no monitor call.
  - First run, with debugger stops: 1, 566B, 1344B (1, 374, 740 units).
  - Second run in the same session, with no stops: 517B, 1253B, 2017B (335, 683, 1039 units).
  - Second run: each loop of 2,000,000 turns adds 335, 348 and 356 units (6.7 to 7.1 s). In the first run, the
    first loop gave only 1 unit; the debugger stops in that run may explain it, NOT VALIDATED.
  - TIME-USED printed ND-500 14 SECS after the first run (740 units = 14.8 s) and 35 SECS after the second
    (740 + 1039 = 1779 units = 35.6 s). The second run's 114B started again near 0 (335 after its first loop).
    So 114B gives the count of the program running now, and TIME-USED gives the user's total. A reading of this
    one boot; that 500TU starts at 0 for each ND program is NOT VALIDATED in the code.
  - Source: WSL `~/mlow-keep/b467-transcript.txt` lines 63-65, 73, 79-81 and 89, printed in octal by the probe.
- **A FORTRAN loop (ND-500 lane, section 23 of `nd500-registers-2026-12-23.md`):** about 15.5 s per million turns of
  `J=J+MOD(I,7)`, by TIME-USED in whole seconds.
- **On lane 2 the count is emulated time.** Lane 2's ND-500 is nd500x inside nd100x, so these numbers show how fast the
  emulated ND-5000 runs against the emulated ND-100 clock. They are not a real ND-5000's speed (same section 23).

**3. How SINTRAN works it out (read in the NPL and the L07 carve, by the ND-500 lane and the core lane).** Sources:
`nd500-registers-2026-12-23.md` sections 31i and 31j, and the plan's question 43 text.
- The clock routine 500HIST, called each basic time unit from ICLCK, runs 500H2.
- 500H2 adds 1 to the double word 500TU of the process that holds a live, running ND-500 CPU. It is in NDInsight
  `SINTRAN/NPL-SOURCE/NPL/MP-P2-N500.NPL`; in L07 the add is at 133251B-133255B.
- The MON number test for 114B (2TUSED) is at L07 137242B-137255B. At 137256B-137266B, 500TU is loaded into AD and the
  process is restarted with nothing in between.
- One basic time unit is 1/50 s: the time-out table 8CLCN holds 1, 50, 3000 and 180000, and the M release notes say
  "Basic time units (20 ms)".
- NOT VALIDATED (as written there): that the clock really ticks every 20 ms.

**4. What the programs do with the value (lane 2, read in the transcripts).**
- **FORTRAN-500 K02:** prints it in the compile line: `COMPILING: LP LINE: 1- CPU TIME USED: 0.3 SECONDS. 9 LINES
  COMPILED.` (WSL `~/n500-lane/rt1/transcript.txt`). So it takes the difference of two calls and shows tenths of a
  second.
- **COBOL-85 K01 and the ND-500 COBOL compiler ND-10177H:** print `Lines/minute (CPU time):` in the end block: 6000 for
  6 lines (boot 387), 3600 for 6 lines (boot 458), and 2000 on the ND-500 lane's run. These fit 6 x 3000 / units with 6,
  10 and 9 units; the formula is inferred, NOT VALIDATED.
  - On sintranx m27, before 114B stopped, it answered 0 both times, and the line printed `n17727`. So a 0 difference is
    not a value the compiler handles well. This is a reading of one run.
- **NC-A06:** the compile on lane 2 (p19 pack, WSL `~/lane2-packs/p19-2026-12-02/transcript.txt` lines 87-95) prints
  no time line. What NC does with its 114B answers is not read.
- **The linked C program HW:** prints `execution time 0:00:00` after `program HW terminated`. That this line comes from
  114B is NOT VALIDATED; the run library's calls were not read.
- **Seen so far, in these runs:** the value is only printed in a statistics line. No run was seen to take another path
  because of it. That nothing else uses it is NOT VALIDATED.
