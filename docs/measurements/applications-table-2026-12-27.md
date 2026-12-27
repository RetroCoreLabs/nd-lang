# Applications tried on sintranx, 2026-12-27 (application lane)

One row per application: its written list of uses, the furthest step on sintranx, the stop, and what it waits on.
m31 = sintranx md5 da072f1b (sintranx cdb38eb, nd100x 87b1a90, ndmonlib 80ab8f2). Where a row was not run on m31,
the build it was last run on is named. "Boot n" = a lane-2 boot not yet compared. Evidence is in WSL `~/app-keep`
(application lane) and `~/notis-lane/sx` (NOTIS lane) under the run names given.

| Application | Uses (written list) | Furthest step, build | Stop | Waits on |
|---|---|---|---|---|
| FORTRAN-100 F02 | compile, compile with errors, two modules, run with terminal I/O and a data file, a file named at run time | all uses work, m27; the run-time file name SAME as real (boot 480) | none | boots 489 (two modules), 490 (errors), 491 (ESC) |
| PLANC-500 G00 | compile, link, run with terminal I/O and a data file, compile with errors, ESC during a compile | all uses work, m27 | none on sintranx; lane 2's first SET-DOMAIN block | boots 489, 490, 491; MLA-PLGNLL (boot 377) |
| FORTRAN-500 K02 | install from floppy 210190K02; compile, link, run HI | m31: stops at the start of the compile | MON 60B 127B with a 15-character name (FORTRAN-500-K02), P=146256 | boot 497 landed (17-character name accepted); MON lane low's ndmonlib build for names over 14 characters |
| DMAC-1915E / MAC-1628C | assemble, link, run a program that reads a name and writes a data file | m31: all steps work (A=12 B=34 S=46, the data file 7 bytes); 133B ILLEGAL MONITOR CALL as on real | none | boot 502 (MLA-DMAC2B: 133B after a good assembly; ERROR 24 at )9ASSM or not) |
| BASIC (January 85) | type a program, SAVE, NEW, OLD, LIST, RUN, EXIT | m31: all uses work | none | boot 503 (MLA-BAS1, the APPBS:SYMB bytes) |
| QED-1644L | append, list, write, start with a file, substitute, write back (W *), X, read back, exit | m31: all uses work; QEDT2:SYMB 30 bytes, md5 ef59435c | none | boot 505 (MLA-QED2, QEDT2:SYMB bytes) |
| PED-ENG-J | read a QED file, write a new file, HOME, EXIT, QED reads it back | all uses work, m19 (NOTIS lane runs sped1 to sped3); start and exit SAME as real (boot 464) | none | nothing; not yet run on m31 |
| SIBAS II F02 | install from floppies 210166F02-XX-01D/-02D; define a database (SIB2-DRL); a FORTRAN program with OPEN, STORE, FIND, CLOSE (manual ND-60.127.5, 4.2.1, 4.2.10, 4.2.5, 4.2.2) | m31: the installer's mode job (run sys-sib1/sib2) | RT-LOADER `WRITE-SEGMENT 0,,` refused in the mode job; the installer is not started again | question 64 (RT common) |
| User Environment install (UE-INSTALL-C03) | install from floppy 210518C02 | m19: past 317B | MON 244B, an entered disc's directory entry, P=074101 | question 67; not yet run on m31 |
| NOTIS-DS D04 install | install, FILE-STATISTICS of the installed files | m31: completes, the same as boot 389 (run sds32) | none | nothing |
| INSTALL-DS-C C02 | install | m31: stops after the segment-file space check (run sdc3) | RT-LOADER DUMP-SEGFILE-BITMAP not built | question 70 |
| IN-DS-ID-EN-A00 | install | m31: "The subsystem BACKUP-SYSTEM is not found." (run sia3) | set-up: the root's SEGMENTS come from the test root, which has no BACKUP-SYSTEM; next is DUMP-SEGFILE-BITMAP | root set-up (NOTIS lane), then question 70 |
| NOTIS-RP C02 install | install from floppy 211065C02-EN-01D | m31: `INST-RP-100-C02` at @ gives NO SUCH FILE NAME (run srp3) | the command processor's program lookup does not find a FLOPPY-USER file on an entered floppy, as real does | the rule is not carved yet (NOTIS lane) |
| NOTIS-TF N09 | open a document by drawer, folder, document | m30: banner and "Drawer name:" (run stf2) | needs NOTIS-DS's server over XMSG ("RR: Unknown system", m19) | lane-2 row NOTIS-TF1 |
| NOTIS-BG-SW-B02 | open a new diagram | m19: `"BGT1":PLOT` answered 56B (run sbg2) | how real treats a quoted name before the type is not measured | MON lane low (lane-2 measurement) |
| DRAW0-B04 | make an item, store it | m19: menu and Draw/Lines (runs sdr1, sdr2) | the TDV arrow and END key codes are not known here | the key codes |
| NOTIS-WP N09, NCALC D03 | start through User Environment | m19: "You must log in via USER-ENVIRONMENT" | needs the UE install | question 67 (UE install), question 68 |

Rows that wait on nothing: PED-ENG-J (to be run on m31 next) and NOTIS-DS D04 (done; matches boot 389).
