# L07: what one recorded run of the real SINTRAN executed, against the decompiler (2026-12-25)

Measurement only. "Seen run" means: fetched as an instruction **in this one run**. A routine **not seen run is
unproved, not wrong**: this session did not reach it, nothing more.

## What was run

- Disc: a private copy of nd100x's `SMD0-org.IMG` (md5 03e5397fde72c20dfd3c2d9d5451a51d; boots as SINTRAN III
  VSX/500 L, generated 16 December 1988). The copy was made by `tools/nd100x_expect.py` (`work_dir`) and deleted at the
  end. The original was never opened.
- Emulator: nd100x at commit 4ca2b73 (the recorder commit), Release build in a fresh build folder of its own. The
  nd100x source tree was checked equal to 4ca2b73 (`git diff 4ca2b73 -- src CMakeLists.txt` empty) before and after
  the build. Nothing in nd100x was changed.
- Switches: `--pipe --boot=smd --smd0=<copy> --record-code=code.txt --record-writes=ranges.txt,writes.log`, driven by
  nd100x `tools/nd100x_expect.py`. No network port was used.
- Write ranges: one range, physical `370000-7777777` (every physical page above the resident, page 176 up). Why not
  the pointer words alone: a first short run with `--record-code` only (log in, LIST-FILES, LIST-RT-DESCRIPTION,
  WHO-IS-ON) showed the pages of 006-S3FS (page table 4) in different physical frames all the time, often two frames
  for one logical page in one run (logical page 013 in frames 535 and 3756, page 014 in 536 and 571, ...). So **a
  fixed physical address of a pointer word cannot be proved**, and the writes were recorded over all the frames
  instead. Which 006 page a frame held is taken from the write log itself: a DMA write of 1024 words into a frame
  whose content is equal, word for word, to a page of the carved `006-S3FS.bin` means that frame holds that page
  until the next DMA write into it.

### The session typed (after `ESC`, `SYSTEM` with an empty password)

| command | answer seen |
|---|---|
| `LIST-FILES ,,,` | 44 files of (PACK-ONE:SYSTEM) |
| `WHO-IS-ON` | `1 SYSTEM` |
| `DATCL` | `09.35.04 16 DECEMBER 1988` |
| `CREATE-FILE TEST-C:SYMB,0` | `@` |
| `COPY-FILE TEST-C:SYMB,SYMBOL-1-LIST:SYMB` | `@` |
| `FILE-STATISTICS TEST-C:SYMB`, output file: Return | 51 pages, 102456 bytes |
| `COPY-FILE TERMINAL,RONNY:TXT` | `NOT MASS STORAGE FILE` |
| `LIST-FILES ,TEST,,` | the file |
| `DELETE-FILE TEST-C:SYMB` | `@` |
| `LIST-FILES ,TEST,,` | `NO SUCH FILE NAME` |
| `MAC-1628C`, then `)9TSS` | `- MAC -`, back to `@` |
| `FIND-FILE`, then Return | `NO SUCH PAGE` |
| `XMSG-COMMAND`, then `EXIT` | `XMSG Kernel error: XMSG is either not generated, not loaded or not started`, `X-C:` |
| `LIST-RT-DESCRIPTION ,,` | the background program's description |
| `BATCH` | `BATCH NUMBER = 1` (batch process started) |
| `APPEND-BATCH 1,XMSG-STARTEX:BATC,TERMINAL` | the batch job ran and stopped: `THERE IS NO USER SYSTEM WITH THE SPECIFIED PASSWORD`, `Batch input error` |
| `LIST-BATCH-PROCESS` | `1 IDLE, NO USER LOGGED IN` |
| `LIST-BATCH-QUEUE 1` | `EMPTY` |
| `LIST-EXECUTION-QUEUE` | RTRFA, BCH01, BAK01, ERS3WD, DUMMY |
| `ABORT-BATCH 1` | `@` (batch process stopped) |
| `LIST-BATCH-PROCESS` | all 5 `PASSIVE` |
| `LIST-TIME-QUEUE` | RTSLI, TIMRT, BPTMP |
| `LIST-EXECUTION-QUEUE` | RTRFA, BAK01, ERS3WD, DUMMY |
| `LIST-RT-PROGRAMS`, output file: Return | the RT program list |
| `LIST-OPEN-FILES` | `OUTPUT FILE:` (the next line was taken as its answer) |
| `LIST-DIRECTORIES-ENTERED` | `TOO LONG PARAMETER` (it was the answer to the question above) |
| `LIST-USERS`, user name: Return | `OUTPUT FILE:` left open |
| idle | 600 s with no input, the machine waiting at `OUTPUT FILE:` |

The "background program" here is a batch process (BATCH / APPEND-BATCH / ABORT-BATCH). The batch job itself failed
at once on the password of its input file; it was started and stopped, but did no file work.

Record sizes: code record 38,554 distinct (physical, virtual, level, page table) keys; write log 4,328,659 writes
(3,781,843 CPU, 546,816 DMA).

## How the record is read

- **006-S3FS**: a routine is seen run when its start address (the piece's `first` in the committed `006-S3FS.json`) was
  fetched with page table 4, any level. Page table 4 holds segment 006 alone in the carved segment table (README of
  npl-segment-006-S3FS-2026-12-21, round 38 step 2). Every (frame, 006 page) pair fetched on page table 4 in this run
  (54 pairs) had a DMA load of exactly the carved page into that frame before it: 0 frames ran 006 code from a page
  that did not come from the disc words.
- **Resident**: a routine of the committed `resident-SINTRAN-DATA_commoncode.json` is seen run when its start was
  fetched with virtual address = physical address. The resident sits at physical 0 (the round-28 dump: 347 of 348
  words equal to the carve). 421 fetch keys hit a physical word below 176000 under a different virtual address
  (page tables 9, 1, 7); those are not counted for the resident. The resident's own words were not in the write
  ranges, so this run does not show whether they were changed in memory.

## Results

| | routines | seen run | not seen run |
|---|---|---|---|
| 006-S3FS (`006-S3FS.json`) | 333 | **129** | 204 |
| resident (`resident-SINTRAN-DATA_commoncode.json`) | 358 | **160** | 198 |

**Rule B** (the 73 starts not in 006's own symbol list, round 35: 62 in no list, 11 with a SYMBOL-1-LIST name):
**23 of 73 seen run**, all on page table 4.

- Seen, in no list (16): 031610 051552 052151 052641 067711 073076 075115 075133 075554 075555 075577 076651 077525
  077675 100116 103313.
- Seen, SYMBOL-1-LIST name (7): SETOL 050666, UECOM 050701, UELOG 050726, IOUT 051377, RSIO 051430, MBECH 051476,
  UEADM 065453.
- Not seen (50): 026653 035064 035750 036335 042430 042432 051444 051644 052062 052306 052464 052663 053030 057155
  057374 061367 063265 063267 063277 066036 071376 073075 075557 075563 075571 075643 076741 077214 077530 100115
  100120 100310 100553 104361 104362 104764 105243 107364 107725 110376 110765 111463 112005 112215 123415 131630,
  and COMSB 050673, TRTER 122606, CPFTS 100554, ERLIS 060033.

**Rule A** (JMP I / JPL I P-relative through a pointer cell follows the cell's carved value). Sites: every word of
`006-S3FS.bin` of the form JMP I d / JPL I d (P-relative, word & 177400 = 125000 or 135000) that the committed walk
(`walk-summary.json` `class`) puts in any class but data: **1,922 sites, 1,635 cells**.

| question | answer in this run |
|---|---|
| were the pointer cells written? | **No CPU write** to any of the 1,635 cells while its frame held its 006 page. The only writes were the DMA page loads, and every load recognised as a 006 page was equal to the carved page word for word, so each cell then held its disc value |
| how many cells were in memory at all | 1,270 of 1,635 are on the 39 pages loaded in this run; 14 pages (25 26 30 35 36 38 40 41 42 45 46 47 48 49, counted from 026000) were never loaded, so their cells were not seen |
| did each jump through a cell go to the disc value? | **589 sites ran** (site fetched on page table 4); for **all 589** the cell's disc value was fetched as an instruction on page table 4; **0** ran without it |

What this does not prove: a site and its target both fetched shows the target ran, not that this jump led there
(the record has no order of fetches). The stronger part is the write log: no CPU write reached a cell, and the cell's
frame held disc words, so the CPU's rule (ND-06.014, JMP I takes the word at P+d) leaves no other target. That holds
for this run only. The frames a 006 page went to are known only from DMA loads; a page put in a frame by the CPU
(not by DMA) would not be followed, but no page-table-4 fetch came from such a frame. Pages 51 and 52 have equal
carved words; 126 DMA loads matched them, some of which are **GUESS, NOT VALIDATED** loads of other segments' pages
with the same words. They do not change the count of cell writes (0).

### 006-S3FS routines not seen run (start, first name), 204

```
026000 FCSTA, 026106 WLOCQ, 026351 500MT, 027530 SLRMO, 027622 GPHPA, 030150 ACOPY, 030267 CABST, 030570 MABST
030656 FDABS, 030733 SABST, 031000 SINBT, 031064 SUCPB, 032741 7MCTY, 033311 FBREL, 033347 CDATF, 033374 SDATF
033544 CTOWQ, 034032 LOCKQ, 034062 UNLCQ, 034113 WRITQ, 034147 READQ, 034202 INITQ, 034223 FINDQ, 034305 RSPQB
034643 G3BUF, 035112 R3BUF, 036752 SSIZE, 037157 RSSPG, 037565 CHDEN, 040162 REENB, 040221 WDIRS, 040310 MOCTA
040473 DECIT, 040704 TWODE, 041732 DUMP, 042003 CHANG, 046120 FERRO, 047204 GNAMR, 047262 SPACI, 047365 TSTWP
051025 TPAGF, 053217 RUSPW, 054130 GMFKN, 054741 COLUN, 055263 GDEFD, 057505 DIRUN, 061044 MDEAB, 061735 SHRIN
062314 INSUS, 062556 RMVAL, 062676 RMUSF, 063022 CPUST, 064410 CRNEW, 066514 TER20, 066735 OFRND, 067416 TST22
067572 SPCLO, 072072 SBLOP, 072620 SMAXB, 074316 INSQB, 074443 GPUPI, 074510 DFPAG, 100130 FWRT, 101043 FOPTB
101201 DEENT, 101303 CHDUO, 101537 CHLDN, 102021 RDISK, 103350 BCLOS, 103417 SETUP, 103463 WCI, 103602 SETW
103706 SMAX, 104035 MROBJ, 104410 DWOBJ, 105010 MRUSE, 105432 GUIOI, 105552 SFACC, 106043 SETTF, 106212 RSPQE
106307 APSPF, 106377 SUSCN, 106562 RUSCN, 107106 WDIEN, 107401 RESDI, 107434 500RD, 110050 COPAG, 110472 DELPG
111013 MGFIL, 111210 FOBJN, 111501 SDRUS, 111563 MFFSC, 113234 MGFNA, 113312 GTYPR, 114036 GTOPF, 115317 RDRUI
120037 CHNAM, 122606 TRTER, 122712 CALAB, 123142 RMAGT, 123435 SPARM, 123525 OPENF, 123640 CONNF, 123741 CLOSF
124476 SBLOS, 124542 SPERO, 124570 SBYTP, 124635 SBLOC, 124701 RELFI, 125033 WHEFI, 125510 OPRTF, 125656 XFPEN
125711 CORTF, 126050 XFCNN, 126104 CLRTF, 126176 OPENS, 126514 SAVDI, 131256 SRESD, 133343 GPOOL, 133637 CHRON
133701 RGPOO, 134030 GDINA, 134122 RGDIN, 134206 QUINI, 134303 CLTOT, 134346 DCPOO, 134516 RCPOO, 134670 ECLCO
134721 WNKER, 135010 WBDIO, 135075 WERRE, 135155 FPOOL, 135307 CPOOL, 135414 AREST, 135475 OPARE, 135557 CLALL
135636 DPOOL, 135711 DSHIN, 136056 GVACD, 136123 CRPRT, 136162 OPPRT, 136252 CRMSG, 136312 DCRPR, 136352 DOPPR
136443 DCRMS, 136506 CLPRT, 136544 DCLPR, 136613 WRMSG, 136650 SNMSG, 136705 RCMSG, 136741 CRDIR, 137500 ALBIT
137731 RNDIR, 141042 RLDIR, 142574 CLEAS, 142614 LIMAS, 143165 DLMST, 143423 CRUSE, 144017 RNUSE, 144265 DLUSE
144612 GIUSE, 145214 TAUSE, 146222 DUUSE, 146344 CHUSE, 146506 CHANP, 146702 CLPAS, 146763 CRFRI, 147160 DLFRI
147311 SFRIA, 147457 SIFRI, 147516 LIFRI, 154234 XRTRF, 154367 DUPAG, 154536 CHPAG, 154673 DUBIT, 155061 CHBIT
155251 DUOBJ, 155357 CHOBJ, 157415 RESFI, 157730 UNDIR, 160070 SMSSI, 160276 LIALL, 160457 LSTFI, 160700 FILOG
161011 STARS, 161447 STSPL, 161610 STPRI, 161622 STAPR, 162122 LSPOQ, 165307 FPERI, 165361 FFILI, 165567 MSPQE
166243 SNSPC, 166541 BSPRI, 167012 DSCON, 167202 SSFOR, 167347 LSFOR, 171255 SETAL, 171306 COPBF, 171606 UTTEX
171675 SPRIN, 172244 PRIFF, 172261 FDREL, 172646 TRAPR
```

### Resident routines not seen run (start, first name), 198

```
000215 ER126, 000334 ER205, 000340 ER209, 000342 2ADP, 000344 ER213, 000346 ER215, 000354 ER221, 000356 ER223
001016 GND5P, 001020 SG102, 001030 SG103, 001037 MSXMK, 001040 SG104, 001051 ENOSW, 001052 NOPHS, 001114 S1114
001115 FIX5D, 001117 S1117, 001121 S1121, 001122 S1122, 001123 S1123, 001124 S1124, 001127 S1127, 001131 S1131
001732 COPYT, 002136 EFUNR, 002235 BDBRK, 002336 E2336, 002627 MLMOV, 002677 RV2, 002721 OSTER, 003547 CEXIT
003551 TEXIA, 004046 RTLPA, 004545 SABRG, 004565 FXTAD, 004603 BGERR, 005056 X9HNT, 005150 DAMON, 005176 PX8CL
005212 XCLNU, 005627 TDWGE, 007444 P2XMS, 007570 MERRC, 007772 SCCLD, 010055 DISPC, 010064 DISMC, 010121 ENACA
010301 DOWNP, 010306 CXLOC, 011312 ANTIJ, 011514 TRLCC, 012201 9ERRA, 013213 SPRT7, 013315 SPR10, 013352 DOLVE
013526 DOREM, 014263 GBRKD, 014510 SBRKD, 016063 CHMTA, 016077 CHNOT, 016113 CMTNO, 017622 XISWT, 017751 CXRES
017777 MACTD, 020014 SMATI, 020720 SVRBL, 021216 CXCFR, 021321 DMLPC, 021342 DMCLP, 021361 XRTEN, 021575 ZDALT
021636 ACT12, 021662 STL12, 021700 STL13, 021716 ICHAI, 021766 TSTCH, 021772 DICHA, 022005 DOCHA, 022100 MTCLD
022137 VDMAC, 022203 ESC5O, 022343 CALLR, 022507 TER50, 022554 X5MCS, 022570 ITO50, 022704 IFM50, 022763 LOWAC
022764 XLOWA, 022775 SETIO, 023000 NWREM, 023025 OKMON, 023030 MONIC, 023101 FSYSI, 023203 X5DCN, 023320 SPITM
023364 PNW5S, 023624 GCPUD, 023647 GETC5, 023662 RN5ST, 023670 WN5ST, 023706 NNJ05, 024041 NNJ06, 024051 BAK16
024103 F5DBH, 031204 DT135, 031206 0CLDE, 031215 DT160, 031221 0CHME, 031237 DT285, 031250 DT300, 031261 DT450
031272 DT460, 031314 DT470, 031336 DTSSS, 031346 3UTXT, 031377 FOCTU, 031423 7INBT, 031441 7OUTB, 031452 FDRI2
032052 DF2BB, 032121 SLV11, 032130 BRET, 032136 D2DF3, 032141 SWAPP, 032145 XRTCH, 032150 RTCHE, 032157 P2IPI
032206 FINBT, 032226 MPIOM, 032230 XMLGI, 032236 M500, 032240 MMLAM, 032242 BMFIX, 032247 BMCAL, 032324 MOFIA
032326 MOFIB, 032330 MOFI2, 032354 D3DF1, 032355 OUTBT, 032640 MSTUS, 032646 D4DF3, 032650 RTWT, 032653 CHBME
032656 PSBRT, 035025 SINCH, 035034 FINDS, 035056 LNKSE, 035071 LNKXS, 035077 1CLAM, 035103 SLAMU, 035105 CLAMU
035611 CLERT, 035643 SETRT, 035656 T5ERR, 035672 T5TRP, 035677 SEGCH, 035706 TOCTM, 053423 GLOGD, 055341 DT43R
061434 GCPUN, 061441 BD08R, 061451 BCCOM, 061454 BD08W, 061467 BD09R, 061502 BD09W, 061515 BD10R, 061522 SVSPE
061530 BD10W, 061531 MNNXT, 061532 DUMF, 061535 WAIF, 061543 BD11R, 063320 CBPOO, 075010 BDTTY, 075011 BQ06O
076714 HOLI4, 077400 FAERO, 077402 FAERR, 077711 LTSPR, 077720 ERPRI, 077723 EIPIT, 101637 HIL12, 101707 CHNSW
101714 HOF13, 102056 HIF13, 102164 INTCH, 102206 HIL13, 102276 PRHIS, 102307 HODIN, 102310 HODI1, 102365 MPAGE
102404 HOL14, 102413 RERRP, 102525 GERDV, 102723 EXHEN, 102737 Z0PHY, 103004 PIO02
```

## Commands

```
cmake -S <nd100x> -B <build> -DCMAKE_BUILD_TYPE=Release && cmake --build <build> -j4
# driven with nd100x tools/nd100x_expect.py: Nd100x(exe=<build>/bin/nd100x, boot="smd", smd0=<SMD0-org.IMG>,
#   work_dir=<scratch>, extra_args=["--record-code=<scratch>/code.txt",
#   "--record-writes=<scratch>/ranges.txt,<scratch>/writes.log"]), the session above, then 600 s idle
```

The mapping script read `code.txt`, `writes.log`, NDInsight `versions/L-VSX-500/segments/006-S3FS.bin`, the committed
`006-S3FS.json`, `walk-summary.json` and `resident-SINTRAN-DATA_commoncode.json`. The record files, the disc copy and
the scripts were deleted afterwards.
