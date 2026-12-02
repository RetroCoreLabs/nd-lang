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
