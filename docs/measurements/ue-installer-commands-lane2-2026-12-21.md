# The UE installer's commands after USER-STATISTICS, typed and through 70B, lane 2 (2026-12-21)

What was run: SINTRAN III VSX/500 L on nd100x (lane 2), cpu ND120CX, fpp 48, a fresh copy of the base pack
for each run, logged in as SYSTEM on terminal 1, floppy 210518C02-EN-01D (md5 c339bde88a55217fd71d5cf62e744eb5)
in FLOPPY-DISC-1 unit 0. Run by an AI session; no real ND hardware.

Why: the sintranx run of the User Environment C02 installer stops at commands ndmonlib does not yet carry
(the status table in [../entered-directories-2026-12-18.md](../entered-directories-2026-12-18.md) section 6.1).
These are the installer's own forms, from UE-INSTAL-EN-C02:COM, so MON lane 2 can build them from a measurement.

- 70B half: probe `tools/image/nd100-probes/MUE1.MAC`, built and run with `tools/image/lane2-nd100.sh` (real
  FMAC-1408D and BRF-LINKER-C01), then run again with `tools/image/lane2-commands.sh` with the floppy in.
  MONNC call form as MSLT: A the text ending with an apostrophe, D T X loaded 1 2 3.
- Typed half: `tools/image/lane2-commands/MUE1T.cmds` through `tools/image/lane2-commands.sh`.

In every 70B case the return was P+1 (` N`) and D T X came back 1 2 3, A the text address. No case skipped.
Files were taken off with `ndtool -x`; file bytes are shown with even parity in bit 7, as SINTRAN keeps text.

## 1. Through 70B (probe MUE1)

"Printed" is the exact bytes SINTRAN wrote to the terminal between the case header and the ` N`.

| Case | Text | Printed | File written |
|---|---|---|---|
| 01 | `CREATE-USER UETEST` | nothing | - (USER 9 UETEST then exists, case 14) |
| 02 | `GIVE-USER-SPACE PACK-ONE:UETEST 5` | nothing | - |
| 03 | `SET-DEFAULT-FILE-ACCESS,N,RWAD,,` | nothing | - |
| 04 | `LIST-DIRECTORIES 210518C02-EN,TERMINAL` (before ENTER-DIRECTORY) | `0d 0a 0d 0a` only | - |
| 05 | `ENTER-DIRECTORY 210518C02-EN,FLOPPY-DISC-1,0` | nothing | - |
| 06 | `LIST-DIRECTORIES 210518C02-EN,TERMINAL` | `0d 0a 0d 0a` `DIR INDEX 40 : FLOPPY-DISC-1 UNIT 0 : 210518C02-EN-01D` `0d 0a` (60 bytes) | - |
| 07 | `LIST-DIRECTORIES 210518C02-EN,"MUE1L:DATA"` | nothing | MUE1L:DATA, 60 bytes, the same text as case 06 (`8d 0a 8d 0a 44 c9 d2 a0 ...`) |
| 10 | `FILE-STATISTICS (210518C02-EN:FLOPPY-USER)UE-RSTAT-EN-C02:TEXT,TERMINAL` | 404 bytes, see below | - |
| 11 | the same, output `"MUE1F:DATA"` | nothing | MUE1F:DATA, 404 bytes, the same text |
| 12 | `CREATE-FILE MUE1A:DATA,0` | nothing | - |
| 13 | `RENAME-FILE MUE1A:DATA MUE1B:DATA` | nothing | MUE1A is now MUE1B:DATA, 0 bytes |
| 14 | `LIST-USERS ,TERMINAL` | `USER 0 : PACK-ONE:SYSTEM` CR LF ... `USER 9 : PACK-ONE:UETEST` CR LF (269 bytes, no blank line before) | - |
| 15 | `LIST-USERS ,"MUE1U:DATA"` | nothing | MUE1U:DATA, 269 bytes, the same text |
| 16 | `LIST-RTOPEN-FILES TERMINAL` | `0d 0a` `FILE NUMBER 000100 : (PACK-ONE:SYSTEM)PMA-ERS-BUFFER:DATA;1` `0d 0a 0d 0a` (65 bytes) | - |
| 17 | `LIST-RTOPEN-FILES "MUE1R:DATA"` | nothing | MUE1R:DATA, 65 bytes, the same text |
| 20 | `RTCLOSE-FILE 100` | nothing | - |
| 21 | `DISABLE-ESCAPE,,,,` | nothing | - |
| 22 | `RELEASE-DIRECTORY 210518C02-EN` | nothing | - |
| 23 | `ENTER SCRATCH` | nothing | - |
| 24 | `CREATE-FILE MUE1S:DATA,0` | nothing | MUE1S:DATA made on **SYSTEM**, not SCRATCH |

Case 10 printed, line by line (each line ends CR LF; the indent is 11 spaces):

```
FILE 11 : (210518C02-EN-01D:FLOPPY-USER)UE-RSTAT-EN-C02:TEXT;1
           (INDEXED FILE)
           PUBLIC ACCESS : READ
           FRIEND ACCESS : READ
           OWN ACCESS : READ
           OPENED 3 TIMES
           CREATED 17.16.29  JUNE 24, 1987
           OPENED FOR READ 11.52.18  JUNE 5, 1987
           OPENED FOR WRITE 17.16.30  JUNE 24, 1987
           6 PAGES , 10361 BYTES IN FILE
```

Points read from this table:

- LIST-DIRECTORIES names the directory by its start (`210518C02-EN` finds `210518C02-EN-01D`) and prints the
  full name. With the directory not entered it prints only two empty lines and returns normally: no error.
- To a file, LIST-DIRECTORIES, FILE-STATISTICS, LIST-USERS and LIST-RTOPEN-FILES write exactly the terminal
  bytes, and print nothing on the terminal.
- FILE-STATISTICS names the directory by its full name in the output (`210518C02-EN-01D`) and the version `;1`.
- RTCLOSE-FILE 100 (100 being the number LIST-RTOPEN-FILES printed, octal) returned normally and printed nothing.
- **ENTER SCRATCH through 70B, as SYSTEM, does not change the user the next 70B command works as**: the file of
  case 24 was made on SYSTEM. What the installer's XCOM `^ENTER 'SCRATCH'` does is NOT measured here: XCOM's
  `^ENTER` is an XCOM command, and this probe gives SINTRAN's ENTER through 70B. Not read.

## 2. Typed at @ (MUE1T)

The same texts typed at @ printed the same lines as through 70B, with these differences and additions:

| Typed | What came back |
|---|---|
| `LIST-DIRECTORIES 210518C02-EN,TERMINAL`, before and after ENTER-DIRECTORY | two empty lines, then the `DIR INDEX 40 ...` line once entered; as 70B |
| `LIST-DIRECTORIES-ENTERED,,TERMINAL` | two empty lines, `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE`, `DIR INDEX 40 : FLOPPY-DISC-1 UNIT 0 : 210518C02-EN-01D` |
| `LIST-RTOPEN-FILES TERMINAL` | two empty lines and no file line (in the 70B run the same text listed PMA-ERS-BUFFER:DATA as file 100; why the two runs differ is not measured) |
| `DISABLE-ESCAPE,,,,` | one empty line, then @ |
| `PLACE-PROGRAM PMUE1:PROG` | one empty line, then @ |
| `LOOK-AT ALT-MEMORY` | `READY:` |
| `1/` | `1/ 000000 ` then on the next line ` 000000 ` (the cell and its value; it waits for a new value) |
| `1/0` | no prompt within 30 s; the screen then showed `1/ 000000 0` and ` 000000 ` |
| `.` | `-END`, then @ |
| `DUMP "MUE1X:PROG" 0 0` | one empty line, then @; MUE1X:PROG made on SYSTEM, 1668 bytes |
| `ENTER SCRATCH`, `ENTER SYSTEM` | one empty line each, then @ |
| all other texts | nothing but the echo, then @ |

The LOOK-AT lines the installer types are of the form `<n>/<value>` and `.`; this run typed the cell number
first and then the value on the same line, and what LOOK-AT expects after `1/` is NOT fully read from these
lines (the second line ` 000000 ` came before any value was typed).

## 3. The installer's UE-LOAD:MODE and UE-ENABLE:MODE

Taken off the result pack of a full lane-2 install at fpp 48 (nd100x `tools/installs/user-environment-c02/install.py`,
fpp changed in memory only; `PASS: User Environment C02 installed; UE log-in screen after a second boot`).
Files on (USER-ENVIRONMENT). Text below with the parity bit taken off; the bytes on disc carry even parity
(UE-LOAD starts `c0 63 63 a0`, UE-ENABLE is `c0 f5 65 2d e1 f5 74 6f ...`).

UE-LOAD:MODE, 1366 bytes:

```
@cc    Load and start the User Environment Profile Server.
@cc
@datcl
@unfix ueseg
@cc
@schedule 503
@rt-loader
clear-segment ueseg
y
set-page-table 2
new-segment ueseg,,DM,,,
read-progfile (user-environment)ue-pserver-c,ueseg,,
end-load
write-segment ueseg,,,
declare-program uexps,,,
y
change-rt-descr uexps 101 ueseg,,0,,2,,,
end-load
exit
@hold 1,1
@hold 4,2
@delete-reentrant   ue-menu-c
@delete-reentrant       ue-me-c
@dump-program-reent ue-menu-c  (user-environment)ue-menu-c:prog
@delete-reentrant   ue-run-c
@dump-program-reent ue-run-c   (user-environment)ue-run-c:prog
@delete-reentrant   ue-login-c
@dump-program-reent ue-login-c (user-environment)ue-login-c:prog
@delete-reentrant   ue-func-c
@dump-program-reent ue-func-c (user-environment)ue-func-c:prog
@delete-reentrant   ue-pman-c
@schedule 503
@rt-loader
clear-segment uepmex
yes
clear-segment uepmma
yes
delete-segment-name uepmex
delete-segment-name uepmma
clear-segment uemeut
yes
clear-segment uemema
yes
delete-segment-name uemeut
delete-segment-name uemema
exit
@load-reentrant-segment (user-environment)ue-pman-ext-c:prog uepmex
@dump-program-reent ue-pman-c (user-environment)ue-pman-main-c:prog uepmma
@load-reentrant-segment (user-environment)ue-meutil-c:prog uemeut
@dump-program-reentrant ue-me-c,(user-environment)ue-memain-c,uemema
```

UE-ENABLE:MODE, 25 bytes: `@ue-automatic-login y 1`

The commands this mode file needs, in lower case as written: `cc`, `datcl`, `unfix`, `schedule`, `rt-loader`
(and its own commands: clear-segment, set-page-table, new-segment, read-progfile, end-load, write-segment,
declare-program, change-rt-descr, delete-segment-name, exit), `hold`, `delete-reentrant`, `dump-program-reent`
(and the full `dump-program-reentrant`), `load-reentrant-segment`. Each one run on its own is NOT measured here.

## 4. The open points, second runs

Same machine and floppy. Probes `tools/image/nd100-probes/MUE2.MAC` (prints `<`, every character MON 1 gives
from the terminal up to CR, then `>`) and `MUE3.MAC` (70B, MONNC form as above), typed commands
`tools/image/lane2-commands/MUE2T.cmds`, and a mode file MUE2:MODE on SYSTEM holding the three lines
`@PMUE2 ;ABC,DEF`, `@()PMUE2 ;(SYSTEM)X:DATA,Y`, `@WHO-IS-ON` (CR LF, even parity).

### 4.1 GIVE-USER-SPACE

`USER-STATISTICS UETEST,TERMINAL` right after `CREATE-USER UETEST` printed `0 PAGES USED OUT OF 0 PAGES`;
after `GIVE-USER-SPACE PACK-ONE:UETEST 5` it printed `0 PAGES USED OUT OF 5 PAGES`. So the number is the
pages given, added to a new user's 0. LIST-USERS was the same before and after (it shows no pages).
The full USER-STATISTICS block for a new user, as printed (14-space indent, CR LF line ends):

```
USER 9 : PACK-ONE:UETEST
              CREATED 09.34.42  DECEMBER 16, 1988
              DEFAULT PUBLIC ACCESS : NONE
              DEFAULT FRIEND ACCESS : READ, WRITE, APPEND, COMMON, DIRECTORY
              DEFAULT OWN ACCESS : READ, WRITE, APPEND, COMMON, DIRECTORY
              0 PAGES USED OUT OF 5 PAGES
              MAXIMUM NUMBER OF FILES : 256
```

### 4.2 DISABLE-ESCAPE short forms

Typed, `DIS-ESC,,,,`, `DISA-ES,,,,` and `DI-E,,,,` were each taken: one empty line, then @, no error.
`DISABLE-E` with no commas asked `TERMINAL NUMBER: `, so the command has a terminal-number parameter and the
installer's four commas leave it (and the other three) empty. Through 70B `DIS-ESC,,,,` and `DISA-ES,,,,`
printed nothing and returned at P+1. What the parameters after the terminal number are is not read.

### 4.3 A program with a `;` argument

| Form | What happened |
|---|---|
| typed `PMUE2 ;ABC,DEF` | the program started (`<`) and waited: the text after `;` was NOT given to it as terminal input. The next typed line `XYZ` was what it read (`XYZ>`) |
| typed `()PMUE2 ;(SYSTEM)X:DATA,Y` | the same: `<`, then it read the next typed line |
| in the MODE job, `@PMUE2 ;ABC,DEF` | the program started (`<`) and read the NEXT LINE OF THE MODE FILE as its input: `@()PMUE2 ;(SYSTEM)X:DATA,Y` then `>`. That line was therefore not run as a command. Then `@WHO-IS-ON` ran |

(In the first typed run `PMUE2 ;ABC,DEF` came right after `DISABLE-E` and was taken as the answer to
`TERMINAL NUMBER:`, which printed `ILLEGAL PARAMETER`; it was run again on its own for the row above.)

So the text after `;` does not reach the program through MON 1. How a program reads it (the UE programs do)
is NOT measured: some other monitor call. In a mode job the program's terminal input is the mode file.

### 4.4 ENTER SCRATCH, as SYSTEM

Typed and through 70B alike: `ENTER SCRATCH` printed one empty line (typed) or nothing (70B), no question and
no error, and the next `WHO-IS-ON` still printed `===>      1  SYSTEM` (and `670  SYSTEM`). A CREATE-FILE after it
made the file on SYSTEM. So in this state ENTER SCRATCH did not change the user. Why (a password on SCRATCH,
or ENTER refusing without a message) is NOT measured.

XCOM `^ENTER 'USER-ENVIRONMENT'` is an XCOM command (UE-INSTAL-EN-C02:COM lines 63, 541, 752 and others); its
monitor calls cannot be seen with lane 2 here (the MON log of lane2-commands.sh covers ND-500 calls only).
What is measured is its effect in the full install: the CE5_4 mode job that follows `^ENTER 'USER-ENVIRONMENT'`
(`create-file ue-log-file:data 0` and the other profile files, no user in the name) left those files on
USER-ENVIRONMENT in the result pack (section 3).

### 4.5 LIST-RTOPEN-FILES

Typed, right after log-in and again a few commands later, it printed CR LF `FILE NUMBER 000100 :
(PACK-ONE:SYSTEM)PMA-ERS-BUFFER:DATA;1` CR LF CR LF. Later in the same session (after the mode job) and in a
run where it was typed about 60 s after log-in, it printed only two empty lines. So the file was open for a
while after the start and then closed by whatever had it open; the 70B and typed runs of section 1 and 2 simply
asked at different moments. Which program holds PMA-ERS-BUFFER open, and for how long, is NOT measured.

## 5. Not measured

- The monitor calls behind XCOM `^ENTER`, and why SINTRAN's ENTER SCRATCH did not change the user (4.4).
- How a program reads the text after `;` on its command line (4.3).
