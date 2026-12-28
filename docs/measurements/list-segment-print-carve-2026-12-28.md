# LIST-SEGMENT of a segment that exists: what L07 prints (carve and prediction, MON lane high, 2026-12-28)

For ndmonlib BUGS M234 and Q156: the prediction to read boot 766 against, so the build can follow at once. Read from
NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/003-S3CP.dis` and `segments/003-S3CP.bin` (load base
030000B). Labels: **[R]** read in the code or the data; **[M]** measured; **[NV]** NOT VALIDATED.

## The routine

The command table gives LIST-SEGMENT at LISTS 072412B **[R]** (`command-processor/cmdtable-L07.generated.md` row 36).

1. 072414B-072415B: the question text at 033363B, `SEGMENT (NAME OR NUMBER (OCT)): `, then the field reader through
   072533B = 035720B **[R]**. It returns the segment number in A. How a NAME becomes the number there was not read
   **[NV]** (the unknown-name answer ILLEGAL SEGMENT NAME of boot 772 comes from that reader).
2. 072416B-072422B: the number must be above 0 and below the word at 004015B (through 072534B); otherwise the text at
   031402B, `ILLEGAL SEGMENT NUMBER` **[R]** (boot 192 measured 0 and the empty answer **[M]**).
3. 072423B-072432B: MOVEW of 8 words from the segment table: address = number * 10B (072535B) + the word at 004321B
   (through 072536B), into the command processor's buffer at 145116B (072537B) **[R]**. So an entry is 8 words.
4. The print, each text through B-35 and each number through 040325B (072542B), each line ended by CRLF 026750B
   (072544B) **[R]**:

| Line | Texts and values, in order |
|---|---|
| 1 | CR LF (the `$` that starts the text at 072221B), `FIRST PAGE:   `, entry word 2; ` LENGTH:    `, entry word 3; CR LF |
| 2 | `SEGMENT FILE: `, entry word 5 shifted right 13 (its top 3 bits); ` MASS. ADR: `, entry word 4; CR LF |
| 3 | the names of the bits set in entry word 6, each followed by its space, from bit 15 down; CR LF |
| 4 | the names of the bits set in entry word 5, the same way; CR LF |

The command loop then adds its own CR LF before the `@`.

5. Numbers (040325B): octal, right-justified in 7 places, then `B` (boot 192: `      0B`, `    376B` **[M]**).
6. The bit names, from the tables at 072352B (word 6) and 072372B (word 5); a zero pointer prints nothing **[R]**:

| Bit | Word 6 | Word 5 |
|---|---|---|
| 15 | WPM | - |
| 14 | RPM | - |
| 13 | FPM | - |
| 12 | WIP | - |
| 11 | PGU | - |
| 10 | RING2 | - |
| 9 | RING1 | DEMAND |
| 5 | - | FIXC |
| 4 | - | REE-SUB |
| 3 | PITFIXED | PROTECT |
| 1 | FIX | INHIB |
| 0 | NOCLEAR | OK |

Word 5's bits 15-13 are the segment file number (line 2), and its table has no names for them. The `OK` text has no
space after it in the data **[R]**; whether the printer adds one was not read **[NV]**. The loop runs X from 0 to 16
(17 steps); step 16 reads the first word of the next table, which is 0 for both **[R]**.

## Checked against boot 192 (LIST-SEGMENT 1, SYSTEM) [M]

`~/mlow-keep/b192-session.log`: after the echo CR LF, `\r\nFIRST PAGE:         0B LENGTH:        376B\r\nSEGMENT FILE:
      0B MASS. ADR:       0B\r\nWPM RPM FPM RING1 \r\n\r\n\r\n@`. This fits the routine: word 2 = 0, word 3 = 376B,
word 5 = 0, word 4 = 0, word 6 with bits 15, 14, 13 and 9 set (161000B), word 5 with no bits set (the empty line 4).

## Prediction for boot 766 (NV until it lands)

For any segment, the same four lines filled from its 8-word entry, numbers as `%7oB`. ndmonlib can print it only
for a segment whose entry it knows: the first page, length, segment file, mass address and the two flag words. Its
segment list (SEGMENTS.JSON, mon_segments.c) keeps a name, a number and a file, not these words, so the build needs
those values from somewhere measured (the open question for Q156), or the entry stops by name.

## Open

- How the field reader at 035720B turns a name into the number **[NV]**.
- Where the words of the table at 004321B come from for a segment ndmonlib loads itself **[NV]**.

## How a segment NAME becomes the number (added 2026-12-28)

Read from `003-S3CP.dis` and `.bin`. The reader LISTS calls (035720B, an entry of AGPAR) looks at the first character
through the character classifier 036667B and jumps on its class (035766B-035777B) **[R]**. One of the targets,
036272B, reads a word of letters and digits **[R]**:

- 036301B-036323B: a run of digits, with an optional `D` or `B` after them, goes back to the number reader **[R]**.
- 036342B-036373B: otherwise the characters are packed 6 bits each (036104B) into B-173B..B-171B, three words
  **[R]**. A first character of class 1 gives the error at once (036356B-036362B). After the 7th character the count
  test at 036367B-036372B (7 > count) fails and gives the error, so by this code a name may have at most 6
  characters **[R]**. Real behaviour for 7 and 8 characters is NOT measured **[NV]**: S3XMSGD has 7.
- 036405B-036421B: when B-176B is `S` (123B) the packed name goes to 037711B, the segment entry of the name
  lookup **[R]**. B-176B is the value 027235B (O1REA) returned at 036272B, so it is not the typed character but a
  mode the command gives (by this reading **[NV]**; `G` 107B is the other value tested, at 036334B).
- 037711B: it unpacks the name back to text ending with an apostrophe and runs the MON call stored at 037710B,
  **MON 322B GetSegmentNo (GSGNO)**, through `EXR` (037756B-037765B) **[R]**. The other entry, 037720B, does the same
  with MON 151B (GetRTAddress) at 037707B for RT program names **[R]**. So the segment table search, and the rule for
  shortened names, is GSGNO's (S3CP 041424B), the same one MON 322B gives a program. ndmonlib's 322B worker already
  answers it from the host's segment list (lane 2 probes MONSG, MONSG4, MONSG5; mon_322B_GetSegmentNo.c).
- A name GSGNO does not find takes the normal return (036421B, `JMP I` to 036260B): `LDA 11` loads 336B from
  036271B, and MON 64B prints **ILLEGAL SEGMENT NAME** (036243B-036247B) **[R]**. This is what boot 772 measured for
  PICD01 **[M]**. A name it finds takes the skip return to 036157B with the number in A, and LISTS goes on as for a
  typed number **[R]**.

So for ndmonlib: LIST-SEGMENT <name> = MON 322B's lookup of that name, then the number form above. The name rules
(how short a form matches, at most 6 characters) are GSGNO's and the reader's; only PICD01 (unknown) is measured.

## Open: which control letter is AGPAR's mode (added 2026-12-28)

Each question text starts with two control letters before its words: LIST-SEGMENT "GG" (033363B),
LOAD-REENTRANT-SEGMENT's segment question "GS" (032736B), its file question "S " (033413B). CLEAR-REENTRANT-SEGMENT
and DELETE-REENTRANT read through 035700B with "N " (033114B), not through AGPAR's entries. The 322B lookup (037711B)
is reached only when the mode byte is 'S' (036405B) **[R]**. That does not fit both facts at once: LIST-SEGMENT has
no 'S' but its unknown name printed ILLEGAL SEGMENT NAME **[M]**, and LOAD-REENTRANT-SEGMENT has 'S' but must take a
NEW name. So which letter is the mode, and whether a shortened name matches in the other segment commands, is
**open**. Row MHR-SGSH1 (debugger stop at 036272B for both commands, plus shortened names in
LOAD-REENTRANT-SEGMENT, CLEAR-REENTRANT-SEGMENT and RT-LOADER DELETE-SEGMENT-NAME) measures it.

## UE-FUNC-NO-B01: what 16B is asked and where real waits (prediction, added 2026-12-28)

From the program file (USER-ENVIRONMENT UE-FUNC-NO-B01:PROG, md5 e4848637; header: start 20225B, Bank 1 0-125046B
from file byte 512, Bank 2 2000B-47347B) and the round-81 MON log (`~/ts62-work/res-r81-2.json`, the stored end of
the log) **[R]**:

- The program first waits in 1B InByte (MON at 113566B). The round-81 row typed HELP: the 1B calls returned
  110B 305B 314B 120B 215B (H E L P CR, E and L with bit 7 set). Then come 312B, 321B (function 1), 262B, 143B
  ExecutionInfo (out D=T=45B, the row's terminal 37), 13B, 263B GetDeviceType (A=1), then 16B at 120424B.
- 16B MGTTY is asked with T=45B: the type of the program's own terminal (the 143B answer). It takes no file name.
  sintranx answered A=100000B with the skip return. The YAML (16B_GetTerminalType.yaml): the type is the
  terminal's own, from SET-TERMINAL-TYPE; with nothing set real answers 0 (nd-lang M16, devices 1 and 0). So
  real would answer 0 for terminal 37 on base8u unless something set its type. Where sintranx gets 100000B is
  NOT VALIDATED (the host's start types are the first place to look). Then the program called 65B with A=010066B,
  so the 16B answer is the first candidate for the different path. That link is NOT VALIDATED.
- **Where real waits at 2176B: my first prediction was WRONG and is withdrawn.** nd100-instruction-diffs-2026-12-23.md
  section 5 already measured this on lane 2 with HELP typed. Real still gives USER BREAK AT 2176B, so it is not a
  missing HELP. DAP at ESCER (S3CP 042314B) showed that CMDFF was 144450B, not 0. ESCER then takes its first exception
  and does not copy the program's P, so ESCOP's 002176B is what gets printed. 2176B is therefore not a call the
  program is held in. That fits what I read: Bank 1 word 2176B is LDD ,B -163, and TCCOM and CC-COM-100 have other
  words there. Commit 9cd1d454b (rows UEFN1-3, MON lane low) also says that from terminal 39 real makes 263B, 16B and
  the 65B 10066B as sintranx does. Still open (from that page): which call sets CMDFF, and why round 81's terminal
  differs. The row MHR-UEF1 (debugger stops after 16B and at the 65B, on the row's own terminal) reads the 16B
  answer and whether the 65B is reached.

## Round 81's 22 "SINTRAN error" rows, grouped (added 2026-12-28)

Source: `~/ts62-work/res-r81-1.json` and `res-r81-2.json` (kind "SINTRAN error"), each row's text after the
program name **[R]**. "Real" is the earlier lane-2 measurement named in the last column; I did not run anything
again.

| Error | Rows (address) | What gives it | Real SINTRAN | Lane |
|---|---|---|---|---|
| ERROR 24 PRIVILEGED INSTRUCTION | ACCOUN-SERV-PROG 67402, COP-VERIFY-H00 11512, FILE-MAN-EN-C00 1404, FLOPPY-FU-1986F 5073, MCOPY-HP-1650G 5725, WINCH-TO-FLO-E00 54214, DS-BDSEG-D04 17505, DS-DDSEG-D04 72235, COS-TADADM 110211, FLOPP-TO-WIN-E00 60037, FLOPPY-MON-H01 3, INSTALL-FH-C01 24373 | an I/O or other privileged instruction run by a user program (these are stand-alone or system programs) | SAME text and address (bpun-standalone-b3-2026-12-10.md table; lane-c-round13 for COP-VERIFY-H00; nd100-instruction-diffs-2026-12-23.md sections 6 and the app table) | none |
| ERROR 24 PRIVILEGED INSTRUCTION, start-register case | F32-MAC-1628C 145316 | the program runs its own text as code; an MPY ,X / STD makes an IOT at 145315B | 145316B as the first program after a start; lane 2 gave 145622B after a program that left registers set. Explained by start registers (nd100-instruction-diffs-2026-12-23.md section 1; Ronny's decision on start registers) | none |
| ERROR 24 ILLEGAL INSTRUCTION | DMAC-1915E 126311 (after HELP) | an instruction in its own table at 126311B | SAME (nd100-instruction-diffs-2026-12-23.md section 2) | none |
| ERROR 00 ILLEGAL MONITOR CALL 142 | COS-FSART-E02 20474, COS-COSP-VSX-E02 10261, XMSG-XROUT-L03 21661 | MON 142B ToErrorDevice from a background program; SINTRAN's BMCAL refuses it (illegal-monitor-call-bmcal-carve-2026-12-26.md) | SAME with the same addresses (142b-lane2-2026-12-17.md) | none (XMSG-XROUT-L03 is parked with XMSG work anyway) |
| ERROR 00 ILLEGAL MONITOR CALL 125 | TCPP-D02 102321 | MON 125B from a background program (the same BMCAL check) | SAME with the six AIP-*:SYMB files on the pack (app table) | none |
| ERROR 00 ILLEGAL MONITOR CALL 105 | UE-PSERVER-C03 146252 | MON 105B, after the ISAM error text | SAME with UE-ERMSG-EN-D00:ERR on the pack (app table) | none |
| ERROR 14 OUTSIDE SEGMENT BOUNDS, PAGE NO. 100 | DEBUGGER-F01 7, DEBUGGER 7 | a reference to page 100B, past the program's segment | SAME (app table; core-round37) | none |
| FREE SEGMENT NOT FOUND | TEST-REAL:DOM | the ND-500 domain needs (SYSTEM)FORTRAN-LIB-K02:SEG | SAME through ND-500-MON (app table). Note: real does not start a :DOM by its bare name, sintranx does (Ronny's decision) | none |

So all 22 are the same as real SINTRAN, by earlier lane-2 runs. None of them needs work in any lane. That is
reading, not a new run: the round-81 text was compared with the earlier pages, not with a new boot.

## Round 81's 25 "stops on a file" rows, grouped (added 2026-12-28)

Source: `~/ts62-work/res-r81-1.json` and `res-r81-2.json` (kind "stops on a file"). The missing name and "real" are
from applications-table-2026-12-27.md (rows 160-165, real SINTRAN boots on base8 and c3) **[R]**. The floppy check is
a search of the software archive's `catalog/floppies.json` (1145 records, file names in each record's ndfs list),
done 2026-12-28 **[V]**. No root was changed, and nothing was run.

| Group | Rows | Missing | On a floppy? | Real SINTRAN |
|---|---|---|---|---|
| Not on any floppy (stays) | PICDISP-01, -02, -03, -05, -06, -07, -08, -09, -11, -12, -22 (11, OTS-CRS-SOURC-1) | TAG-NAMES-nn:TAGN | no file named TAG-NAMES on any floppy | stops the same (app table) |
| Not on any floppy (stays) | DATABASE-GENERAT, MELD-LINKER, NORA-FRANZ-LINK, NORA-LINKER, PICASSO-LINKER, IDB-SIMULATOR (6) | PICASSO-DABAS:DATA | no file named PICASSO-DABAS on any floppy | stops the same (app table; PICASSO-LINKER also ends at the same USER BREAK AT 26151B) |
| Not on any floppy (stays) | ACC-S-48-203899B, ACC-S-32-203900A (2) | a 50B open of a name the app table decodes as ACCOUNT-SER-PROG (decoding NOT VALIDATED) | no file of that name. ACCOUN-SERV-PROG:PROG is on floppy CRUNCH (img-df106ec0f633, md5 df106ec0) and is in the test root already | stops the same |
| Needs an entered directory (Q158) | IN-LINK-XX-B01, IN-CONV-XX-A03, IN-NLL-XX-H02 (3) | their own floppy's files: DIRECTORY NOT ENTERED | yes: 211224B01-XX-01D (md5 1097cc3b), 211229A03-XX-01D (58ef6f66), 210319H02-XX-01D (016307c9) | a bare start has no floppy entered. Run from their floppies on m38 they get further (app table). Real is still being measured (row MLA-INLINK, boot 773) |
| Needs an entered directory (Q158) | INSTALL-DS-D (1) | (210691D:F-U)DS-XCOM:PROG | yes: DS-XCOM-A06:PROG on 210691D03-XX-01S (f6f6511f) and 210691D04-XX-01D (73abcb7e) | the same: DIRECTORY NOT ENTERED with no floppy entered |
| Made by an install, not a file to copy | UE-MEMAIN-C03 (1, USER-ENVIRONMENT) | its NDPF file ("Open NDPF file") | UE C floppies hold NDPF files (UE-ME-SW-C03:NDPF on 210518C03-SW-01D, a1fe302f / a218277b; UE-ME-EN-C02:NDPF on 210518C02-EN-01D, c339bde8). Which name the program opens is NOT VALIDATED | the app table: made by a UE C install, which stops at 244B (question 67) |
| Not a file stop | STAR-TREK (1, GAMES) | the runner's HELP was taken as the terminal-type answer, then "ELP" was typed at @ (NO SUCH FILE NAME) | - | not a stop. Which file it asked for first is not in the stored log (app table) |

Count: 11 + 6 + 2 + 3 + 1 + 1 + 1 = 25. Nothing can simply be added to the test root from a floppy. The floppy
groups need an entered directory (Q158) or an install, not a copy.

## Round 81's 17 "END OF FILE at load" rows, grouped (added 2026-12-28)

Source: `~/ts62-work/res-r81-1.json` and `res-r81-2.json`. Every row is `LOAD-BINARY <name>` answered CR LF
"END OF FILE" CR LF CR LF @, with no program run and no MON log (no program started) **[R]**. What reads past the
end: the LOAD-BINARY command itself (ndmonlib's :BPUN loader, src/support/mon_binary.c), reading the file for a
block start and reaching the end first. It is not a program call, and not device 0. File shapes are from
r64-end-of-file-rows-2026-12-26.md (sizes and leading zero bytes) **[R]**.

| Rows | File shape | Real SINTRAN | Lane |
|---|---|---|---|
| ENCOS-SER-B2/B3-B01, XDA0002, TCP-SER-B0/B1/B2/B3-D02, DMAC-1915G, RONNY, INSTRUCTION-B, MEMTOF-2326A (11) | 63, 127 or 2 zero bytes before the data | SAME: real boot 465 (row MLA-EOF11) against m33, 11 of 11; the four TCP-SER files SAME again on m37 once the root gave TCP-IP read access (applications-table-2026-12-27.md row 39) | none |
| ENCOS-SER-B0-B01, ENCOSE0-DUMP (2) | 63 zero bytes | SAME: real boot 132 (r64 page) | none |
| CONFIGURATIO-C08 (1) | 1536 bytes, 127 zero bytes | SAME: END OF FILE on lane 2 (bpun-short-block-2026-12-14.md, last table row) | none |
| ENCOS-SER-B1-B01 (1) | the same size and shape as B0, B2 and B3 (131205 bytes, 63 zero bytes) | not measured on its own; its three siblings are SAME | none (a check row would only confirm) |
| FS (1, RONNY) | 124 bytes, all zero | not measured | open: a one-line lane-2 row (LOAD-BINARY of the file) would settle it |
| RTC (1, BPUN-FILES) | 2342 bytes, data from byte 2; no '!' or block header found by the scanner (test-system-layout) | not measured | open: the same one-line row |

So 15 of 17 are SAME by existing boots (one by its siblings). FS and RTC are not measured, and both are LOAD-BINARY
(commands, MON high). A row with `LOAD-BINARY (RONNY)FS` and `LOAD-BINARY (BPUN-FILES)RTC` would close them.

## Round 81's five rows that still differ from real (round62-sort 9.44), where they part (added 2026-12-28)

Read from round62-sort-2026-12-25.md sections 9.20 and 9.26 (lane 7's decodes of the real boots) and the stored
round-81 MON logs in `~/ts62-work/res-r81-*.json`. The stored logs hold only the end of each log (UE-RUN-NO-B02's
starts at call #65), so a first parting before that cannot be read from round 81 **[R]**. Lane 7 says none of the
five are its rows. It also warns that in a round each row runs after other programs on terminal 37 in one sintranx
process, and state can carry over (ACCRT-F00: word 223B left by TELNET-SERV-B05).

| Row | Real (boot) | Round 81 | First parting | Owner | Measured? |
|---|---|---|---|---|---|
| CC-COM-100 | 670: held in 50B OpenFile from 160106B, ESCAPE USER BREAK AT 2176B. 708 (run alone, later ESCAPE): 50B returns skip A=101, then the same calls as sintranx, USER BREAK AT 154020B | the 50B returns, then 1B loop from 154021B | none in 708: the same as sintranx. 670's hold matches a too-early ESCAPE (9.26: about 4 s after the name, two boots at once), NOT VALIDATED; row MLC74-HLD3 tests that | lane 7 (HLD3) | yes (708); the 670 cause is open |
| TELEFIX-A-RECE-C | 670: ESCAPE prints `*** TELEFIX-RECEIVER ABORTED ***` and logs the terminal out (`--EXIT--`) | the same byte protocol (1B, then 2B NAK, DEL, DEL, ETX on T=1, over and over); ESCAPE gives nothing and the program keeps running | at the ESCAPE: real runs the program's own escape path, sintranx does not. Which call sets that path (an escape handler or a 1B break) is not read | MON lane low (ESCAPE) | the screen yes (670); the mechanism no |
| UE-RUN-NO-B02 | 678 (on the CONSOLE, terminal 1, early ESCAPE): a 13-call loop (34B, 312B, 33B, 312B/321B, 260B, 312B, 262B, 143B from 117016B, 13B), no 2B; USER BREAK AT 116457B | terminal 37: 2B NUL bytes to T=45B (the stored log ends them at #68; 48 in all by lane 7), 3B, 4B, 1B "H", 312B, 321B (function 4), two 317B ExecuteCommand, 0B | not comparable yet: real ran on the console, the round on terminal 37. UE-PMAN-NO-B00 was "different" in the same way until boot 717 ran it on terminal 39, where it matched call for call | MON lane high (row needed) | no: needs a real run on an ordinary terminal (as boot 717) |
| UE-RENAME-A01 | 666: does not end; 215B scans, 145 × 267B, ESCAPE USER BREAK AT 2176B; nothing deleted | 215B scan, 54B deletes DDBTABLES-E:VTM, 0B | 215B call 136 (entry 207B): real answers 247B, sintranx finds NFS-PLACE-PM-A00:PROG and five more. Those are test-root SYSTEM files that base8 does not hold, so this is set-up, not the 215B handler | lane 7 / core (test root) | yes (666); why real never deletes is open |
| UEER-RENAME-D00 | 666: does not end; USER BREAK AT 42212B | finds the file already gone and ends | follows UE-RENAME-A01 (it runs after it and finds the file deleted) | as UE-RENAME-A01 | yes (666) |

What would settle the open ones:
- UE-RUN-NO-B02: a real run on terminal 39, as boot 717 did for UE-PMAN-NO-B00, with HELP typed and a late ESCAPE.
- UE-RENAME: a real run with the same SYSTEM files as the test root (lane 7's note).
- TELEFIX: the ESCAPE carve.

## UE-RUN-NO-B02 on an ordinary terminal: already measured, the same (added 2026-12-28)

Boot 717 (row MHR-UET3) already ran UE-RUN-NO-B02 on terminal 39 (47B) with HELP and a later ESCAPE
(`~/mlow-keep/b717-emulator.err` from line 10580) **[V]**. Its calls, in order: 321B, 312B, 321B, 260B, 312B, 262B,
143B (117016B), 13B, 263B, 16B, 48 × 2B from 120023B on T=47B, 3B, 4B, 1B (120107B, "H"), 312B, 321B (A=4), 312B,
317B, 312B, 317B, 0B (116554B). The rest of HELP ("ELP") then went to @ (`"ELP"` NO SUCH FILE NAME). These are the
same calls, return addresses and arguments as round 81 on terminal 37 (from #65 on: 2B, 3B, 4B, 1B, 312B, 321B A=4,
312B, 317B, 312B, 317B, 0B). So **UE-RUN-NO-B02 is the same as real on an ordinary terminal**. Boot 678's loop was the
console case, as for UE-PMAN-NO-B00. No new row is needed.

## TELEFIX-A-RECE-C: its own escape path (prediction, added 2026-12-28)

Read from the program file (SYSTEM TELEFIX-A-RECE-C:PROG, one bank 0-6021B, start 1303B; disassembled with
nd100-dis after swapping the bytes) and the full sintranx MON log of round 75
(`~/ts62-work/mon-logs-r75/g5898-07/TELEFIX-A-RECE-C-20261227-143306-T37-4.LOG`) **[R]**:

- Call #2 is **71B DisableEscape** from 005241B (T=1, in the library wrapper at 005237B). sintranx made it and
  answered P+1 ok. With escape off, an ESCAPE reaches the program as a byte, 033, through 1B.
- The program then counts ESC bytes itself (001222B-001257B): it reads a byte through the 1B wrapper (004706B) and
  compares it with 033 (SAT 33, SKP IF DA EQL ST). On a match it adds 1 to a counter, and when the counter reaches 3
  it takes the exit at 001242B (A=0). The text `$*** TELEFIX-RECEIVER ABORTED ***` is at 001176B; its address is the
  word at 001167B. The 70B CallCommand wrapper at 005233B is the likely way to the logout (`--EXIT--`), NOT
  VALIDATED.
- In sintranx's log the ESCAPE did arrive as data: one 1B returned A=033B. The program then went on with its protocol
  and waited in 1B again (#76).
- Prediction (NOT VALIDATED): the difference is **how many ESC bytes reach the program**, not a missing call. On real
  three ESCs in a row came in (boot 670: the runner's ESCAPE plus its recovery ESCAPEs, which type ESCAPE up to twice).
  In the round only one was counted. So the 71B path is built. To settle it, compare the ESC bytes typed in boot 670
  with the round's, or run a row that types ESC three times. This is for MON lane low (ESCAPE). No ndmonlib change
  is indicated yet.

### TELEFIX-A-RECE-C, checked against boot 670 (added 2026-12-28): one ESCAPE typed, three 033 bytes read

Boot 670 (`~/mlow-keep/b670-*`) **[V]**:
- The row typed HELP CR, then ONE ESCAPE: the transcript has one `[typed: ESCAPE]`. The runner's ESC line writes
  one byte, `\033` (lane2-commands.sh, `ses keys "$OUT" '\033'`; nd-session.sh `keys` writes it with one printf).
- The program's 1B calls from 004707B in the MON trace (b670-emulator.err lines 10411-10557) returned, in order:
  110B, 305B, 314B, 120B, 215B (H E L P CR), then **033B (L=001225B), 033B (L=001247B), 033B (L=001225B)**. There
  were 267B calls between them. Then the program printed `*** TELEFIX-RECEIVER ABORTED ***` and logged the terminal
  out (`--EXIT--`).
- So real gave the program three 033 bytes for one ESCAPE key, with escape off by 71B. The round (round-75 full log)
  gave one.

So my prediction above was wrong in its cause: this is **not** a runner difference. Real SINTRAN (or nd100x's
terminal under it) turns one ESCAPE into three 033 bytes while escape is off, and sintranx gives one. Where the
other two come from is not read, and it needs the 71B/ESCAPE carve of the terminal driver. That carve is for MON
lane low. The row stays a real difference.

### TELEFIX-A-RECE-C, corrected (added 2026-12-28): the three ESCs were typed by the runner; the row is explained

The section above is wrong about where the bytes came from. Checked:
- **nd100x passes one byte for one byte.** src/ndlib/keyboard.c reads a bare ESC as one KEY_ESCAPE event, and
  src/frontend/nd100x/nd100x.c (about line 1488) forwards every raw byte of the event once to the terminal **[V]**.
- **SINTRAN's ESCAPE routine keeps the byte once** when 5IESC (escape off) is set: one skip return, with no queue
  and no repeat (NDInsight re/kernel-carving/TERMINAL-ESCAPE/README.md section 3, 007064B-007067B) **[V, carve]**.
- **The runner typed the other two.** In boot 670 the ESC line found no @ within its wait, so the next row's `@`
  called `recover` (lane2-commands.sh lines 173-183). That function types ESCAPE twice more (`ses keys '\033'`,
  10 s each) and then EXIT, and it writes only the closing line "prompt not back, not recovered" to the transcript,
  not one line per ESCAPE **[V, code]**. In the MON trace the second 1B (L=001247B) waits, and its 033 comes back
  later, after other programs' calls **[V]**. That fits the recovery ESCAPEs, about 10 s apart.

So on real three typed ESCAPEs gave three 033 bytes, and the program aborted at its count of 3. The round typed one
ESCAPE. **The difference is the runner, not sintranx. The row is explained.** No row, carve or BUGS entry is needed.
A check, if one is wanted: the round runner types ESC three times for this program and sintranx should print the
ABORTED text and log out.

### A typed line that starts with "@" (boot 788, added 2026-12-28)

**Real [V, boot 788 session.log lines 110-117]:** at the @ prompt the row typed `@MODE (NOTIS)NOTIS-CTL:MODE`. The screen
shows the echo `@@MODE ...`, then an empty line and `@` again: nothing ran. The same text without the leading @ then ran
(`OUTPUT FILE:`). The same happened for `@MODE (NOTIS)DUMP-DRAW-B-100:MODE,,,,,`. Inside the mode file, lines that begin
with `@@` are printed and skipped as well.

**Where real skips it (carve, part read):** S3CP (003-S3CP.dis) 035614B-035643B reads the line's first character that is
not a space or CR into B-200, then 035636B-035641B loads it and compares it with 100B ('@'). If it matches, the code jumps
through the pointer at 035651B; otherwise it goes on. **[V]** for the compare. Where the pointer leads (the "comment, print
the line end, prompt again" path) has not been read **[OPEN]**.

**Where sintranx takes the line [V, code]:** sintranx `src/shell/shell.c`. command_word() (about line 344) and the
command loop (about line 860) both skip every leading '@' (`while (*line == ' ' || *line == '@')`), so `@MODE ...` runs
as `MODE ...`. That is sintranx's shell, not ndmonlib, so the fix belongs to core.

**Correction to the carve above (read further, 2026-12-28).** I had the branch the wrong way round. At 035640B, `SKP IF DA
EQL ST` skips the jump when the character IS '@'. So the jump through 035651B is taken when the character is NOT '@'.
The pointer holds 066755B. That code loads the word at 066762B (031073B) and calls through B-35. 031073B holds the
text "$ILLEGAL COMMAND'" **[V]**. When the character IS '@', the code goes on at 035642B (`STZ ,B -145`, then
`JMP I ,B -36`, a target held in the data field and not known from the listing). So this compare is not the place where
a typed "@@" line is skipped. **Where real skips the line is still OPEN.** It needs another carve of S3CP's line reader,
or a lane-2 trace (an instruction stop at 035636B while typing `@MODE ...`). Whether a MODE file line is treated the same
way is OPEN too. The file lines in boot 788 that begin with "@@" are printed and skipped, but they come in through
another path.

### "N500 USER BREAK WHEN EXECUTING MONITOR CALL AT:" is printed by ND-500-MON-J (added 2026-12-28)

**Where the text is [V]:** in (SYSTEM)ND-500-MON-J:PROG (file byte 170002, md5 67d0bbb5248646a06350e4902c8d46fd)
and in SEGMENTS/212.SEG of the sintranx test root. It is not in the SINTRAN segments.

**Boot 727's MON trace after the ESCAPE [V, b727-emulator.err lines 200230-200447]:**
1. ND-500-MON-J's waiting 60B (from P=146256B, A=000463B) comes back skip, A=0.
2. 2B from P=176274B prints CR, LF, " *** N500 USER BREAK WHEN EXECUTING MONITOR CALL AT: ", byte by byte.
3. 60B with A=000503B, D=000077B, back skip A=0.
4. 2B prints " 1", then spaces and "770416B".
5. 2B prints " ***".
6. 60B with A=000304B D=3, then 60B with A=000301B D=16 (both skip A=0), then MON 0.

sintranx: ndmonlib's 60B (mon_60B_N500M.c line 696) stops the run with its own [STOP] text at the waiting call in step 1,
whose registers are the same as real's.

**ND-500-MON-J's 60B wrapper (carve, 146243B-146305B) [V, disassembly after swapping bytes]:**
- A points at a parameter block. It makes MON 60 at 146256B, and the skip return goes to 146261B, which keeps A in B-160.
- A = 002032B or A = 004017B (the words at 146304B and 146305B): A is stored in word 6 of the block at B-176, two
  routines are called, and the code jumps back to 146254B, which makes the 60B again.
- Any other A, so A = 0 here: return through the routine pointed to by 146307B.
- So A = 0 is "done". The break itself must be told in the parameter block, which the MON trace does not show. Boot 800
  (row MHR-N5BRK1) reads the four blocks before and after.
- Prediction, NOT VALIDATED: after the ESCAPE the block of the waiting function 12B call says "user break". The A=503B D=77
  call then returns the domain's segment and the address of the waiting monitor call (1, 770416B). The numbers are
  printed from that.
- **Two texts, side by side [V]:** ND-500-MON-J's data bank (bank 2), from 045400B on, holds "N500 USER BREAK" and then
  "N500 USER BREAK WHEN EXECUTING MONITOR CALL", each ending in a 0 byte, followed by "MON ...". So the program picks one
  of two texts: a break while the ND-500 program is waiting in a monitor call (LED in 503B), or a break at another time.
  Which block word decides between them is not carved. The code does not hold the text address as a plain word (one
  coincidental 045411B in bank 1, at 037204B, is an instruction), so the program reaches it through a table. Boot 800's
  blocks are the quicker way to name it.

### MON 320B runs S3CP's own UELOG routine (boot 798, added 2026-12-28)

- **[V, boot 798 trace ring, ~/mlow-keep/b798-ring-level1.txt]:** From UE-LOGIN-C (A=022000B, which points at
  "USER-ENVIRONMENT'"), the entry at 050726B runs on level 1 under PCR 045606, with B=144200B. The code there is S3CP's.
  The S3CP symbol list (003-S3CP.ghidra-symbols.txt) names 050726B **UELOG** and 065034B **UUELO**.
- **Path [V, ring]:**
  - UELOG saves registers through 027346B.
  - 050750B-050772B copies the caller's name byte by byte up to the "'", turning small letters into capitals.
  - 050773B-050776B puts a CR after it.
  - 051011B: when B-175 = 3 (D was 1 here; that word comes from the call), it calls UUELO at 065034B.
  - UUELO copies 7 words into a table through X (STA I ,X 53, 065045B-065053B, T = 7). The first words are blanks,
    020040B.
  - Then come S3CP routines at 106275B (X2OLD), 101066B (PILER), 101166B (PDRIV), 053100B (HDFO1), 053200B (MNID0) and
    more. Not read.
- **So [I]:** 320B is not "run this text as a command line". It is a log-in routine of its own in the command processor,
  which writes the user name into a table. Which table that is, and who reads it (UESID? 321B?), is OPEN.
- Building it means a new record in ndmonlib for that table, so the question goes to Ronny before anything is built.

### 320B: what UUELO writes (static carve of 003-S3CP.dis, 2026-12-28)

- **[V, carve]:** UELOG's copy loop (050747B-050772B) writes the caller's name, in capitals, through the byte pointer
  held at 051010B (= 144744B). It stops at "'" and then puts a CR after the name (050773B-050776B).
- **[V, carve]:** UUELO's 7-word loop (065045B-065053B):
  - It reads from the address held at B-173. That is the word at 065123B (144744B) + 12B = **144756B**, so it starts
    12B words after the start of the name buffer.
  - It writes through the pointer at 065124B, to **145116B..145124B**.
  - In boot 798 every word it moved was 020040B (two blanks) [V, ring].
- **[V, carve]:** 145116B is not a table for this call only. 31 instructions in S3CP use it through ,X: BD20W, BD22R,
  BD35W, LDEND, FCOPY, E2000, ID30I, STCEE, STCER, BT05O, HITMR, XSSDA and OPD32 (17 places). So it is a work buffer
  the whole command processor shares, and UUELO fills its first 7 words with blanks.
- **OPEN:** who reads 145116B..145124B after 320B, and what X2OLD, PILER, PDRIV, HDFO1 and MNID0 do with the name at
  144744B. These cannot be settled from the carve alone, so they need one lane-2 row (data watchpoints).

### LIST-SEGMENT: boot 766 (MLB-LSEG1) read with boot 782 (2026-12-28)

Read from the transcripts ~/mlow-keep/b766-transcript.txt and b782-transcript.txt [V, real L].

- **Segments loaded with LOAD-REENTRANT-SEGMENT:** they are found by their name and by their number. DS1D and 132 print
  the same lines (first page 100B, length 70B, mass address 17763B). LRSK and 133 print the same lines too (first page
  110B, length 7B, mass address 20053B). Both show "WPM RPM FPM " and then "DEMAND REE-SUB OK".
- **Segment 1:** "FIRST PAGE: 0B LENGTH: 376B", "MASS. ADR: 0B", then "WPM RPM FPM RING1 ". The flags line after it is
  empty: an empty line comes before the blank line and the @.
- **Segment 77:** the same lines as S3XMSGD in boot 782 (first page 200B, length 50B, mass address 2760B, RING2). Its
  flags line is "PROTECT " alone, with no DEMAND and no OK.
- **A name that does not exist:** "NOSUCHSG" (8 letters), "S3C", "ABCDEF" and "ABCDEFG" all print "ILLEGAL SEGMENT NAME".
  So a short form of S3CP is not taken. This matches boot 784: full names only.
- **LIST-FREE-SEGMENTS at @:** this machine prints `"LIST-FREE-SEGMENTS"` and then "TOO LONG PARAMETER", both times.
  The reason is settled. LIST-FREE-SEGMENTS is not one of SINTRAN's commands: it is missing from S3CP's command table
  (ndmonlib src/support/mon_s3cp_cmdtable_gen.c) and is listed only as an RT-LOADER command (mon_rt_loader.c). So @ reads
  it as a program name. At 18 characters that name is longer than a file name's 16, and @ answers TOO LONG PARAMETER.
  That is the rule measured before (mon_command.c, the comment above reentrant_lookup).
- **ndmonlib today:** it stops LIST-SEGMENT for a segment by name ("SINTRAN's own segment table, not kept here", BUGS
  M234), so there are no lines to compare yet. Building it needs the segment table in ndmonlib; that is M234's work.
