# SINTRAN III commands at the @ prompt: LIST-FILES, COPY-FILE, program names (2026-12-02)

Lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (no real ND hardware). The pack
was a private copy of the nd100x base pack `ND5000.IMG`. The steps were those of
`tools/image/lane2-commands.sh`: SYSTEM started the swapper, then user LANE2 (added with
`ndtool --useradd LANE2 6000`) logged in on terminal 1. The raw console bytes were kept for each
command. Three runs: r1 (first try), r2 and r3. Lines below are the bytes as printed: `<CR><LF>` is
written as a line end, and an empty line is a bare CR LF.

Files put on the pack for LANE2, in this order (r3): ABCDEF:DATA, ABCXYZ:SYMB, ONLY:DATA, MYPROG:PROG,
MYPRO2:PROG, ZZ:PROG, ZZ:BPUN, FMAC-1408D:BPUN, F1:DATA to F4:DATA. The :PROG files are copies of
(SYSTEM)FMAC-1408D:PROG. They load and stop at once with ILLEGAL INSTRUCTION, which is enough to see
which file was loaded. The text files and the :BPUN files hold `hello` CR LF. A :BPUN with that
text gives WRONG FORMAT IN FILE.

Built in ndmonlib 5b7c657 (`mon_command_list_files`, `mon_command_copy_file`,
`mon_command_program`, `mon_command_prompt_ambiguous`). Test `test_command_files`. Open cases:
ndmonlib BUGS.md M46.

## 1. LIST-FILES

| Typed | SINTRAN III printed |
|---|---|
| `LIST-FILES` | `FILE NAME: `; empty answer: `OUTPUT FILE: `; empty answer: the full list (as `,TERMINAL`) |
| `LIST-FILES ,` / `LIST-FILES ABC,` / `LIST-FILES ABC` | `OUTPUT FILE: ` |
| `LIST-FILES ,TERMINAL` / `LI-FI ,TERMINAL` | every file of LANE2, one line each (below) |
| `LIST-FILES ,,` | empty line, `NO SUCH FILE NAME` |
| `LIST-FILES ,NOSUCHOUT` | empty line, `NO SUCH FILE NAME` |
| `ABC,TERMINAL` | FILE 0 ABCDEF:DATA, FILE 1 ABCXYZ:SYMB |
| `ABCDEF,TERMINAL`, `ABCDEF:DATA,TERMINAL` | FILE 0 only |
| `:DATA,TERMINAL`, `:DA,TERMINAL` | FILE 0, 2, 8, 9, 10, 11 (the :DATA files) |
| `F,TERMINAL` | FILE 7 FMAC-1408D:BPUN, FILE 8 to 11 F1 to F4 |
| `ABC;1,TERMINAL` | as `ABC` |
| `NOSUCH,TERMINAL`, `A-B,TERMINAL` | nothing |
| `(SYSTEM)HELLO,TERMINAL` | FILE 28 HELLO:C, 55 HELLO:CAT, 56 HELLO:LIST, 62 HELLO:NRF, 82 HELLO:DOM |
| `(SYSTEM)HELLO:C,TERMINAL` | FILE 28 HELLO:C, FILE 55 HELLO:CAT |
| `(UTIL),TERMINAL` | UTILITY's three files, FILE 0 to 2 |
| `(LANE2),TERMINAL` | as `,TERMINAL` |
| `(RONNY),TERMINAL` | nothing (RONNY has TEST:SYMB, which LANE2 may not read: see COPY-FILE) |
| `(NOUSER)X,TERMINAL`, `(NOUSER),TERMINAL` | empty line, `NO SUCH USER NAME IN MAIN DIRECTORY` |
| `"ABC",TERMINAL` | empty line, `ILLEGAL CHARACTER IN PARAMETER` |

One line a file, with nothing before the first line:

    FILE 0 : (PACK-ONE:LANE2)ABCDEF:DATA;1
    FILE 10 : (PACK-ONE:LANE2)F3:DATA;1

The number is the file's object index in decimal. SYSTEM's HELLO:C is FILE 28, which ndtool shows as
slot `[0034]` (octal). The lines come in object index order. Each part of the pattern is matched as
the start of the same part of the file name, and an empty part matches anything.

## 2. COPY-FILE \<destination\>,\<source\>

| Typed | SINTRAN III printed / did |
|---|---|
| `COPY-FILE` | `DESTINATION FILE: `, then `SOURCE FILE: ` |
| `COPY-FILE "NEWA:DATA"` | `SOURCE FILE: `; answer ONLY:DATA: copied, nothing printed |
| `"NEW1:DATA",ONLY:DATA` | made NEW1:DATA, nothing printed |
| the same again | empty line, `"NEW1:DATA"`, `FILE ALREADY EXISTS` |
| `NEW1:DATA,ABCXYZ` | wrote over NEW1:DATA, nothing printed |
| `NEW1,ABCXYZ` | empty line, `"NEW1"`, `NO SUCH FILE NAME` (no NEW1:SYMB) |
| `NEW,ONLY:DATA` | wrote NEW7:SYMB, the only :SYMB file among the NEW files |
| `"NEW7",ABCDEF:DATA` | made NEW7:SYMB |
| `"NEW3:DATA",AB` / `"NEW7:DATA",ABC` / `"NEW8:DATA",ABCX` | copied ABCXYZ:SYMB |
| `"NEW6",ONLY` | empty line, `"ONLY"`, `NO SUCH FILE NAME` (ONLY:DATA is there, but ONLY:SYMB is not) |
| `"NEW2:DATA",NOSUCH:DATA` | empty line, `"NOSUCH:DATA"`, `NO SUCH FILE NAME` |
| `"NEW3:DATA",(SYSTEM)HELLO:C` | copied |
| `"NEW4:DATA",(RONNY)TEST:SYMB` | empty line, `"(RONNY)TEST:SYMB"`, `NOT READ ACCESS` |
| `"(SYSTEM)NEW5:DATA",ONLY:DATA` | empty line, `"(SYSTEM)NEW5:DATA"`, `NOT DIRECTORY ACCESS` |
| `"(LANE2)NEW6:DATA",(SYSTEM)HELLO:C` | copied |
| `"NEW8:DATA",(NOUSER)X:DATA` / `"(NOUSER)X:DATA",ONLY:DATA` | empty line, the name in quotes, `NO SUCH USER NAME IN MAIN DIRECTORY` |

A name in quotes is a new file. A name without quotes must already exist, and is written over. With
no type given, both sides default to :SYMB.

## 3. A program name at the prompt

| Typed | What happened |
|---|---|
| `MYPR` (r1: only MYPROG:PROG fit) | ran MYPROG:PROG |
| `MYPROG`, `MYPROG:PROG`, `(LANE2)MYPROG` | ran MYPROG:PROG |
| `MY` (MYPROG and MYPRO2 both fit) | `"MY"`, `AMBIGUOUS FILE NAME`, then an empty line |
| `ZZ` (ZZ:PROG and ZZ:BPUN) | ran ZZ:PROG |
| `ZZ:BPUN` | empty line, `WRONG FORMAT IN FILE`, empty line (the :BPUN was loaded) |
| `FMAC`, `FMAC-1408D` (LANE2 has FMAC-1408D:BPUN) | ran SYSTEM's FMAC-1408D:PROG (`- MACF -`) |
| `(SYSTEM)FMAC`, `(SYSTEM)FMAC-1408D`, `FMAC-1408D:PROG` | ran SYSTEM's FMAC-1408D:PROG |
| `(SYSTEM)HELLO:C` | empty line, `WRONG FORMAT IN FILE`, empty line |
| `ONLY`, `HELLO`, `PHELLO`, `NOSUCHPROG`, `(RONNY)TEST` | `"NAME"`, `NO SUCH FILE NAME`, then an empty line |
| `RECOVER ZZ` / `RECOVER ONLY` | the same as `ZZ` / `ONLY` |

The search goes: the own user, then SYSTEM. With no type given, only :PROG files are looked at, and
SYSTEM's :PROG comes before the own :BPUN. :DOM files are never looked at: HELLO and PHELLO exist in
SYSTEM as :DOM and still gave NO SUCH FILE NAME. A given type is taken as typed. Not measured: a
:BPUN found when no type is given, and the same name as a :PROG in both the own user and SYSTEM.

## 4. Other commands at the prompt

- `L`, `LIST`, `LI`: empty line, `AMBIGUOUS COMMAND`, empty line, then `@`. When an ND-100 program
  sends the same through 70B there is no empty line after the text (tests/moncall M70).
- `WHO-IS-ON`, `WHO`: empty line, then

      ===>      1  LANE2
              670  SYSTEM

  `===>` marks the own terminal. The terminal number is right-aligned so that it ends in column 11,
  then two spaces, then the user name. The radix of the number was not seen with a number of 8 or
  more. This is not built in ndmonlib: MonSystem keeps only the console session (BUGS.md M46).
- `ENTER` and `ENTER LANE2`: only an empty line. What they do was not found.

## 5. FILE-STATISTICS \<file name\>,\<output file\>, and the dates SINTRAN III keeps

Runs r1, r2 and r3 of 2026-12-02 (other runs than those above), each on a fresh private copy of the
pack, `tools/image/lane2-commands.sh`, user LANE2, clock 16 December 1988. A first try of r3 stopped
at START-SWAPPER with "Other user(s) already logged on ND-500(0)" and was run again; why is not known.
Files put by ndtool have its own dates (2 December 1996, the put: CREATED and OPENED FOR WRITE).

One file prints:

    FILE 28 : (PACK-ONE:SYSTEM)HELLO:C;1
               (INDEXED FILE)
               PUBLIC ACCESS : READ
               FRIEND ACCESS : READ, WRITE, APPEND
               OWN ACCESS : READ, WRITE, APPEND, DIRECTORY
               OPENED 4 TIMES
               CREATED 09.54.32  DECEMBER 16, 1988
               OPENED FOR READ 10.23.03  DECEMBER 16, 1988
               OPENED FOR WRITE 09.54.32  DECEMBER 16, 1988
               1 PAGE , 47 BYTES IN FILE

| Field | What it is |
|---|---|
| `FILE n` | object index in decimal, as LIST-FILES; each version has its own (HELLO:DATA;2 was FILE 6) |
| kind | `(INDEXED FILE)`, `(CONTIGUOUS FILE)`; a blank line for a file made with 0 pages and never opened. The first open, also for read, made it INDEXED |
| access | the letters in words, `NONE` for none |
| `OPENED n TIMES` | total opens in decimal, `1 TIME` |
| `CREATED`, `OPENED FOR READ`, `OPENED FOR WRITE` | `hh.mm.ss  MONTH d, yyyy`; a 0 has no line for the two OPENED dates only; CREATED is always printed, a 0 as `00.00.00  ?0, 1950` (`src/docs/analysis-sintran-dates.md` in the sintranx repository section 1) |
| size | pages of 2048 bytes held on the pack, `1 PAGE`; bytes in decimal, `1 BYTE`; EMPTY:DATA `0 PAGES , 0 BYTES IN FILE` |

ndtool `--stat` on the stopped pack of r1 gave the same for HELLO, FIVE, CONT, EMPTY, CQ and
(SYSTEM)HELLO:C: FileNumber, PagesInFile, BytesInFile, TotalOpenCount and the three dates (`(not set)`
where FILE-STATISTICS printed no line). Its ObjectIndexOfThisObjectEntry is the user index times 256
plus the FILE number (2304 for LANE2 file 0). It calls EMPTY:DATA's FileType Contiguous (FileTypeAsText I);
FILE-STATISTICS says INDEXED.

| Typed | SINTRAN III printed |
|---|---|
| `FILE-STATISTICS` | `FILE NAME: `, then `OUTPUT FILE: `; empty answer to the second: on the terminal |
| `FILE-STATISTICS HELLO:DATA` / `,` | `OUTPUT FILE: ` |
| `HELLO:DATA,TERMINAL`, `;1` after the type | the file |
| `,TERMINAL`, `,,` | every file of LANE2 (LIST-FILES `,,` gave NO SUCH FILE NAME) |
| `(SYSTEM)HELLO:C,TERMINAL`, `FR:DATA,TERMINAL` | every file the parts are the start of (HELLO:C and HELLO:CAT; FR, FRW, FRX, FRC) |
| `NOSUCH:DATA,TERMINAL`, `(RONNY)TEST:SYMB,TERMINAL` (no read access) | nothing |
| `(NOUSER)X:DATA,TERMINAL` | empty line, `NO SUCH USER NAME IN MAIN DIRECTORY` |
| `"HELLO",TERMINAL` | empty line, `ILLEGAL CHARACTER IN PARAMETER` |
| `,NOSUCHOUT` | empty line, `NO SUCH FILE NAME` |
| own file with access N,N,N | the file, all NONE (the owner sees it) |

What changes the dates (DATCL typed around each step):

| Step | Change |
|---|---|
| CREATE-FILE, 0 pages or 10 | CREATED; opened 0 times; no other date; CONT:DATA 10 PAGES , 0 BYTES |
| CONNECT-FILE R, RX; RC (contiguous) | OPENED FOR READ, 1 open |
| CONNECT-FILE W, WA | OPENED FOR WRITE, 1 open |
| CONNECT-FILE RW, WX; WC (contiguous) | both, 1 open |
| CLOSE-FILE | no date and no count. W with nothing written: the byte count became 0 at the close (5000 while open), the pages stayed 3 |
| an open refused (NOT READ ACCESS, FILE ALREADY OPEN, FILE NOT CONTIGUOUS) | nothing |
| COPY-FILE | source: read, 1 open. Destination: write, 1 open; a new one is CREATED then; an old one keeps CREATED, and CONT:DATA kept its 10 pages |
| RENAME-FILE, SET-FILE-ACCESS | no date and no count |
| a :PROG started by its name (MYP) | OPENED FOR READ, 1 open |
| CREATE-NEW-VERSION HELLO:DATA,0 | HELLO:DATA;2 with its own entry; ;1 unchanged |

CONNECT-FILE with D or DC: ILLEGAL CHARACTER IN PARAMETER. OPEN-FILE with three parameters the same.
DUMP-OBJECT-ENTRY as LANE2: YOU ARE NOT AUTHORIZED TO DO THIS.

Built in ndmonlib: `mon_file_info`, the keys of the side file, test `test_file_info`. What it does not
hold: ndmonlib BUGS.md M48.

## 6. 50B access codes 10B to 13B, and 41B ReadObjectEntry (probe G50V)

One run on lane 2 (the nd-lang session; SINTRAN III VSX/500 L on nd100x with its emulated ND-5000), a private copy of
the pack, user LANE2, `tools/image/lane2-commands.sh`: the files were made with COPY-FILE (I0 to IB, 5000
bytes, indexed) and CREATE-FILE (C1 to CB, 10 pages, contiguous; E1 to EB, 0 pages), then
FILE-STATISTICS ,TERMINAL, `ND G50V` (`tools/image/nd500-probes/G50V.PLNC`), FILE-STATISTICS again.

| Code | Indexed, 0 pages or a new name in quotes | Contiguous | Dates set, opens |
|---|---|---|---|
| 10B | error 1001B; a new file stays | opened | read and write, 1 - also where it gave 1001B |
| 11B | error 1001B; a new file stays | opened; 41B on it 132B | read and write, 1 - also where it gave 1001B |
| 12B | opened | opened | read and write, 1 |
| 13B | opened; a new name is made | opened | read, 1 |

Codes 0, 1, 2, 5, 6 and 7 did as the letters of section 5 (0 and 5 write, 1 and 7 read, 2 and 6 both).
A file made with 0 pages became INDEXED by the open, with 1001B too.

41B on the open file, 100B bytes, big endian (offsets in decimal):

| Offset | Value |
|---|---|
| 0 | 110001B read of a file that was written, 100001B of one never written, 150001B open for write (codes 0, 2, 4, 5, 10B, 12B), 154001B code 6, 104001B code 7 |
| 2, 18 | name and type, apostrophe |
| 22, 24, 34 | user index * 400B + FILE number (LANE2 is 11B) |
| 26 | 2377B (R; RWA; RWACD) |
| 28 | 10B indexed, 20B contiguous |
| 30, 32 | 1100B; the user index 11B |
| 36, 38 | 1; the open count with this open in it |
| 40, 44, 48 | created, read, written, with this open in them; 0 where FILE-STATISTICS has no line |
| 52 | pages: 3, 12B, 0 |
| 56 | bytes - 1; 37777777777B for no bytes |
| 60 | a disc address |

While the file is open the byte count is the one from before: code 0 on 5000 bytes gave 4999 (0 bytes after
the close); WR:DATA, new, code 4, 4097 bytes written with 2B, gave 37777777777B and 1 page (4097 bytes and 3
PAGES after the close). The ND-100's 41B (MONPQ, nd100-compilers-shell section 9) has the same words.

Not measured: 10B and 11B from an ND-100 program, 41B after 73B on the same open, what bit 12 of word 0
is (it was set in every open for write and on files written before).

## 7. A comma or a space between the command and its parameters (LIST-FILES)

One run on lane 2 (a private copy of the pack, user LANE2, `tools/image/lane2-commands.sh`), files ABCDEF:DATA,
ABCXYZ:SYMB and ONLY:DATA.

| Typed | SINTRAN III printed |
|---|---|
| `LIST-FILES,ABC` | `OUTPUT FILE: `; empty answer: FILE 0 ABCDEF:DATA, FILE 1 ABCXYZ:SYMB |
| `LIST-FILES ABC` | the same |
| `LIST-FILES ,ABC` | nothing, and no question: the first parameter is empty, ABC is the output file |
| `LIST-FILES,ABC,TERMINAL` | FILE 0 and FILE 1 |
| `LIST-FILES ABC,TERMINAL` | the same |
| `LIST-FILES ,ABC,TERMINAL` | nothing, not a third parameter's error either |
| `LIST-FILES ,TERMINAL` | all three files |

So one comma right after the command name, or spaces, are one separator and both give ABC as the first
parameter; spaces and then a comma give an empty first parameter. `LIST-FILES ,ABC` printed nothing and
gave no NO SUCH FILE NAME (an output file ABC that does not exist, section 1 `,NOSUCHOUT`, gives it); that
ABC was taken as an abbreviation of ABCDEF:DATA, and that the list went there, is **inference**: the file
was not read. Nothing was changed in the shells for this.
