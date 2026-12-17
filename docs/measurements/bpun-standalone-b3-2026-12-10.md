# The 86 stand-alone :BPUN programs: lane 2 and sintranx compared (2026-12-10)

Question (sintranx PLAN B3): `measurements/bpun-start-2026-12-09.md` section 4 found 86 :BPUN files
that sintranx ends with `ERROR 24 ... PRIVILEGED INSTRUCTION` and one with `ILLEGAL INSTRUCTION`; only
three were compared with lane 2. Does real SINTRAN III give the same answer for the others?

Answer: yes for the line that matters. All 86 programs below print the same first line on lane 2 and in
sintranx, to the address. The lines around it differ (section 4); those go into sintranx
`src/docs/BUGS.md` S75. They are not stops, so nothing is added to `not-implemented-stops.md`.

Done by an AI session in WSL; no real ND hardware.

## 1. The list, and how it was made

No file named the 83 programs. The list was made again the way section 4 of
`bpun-start-2026-12-09.md` made it: every :BPUN of SYSTEM in a copy of the B1 test root (242 files) was
typed as `NAME:BPUN` in the B1 test sintranx, and the programs whose answer holds
`PRIVILEGED INSTRUCTION` were taken: 85. The one with `ILLEGAL INSTRUCTION` then (MCOPY-TANB-O01) was
added: 86 in all. That is one fewer than the 86 + 1 of 2026-12-09 (241 files then, 242 now); which file
moved between the groups was not looked into. The three already compared on 2026-12-09 (BIG-RAND-1876C, 100-ERRCOR-2339B and MACM-1718K) were run again with the rest.

## 2. How it was run

- Lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (`tools/image/lane2-commands.sh` as
  in the nd-lang working tree on 2026-12-10, a private copy of `ND5000.IMG`, no telnet port, one
  emulator at a time). The 86 files were put on the copy as LANE2's `NAME:BPUN`; logged in as LANE2,
  each typed as `LOAD-BINARY NAME:BPUN`, then ESCAPE. Two boots: 3 programs, then 83.
- sintranx: the B1 test sintranx (`~/sintranx-b1/bin/sintranx`) on a copy of its root, no window
  (`SDL_VIDEO_DRIVER=dummy`, `SDL_RENDER_DRIVER=software`), MCP port 5931, logged in as SYSTEM, each
  typed as `LOAD-BINARY NAME:BPUN` (built in B1) on terminal 1, and once more as `NAME:BPUN` (the
  owner's extension). The terminal's bytes were read with `terminal_output`.

## 3. First line after the command

LOAD-BINARY on both. "same" = the sintranx line is equal byte for byte. `NAME:BPUN` in sintranx gave
the same line as LOAD-BINARY for 82 programs; for the four with CHECKSUM ERROR it ran them instead (the
:BPUN-by-name path does not check the sum; not looked into, the name form has no lane-2 counterpart).

| program | lane 2 | sintranx |
|---|---|---|
| 100-ERRCOR-2339B | `ERROR 24 AT   4556; PRIVILEGED INSTRUCTION` | same |
| 1158-SIMPL-2219A | `ERROR 24 AT     27; PRIVILEGED INSTRUCTION` | same |
| BIG-RAND-1876C | `ERROR 24 AT   2010; PRIVILEGED INSTRUCTION` | same |
| BIGFUNC-1824I | `ERROR 24 AT  17020; PRIVILEGED INSTRUCTION` | same |
| BIMS-1871C | `ERROR 24 AT   5532; PRIVILEGED INSTRUCTION` | same |
| CACHE-2063D | `ERROR 24 AT  15221; PRIVILEGED INSTRUCTION` | same |
| CARDR-1642A | `ERROR 24 AT   2504; PRIVILEGED INSTRUCTION` | same |
| CHATA-1832A | `ERROR 24 AT   1215; PRIVILEGED INSTRUCTION` | same |
| CONFI-INV-1672M | `ERROR 24 AT  27353; PRIVILEGED INSTRUCTION` | same |
| COP-VERIFY-2035D | `ERROR 24 AT  10566; PRIVILEGED INSTRUCTION` | same |
| COP-VERIFY-2035E | `ERROR 24 AT  10047; PRIVILEGED INSTRUCTION` | same |
| COP-VERIFY-H00 | `CHECKSUM ERROR` | same |
| COP-VERIFY-J01 | `ERROR 24 AT  14252; PRIVILEGED INSTRUCTION` | same |
| DRUMS-1297A | `ERROR 24 AT      2; PRIVILEGED INSTRUCTION` | same |
| DS-BDSEG-D03 | `ERROR 24 AT  17505; PRIVILEGED INSTRUCTION` | same |
| DS-BDSEG-D04 | `ERROR 24 AT  17505; PRIVILEGED INSTRUCTION` | same |
| DS-DDSEG-D03 | `ERROR 24 AT  72235; PRIVILEGED INSTRUCTION` | same |
| DS-DDSEG-D04 | `ERROR 24 AT  72235; PRIVILEGED INSTRUCTION` | same |
| DS1172-2282C | `ERROR 24 AT   3222; PRIVILEGED INSTRUCTION` | same |
| DSERV-1395A | `ERROR 24 AT   1525; PRIVILEGED INSTRUCTION` | same |
| ECCTEST-2224B | `ERROR 24 AT     22; PRIVILEGED INSTRUCTION` | same |
| ERRCOR-2112A | `ERROR 24 AT   2223; PRIVILEGED INSTRUCTION` | same |
| ES-PICT-2216A | `ERROR 24 AT     25; PRIVILEGED INSTRUCTION` | same |
| EXTEN-ONE-1519B | `ERROR 24 AT    707; PRIVILEGED INSTRUCTION` | same |
| F32-MAC-1628C | `ERROR 24 AT      1; PRIVILEGED INSTRUCTION` | same |
| FL-LOOPS-1996A | `ERROR 24 AT      1; PRIVILEGED INSTRUCTION` | same |
| FLOATING-1529D | `ERROR 24 AT   3461; PRIVILEGED INSTRUCTION` | same |
| FLOPP-FORM-1990B | `ERROR 24 AT   4727; PRIVILEGED INSTRUCTION` | same |
| FLOPP-TO-WIN-E00 | `ERROR 24 AT  60037; PRIVILEGED INSTRUCTION` | same |
| FLOPP-TO-WINCH-A | `ERROR 24 AT  47267; PRIVILEGED INSTRUCTION` | same |
| FLOPP-TO-WINCH-B | `ERROR 24 AT  53430; PRIVILEGED INSTRUCTION` | same |
| FLOPP-TO-WINCH-D | `CHECKSUM ERROR` | same |
| FLOPPY-FU-1986F | `ERROR 24 AT   5073; PRIVILEGED INSTRUCTION` | same |
| FLOPPY-MON-2010G | `ERROR 24 AT      3; PRIVILEGED INSTRUCTION` | same |
| FLOPPY-MON-H00 | `ERROR 24 AT      3; PRIVILEGED INSTRUCTION` | same |
| FLOPPY-MON-H01 | `ERROR 24 AT      3; PRIVILEGED INSTRUCTION` | same |
| FLOPPY-RAN-1988B | `ERROR 24 AT   2001; PRIVILEGED INSTRUCTION` | same |
| FOUR-CH-1418E | `ERROR 24 AT      4; PRIVILEGED INSTRUCTION` | same |
| GREMS-2231G | `ERROR 24 AT   6546; PRIVILEGED INSTRUCTION` | same |
| HDLC-2-2370A | `ERROR 24 AT  17000; PRIVILEGED INSTRUCTION` | same |
| HPMAG-1523C | `ERROR 24 AT    430; PRIVILEGED INSTRUCTION` | same |
| INTER-T-2233A | `ERROR 24 AT   2002; PRIVILEGED INSTRUCTION` | same |
| LP-TEST-1878A | `ERROR 24 AT   1626; PRIVILEGED INSTRUCTION` | same |
| MAC-1415C | `ERROR 24 AT   1626; PRIVILEGED INSTRUCTION` | same |
| MACM-1718K | `ERROR 24 AT 132316; PRIVILEGED INSTRUCTION` | same |
| MACM-1718L | `ERROR 24 AT 132444; PRIVILEGED INSTRUCTION` | same |
| MCOPY-HP-1650G | `ERROR 24 AT   5725; PRIVILEGED INSTRUCTION` | same |
| MEMTOF | `ERROR 24 AT   2001; PRIVILEGED INSTRUCTION` | same |
| MINI-LOAD-H00 | `ERROR 24 AT 176553; PRIVILEGED INSTRUCTION` | same |
| MINI-LOAD | `ERROR 24 AT 176553; PRIVILEGED INSTRUCTION` | same |
| ONE-CHECK-1192A | `ERROR 24 AT   1701; PRIVILEGED INSTRUCTION` | same |
| PARAL-BYTE-1942C | `ERROR 24 AT     13; PRIVILEGED INSTRUCTION` | same |
| PASCAN-2226A | `ERROR 24 AT     22; PRIVILEGED INSTRUCTION` | same |
| PFAIL-12-1940B | `ERROR 24 AT      4; PRIVILEGED INSTRUCTION` | same |
| PFAIL-1355G | `ERROR 24 AT   2131; PRIVILEGED INSTRUCTION` | same |
| PROCES-PAN-1865A | `ERROR 24 AT   1216; PRIVILEGED INSTRUCTION` | same |
| RGCHK-1543D | `ERROR 24 AT   1126; PRIVILEGED INSTRUCTION` | same |
| RTC-12-1902B | `ERROR 24 AT   1434; PRIVILEGED INSTRUCTION` | same |
| S1172-2235C | `ERROR 24 AT   4162; PRIVILEGED INSTRUCTION` | same |
| STC-RUNNER-2410B | `ERROR 24 AT  27271; PRIVILEGED INSTRUCTION` | same |
| STC-TEST-2411E | `ERROR 24 AT  34626; PRIVILEGED INSTRUCTION` | same |
| SUPER-RAND-2222C | `ERROR 24 AT   3034; PRIVILEGED INSTRUCTION` | same |
| T-32B-FLOA-1860B | `ERROR 24 AT     23; PRIVILEGED INSTRUCTION` | same |
| TANB-MAG-1559G | `ERROR 24 AT   6426; PRIVILEGED INSTRUCTION` | same |
| TANB-MAG-1559H | `ERROR 24 AT   6426; PRIVILEGED INSTRUCTION` | same |
| TCODR-1299A | `ERROR 24 AT     22; PRIVILEGED INSTRUCTION` | same |
| TECOD-1451E | `ERROR 24 AT    574; PRIVILEGED INSTRUCTION` | same |
| TERMBUF-1751A | `ERROR 24 AT   2315; PRIVILEGED INSTRUCTION` | same |
| TESTMONO-1534A | `ERROR 24 AT  16410; PRIVILEGED INSTRUCTION` | same |
| THREE-CH-1528D | `ERROR 24 AT     21; PRIVILEGED INSTRUCTION` | same |
| TLINE-1541B | `ERROR 24 AT   1245; PRIVILEGED INSTRUCTION` | same |
| TREAL-1399B | `ERROR 24 AT   1136; PRIVILEGED INSTRUCTION` | same |
| TREPU-1269C | `ERROR 24 AT   1330; PRIVILEGED INSTRUCTION` | same |
| TSTAD-1870B | `ERROR 24 AT   1474; PRIVILEGED INSTRUCTION` | same |
| TTEST-1206A | `ERROR 24 AT   2143; PRIVILEGED INSTRUCTION` | same |
| TWO-CHECK-1190A | `ERROR 24 AT    512; PRIVILEGED INSTRUCTION` | same |
| WINCH-TO-FLO-E00 | `ERROR 24 AT  54214; PRIVILEGED INSTRUCTION` | same |
| WINCH-TO-FLOPP-A | `ERROR 24 AT  47165; PRIVILEGED INSTRUCTION` | same |
| WINCH-TO-FLOPP-B | `ERROR 24 AT  51402; PRIVILEGED INSTRUCTION` | same |
| XMSG-KE-S-CX-J00 | `ERROR 24 AT 140202; PRIVILEGED INSTRUCTION` | same |
| XMSG-KE-S-NX-J00 | `ERROR 24 AT 140202; PRIVILEGED INSTRUCTION` | same |
| XMSG-KERN-CX-J00 | `ERROR 24 AT 140202; PRIVILEGED INSTRUCTION` | same |
| XMSG-KERN-NX-J00 | `ERROR 24 AT 140202; PRIVILEGED INSTRUCTION` | same |
| XMSG-KERN-NX-L03 | `ERROR 24 AT 140202; PRIVILEGED INSTRUCTION` | same |
| XMSG-KERNEL-K | `CHECKSUM ERROR` | same |
| MCOPY-TANB-O01 | `CHECKSUM ERROR` | same |

## 4. Differences in the lines around it

Raw bytes for CACHE-2063D (the same shape for every ERROR 24 row; `\r\n` = a line end):

| | after the echoed command |
|---|---|
| lane 2 | `\r\n` `  ERROR 24 AT  15221; PRIVILEGED INSTRUCTION\r\n` `\r\n` `\r\n` `@` |
| sintranx | `\r\n` `\r\n` `  ERROR 24 AT  15221; PRIVILEGED INSTRUCTION\r\n` `\r\n` `-- dump PROGRAM-008:DUMP --\r\n` `\r\n` `@` |

1. One empty line before the ERROR 24 line on lane 2, two in sintranx.
2. sintranx prints `-- dump NAME:DUMP --` and writes that file into the user's area; lane 2 prints no
   such line and LANE2 held no file but the 83 :BPUN files after the run. After LOAD-BINARY the dump is
   called `PROGRAM-nnn`, after `NAME:BPUN` it is `NAME-001`.
3. Lane 2 then prints the error-device report on the same terminal (the console is the error device
   there): `ERROR   * 15B:44B * <date time> * BAK01.<address>B`, `SINTRAN III Runtime System`,
   `Privileged instruction`. Whether sintranx has an error device to print it to was not looked into;
   not compared.

The four CHECKSUM ERROR rows are equal byte for byte (`CHECKSUM ERROR\r\n@`).

Recorded as sintranx BUGS S75. The other :BPUN groups of `bpun-start-2026-12-09.md` section 4 (the 154
"other") are rows L1-L3 of `not-implemented-stops.md` and were not part of this comparison.
