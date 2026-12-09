# LIST-RT-PROGRAMS, LIST-SERVERS and LIST-RT-ACCOUNT on lane 2 (2026-12-09)

Measured 2026-12-09 by an AI session on lane 2: SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a
private copy of the lane-2 pack (`tools/image/lane2-commands.sh`, no telnet port), user SYSTEM on terminal 1,
command file `tools/image/lane2-commands/LRT1.cmds`. No real ND hardware. The S3CP code of the three commands is
carved in NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/re/command-processor/LIST-RT/README.md`
(LRTPR 072744B, LSSRV 107053B, 122403B). Owner's decision 2026-12-09: sintranx prints this layout with its own
contents, never the real machine's list.

## 1. LIST-RT-PROGRAMS

| Typed | Printed |
|---|---|
| `LIST-RT-PROGRAMS TERMINAL` | the heading, an empty line, one line per RT program, then the prompt's line end and `@` |
| `LIST-RT-PROGRAMS`, then an empty answer | `OUTPUT FILE: `, the empty answer's line end, then the same list |
| `LIST-RT-PROGRAMS TERMINAL,X` | the same list (the second parameter passed over) |
| `LIST-RT-PROGRAMS NOSUCHFILE` | empty line, `NO SUCH FILE NAME`, empty line |
| `LIST-RT-PROGRAMS "LRTX"` | nothing; LRTX:SYMB was made (taken off the pack: 7972 bytes, the terminal's text with even parity, the heading, CR LF, CR LF, the lines each ending CR LF) |
| `LIST-RT-PRO TERMINAL` | the same list |

The heading is `  NAME  RT-DESC  PRIOR STATUS    P-REG  T.LEFT  INTERV   ACTUAL SEGM`. Lines as lane 2 printed them
(SYSTEM's own background program BAK01 is READY while it runs the command; its priority was 45 and 36 in this run,
48 in the bak corpus):

```
   DUMMY  12071B      0 READY    40442B                    0B      0B
   TIMRT  12221B    128 PASSIVE  43673B      0      1      0B      0B
   SPRT9  13267B     44 PASSIVE      0B                    0B      0B RTOFF
  RWRT10  13575B     64 PASSIVE      0B                    0B      0B
  XMFIDO  14465B     30 RTWAIT  114427B     18             0B    103B
   BAK01  23337B     45 READY    42022B                 1072B      3B
   BCH01  30505B     16 IO-WAIT  42552B                 1454B      3B
```

Columns: the name right-aligned in 8; the RT description address `%7o` and `B`; the priority in decimal in 7; the
state text of 8 characters (` RTWAIT `, ` PASSIVE`, ` IO-WAIT`, ` READY  `, ` W-QUEUE`); the P register `%7o` and
`B`; the time left and the interval in decimal in 7, or 7 spaces each; ACT2S then ACT1S `%7o` and `B` (the carve:
word 15B is printed before word 14B); ` RTOFF` when set. The manual (ND-60.128.5) lists the same nine items.

## 2. LIST-SERVERS

The same question, parameter and file forms as LIST-RT-PROGRAMS (`TERMINAL`, an empty answer, `TERMINAL,X`,
`NOSUCHFILE`: NO SUCH FILE NAME framed, `"LSVX"`: LSVX:SYMB with the terminal's text, 415 bytes, `LIST-SERV`).

```
    INDEX   START-CODE    PROGRAM    VERSION
      0B       2B         NKSERV     C02 September 26, 1988
      1B       0B         NKNAME     C02 September 22, 1988
      2B       2B         PROMAN     C02 September 26, 1988
      3B       0B         EVMESG     ?
      4B       2B         BOPCOM     VERSION C02 SEPTEMBER 22, 1988
      5B       2B         MTSERV     MTAD-SERVER. B03 September 28, 1988 
```

Four spaces and the heading; a line end before each server and one after the last; INDEX and START-CODE `%7o` and
`B` with a space between, 9 spaces, the RT program's name (the carve: printed with no padding), 5 spaces, the
version text. All six names here have six letters, so a name of another length was not seen.

## 3. LIST-RT-ACCOUNT

`LIST-RT-ACCOUNT`, `LIST-RT-ACCOUNT DUMMY`, `LIST-RT-ACCOUNT TERMINAL` and `LIST-RT-ACCOUNT X,Y` each printed an empty
line, `ACCOUNTING ERROR: FILE SYSTEM ERROR:`, `NO SUCH FILE NAME`, an empty line. No question.

The file it opens (command file `tools/image/lane2-commands/LRA1.cmds`, SYSTEM on terminal 1, the same private pack
copy). The accounting manual ND-10315B names three files of the accounting system; each was made empty in turn with
`CREATE-FILE <name>,0`, then `LIST-RT-ACCOUNT`, then the file deleted:

| File there | LIST-RT-ACCOUNT printed |
|---|---|
| none | empty line, `ACCOUNTING ERROR: FILE SYSTEM ERROR:`, `NO SUCH FILE NAME`, empty line |
| RTPROJ:DATA (0 pages) | an empty line |
| ACCOUNTS:DATA (0 pages) | the same as none |
| PROJNAM:DATA (0 pages) | the same as none |

So the file is RTPROJ:DATA (the manual's RT-program to project file). The user was SYSTEM, so whether S3CP names
(SYSTEM) itself or the user's own directory is not told apart (only RT and SYSTEM may give the command). An
RTPROJ:DATA with entries was not measured.

## 4. What ndmonlib does with it (ndmonlib 978c58b, BUGS M106)

The questions, the parameter and file forms, the headings and the column layout are built. A value ndmonlib does
not keep stops the command by name before anything is printed: the background programs' priority, state, P
register and actual segments (so LIST-RT-PROGRAMS stops on BAK01 today), an RT-LOADER program that runs or waits,
LIST-SERVERS when an XMSG name is registered, and LIST-RT-ACCOUNT with entries in RTPROJ:DATA. A passive RT-LOADER
program is printed from its own record. With no XMSG name registered, LIST-SERVERS prints the heading and the line
end. LIST-RT-ACCOUNT with no RTPROJ:DATA, or an empty one, is built as section 3 (ndmonlib 34d545a).

Where the background program's priority comes from (Tuning Guide ND-30.049.1 chapter 10): every background program
is moved by the time slicer RTSLI, which runs twice a second and lowers the priority as the program uses CPU time,
by time slice class; a break character sets break priority 55B (45) when the priority is under the break limit 44B
(36); an escape sets escape priority 60B (48). The lane-2 values 45, 36 and 48 are those three; the idle 64 (100B)
is not explained. ndmonlib has no time slicer, and RTSLI and its class tables are not carved.
