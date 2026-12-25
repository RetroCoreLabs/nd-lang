# MON 60B (N500M) sub-functions: what each one is, what ndmonlib builds, what programs stop on

MON 60B is the ND-100 side's door into the ND-500: one call, with a function code that picks the job.
This page lists every function code, what SINTRAN III does for it, whether ndmonlib builds it, and
which of our programs stop on it.

Where the facts come from:

- **Name, code:** ndmonlib `metadata/calls/60B_N500M.yaml`, which lists 94 codes, 0B to 142B.
- **What it does, and where:** the `% FUNCTION=nnn:` labels in NDInsight
  `SINTRAN/NPL-SOURCE/NPL/5P-P2-MON60.NPL`. The numbers in that file are octal. The address beside
  each label is the listing address in that file. A code with two labels has a part that runs on the
  calling side (I...) and a part that ends the call (F...). Where no label was found, the text is the
  YAML's description.
- **Built:** a `case` in ndmonlib `src/handlers/mon_60B_N500M.c` as of 2026-12-25. Many of these are
  built only for the one case that was measured. Any other case stops by name.
- **Stops:** every `*.LOG`, `*.log` and `*.txt` file under the WSL home folder (142 files) that holds
  an `N500M (60B) function` stop, counted per program. Stops from older runs, for codes that have
  been built since, are left out.

## Stops in programs we have, most used first

| Code | Stop text | Programs | State |
|---|---|---|---|
| 12B | before the domain was placed (10B): not measured | ND-500-MONITOR then LINKAGE-LOADER (WSL `~/n500-lane/m14-f6-keep/ND-500-MONITOR-20261225-201938-T36-1.LOG`); the coordinator reports INSTALL-ADA-A00 takes the same path (NOT VALIDATED here) | lane-2 row queued as boot 104: every 60B return at 146257B, with registers and the parameter list |
| 132B LSTDOM | from an ND-100 program: not measured | ND-500-MONITOR (two logs) | not queued yet |
| 131B DELDOM | from an ND-100 program: not measured | ND-500-MONITOR (one log) | not queued yet |
| 127B DEFDOM | a name not ended within the record's words 0-6 | ND-500-MONITOR (one log) | not queued yet |
| 10B / 12B | "the domain X could not be placed" / "stopped other than by its own end" | COBOL-500, APPKB5, NC-A06, LINKAGE-LOADER, MCALL500, ADA, FORTRAN-500, COBOL-85, CONVERT-DOM, PLANC-500, HELLO | these are stops inside the ND-500 domain run or the domain load, not missing 60B functions: ND-500 lane |

Most of the "stopped other than by its own end" lines are older than tonight, and the domain names
in them repeat across runs. This count is per program and per log file, not per run.

## Every function code

| Code | Name | What SINTRAN does (NPL label text) | NPL label | Built | Stops seen |
|---|---|---|---|---|---|
| 0B | RRREG | READ A REGISTER | FRREG 035117B | yes |  |
| 1B | WRREG | Write single register | no label found | yes |  |
| 2B | RPROG | LOGICAL PROGRAM MEMORY READ | FPMREAD 035123B | no |  |
| 3B | RDATA | LOGICAL DATA MEMORY READ | FDMREAD 035123B | no |  |
| 4B | WPROG | LOGICAL PROGREAM MEMORY WRITE | IPMWRITE 031605B | no |  |
| 5B | WDATA | LOGICAL DATA MEMORY WRITE | IDMWRITE 031605B | no |  |
| 6B | PLACE | LOAD (PLACE), ONE SEGMENT | ISEGLOAD 031625B | yes |  |
| 7B | SWLOD | PLACE SWAPPER | IPLSWAPPER 031643B | no |  |
| 10B | RRREG_BLOCK | READ ALL REGISTERS | FRRGS 035132B | yes |  |
| 11B | WRREG_BLOCK | WRITE REGISTERS | IWRGS 031774B | no |  |
| 12B | RUNN | START ND-500 PROGRAM | FPRSTART 035137B | yes | ND-500-MONITOR then LINKAGE-LOADER: 12B before 10B (first case; boot 104) |
| 13B | CNCFI | CONNECT FILE | ICONNFI 031652B; FCONNFI 035146B | no |  |
| 14B | CLSFI | Close file | no label found | no |  |
| 15B | RESRV | RESERVE ND-500 PROCESS | FRES5 035152B | yes |  |
| 16B | RELIS | RELEASE ND-500 PROCESS | FREL5 035156B | yes |  |
| 17B | LISOP | List open files | no label found | no |  |
| 20B | TIMUS | Time used | no label found | no |  |
| 21B | WHO | Who is on | no label found | no |  |
| 22B | ERRFL | Set error flag | no label found | no |  |
| 23B | REACS | READ CONTROL STORE (equal for func=157) | FRCNTS 035222B | yes |  |
| 24B | WRICS | WRITE CONTROL STORE (equal for func=157) | IWCNTS 031666B | no |  |
| 25B | MICST | Start microprogram | no label found | yes |  |
| 26B | DMEXAM | DATA MEMORY EXAMINE (4 BYTES) | FDMEXA 035227B | no |  |
| 27B | DMDEP | Data memory deposit | no label found | no |  |
| 30B | PMEXAM | PROGRAM MEMORY EXAMINE (4BYTES) | FPMEXA 035227B | no |  |
| 31B | PMDEP | Program memory deposit | no label found | no |  |
| 32B | ABSMR | PHYSICAL DATA MEMORY READ | FDAMR 035123B | no |  |
| 33B | ABSMW | PHYSICAL DATA MEMORY WRITE | IDAMW 031605B | no |  |
| 34B | MSTOP | Stop microprogram | no label found | no |  |
| 35B | MSTCL | Master clear | no label found | no |  |
| 37B | LDCS | LOAD CONTROL STORE (LOAD A FILE INTO CS) | ICSLOAD 031703B | yes |  |
| 40B | DEFM | Define memory configuration | no label found | no |  |
| 41B | RSTAT | READ ND-500 INTERFACE STATUS | FRSTATU 035233B | no |  |
| 43B | SPRES | RESERVE ND-500 CPU/SYSTEM FOR SPECIAL USE | ISRES 031712B | no |  |
| 44B | SPREL | RELEASE ND-500 CPU/SYSTEM FROM SPECIAL USE | ISREL 031736B | no |  |
| 45B | DEFSW | Define swap file | no label found | no |  |
| 47B | DELSW | DELETE SWAP FILE | IDELSWAP 031643B | no |  |
| 50B | TESTF | Test function | no label found | no |  |
| 51B | RIFRG | READ INTERFACE (COMMUNICATION), IODATUT REGISTER | FRIREG 035441B | no |  |
| 52B | G500P | Give ND-500 pages | no label found | no |  |
| 53B | T500P | Take ND-500 pages | no label found | no |  |
| 54B | STSWP | Start swapper | no label found | yes |  |
| 55B | SPLAC | START-PLACE | ISPLACE 031760B | yes |  |
| 56B | EPLAC | END-PLACE | IEPLACE 031774B | yes |  |
| 57B | MPVER | READ MICRO PROGRAM VERSION | FRMICV 035441B | no |  |
| 60B | LIMEM | LIST MEMORY CONFIGURATION | FLIMEM 035445B | no |  |
| 61B | RESER | RESERVE MEORY FOR THE ND-500 TEST-MONITOR | IMRESSPES 032003B | no |  |
| 62B | HIDEF | DEFINE HISTOGRAM | IDEFHIST 032044B | no |  |
| 63B | HISTA | START HISTOGRAM | ISTAHIST 032124B | no |  |
| 64B | HISTP | STOP HISTOGRAM | ISTOHIST 032251B | no |  |
| 65B | HISTN | READ HISTOGRAM | IREAHIST 032275B | no |  |
| 66B | HIREL | STOP AND RELEASE HISTOGRAM | IRELHIST 032332B | no |  |
| 67B | SPRTE | READ PROCESS ENTRY FROM NAME SEGMENT | ISPRTE 031643B; FSPRTE 035227B | no |  |
| 70B | GPRTE | READ A PROCESS TABLE ENTRY FROM THE SYS.MON | FGPRTE 035451B | no |  |
| 71B | SSGTE | READ PHYS.SEGMENT ENTRY FROM NAME SEGMENT | ISSGTE 031643B; FSSGTE 035455B | no |  |
| 72B | GSGTE | READ A PHYS.SEGMENT TABLE ENTRY FROM SYS.MON | FGSGTE 035461B | no |  |
| 73B | RPHSG | READ FROM A PHYSICAL SEGMENT | FRPHSG 035465B | no |  |
| 74B | SPRNM | SET NAME ON CURRENT PROCESS | ISPRNM 032354B | no |  |
| 75B | USYST | CHECK IF CURRENT USER IS USER SYSTEM | ITSTUSER 032362B | no |  |
| 76B | TOSWP | MESSAGE TO SWAPPER | ITOSWP 032372B | no |  |
| 77B | RPROC | READ MESSAGE | IRMESS 032404B | no |  |
| 100B | RFLAG | READ FLAGS FROM ND-500 DATA SEGMENT | RRFLAG 032453B | no |  |
| 101B | SPFLAG | WRITE FLAGS INTO ND-500 DATA SEGMENT | WWFLAG 032453B | no |  |
| 102B | GPSGE | STOP ND-500 SYSTEM (ABORT ALL ACTIVE PROCS, AND RELEASE MON60 BUFFERS) | IFORGET 032567B; FFORGET 035474B | no |  |
| 103B | RSYSP | READ SYSTEM VARIABLES | IRSYSP 032702B | no |  |
| 104B | WSYSP | WRITE SYSTEM PARAMETERS | IWSYSP 032715B | no |  |
| 105B | SPRIO | SET PRIORITY | FSPRIOR 035500B | no |  |
| 106B | LNKPR | Link to process | no label found | no |  |
| 110B | WPHSG | WRITE INTO A PHYSICAL SEGMENT | IWPHSG 032730B | no |  |
| 111B | SLOG1 | START PROCESS LOG ONE | ISTAPRLOG 032750B | no |  |
| 112B | STOPLOG | STOP LOGGING | ISTOLOG 033025B | no |  |
| 113B | RLOG | READ LOG DATA (PRINT LOG INFO) | IPRILOG 033043B | no |  |
| 114B | RELLOG | STOP LOGGING AND RELEASE LOGGING FACILITY | IRELLOG 033124B | no |  |
| 115B | SLOGA | START PROCESS-LOG-ALL. | ISTLAPR 033143B | no |  |
| 117B | ABORT | ABORT PROCESS | IPRABORT 033205B | no |  |
| 120B | SETOUT | Set output device | no label found | no |  |
| 121B | RDSWP | READ FROM SWAPPERS DATA MEMORY (LOGICAL ADDRS) | FRSWPDATA 035123B | no |  |
| 122B | LOGOUT | LOGOFF PROCESS | ILOGOFF 033205B | no |  |
| 123B | RELMEM | RELEASE ND-500 AND MEMORY FROM THE TEST-MONITOR | IMRELSPES 033327B | no |  |
| 124B | SMONLOG | START MONITOR CALL LOG | ISTAMLOG 033340B | no |  |
| 125B | PMONLOG | READ MONCALL LOG DATA (PRINT MONCALL LOG) | IPRIMLOG 033444B | no |  |
| 126B | XMONLOG | STOP AND RELEASE MONCALL LOG | ISTOMLOG 033473B | no |  |
| 127B | DEFDOM | DEFINE STANDARD DOMAIN | IDFSYDOM 033512B | yes | ND-500-MONITOR: a name not ended in words 0-6 (1 log) |
| 130B | PLADOM | START STANDARD DOMAIN | ISFSYDOM 031643B; FSFSYDOM 035227B | yes |  |
| 131B | DELDOM | DELETE STANDARD DOMAIN | IDLSYDOM 031643B | no | ND-500-MONITOR (1 log) |
| 132B | LSTDOM | List standard domain | no label found | no | ND-500-MONITOR (2 logs) |
| 133B | LSTEXQ | LIST ND-500 EX-QUEUE | ILI5EXQ 033521B | no |  |
| 134B | PLADBG | PLACE DEBUGGER | IPLDEB 033524B | no |  |
| 135B | LOGABT | LOGG OFF PROCESS AND ABORT RT-PROGRAM. | IABLOG 033533B; FABLOG 035574B | no |  |
| 136B | ACTIV | ACTIVATE STOPPED PROCESS | IPRACTIVE 032354B; FPRACTIVE 033565B | no |  |
| 137B | UNUSED | Not used | no label found | no |  |
| 140B | SRESPL | Start residual place | no label found | no |  |
| 141B | SETBLK | Set block size of a file | no label found | no |  |
| 142B | DEFINF | Redefine default infant file | no label found | yes |  |
| 160B | - | LOAD (PLACE), ONE SEGMENT (NEW DOMAIN FORMAT) | IN5SEGLOAD 034171B | yes | |
| 161B | - | DEFINE STANDARD DOMAIN (NEW DOMAIN FORMAT) | INDFSYDOM 033512B | yes | |
| 170B | FGCPUTYPE | READ ND-500 CPU-TYPE AND MIC.VERSION | FGCPUTYPE 035670B | yes | |
| 173B | - | SET CPU STATUS | ICPUSTAT 034211B | no | |

The NPL also has labels for codes the YAML does not list: 143B, 144B, 145B, 147B, 150B, 154B, 156B,
157B, 166B and 172B. No program of ours has been seen to stop on them. No NPL label for 174B was
found.
