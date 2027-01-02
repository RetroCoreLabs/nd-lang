# File and terminal I/O with PLANC-500 and COBOL-500 on both lanes, 2026-12-01

Lane 1: nd500x 0146694 `--monitor` (ndmonlib 07abb2f), private roots
(`tools/oracle/run-probes.sh` for PLANC). Lane 2: SINTRAN III VSX/500 L on nd100x dbb5604 with its
ND-5000, private copies of the packs (`tools/image/lane2-probes.sh` for PLANC). No real ND machine.

## 1. PLANC-500 probes (tools/image/nd500-probes/GIO1-GIO3)

| Probe | What it does | Lane 1 | Lane 2 |
|---|---|---|---|
| GIO1 | terminal: a line with `$`, a text without CR LF and more text after it, a 150-byte line, 2B OutByte of L LF C CR X CR LF, a last text without CR LF before the end | runs | runs, same |
| GIO2 | OPEN 'W' of `"GIO2-D"`, five OUTPUTs (`$` lines, an integer, an empty line, a last line without `$`), CLOSE; OPEN 'R', FILESIZE, 1B InByte to the end, two 1B past the end | runs | runs, same |
| GIO3 | 2B OutByte writes AB CR LF, CD LF, EF CR, GH CR LF, 60 digits CR LF, IJ; OPEN 'R', INPUT 'A80' to the end, one INPUT past the end | runs | runs, same |

Compared, all equal: the compiler messages, the NRF, the program output (lane-2 `output.txt` against
lane-1 `NAME.out`), the written data files byte for byte (`GIO2-D:DATA` 41 bytes, `GIO3-D:DATA` 78
bytes), and the raw console bytes of the program (lane 1 from the nd500x output, lane 2 from the
session log). The domains differ only in the link lock (bytes 0-3).

What the programs show (the same on both lanes):

- OUTPUT `$` writes CR LF, to the terminal and to a file. OUTPUT returns the bytes moved (10 for
  `ONE LINE$`, 150 for the long line).
- 2B to the terminal passes LF and CR as they are (`L` LF `C` CR `X` CR LF).
- A text without CR LF stays on the line; the next OUTPUT goes on after it.
- 1B on a file opened with PLANC OPEN 'R' gives every byte, CR LF as two bytes; at the end error 3,
  and error 3 again on each further 1B. FILESIZE of the 'R' file is the byte count (41).
- INPUT 'A80' ends a record at CR (the LF after it is skipped); a bare LF does not end it (`CD` LF
  `EF` comes back as 5 bytes); unread places keep what was there. The last text without a line end
  (`IJ`) is not returned: INPUT gives error 3 with out-value 3. One more INPUT gives error 3 again.
- After the program, lane 2 prints CR LF `@` (SINTRAN's command level); lane 1 prints LF
  `-- program exited ... --` LF `@`. That is the nd500x shell's own notice, not program output.

## 2. COBOL-500

**Where it is.** No COBOL compiler on `~/ND500USERS` (only `COBOL-85-LIB.NRF` and
`LINKER-AUTO-COB.JOB`) or on ND5000.IMG. The archive floppy `210177K01-XX-01D` (md5
6a774ca2eac376a4a060d5a375d6ad2c, archive file `ND-disk-00092.img.gz`) holds COBOL-85-K01
as an old-format domain (:PSEG/:DSEG/:LINK and DESCRIPTION-FILE:DESC) and COBOL-85-LIB-K01:NRF; no
installer and no install mode file.

**Install on lane 2.** The floppy has no install program, so the install uses the way ND documents
for moving a domain to another installation: the Linkage-Loader's `COPY-DOMAIN` with the source
prefixed by directory and user (ND-500 Loader Monitor ND-60.136.04, 6.1.8), then
`DEFINE-STANDARD-DOMAIN COBOL` (the COBOL manual ND-60.144.3, 1.3.1, starts it with `@ND COBOL`).
Script: nd100x `tools/installs/cobol-85-k01/install.py`, on a pack that has the reentrant
ND-500-MONITOR and the LINKAGE-LOADER (nd100x `tools/installs/nd500-monitor-reentrant`, then
`linkage-loader-h02`). On SYSTEM it makes COBOL-85-K01:PSEG/DSEG/LINK (byte-equal to the floppy),
an entry in SYSTEM's DESCRIPTION-FILE:DESC (`Domain no. 2: COBOL-85-K01 SA 1000001720`) and
COBOL-85-LIB-K01:NRF; `LIST-STANDARD-DOMAINS` shows `COBOL (Standard domain is initialized)` with
`(PACK-ONE:SYSTEM)COBOL-85-K01:PSEG`.

## 3. COBOL-85-K01 on lane 2 (2026-12-02)

Lane 2: a copy of the COBOL500 pack on nd100x, user LANE2 added, CIO1.COB (CR LF) as LANE2's CIO1:COB, EXCEPT-LIB-D02:NRF put on SYSTEM.

**Lane 2.** `ND COBOL`, `COMPILE CIO1,"CIO1:LIST","CIO1"`: 0 errors, 1 warning, 1
obsolete. ND LINKER-B01: OPEN-DOMAIN "CIO1", LOAD CIO1, LOAD (SYSTEM)COBOL-85-LIB-K01, LOAD
(SYSTEM)EXCEPT-LIB-D02, CLOSE (warns: no LINKER-AUTO-COB:JOB). `ND CIO1` printed:

```
ONE LINE
NUMBER 1234
ABCDEFGHIJ... (100 characters)
OPEN OUTPUT 00
WRITE 00
CLOSE 00
OPEN INPUT 00
[
FIRST LINE
SECONDTHIRD BEFORE
FOURTH] 00
END 10
RECORDS 0001
** COBOL Runtime Error in line 49: I-O error; Status: 46
** File name:    CIO1-D:DATA
```

CIO1-D:DATA, 49 bytes: `CR LF "FIRST LINE" CR LF "SECOND" "THIRD BEFORE" CR LF "FOURTH BEFORE" CR LF`.
The four WRITEs reach SINTRAN as one 144B function 1 (Write-Record) at CLOSE, then 73B with 60B
(nd100x MON log: `MON 144B args: 0x1 ... 0x41 0x800`, `MON 73B args: 0x41 0x30`). The READ gives the
whole file as one record, as before.
