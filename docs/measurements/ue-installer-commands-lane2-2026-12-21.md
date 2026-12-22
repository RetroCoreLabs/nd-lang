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

## 5. The three unknowns, carved and then measured

The carve is NDInsight's L07 carve (`tools/sintran-segment-carver/versions/L-VSX-500/re/` in that repository).

### 5.1 The text after `;` is on logical device 0 (the command buffer)

Carve: `mon-analysis/1B-InByte/DEVICE0-CR-TERMINATION.md`. A MON 1B read of logical device 0 reads the
command buffer (byte pointer `CPNT` = 144033B, string `CSTRIN` = 144035B). The command processor writes CR
(`SAA 15` at S3CP `050773`) where its source line ends. What a read returns past that CR is not carved.

Lane 2, probe `tools/image/nd100-probes/MUE4.MAC`: MUE2 with MON 1 on T = 0. Commands:
`tools/image/lane2-commands/MUE4T.cmds`, plus a mode file MUE4:MODE. These are the exact bytes between `<`
and `>`:

| Started as | Device 0 gave |
|---|---|
| typed `PMUE4 ;ABC,DEF` | ` ;ABC,DEF` CR |
| typed `()PMUE4 ;(SYSTEM)X:DATA,Y` | ` ;(SYSTEM)X:DATA,Y` CR |
| typed `PMUE4` | CR only |
| typed `PMUE4 ABC` | ` ABC` CR |
| MODE job `@PMUE4 ;ABC,DEF` | ` ;ABC,DEF` CR |
| MODE job `@()PMUE4 ;(USER-ENVIRONMENT)UE-PMAN-EN-C,UE-PMAN-MAIN-C` | ` ;(USER-ENVIRONMENT)UE-PMAN-EN-C,UE-PMAN` (the probe stops after 40 characters) |

So a program reads everything after its name from device 0: the space, the `;` and the rest, then one CR.
The `()` in front of the name is not part of it. A typed line and a mode-file line give the same bytes. The
ILLEGAL PARAMETER of 4.3 was the answer to DISABLE-E's question, not the program.

The coordinator also named MON 3B and 161B. They were not needed: MON 1B with T = 0 alone gives the text.
The MON index has no folder for 161B (worker `3INST` = 112430). Neither call was read.

### 5.2 ENTER is an empty command in L07

Carve: `command-processor/cmdtable-L07.generated.md`, record 67 at `052513`: name `ENTER`, routine
`073527` (label CCDUM). `003-S3CP.dis` at `073527` holds `146142 EXIT`, so the routine returns at once.
The same routine is used by record 57, `CC` (the comment command), and by record 255. SINTRAN's own ENTER
command therefore does nothing in this SINTRAN, whatever the user and whoever types it. This matches 4.4: no
question, no error, the user unchanged.

XCOM's `^ENTER` is XCOM's own command, and in the full install it does change the user (4.4). How it does
that, and with which monitor call, is in the program that carries out the :COM file. That program is not
part of SINTRAN and is not carved; which file on the floppy it is (UE-INSTALL-C01:PROG is the one the
operator starts) has not been checked.

### 5.3 PMA-ERS-BUFFER is PROMAN's event log

Nothing in the S3CP or log-in carve names the file. It is named in the ND-500 PROMAN segment:
- `domino-nucleus-io/PROMAN-AUTORUN-RECON.md` lists the string `"(SYSTEM)PMA-ERS-BUFFER"` in segment 121
  (S3IPRMA, PROMAN).
- The DOMINO and NUCLEUS Software Guide (ND-820026, NDInsight `Reference-Manuals/500/`) calls
  `PMA-ERS-BUFFER:DATA` on SYSTEM PROMAN's event log, a ring file. PROMAN creates it if it is missing, and it
  is opened through user RT's rights (NDInsight `SINTRAN/ND5000/DOMINO-NUCLEUS-PROMAN-2026-11-04.md` 4.1).

So the open file that LIST-RTOPEN-FILES shows early (4.5) is PROMAN's. It is opened by an RT program that
starts with the system, not at log-in. When PROMAN closes it is NOT carved; on lane 2 it was closed about
a minute after log-in.

### 5.4 SET-DEFAULT-FILE-ACCESS across a log-out (asked by MON lane 2)

Commands `tools/image/lane2-commands/SDFA1.cmds`, as the work user LANE2 (user 9), no floppy.
USER-STATISTICS LANE2 showed these default access lines (14-space indent):

| Moment | DEFAULT PUBLIC | DEFAULT FRIEND | DEFAULT OWN |
|---|---|---|---|
| before | `READ` | `READ, WRITE, APPEND` | `READ, WRITE, APPEND, COMMON, DIRECTORY` |
| after `SET-DEFAULT-FILE-ACCESS,N,RWAD,,` | `NONE` | `READ, WRITE, APPEND, DIRECTORY` | unchanged |
| after LOGOUT, ESCAPE, log-in as LANE2 again | `NONE` | `READ, WRITE, APPEND, DIRECTORY` | unchanged |

- A new file before the log-out (`CREATE-FILE SDFA:DATA,0`) got PUBLIC `NONE`, FRIEND
  `READ, WRITE, APPEND, DIRECTORY`, OWN `READ, WRITE, APPEND, COMMON, DIRECTORY`.
- A new file after the log-in (SDFB:DATA) got the same.
- So the first field is public, the second friend, and empty fields leave the value as it was. `D` is
  printed as DIRECTORY.
- The new default survives a log-out and a new log-in in the same running system.
- Whether it is written to the user entry on disc was not read off the pack. A reboot between the two was not
  tried either.

The same run printed things that are not about this command:
- The log-in line `LAST DATE ENTERED` changed to the new log-in time.
- `0 PAGES USED` became `1 PAGES USED` once the first file had been made.
- The user's `CREATED 00.00.00  ?0, 1950` comes from the work user being added with ndtool.

### 5.5 SET-DEFAULT-FILE-ACCESS survives a reboot: it is on disc

The runs used `tools/image/lane2-commands/SDFA2.cmds` and `SDFA3.cmds`, logged in as SYSTEM.
- Run 1 gave `SET-DEFAULT-FILE-ACCESS,N,RWAD,,`. The defaults went from public READ, friend
  READ WRITE APPEND, own READ WRITE APPEND DIRECTORY to public `NONE`, friend `READ, WRITE, APPEND, DIRECTORY`,
  own unchanged.
- The pack run 1 left was then booted again from cold as run 2 (a new emulator, `SINTRAN III RUNNING`).
- In run 2, USER-STATISTICS SYSTEM printed the new defaults, public `NONE` and friend
  `READ, WRITE, APPEND, DIRECTORY`.
- A file made in run 2 (SDFC:DATA) got public NONE, friend RWAD, own RWAD.

So the default access is written to the pack, and a cold boot reads it back.

**Where it sits.** The norskdata-ndfs layout (`docs/NDFS-FORMAT.md`, User Entry) puts Default File Access at user-entry
bytes 40-41, 16 bits big-endian. `ndfs-c/include/ndfs/object_entry.h` gives own = bits 0-4, friend = bits 5-9,
public = bits 10-14. Bit 3 is C, bit 4 is D, and by the readings below bit 0 is R, bit 1 W and bit 2 A.

SYSTEM's 64-byte entry was compared on the pack, the base pack against the same pack after SDFA2 (byte
38270976, page 18687, offset 0):

| Bytes 40-41 | Own (bits 0-4) | Friend (5-9) | Public (10-14) | USER-STATISTICS said |
|---|---|---|---|---|
| before `04 f7` | 0x17 R W A D | 0x07 R W A | 0x01 R | own RWAD, friend RWA, public READ |
| after `02 f7` | 0x17 R W A D | 0x17 R W A D | 0x00 | own RWAD, friend RWAD, public NONE |

Only three bytes of the entry changed:
- byte 40, the access word above;
- byte 27, the last byte of Last Date Entered (bytes 24-27);
- byte 35, the last byte of Pages Used (bytes 32-35), from `42 c3` to `42 c4`.

So SET-DEFAULT-FILE-ACCESS writes bytes 40-41 of the user entry, and the value read off the disc matches the
printed text bit for bit. The carve says the SDFIA routine does not write the user entry itself (MON lane 2,
ndmonlib BUGS M176), so some other routine writes it.

### 5.6 XCOM's ^ENTER: MON 241B and 242B in XCOM

The program the operator starts, `(210518C02-EN-01D:FLOPPY-USER)UE-INSTALL-C01:PROG` (151062 bytes), is XCOM
itself. Its strings include `XCOM-A05`, `#XCOM Extended command processor`, `Command file (default extension
:XCOM)?` and `Illegal user name`.

All MON instruction words (153000B + n) in the file were counted. MON 241B (NewUser, short name SUSCN:
"switches the user name you are logged in under ... your program continues under this user name") and MON
242B (OldUser) each appear once:

| Call | File word (octal) | The 10 words before, the call, the 3 after |
|---|---|---|
| MON 241 | `074413` | `050613 030634 170421 004637 034606 030640 135012 135012 054613 044611` **153241** `135007 004614 044614` |
| MON 242 | `074430` | `044614 135005 104130 074607 104157 104157 104165 146547 135005 000000` **153242** `135003 135003 104130` |

Call descriptions: NDInsight `Developer/MON/calls/241B_NewUser.yaml`. Its parameters are the user name, the
password word from the user entry and the project password, and it gives back the user type: 0 public,
1 SYSTEM, 2 RT. ndmonlib already has `src/handlers/mon_241B_NewUser.c` (105 lines) and `mon_242B_OldUser.c`.

What is proved is that XCOM contains these two calls, once each. Whether any other call in the list
changes the user was not checked call by call (the MON numbers found, octal: 0 1 2 3 4 7 10 12 13 16 33 34 41 43 44 50 53 54 57 62 64 65 66 70 71 72 73 74
75 76 113 117 120 143 204 206 213 214 215 217 220 221 232 237 241 242 243 244 245 250 251 254 256 257 262 274
312 317 321 322 325; a data word that happens to look like a MON instruction would be counted too). That the `^ENTER` code
path is the one that reaches the MON 241 at word 074413 is NOT traced: the routine around it is not
disassembled, and lane 2 here logs only ND-500 monitor calls. The way to prove it is a breakpoint on that
instruction while XCOM runs `^ENTER`.

### 5.7 XCOM's ^ENTER caught at the monitor call (nd100x DAP breakpoint)

How it was run:
- nd100x's own UE C02 install script ran on a private lane-2 pack at fpp 48, with nd100x started with its
  debugger on a private port.
- After XCOM had started, an instruction breakpoint was set at the L07 monitor-call dispatch `072260` (the
  `JMP ,X` after ENT14), with the condition `PIL == 14 && (T == 0241 || T == 0242)`.
- Address and condition come from the nd100-debug skill's `sintran_bp.py` for L07.
- The first three runs stopped elsewhere, so their results are not used:
  - a native `--breakpoint` at file word 074413 minus 200 (it has no condition);
  - a native breakpoint at the NewUser handler `106377`, which stopped in another program as ERS3WD started;
  - a DAP run with the breakpoint set before log-in, which stopped the log-in.

During the copy of the language files (COPY_DISCETTES) it stopped four times, in this order:

| Stop | Call | Level 1 P (after the MON) | Level 1 A, T, X | At X (data page table of level 1) |
|---|---|---|---|---|
| 1 | MON 242 (OldUser) | 074031 | not kept | - |
| 2 | MON 241 (NewUser) | 074014 | A 0, T 000444, X 000444 | `SYSTEM'''` |
| 3 | MON 242 (OldUser) | 074031 | A 000047, T 000416, X 000435 | - |
| 4 | MON 241 (NewUser) | 074014 | A 0, T 000444, X 000444 | `USER-ENVIRONMENT''` |

The four stops show four things:
- **The code that ran is XCOM's, at file word minus 400.** At stop 1 the code around level 1's 074030 read
  `... 104165 146547 135005 000000 153242 135003 135003 104130`. That is the word sequence at file words
  074420-074433 of UE-INSTALL-C01:PROG. So the MON 242 at file word 074430 runs at 074030 (file word = address +
  400; the 400 is the header of this file). The MON 241 at file word 074413 is at 074013 (P after it is 074014).
- **Each ^ENTER is OldUser followed by NewUser:** first MON 242 (back to the user that started XCOM), then MON 241
  with the new user's name. Stops 1-2 are an ENTER to SYSTEM, stops 3-4 an ENTER to USER-ENVIRONMENT.
- **NewUser's argument:** X (and T) = 000444, the address of the user name, which ends with `'`.
  - SYSTEM is followed by two more `'` (stop 2); USER-ENVIRONMENT by one more (stop 4).
  - That fits the call's three parameters: user name, password word, project password (241B_NewUser.yaml),
    with the two strings empty.
  - A = 0 before the call; the code loads it from `,B -167`, so 0 may be the password word.
  - The words before the name at stop 4, 000435-000443, read `000374 000000 000021 000000 000374 000444
    000021`. So 000444 also appears as a pointer at 000442. Which of these words SINTRAN reads, and how, is NOT
    decoded here.
- **Which ^ENTER lines these were** (the COPY_V_FILE path enters USER-ENVIRONMENT and goes back to SYSTEM around
  the copies) was not tied to a line of the :COM file. The call order and arguments are measured; the line is
  not.

### 5.8 What the carve says about NewUser's argument, and ndmonlib's 241B/242B against 5.7

**The carve.** NDInsight `mon-analysis/241B-NewUser/` holds the SUSCN worker, 006-S3FS `106377`-`106527`.
- Its control flow is byte-verified: name check, the user-RT test, saving and restoring the old name, the
  install call and the error tails.
- Its register table is marked "inferred (manual)":
  - X = address of the user name;
  - A = the password word (the contents of the password location in the user entry);
  - T = address of the project password;
  - on return, A = the user type.
- So the carve does NOT decode, from the bytes, which words are read. The words at 000435-000443 in 5.7 are not
  named anywhere in it.

What 5.7 adds:
- At XCOM's call, **X = T = 000444**, so the project-password pointer is the user name's own text.
- **A = 0.** Read with the manual, that is the password word of a user that has no password. SYSTEM and
  USER-ENVIRONMENT have none on this pack.
- Each name ends at its first `'`. The extra `'` after it are XCOM's own bytes and are not part of the name.
  Which bytes SINTRAN reads past the first `'` is not decoded.

**ndmonlib 0580aa8..429bdbd** (read only):
- `src/handlers/mon_241B_NewUser.c` and `mon_242B_OldUser.c`;
- the reader `mon_fetch_nd100_241B` in `include/ndmon/mon_calling_gen.h`.

| Point | What 5.7 measured | What ndmonlib does | Same? |
|---|---|---|---|
| Name | X, ends at the first `'` | reads bytes from X and stops after the first `'` (at most 64), drops that `'` | yes |
| Password word | A = 0 | compares A with the user's password word from USERS.JSON (0 if the user has none). Stops (halt) if USERS.JSON has a password hash but no word | yes, if USERS.JSON gives USER-ENVIRONMENT a word or no password; a user made by CREATE-USER in sintranx was not checked |
| Project password | T = X | not read (measured earlier with T = X: no change, probe MONNP) | yes |
| Who may call | XCOM runs as SYSTEM | SYSTEM allowed; RT after a NewUser from SYSTEM allowed; other users 025B | yes |
| Order | 242 first, then 241 to the new user | 242 gives back the first user and clears it; a 241 after that is again "from SYSTEM" | yes |
| 241 to SYSTEM while SYSTEM | stop 2 (after the 242 of stop 1) | allowed, password word compared | yes |
| Return | not read at the stops | skip with A = user type (RT 1, SYSTEM 2, others 0, from probe MONUS) | not checked by 5.7 |
| Effect on later commands and new files | the install's mode-job files landed on USER-ENVIRONMENT (section 3) | the handlers change `mon_session()->user`. Whether the 70B command path and the mode job in sintranx use that user was not read | not checked |

No difference was found in what the two handlers do with the measured arguments. Two things are left open:
- whether a user made by CREATE-USER in sintranx has a password word in USERS.JSON (if it has only a hash, 241B
  stops);
- whether sintranx's 70B command path and its mode job follow the switched user.

### 5.9 The two open points of 5.8, read in ndmonlib and the sintranx test root

Read only: ndmonlib 429bdbd, and the sintranx test root's `USERS.JSON`.

**(1) The password of a new user.**
- `mon_config_create_user` (`src/support/mon_config.c` about line 582) writes these keys for a new user:
  - name, directory index, user index;
  - pages reserved and pages used, both 0;
  - default access `MON_RIGHTS_WORD(0, 0x1F, 0x1F)`;
  - date created, enter count 0, last entered 0.
- It writes no password key at all.
- In the test root, `USER-ENVIRONMENT` has no password or hash key either. Its keys: directory_index,
  user_index 18, friends `SYSTEM=RWAD,RT=RWAD`, enter_count, user_date_created, last_entered, pages, default
  access 1023.
- So the password word read is 0, which matches XCOM's A = 0, and 241B does not stop there. The same holds for
  SYSTEM in that root: it has no password key either.

**(2) Whether later commands follow the switched user.**
- 241B calls `mon_session_switch_user` (`set_user(s, user, false)` in `src/support/mon_password.c`). That writes
  `s->user`.
- A file name with no user, `mon_path.c` line 279, takes the user from `mon_config_get_current_user()`. That
  function returns `mon_session()->user`.
- The command checks in `mon_command_line.c` (SYSTEM-only commands, friends, `(%s)name` shown) read
  `mon_session()->user` too.
- So within the same session, 70B commands and file names after a 241B use the new user.

Not read:
- whether a MODE job started from the program (XCOM's `^CALL EXECUTE`) runs in the same `MonSession` as the
  program that started it. The mode state lives in `src/support/mon_mode.c`, which was not read.

One more thing seen in `set_user`. With `enter` false (the 241B path) it also:
- zeroes the session's CPU-used counters;
- restarts its clock, which TIME-USED counts from;
- clears `log_in_failures`.

Whether SINTRAN's NewUser resets TIME-USED was NOT measured.

### 5.10 NewUser does not reset TIME-USED (lane 2)

Probe `tools/image/nd100-probes/MUE6.MAC`, run with `tools/image/lane2-nd100.sh` as SYSTEM. It does what XCOM
does for `^ENTER`: MON 242, then MON 241 to `SYSTEM'''` with A = 0 and X = T = the name. Around the calls it
gives `TIME-USED` through 70B, with a CPU loop between some of them. Printed:

| Case | What | Printed |
|---|---|---|
| 01 | TIME-USED | `ND-100 CPU TIME USED IS    0 SECS`, `TIME LOGGED ON IS   12 SECS` |
| (loop) | | |
| 02 | TIME-USED | CPU `3`, logged on `16` |
| 03 | MON 242 | skip, A 000000, D T X 1 2 3 unchanged |
| 04 | MON 241 to SYSTEM | skip, A 000002 (SYSTEM), D 1, T and X 000114 (the name's address) |
| 05 | TIME-USED | CPU `3`, logged on `17` |
| (loop) | | |
| 06 | TIME-USED | CPU `8`, logged on `21` |

So on SINTRAN, OldUser followed by NewUser leaves both the CPU time and the time logged on running from the
log-in; neither is reset. ndmonlib's `set_user` with `enter` false (the 241B path) zeroes the CPU-used
counters and restarts the clock (5.9): that is a difference. A MON 242 with no NewUser before it returned skip
with A 0.

### 5.11 A switch of user made with MON 241B stays after the program ends (lane 2)

Probes `tools/image/nd100-probes/MUE7.MAC` and `MUE8.MAC`, commands `lane2-commands/MUE7T.cmds` and
`MUE8T.cmds`, run as SYSTEM. The base pack has no user USER-ENVIRONMENT, so the probes switch to RONNY
(a user with space). Case 01 is MON 241 with A = 0 and X = T = the name `RONNY'`, as XCOM does (5.7). The
probe then ends with MON 0. It never calls MON 242.

- MUE7: case 01 returned `S 000000 000001 000025 000025` (skip, A = 0). After the program ended, WHO-IS-ON
  showed `===>      1  RONNY`, and `CREATE-FILE QQNU:DATA,0` made `(RONNY)QQNU:DATA` (seen with `ndtool -t`
  on the pack after the run). In the lane2-nd100.sh build run, the command after PMUE7 (FMAC-1408D opening
  SYSTEM's `M5MACIMG:DATA`) failed with `NOT READ AND WRITE ACCESS`.
- MUE8: the same call, then case 02, 70B with `MODE (SYSTEM)MUE8:MODE,TERMINAL` (one line,
  `@CREATE-FILE QQNM:DATA,0`, even parity). 70B returned `N 000040 000001 000002 000003`. The job ran after
  the program ended, and the file it made is `(RONNY)QQNM:DATA`. WHO-IS-ON afterwards: RONNY. A typed
  CREATE-FILE afterwards made `(RONNY)QQNV:DATA`.
- A first try with the mode line written without `@` and without parity answered `ILLEGAL COMMAND` and
  `*** BATCH JOB ABORTED ***`. That came from the mode file's form, not from the switch.

So in SINTRAN, the user given to 241B stays in force on the terminal after MON 0, for typed commands and for a
mode job the program started. It lasts until a log-out: the LOGOUT and new log-in in MUE7T gave SYSTEM back.

### 5.12 FILE-STATISTICS ...,TERMINAL, six cases (lane 2)

Commands `lane2-commands/FSTAT1.cmds` and `FSTAT2.cmds`, typed as SYSTEM. The bytes come from
transcript.txt, which has the CR of each line taken out and the parity bit cleared, so a line end here is LF
only. Every text line starts with 11 spaces. The line after the FILE line is always there: the 11 spaces, then
the type texts, which are absent on a new file.

1. A new file, `CREATE-FILE QQF1:DATA,0`. There is no type text, and CREATED is printed:
   `FILE 92 : (PACK-ONE:SYSTEM)QQF1:DATA;1` / 11 spaces / `PUBLIC ACCESS : READ` /
   `FRIEND ACCESS : READ, WRITE, APPEND` / `OWN ACCESS : READ, WRITE, APPEND, DIRECTORY` /
   `OPENED 0 TIMES` / `CREATED 09.34.39  DECEMBER 16, 1988` (two spaces after the time) /
   `0 PAGES , 0 BYTES IN FILE`.
2. After `COPY-FILE TERMINAL,QQF1:DATA` (it answered `"TERMINAL"` / `NOT MASS STORAGE FILE`), the
   second line reads `(INDEXED FILE)`, the count reads `OPENED 1 TIME` (no S), and a new line follows CREATED:
   `OPENED FOR READ 09.34.43  DECEMBER 16, 1988`.
3. `CREATE-FILE QQF2:DATA,5`: `(CONTIGUOUS FILE)`, `OPENED 0 TIMES`, `5 PAGES , 0 BYTES IN FILE`.
4. Other users' files. `(RONNY)TEST:SYMB` and `(RONNY)TEST` print nothing, only `@`; the reason is not
   known. `(UTILITY)LINKAGE-LOAD-H02:UTIL` prints the whole block: `FILE 2 : (PACK-ONE:UTILITY)...`,
   `FRIEND ACCESS : READ, WRITE, APPEND, COMMON, DIRECTORY`, `OPENED 4 TIMES`, an OPENED FOR READ line and
   an OPENED FOR WRITE line, and `2 PAGES , 2440 BYTES IN FILE`.
5. `FILE-STATISTICS QQF,TERMINAL` prints both blocks, QQF1 then QQF2, with no blank line between them and no
   question.
6. `SET-TEMPORARY-FILE QQF1:DATA` on the file that had been opened answered `FILE TYPE ALREADY DEFINED`. On
   a new file (QQF3) it was taken, and the second line reads `(INDEXED FILE)(TEMPORARY FILE)`, with no space
   between the two texts.

### 5.13 The installer's PATCH_SERVER lines in a mode job (lane 2)

Lines 1267-1276 of `UE-INSTAL-EN-C02:COM` were run in a mode job, `PSRV:MODE`, with the test values
1/2 2/10 3/30 4/5 5/3 6/0 in place of `<UEFIX>`..`<INTEGRATION>`. They patched SYSTEM's copy of
`UE-PSERVER-C02:PROG`, named `UE-PSERVER-C:PROG` (md5 31526cc8788b97f8c887b18809bbaaa3). Command file:
`lane2-commands/PSRV1.cmds`. Terminal bytes, written with LF for CR LF as in 5.12:

```
@PLACE-PROGRAM (SYSTEM)UE-PSERVER-C:PROG\n\n@LOOK-AT ALT-MEMORY\nREADY:\n
1/ 000000 2\n 000007 2/ 000007 10\n 000024 3/ 000024 30\n 177777 4/ 177777 5\n
 000007 5/ 000007 3\n 000001 6/ 000001 0\n 041460 .\n-END\n\n
@DUMP (SYSTEM)UE-PSERVER-C:PROG 0 0\n\n\n\n@
```

How LOOK-AT answers each line:
- After `N/` it prints a space and the old word as six octal digits, then a space, then the echo of the typed value.
- After the CR it prints a space and the word at the next address before it reads the next line.
- That next line names its address again (`2/`), so the word is printed a second time.
- `.` ends it after the word at 7 (041460), and `-END` follows.

The word at address 1 was 000000, not the 1 that the installer's own `@CC Old contents` line gives.

The PROG before and after (196608 bytes both), compared as 16-bit words, has 8 changes:

| file word (octal) | before | after |
|---|---|---|
| 000000 | 076267 | 000000 |
| 000001 | 076267 | 000000 |
| 200401 | 000000 | 000002 |
| 200402 | 000007 | 000010 |
| 200403 | 000024 | 000030 |
| 200404 | 177777 | 000005 |
| 200405 | 000007 | 000003 |
| 200406 | 000001 | 000000 |

What the table shows:
- Addresses 1..6 are file words 200401..200406 in this file.
- The typed values are taken as octal: 10 became 000010.
- The first two words of the file went from 076267 076267 to 0 0. What those words mean was not looked up.
- No other word changed.

Afterwards FILE-STATISTICS shows `OPENED 2 TIMES`, with OPENED FOR READ and OPENED FOR WRITE at the same second.

### 5.14 The two loose ends of 5.12 and 5.13

**Why FILE-STATISTICS printed nothing for (RONNY)TEST:SYMB** (`lane2-commands/FSTAT3.cmds`).

As SYSTEM, each of these forms printed nothing, only `@`:
- `(RONNY)TEST:SYMB`
- `(RONNY)TEST:SYMB;1`
- `(PACK-ONE:RONNY)TEST:SYMB`
- `TEST:SYMB`

There was no error text either. As RONNY, both `TEST:SYMB` and `(RONNY)TEST:SYMB` print the full block, and
that block shows `PUBLIC ACCESS : NONE`. Every other user's file that printed for SYSTEM has public READ. That
covers `(UTILITY)LINKAGE-LOAD-H02:UTIL` and `(UTILITY)BACKUP-SERV-I05:PROG`; the second also has friend READ.

So a file the caller has no access to is left out with no message, even when the caller is SYSTEM. One more
fact: a new RONNY file, QQR1, also gets public NONE. That is RONNY's default access.

**The first two :PROG words.** In NDInsight `SINTRAN/File-Formats/prog-fileformat.md` section 2, header word 0
is the start address and word 1 is the restart address. That page established it from the NPL source of
RECOVER and from real files. The installer's `@DUMP ... 0 0` gives start 0 and restart 0, so 076267 076267
became 0 0.

The same page puts bank 2 (the alternate bank) at file byte 0x20200, after a 0x200-byte header block and the
64K-word bank 1. ALT-MEMORY address 1 = byte 0x20200 + 2 = 131586 = file word 200401 octal, which is what
5.13 measured. So LOOK-AT ALT-MEMORY patches the data bank, and DUMP writes both banks back.

### 5.15 MON 256B FullFileName on names that do not exist (lane 2)

Probe `tools/image/nd100-probes/MUE9.MAC`, commands `lane2-commands/MUE9T.cmds`, run as SYSTEM. The call
is made with the same registers as the installer's stop at P=074374 in sintranx: X = the name, T = the
default type, A = the output buffer. The type is an empty string (`'`). The buffers sit at the probe's own
addresses, not at 000604 / 000601 / 000720.

The probe fills the buffer with `**` before each call. It is run twice: once before USER-ENVIRONMENT
exists, then again right after `CREATE-USER USER-ENVIRONMENT`, as the installer does. USER-STATISTICS
then shows `0 PAGES USED OUT OF 0 PAGES`. On the base pack, FLOPPY-USER also has 0 pages reserved, and
SYSTEM and RONNY have pages.

| case | name | before CREATE-USER: A | after CREATE-USER: A |
|---|---|---|---|
| 01 | `(USER-ENVIRONMENT)UE-A` | 000047 | **000073** |
| 02 | `(USER-ENVIRONMENT)UE-A:DATA` | 000047 | **000073** |
| 03 | `(FLOPPY-USER)UE-A` | 000073 | 000073 |
| 04 | `(FLOPPY-USER)UE-A:DATA` | 000073 | 000073 |
| 05 | `(SYSTEM)UE-A` | 000056 | 000056 |
| 06 | `(RONNY)UE-A` | 000056 | 000056 |
| 07 | `(FLOPPY-USER)UNIQUE--` | 000073 | 000073 |
| 08 | `(NOUSER)UE-A` | 000047 | 000047 |

What else the probe printed:
- Every case took the error return (P+1, no skip).
- After the call, D = 000124 and T = 000304 (the probe's type string) in every case.
- X was the name's own address in each case (000156, 000173, 000212, 000224, 000241, 000251, 000260,
  000274), the same value it held before the call.
- The low byte of each of the 32 buffer words still read `*` afterwards, so the call wrote nothing there.
- The high bytes printed as `T` because of a bug in the probe's print routine. They are therefore not
  measured.

So a missing name gives:
- 047 when the user does not exist;
- 073 when the user exists with 0 pages reserved (on the base pack FLOPPY-USER has no files, so no file
  under a 0-page user was found to try; UNIQUE-- is missing too and gives 073);
- 056 when the user has pages.

**Where 073 is set in the carve.** GDEFD, 006-S3FS 055263B (`re/file-system-s3fs/routines/055263-GDEFD/GDEFD.ASM`),
loads `SAA 73` at 055372 and stores it into the frame's A word at 055373. 055372 is reached in two ways:
- at 055274, when the test at 055272 (`SKP IF DA EQL ST` on the two words loaded at 055270/055271) fails;
- when the loop 055307..055371 runs out of entries. The loop steps the frame word ,B 17 by 30 octal, ends
  when that word equals the word at 055367's T, and goes on to the next entry at 055362 when GUSEI returns
  045 or 046.

The meanings of those tests are not decoded here: which entry the loop walks, and why a user with pages gets
056 and not 073.

### 5.16 File versions: CREATE-FILE NAME;N, LIST-FILES, FILE-STATISTICS and the disc entries (lane 2)

Commands `lane2-commands/VERS1.cmds`, typed as SYSTEM on a fresh copy of the base pack.

What CREATE-FILE did:
- `CREATE-FILE VERF:DATA,0` makes `VERF:DATA;1`.
- After that, `VERF:DATA;2,0`, `;3,0`, `;5,0` and a plain `VERF:DATA,0` each answer `FILE ALREADY EXISTS`. No
  version is added to a name that already exists.
- `CREATE-FILE VERG:DATA;3,0` on a new name makes three files at once: `;3`, `;2` and `;1`.
- `LIST-FILES VERG,TERMINAL` prints them highest first: `FILE 96 : (PACK-ONE:SYSTEM)VERG:DATA;3`, then
  `FILE 97 ...;2` and `FILE 98 ...;1`.

What FILE-STATISTICS did:
- `FILE-STATISTICS VERG:DATA,TERMINAL` (no version given) prints all three blocks, in the same order.
- `FILE-STATISTICS VERF:DATA;2,TERMINAL` (a version that does not exist) prints nothing, only `@`.
- The three VERG files have the same creation time to within a second (09.34.48, 09.34.48, 09.34.49).

The object entries, read from the pack after the run (64-byte entries, offsets as in norskdata-ndfs
docs/NDFS-FORMAT.md; object index in octal, the same numbers `ndtool -t` shows):

| file | object index (34) | next version (22) | prev version (24) |
|---|---|---|---|
| VERF:DATA;1 | 000134 | 000134 | 000134 |
| VERG:DATA;3 | 000140 | 000140 | 000141 |
| VERG:DATA;2 | 000141 | 000140 | 000142 |
| VERG:DATA;1 | 000142 | 000141 | 000142 |

What the table shows:
- "Next" points to the next higher version, and "prev" to the next lower one.
- The highest version's next, and the lowest version's prev, point to the entry itself. A single version
  points to itself both ways.
- The highest version has the lowest object index.
- No other word of the three VERG entries differs, apart from the object index, the two links and the
  creation time (words 40-43). So the entry holds no version number: the number has to come from the
  entry's place in the chain, counted from the lowest (;1, prev = self).

### 5.17 Five calls below 200B for MON lane 2 (lane 2)

All runs are as SYSTEM. N = the P+1 return and S = the skip return. Registers are given as A D T X, as each
probe printed them after the call.

**(1) 70B with `TERMINAL-STATUS,,,,`** (probe `MTS1.MAC`, commands `lane2-commands/MTS1T.cmds`, terminal 2 =
telnet terminal 39). Every call returned `N 000012 000001 000002 000003`. The probe's terminal printed this
list, as typed:

```
 LOG.NO  USER            MODE    CPU-MIN OUT OF  LAST COMMAND
      1 SYSTEM           COMMAND      0     0  TERMINAL-STATUS,,,,
     39 SYSTEM           USER         0     0  FMAC-1408D
    670 SYSTEM           COMMAND      0     0  
```

- a. Terminal 39 inside FMAC-1408D, waiting at `IMAGE-FILE :`: MODE `USER`, LAST COMMAND `FMAC-1408D`.
- c. Terminal 39 after `CREATE-FILE` asked `FILE NAME:` and `NUMBER OF PAGES:`, answered `QQT:DATA` and `0`:
  MODE `COMMAND`, and LAST COMMAND is `0`. The last line typed counts as the last command, even when it was
  the answer to a question.
- d. After probe `MBRN.MAC` used CPU: its TIME-USED printed CPU 2 MINS 2 SECS and logged on 3 MINS 21 SECS.
  Own terminal 1 then showed CPU-MIN `2`, OUT OF `3`. Terminal 39, logged on 09.34.49, showed `0  2` at
  about 09.37.4x. Both columns are whole minutes, rounded down. The "OUT OF" column is the time logged on.
- Line 670 (SYSTEM, COMMAND, empty LAST COMMAND) is in every list, along with the logged-in terminals.
- b. A batch job could not be shown. `APPEND-BATCH 1,TSJ:BATC,TSJ:OUT` was taken, but `LIST-BATCH-QUEUE 1`
  answered `EMPTY` 20 s later, and no batch line appeared. The job file was `@ENTER SYSTEM,,` / `@HOLD 600` /
  `@LOGOUT`, with even parity. In the first try, with no TSJ:OUT, the console printed `Batch output error` /
  `No such file name`. Not measured.
- Trap: terminal 39 answers `SYSTEM UNAVAILABLE` until terminal 1 has typed `SET-AVAILABLE`.
- Trap: a typed `TERMINAL-STATUS 39` asks `INTERVAL(SEC.):`.

**(2) 120B WriteToFile** (probe `MWF1.MAC`, run by lane2-nd100.sh). The QQW and QQX files were made with 70B
`CREATE-FILE ...,0`.

| case | call | return |
|---|---|---|
| 02 | MON 50 QQW access 7 | N A=000114 (error return) |
| 03 | 120B on that "file number" (114) | N A=000132 |
| 04 | 120B again, with COUNT as two words 0,20 | N A=000132 |
| 07 | MON 50 QQX access 11 | S A=000101 (file 101) |
| 08 | 120B block 0, COUNT word 20 | N A=000000 |
| 09 | MON 43 close | S |

Afterwards, ndtool shows QQW 0 bytes, and QQX 32 bytes holding 000101 ... 000120. That is 20 octal words,
the whole COUNT. So the single word COUNT is the word count. The two-word form was not tried on an open file.
120B's A was 0 on success and 132 for the bad file number.

**(3) 65B ErrorMessage, A = 10066B, from a background program on terminal 39** (probe `MEM1.MAC`, commands
`lane2-commands/MEM1T.cmds`).
- Terminal 39 printed `000001:` (the probe's own text), then blank lines and `@`.
- The program ended at the call: case 02 never printed.
- The console (terminal 1, the error device) printed:
  `ERROR   * 15B:35B * 1988-12-16 09:34:52 * BAK02.5B` / `SINTRAN III Runtime System` / `File-system error` /
  `10066B`.
- Run on terminal 1 itself, the same block names `BAK01.5B`.

**(4) 65B from an RT program: not measured.** It needs an RT program loaded with RT-LOADER, which this round
did not build.

**(5) 105B StopRTProgram from a background program** (probe `MSR1.MAC`, commands `lane2-commands/MSR1T.cmds`).
- A pointed at a word holding BOPCOM's RT description, 14671B, taken from LIST-RT-PROGRAMS (status RTWAIT).
- The program printed `ERROR 00 AT      5; ILLEGAL MONITOR CALL` / `105` and ended. No register line came, so
  there was no return.
- The console printed `ERROR   * 15B:0B * ... * BAK01.5B` / `SINTRAN III Runtime System` /
  `Illegal monitor call` / `Monitor call number...105B`.
- LIST-RT-PROGRAMS afterwards still shows BOPCOM in RTWAIT, so it was not stopped.

### 5.18 GDEFD at 055323B during 256B (nd100x debugger, lane 2)

Probe `MUE10.MAC` (commands `lane2-commands/MUE10T.cmds`, nd100x run with `--debugger`). It waits for a key
before each 256B call. While it waited, a breakpoint was set at 055323B, the instruction after the call to
GNFLA in GDEFD.

Case 01, `(FLOPPY-USER)UE-A` (a 0-page user), hit it once:
- Registers: level 1, PT 4. A = 002001B (GNFLA's answer), T = 000000B, X = 130143B, D = 000001B,
  B = 147004B.
- The instruction at 055323B is 175235 `BSKP ONE 30 DA`. Bit 3 of 002001B is 0.
- The frame at B: `,B 16` = 000000 (the T loaded at 055320B: directory number 0), `,B 17` = 130143 (X), and
  the user name `FLOPPY-USER'` in the frame.
- The directory entry at X (130143B, data page table of level 1) reads word 0 = 150001B, then 001100, 000000,
  002500, 000000, and the name `PACK-ONE'`.

After continuing, the breakpoint did not fire again, and the call returned `N 000073 ...` (as in 5.15).

Case 02, `(SYSTEM)UE-A`, returned `N 000056 ...` without the breakpoint firing at all. So for a user with pages,
256B does not reach 055323B.

### 5.19 The two missing cases of 5.17 (lane 2)

**(1b) TERMINAL-STATUS while a batch job runs** (commands `lane2-commands/MTS2T.cmds`). Batch processor 1 was
already `IDLE` after the boot, so the processor was not the problem in 5.17. The problem was the job file:
`@HOLD 120` with no unit asked `TIME UNIT:`, and the job ended at once. TSJ:OUT shows the prompt and the
log-out at the same second.

With the job `@ENTER SYSTEM,,,5` / `@HOLD 120,2` / ESC ESC (even parity), LIST-BATCH-PROCESS showed
`1 ACTIVE, USER SYSTEM LOGGED IN`. LIST-BATCH-QUEUE still answered `EMPTY` while the job ran: the queue does
not list the job being run. The probe MTS1 (70B) then printed:

```
 LOG.NO  USER            MODE    CPU-MIN OUT OF  LAST COMMAND
      1 SYSTEM           COMMAND      0     0  TERMINAL-STATUS,,,,
    670 SYSTEM           HOLD         0     0  HOLD 120,2
```

So line 670 is batch processor 1. Its MODE was `HOLD` and its LAST COMMAND was the batch command without the
`@`. When the processor is idle, the line reads `COMMAND` with an empty last command (5.17). TSJ:OUT afterwards
holds the batch banner, `@HOLD 120,2`, and `BATCH USER LOGGED OUT AT 09.36.42`, with `TIME LOGGED ON IS 2 MINS
0 SECS`.

**(4) 65B from an RT program** (probe `MRT1.MAC`, `)9RT RTP65 PRI` with PRI = 30; commands
`lane2-commands/MRT1T.cmds`).

The probe was loaded with the RT loader:
- `NEW-SEGMENT RTSEG,,,` asked `WP/NP:`. RETURN answered it, and the loader replied `NEW SEGMENT NO:   132`.
- `LOAD MRT1,,,`, then `END-LOAD`.
- `WRITE-PROGRAMS TERMINAL` listed `RTP65    15123   132     0`.

`RT RTP65` gave `@` on the terminal at once. The console then printed:

```
ERROR   * 15B:35B * 1988-12-16 09:34:52 * RTP65.2B
          SINTRAN III Runtime System
          File-system error
          10066B
```

This is the same text as from a background program (5.17), with the RT program's name and 2B, the address
after the MON 65. `LIST-RT-DESCRIPTION RTP65` afterwards showed it `PASSIVE`, with A = 010066 and P = 017044
in the saved registers. So the program ended at the call: it never reached its MON 0 at address 2.

### 5.20 SSY-SERVER-A05's 327B function 1 (nd100x debugger, lane 2)

Run with `lane2-commands/SSY1T.cmds`. The pack is the base pack with user ND-OPERATIONS added (3000 pages) and
`(ND-OPERATIONS)SSY-SERVER-A05:PROG` (taken from the sintranx test root). The program was started as SYSTEM.
Without user ND-OPERATIONS the program stops before the call with `Can not open backup file` and
`No such user name in main directory(s)`.

The program's only MON 327 is at 147726B (file word 150326). The instruction before it is `LDA 606`.

| Where | A | T | X | D | Other |
|---|---|---|---|---|---|
| 147726B, before the call (PIL 1) | 000101B | 000001B | 147723B | 000117B | B 134200B, L 150050B |
| 111647B, after LOGPH (PCR 021606B) | 155473B | 147723B | 147723B | 155473B | B 146440B, L 111642B |
| 147730B, after the call | 000101B | 000001B | 147723B | 000117B | the skip return |

The datafield at 155473B, words 0 to 15 (read as data on the PIL 1 page table):
`000000 023337 000000 040000 042730 000002 000010 020037 000000 000000 000000 000000 000264 000000 004401 000001`.
Word 3 has bit 14 set, and the call still took the skip return with A unchanged. So bit 14 of word 3 does not
by itself give 133B. MON lane 2 says the 101B is an open file. sintranx stopped on "function 1B on 73B", so in
sintranx the word at 606 held 73B; the cause is in an earlier call.

After the call the program printed `SPRINT server error:  56  (octal)` and `timeout in ssyse_waitreq`, and
waited. Which call gave the 56 was not read.

### 5.21 105B from a background program, and the batch row's RT description words (nd100x debugger, lane 2)

**105B (MSR2T).** The probe's MON 105 at program address 4 was hit on level 1 with A 000016B (the address of PAR),
T 1, X 000024B, D 000124B. One instruction step did not follow the call into the monitor: nd100x ran on and the next
stop was another program's address 4. The probe then printed `ERROR 00 AT 5; ILLEGAL MONITOR CALL 105`. A breakpoint
at 036721B (MCTAB[105B]) is hit again and again on level 1, PCR 021606B, called from 036651B with A 0, T 0, X 1, so
it is busy file-system code there and says nothing about the 105B worker. Not measured: the path from the level-14
entry to the worker.

**The batch row (MTS3T).** Batch processor 1 ran TSJ:BATC (`@HOLD 120,2`), then TSK:BATC (`@LIST-FILES ,,,` 30
times). BCH01's RT description is at 30505B; read as data on the level-14 page table:

| When | Word 0 | Word 13B | Words 0 to 15B |
|---|---|---|---|
| during `@HOLD 120,2`, 25 s before a TERMINAL-STATUS that showed `670 SYSTEM HOLD 0 0 HOLD 120,2` | 177777 | 000000 | 177777 020007 000100 000020 000000 017721 000000 000000 042105 000003 001454 000000 000003 001454 |
| two later reads, while the job was in or near the end of the HOLD (time not tied to the job) | 014513, then 014465 | 000000 | the rest as above |
| after both jobs had ended | 000000 | 000000 | 000000 100007 000100 000020 ... |

The LIST-FILES job ran from 09.36.43 to 09.36.52 (its output file); the two TERMINAL-STATUS runs after it showed
`670 SYSTEM COMMAND 0 1` with an empty LAST COMMAND, and were not proved to fall inside those 9 seconds. Not
measured: the row and the words while a batch job runs a program that waits on nothing.

### 5.22 How 105B reaches CALLP, 327B function 1 from a probe, and SSY-SERVER-A05 with ND-OPERATIONS at 0 pages (lane 2)

**105B (MSR2T, debugger).** MON 105 at program address 4 (level 1, A 16B) reaches 072260B on level 14 with T 105B,
X 072114B, EA 071340B (071233B + 105B). Stepped: 072114B (MFELL) writes level 2's X and P (P = MEM[072161B] =
032201B), sets level 2 pending and leaves. On level 2 (PCR 051606B), 032201B (CALLP) loads A = 036721B (MCTAB[105B]),
then steps 032202B to 032213B, where `LDT I ,X 70` / `RADD CLD ST DP` jump to 032247B; then 032250B, 032251B. A
breakpoint at 036721B set from there was not hit on level 2; level 2 went back to 032032B and the program printed
ILLEGAL MONITOR CALL. Words from 032247B: 055045 046017 175215 125036 044043 153442 170420 150306 125040 044040
153442 170420 150306 125033 044034 153442 170420 150306 125026 135030. Not stepped: past 032251B.

**327B function 1 (probe MF327, as SYSTEM, T 1, X 33B, D 22B loaded):**

| A loaded | Return | A | D | T | X |
|---|---|---|---|---|---|
| 73B | P+1 | 133B | 22B | 1 | 33B |
| 0 | P+1 | 132B | 22B | 1 | 33B |
| 1 | P+1 | 133B | 22B | 1 | 33B |

**SSY-SERVER-A05 with ND-OPERATIONS at 0 pages (SSY2T, the program on SYSTEM).** It printed `SPRINT server error:`
73, 73, 73, 133, 174, 174, 174, 133, 0, 73 (octal), then `timeout in ssyse_waitreq` over and over, and went on
running. Which call gave each code was not read.

### 5.23 TERMINAL-STATUS of terminal 39 in a CPU loop and in HOLD, and COP-VERIFY-H00 as FLOPPY-USER (lane 2)

**MTS4T (debugger).** Terminal 39 runs PMBRN (a CPU loop) then PMHLD (MON 104B HOLD 60 seconds); terminal 1 runs
TERMINAL-STATUS through PMTS1. BAK02's RT description 023365B, read as data on the level-14 page table:

| Terminal 39 | Row | Words 0 to 13B |
|---|---|---|
| PMBRN, the CPU loop (two runs) | `39 SYSTEM USER 0 0 TIME-USED` | 000000 000007 100100 000024 000000 004532 000000 000000 042105 000003 001074 030505 |
| PMHLD, 15 s into the HOLD | `39 SYSTEM HOLD 2 5 PMHLD` | 014465 020027 100100 000024 000000 047663 000000 000000 042105 000003 001074 000000 |

Word 13B in the loop is 030505B, BCH01's RT description. Not run: a wait in another monitor call.

**COPV1.** `LOAD-BINARY COP-VERIFY-H00:BPUN` as FLOPPY-USER, the sintranx test root's copy (md5
a1e64162e30cde849cdce75b065e1057): `ERROR 24 AT  11512; PRIVILEGED INSTRUCTION`, console `BAK01.11512B`. No CHECKSUM
ERROR.

### 5.24 The UE installer on sintranx with ndmonlib 699838d (not lane 2)

sintranx 270b2ed (ndmonlib 699838d, nd100x 6b6b5d7, nd500x 5dfb9a1), a copy of the sintranx test root with
"link" removed from XMSG.json, SYSTEM on the console. `(210518C02-EN-01D:FLOPPY-USER)UE-INSTALL-C01` now gets past
the 256B stop of 5.15. It prints `FILE ALREADY EXISTS`, then `Unknown terminal type` and asks `Terminal type:`
(answered 53), then the whole question list (defaults taken, N to the reconfiguration question), up to
"Checking SINTRAN user USER-ENVIRONMENT ... Type RETURN when the UE system can be stopped". After that RETURN it
stops:

    [STOP] CallCommand (70B) from an ND-100 program: the command UE-AUTOMATIC-LOGIN
    [STOP] (line UE-AUTO-LOGIN Y 0) is not built here
    [STOP] at P=076100: A=000125 D=000001 T=000000 X=076071 B=000310 L=076210

Which command gave `FILE ALREADY EXISTS` was not read. The same steps on lane 2 are in sections 1 to 4.

### 5.25 UE-AUTOMATIC-LOGIN (lane 2, as SYSTEM, base pack without user USER-ENVIRONMENT)

Runs MUAL1T, MUAL2T, MUAL3T (probe MUAL). The questions, in this order:

    ALL TERMINALS ?            Y or N; 1 or 0 here gives ILLEGAL PARAMETER
    ENABLE=1/DISABLE=0:        a number; 39 here gives ILLEGAL PARAMETER
    TERMINAL NUMBER:           asked only after N

As parameters: `UE-AUTO-LOGIN Y 1` and `UE-AUTO-LOGIN Y 0` print nothing and give the @ back; `UE-AUTO-LOGIN N 39 1`
gives ILLEGAL PARAMETER (the order is N, the 0/1, then the terminal: `N 1 39`). Through 70B from a program
(MUAL, D T X loaded 1 2 3), the installer's line `UE-AUTO-LOGIN Y 0` takes the P+1 return with A 000012B, D 1, T 2,
X 3 (the same as TERMINAL-STATUS through 70B, MTS1) and prints nothing.

What it does at terminal 39 (ESCAPE after each setting):

| Setting | ESCAPE on terminal 39 |
|---|---|
| Y 1 (all on), or N 1 39 | `USER USER-ENVIRONMENT DOES NOT EXIST`, the time, `--EXIT--`; no ENTER prompt |
| Y 0 (all off), or N 0 39 | the normal greeting and `ENTER` |

So the installer's `Y 0` turns automatic log-in off on all terminals.

**The words it changes (MUAL4T, nd100x debugger, terminal 39, `N 1 39` then `N 0 39`).** Both writes set or clear
bit 11 (the disassembler's field 130):

| Word | Where (at the breakpoint) | Before N 1 39 | After N 1 39 | After N 0 39 |
|---|---|---|---|---|
| word 2 of an entry read with LDATX 2 at 115340B | T 2, X 166772B (physical 0x2EDFA; words 0 to 3 there 000061 000000 000000 000012) | 000000 | 004000 | 000000 |
| word 25B of the datafield at X 136774B, read with GET1L (T 25B) at 115357B | the value GET1L returned (A at 115362B), and the value PUT1L writes (A at 115371B) | not read | 004000 | 004000 before, 000000 written |

Which table the LDATX entry belongs to was not read.

**With user USER-ENVIRONMENT on the pack (200 pages, no files)**, after `N 1 39`, ESCAPE on terminal 39 prints
`"UE-LOGIN"` / `NO SUCH FILE NAME` / `UE-LOGIN PROCEDURE IS MISSING`, the time, `--EXIT--`, and no ENTER prompt.

**After a restart (MUAL6T then MUAL5T).** `UE-AUTO-LOGIN N 1 39` on the pack with USER-ENVIRONMENT, terminal 39
answers as above; the emulator is stopped (LOGOUT, then the recorded PIDs), and the same pack is booted again: ESCAPE
on terminal 39 gives the same three lines and `--EXIT--`. The setting stays on the pack. (A first try, MUAL4T then
MUAL5T, is not counted: its last `N 1 39` gave no @ within 120 s after the debugger was disconnected, so what that
pack held was not known; the restart there showed the normal ENTER.)

### 5.26 76B SetBlockSize and 117B ReadFromFile on a file number that is not open (probe MF117, lane 2, SYSTEM)

The calls SSY-SERVER-A05 makes with the error code 73B as its file number (sintranx log #202 and #268). 76B: A 264B,
D 45B, X 33B. 117B: D 412B, T 0, X 33B, A a list as in the log (the address of the file number, the address of a
0, a buffer, the address of a 0, the address of 413B).

| Case | Call | File number | Return | A | D | T | X |
|---|---|---|---|---|---|---|---|
| 1 | 76B | 73B | P+1 | 133B | 45B | 73B | 33B |
| 2 | 76B | 1 | P+1 | 133B | 45B | 1 | 33B |
| 3 | 76B | 0 | P+1 | 132B | 45B | 0 | 33B |
| 4 | 117B | 73B | P+1 | 174B | 412B | 0 | 33B |
| 5 | 117B | 1 | P+1 | 174B | 412B | 0 | 33B |
| 6 | 117B | 0 | P+1 | 174B | 412B | 0 | 33B |

So the lane-2 run's error lines 4 (133) and 5 to 7 (174) fit these calls; sintranx gives 132B for both. 117B gives
174B for file number 0 too, so whether 174B comes from the file number or from another word of the list was not
read.

### 5.27 117B ReadFromFile: which word gives 174B (probes MF118 and MF119, lane 2, SYSTEM)

The list as SSY-SERVER-A05 gives it (sintranx log #268): the address of the file number, the address of W1 (0), a
buffer, the address of W3 (0), the address of the count (413B). D 412B, T 0.

MF118 (X 33B, A the list), file number 0 and then 73B, each with: the list as #268; count 412B; count 2; W3 = 1;
W1 = 1. All ten: P+1, A 174B, D 412B, T 0, X 33B.

MF119 (A = X = the list, as in #268):

| Case | Call | Return | A | D | T | X |
|---|---|---|---|---|---|---|
| 1 | 117B, file number 0 | P+1 | 174B | 412B | 0 | 66B (the list) |
| 2 | 117B, file number 73B | P+1 | 174B | 412B | 0 | 66B |
| 3 | 50B, X `MFOPN'`, A `DATA'`, T 2 (MFOPN:DATA made by CREATE-FILE, empty) | skip | 101B | 412B | 2 | 110B |
| 4 | 117B, file number 101B, count 413B | P+1 | 22B | 412B | 0 | 66B |
| 5 | 117B, file number 101B, count 412B | P+1 | 22B | 412B | 0 | 66B |

So 174B comes from the file number not being open; none of W1, W3 or the count changes it. On the open, empty
file 117B gives 22B with either count. The 50B form is X the name, A the default type, T the access mode (MON
lane 2, from the round-41 log); `A` the full name with T 1 gave 21B (MF118).

### 5.28 COP-VERIFY-H00's two answers, TERMINAL-STATUS rows for a wait in MON 1, a batch job and LAST COMMAND (lane 2)

The command files and the debugger wrapper for these runs were temporary and are not kept.

**COP-VERIFY-H00.** The two notes that disagree were made on two different copies. Both copies were loaded in one
boot as FLOPPY-USER with `LOAD-BINARY`:

| copy | md5 | answer |
|---|---|---|
| sintranx test root, `FLOPPY-USER/COP-VERIFY-H00.BPUN` | a1e64162e30cde849cdce75b065e1057 | `ERROR 24 AT  11512; PRIVILEGED INSTRUCTION` |
| B1 test root, `SYSTEM/COP-VERIFY-H00.BPUN` | 195be470e284ef467070b014f47e7ae0 | `CHECKSUM ERROR`, back to @ |

Both are 22726 bytes and differ in 6 bytes, each by one bit (`cmp -l`). The CHECKSUM ERROR row of
`bpun-standalone-b3-2026-12-10.md` came from the second copy. Which copy matches the floppy archive was not checked.

**Terminal 39 waiting in MON 1.** Terminal 39 (SYSTEM) ran probe ECHB (MON 1, T=1, waits for one key). 70B
`TERMINAL-STATUS,,,,` from terminal 1 (probe MTS1), 20 s and 50 s later, showed both times
`39 SYSTEM USER 0 0 PECHB`. That is the same as the CPU loop of 5.23; only HOLD showed HOLD. BAK02's RT description
(023365B), words 0 to 13B, read while it waited and again after it was back at @:
000000 100007 100100 000055 000000 005052 000000 000000 042105 000003 001074 014567 (the same both times).

**LAST COMMAND after a program ends.** Terminal 39 back at @ after probe GTPD (reads no input, ends with MON 0), and
after ECHB answered with Q: both rows were `39 SYSTEM COMMAND 0 0` with LAST COMMAND empty. Not measured: after a
built-in command such as LIST-FILES.

**A batch job running a program.** Job `@ENTER SYSTEM,,,5` / `@WHO-IS-ON` / `@PMBRN` / ESC ESC, on batch
processor 1 with `APPEND-BATCH 1,TSB:BATC,TSB:OUT`, then `ABORT-BATCH 1`. The output file TSB:OUT shows the job
logged on as 670 (`===> 670 SYSTEM` from WHO-IS-ON). PMBRN printed the TIME-USED lines from its 70B call, and the
file ends `*** BATCH PROCESS ABORTED ***`. TERMINAL-STATUS 25 s and 55 s after APPEND-BATCH showed
`670 SYSTEM USER 0 0 TIME-USED` both times: the batch row, MODE USER, LAST COMMAND the command PMBRN gave to 70B.
BCH01's RT description (30505B), words 0 to 13B: 000000 000007 000100 000016 000000 002676 000000 000000 042105
000003 001454 012071. An earlier run of the same job without WHO-IS-ON (job output not read) gave the same row,
and the same words except word 5 (002715).

### 5.29 232B RenameFile cases, RT-LOADER line forms, and the NC-A06 link's MODE file (lane 2, SYSTEM)

**232B** (probe `tools/image/nd100-probes/MRN32.MAC`; X old name, A new name, T 1 and D 22B loaded; each case its
own old file QR1..QR7:DATA, QRB:DATA made too):

| case | old, new | return | A |
|---|---|---|---|
| 1 | QR1:DATA, QRB:DATA (exists) | P+1 | 076B |
| 2 | QR2:DATA, (SYSTEM)QRC:DATA | P+1 | 021B |
| 3 | QR3:DATA, QR_C:DATA | P+1 | 021B |
| 4 | QR4:DATA, QRC:DATA;2 | P+1 | 021B |
| 5 | QR5:DATA, QRABCDEFGHIJKLMNOP:DATA | P+1 | 044B |
| 6 | `'` (empty), QRD:DATA | P+1 | 057B |
| 7 | QR7:DATA, `'` (empty) | skip | 000250 (the empty word's address) |

D and T came back as loaded; X came back as the old name's address. LIST-FILES QR was the same before and after:
no file was renamed or made, case 7 included.

**RT-LOADER** (`REAL TIME LOADER,  SINTRAN III VSX - L`, prompt `*`):

| line | answer |
|---|---|
| `DELETE-SEGMENT-NAME NOSUCH,,,,` | SEGMENT NAME NOT DEFINED |
| `NEW-BACKGROUND-SEGMENT TSTSG,0,DM,,,` | NEW SEGMENT NO:   132 |
| `DELETE-SEGMENT-NAME TSTSG,,,,` | nothing |
| `NEW-BACKGROUND-SEGMENT TSTSG,0,DM,,,` (second time) | NEW SEGMENT NO:   133 |
| `SET-PAGE-TABLE 1` | nothing |
| `READ-PROGFILE PMRN32:PROG,TSTSG,1` | ONLY ONE NEW-SEGMENT COMMAND IS LEGAL BEFORE THIS COMMAND, PARAMETER NO.  2 IS ILLEGAL |
| `WRITE-SEG TSTSG,,,,,,,` | SEGMENT NOT USED |
| `DECLARE-PROGRAM TSTP,,,,,` | nothing |
| `CHANGE-RT-DESCRIPTION TSTP,45,TSTSG,,0,0,1,2,,,,,` | PARAMETER NO.  3 IS ILLEGAL |
| `LIST-RT-DESCRIPTION TSTP` (inside RT-LOADER) | NO SUCH COMMAND |
| `DELETE-SEGMENT TSTSG` | nothing, no question |
| `@LIST-RT-DESCRIPTION TSTP` after EXIT | ILLEGAL PARAMETER |
| `@CLEAR-REENTRANT NOSUCH` | ILLEGAL SEGMENT NAME |

The two NEW-BACKGROUND-SEGMENT lines in one session were a fault in the recipe. Because of them READ-PROGFILE and
WRITE-SEG answered errors, and CHANGE-RT-DESCRIPTION ran with a segment that was never filled.

**NC-A06 link** (APPC2:C, `int main() { int h; h = 3; return h; }`, CR LF, no parity). `link APPC2:C,"APPC2:PROG"`
printed the four "ok" lines and then:

```
NC: @LINKAGE-LOADER
""
AMBIGUOUS FILE NAME

NC: SET-DOMAIN,"APPC2:PROG",

no such command
```

The same two-line answer followed each remaining line of the MODE file. The file's `EXIT` then ended NC with three
empty lines and `@`. It is SCRATCH-00001:MODE, 201 bytes:

```
@LINKAGE-LOADER
SET-DOMAIN,"APPC2:PROG",
OPEN-SEGMENT,"APPC2:PROG",,
LOCAL-TRAP-DISABLE,ALL
LOAD-SEGMENT,SCRATCH-00001:NRF
LOAD-SEGMENT,(CAT-NC-500)NC-LIB-A
LOAD-SEGMENT,(SYSTEM)CAT-LIB-B
EXIT
```

No APPC2:PROG, no SCRATCH-00001:NRF and no :CAT file were left. `ND APPC2` gave NO SUCH DOMAIN. `LINKAGE-LOADER`
typed at @ gave NO SUCH FILE NAME. The base pack has `(UTILITY)LINKAGE-LOAD-H02:UTIL` and no :DOM of it.

### 5.30 NC-A06 monitor-call order, NOTIS-IR terminal codes, FORTRAN float libraries, FMAC after the linker (lane 2, SYSTEM)

All on private copies of the base pack, as SYSTEM on terminal 1. Files taken from the sintranx test root
or the application-lane folders were only read.

**NC-A06 link, ND-500 monitor-call log** (`LANE2_MON_LOG=30000`; the log holds each call's number and
argument cells, not its answer). The order of calls in the link, without the 377B swapper calls:
41B, 76B, 120B (file 40B, 800B bytes), 73B, 73B, 317B (cell 0x140 = 0x80); the same block again
ending in 317B (cell 0x174 = 0x80); then NC prints `NC: ` with 504B and reads one byte per MON 1B
on device 1. The bytes read are `@LINKAGE-LOADER`; it echoes CR LF with 2B and passes that line
to 317B (cell 0x24C = 0x80), which answers `'""' AMBIGUOUS FILE NAME`. Each later line of the MODE
file is read the same way and answered by NC's own reader, with no 317B. At the end: 1B ×5 (EXIT),
2B ×2, 54B ×3, 0B. The 317B return value is not in this log.

**NOTIS (recipe 3).** `@MODE (NOTIS)IR-100-DUMP-G:MODE,,,` and `@MODE (NOTIS)NCALC-DMP-SW-D03:MODE,,,`
run to the end on a fresh pack (`NO SUCH NAME`, `SEGMENT NAME NOT DEFINED`, the loads silent).
`NOTIS-CALC-SW-D03` prints its terminal-type table; after `53` it prints `NCALC-xx-D:NDPF  ERRCODE = 56B`
and ends. 16B: T 1 skip A 166065B; T 47B skip A 0. `NOTIS-IR-SW-G` draws its first screen with TDV
2200 codes (ESC Q, 0x16, 0x10 xx), no `ESC [`: title `NOTIS-IR-100 - Ver. G03 - 1987-11-01`, a ruler
line, `Formul{rsdatabasen finns inte`, then waits at `IR:`. The pack's `(SYSTEM)DDBTABLES-E11:VTM`
(30610 bytes) has the same md5 as the test root's `DDBTABLES-E.VTM` (67bd2e8c...).

**263B on lane 2** (probe M2DU): T 1 IOFlag 0 → skip A 0 D 5; IOFlag 1 → skip A 0 D 45B. T 44B-47B and
60B-62B → D 5 both ways; T 7, 17B, 52B-57B, 63B-77B, 1040B-1052B → D 1005B. 262B (probe MONP7, A 0) →
skip, words 000144 003010 100014 000156 002514 000000 000000 000042 000011 000020 000014 003704.

**FORTRAN floats** (machine at fpp 48; program APPF2, `X = REAL(K*K) / 2.0`, F8.2):

| Library linked | Its name line | HALF for 1..5 |
|---|---|---|
| FORT32-2BANK-G02 | `FORTRAN-2BANK-G02 32-BIT FLOATING`, `PLANC-2BANK-H00` | .50 .52 .53 .54 .54 |
| FORT48-2BANK-F02 | `FORTRAN-2BANK-F02 48-BIT FLOATING`, `PLANC-2BANK-F00` | .50 2.00 4.50 8.00 12.50 |

The file APPFO:DATA holds the same lines as the screen in both runs. So the wrong values sintranx shows
with the 32-bit library are also what real SINTRAN gives on a 48-bit machine.

**FMAC-1920C after the BRF linker.** BRF-LINKER-C01, `PROGRAM-FILE "PAPPM1"`, `LOAD APPM1`
(`NO SUCH FILE NAME`), `EXIT` (`No main entry`), then `FMAC-1920C`: it prints ` - STACK OVERFLOW AT
000002B` and ends at @ at once - the same as sintranx.

**Segment 7.** RT-LOADER `LIST-SEGMENT 7,,` lists the whole segment-name table; 7 is `S3DMAC`.

### 5.31 The OR-, PG-, TLX-, TELEFIX-, IN* and NFS- programs of the test root's SYSTEM (lane 2, SYSTEM)

All 41 `.PROG` files of these names in the test root's SYSTEM were put on one copy of the base pack. Each was run
as SYSTEM in a fresh session: the name, 15 s, HELP, 4 s, ESCAPE (10 s for an @). "Stuck" means no @ came
after ESCAPE. In PG-EDITOR-K66's raw transcript (one of the stuck ones), the name's echo is the only text, so
the run itself was not at fault. Cells are cut at about 260 characters; " / " joins lines.

| Program | First screen | What HELP got | How it ends |
|---|---|---|---|
| IN-CONV-XX-A03 | SINTRAN file-error when calling file! / \^callfile (211229:f)in-:init / \^ / DIRECTORY NOT ENTERED / @ | HELP / COMMAND: | ends at @ by itself |
| IN-HUFFMAN-D00 | Usage: HUFFMAN <PACK/UNPACK> <from-file> <to-file> (<crypto-key>) / @ | HELP / COMMAND: | ends at @ by itself |
| IN-LINK-XX-B01 | SINTRAN file-error when calling file! / \^callfile (211224:f)in-:init / \^ / DIRECTORY NOT ENTERED / @ | HELP / COMMAND: | ends at @ by itself |
| IN-NLL-XX-H02 | SINTRAN file-error when calling file! / \^callfile (210319:f)in-:init / \^ / DIRECTORY NOT ENTERED / @ | HELP / COMMAND: | ends at @ by itself |
| INDX | ***************************** / *                           * / *   N O V A * S T A T U S   * / *                           * / *   TEXT RETRIEVAL SYSTEM   * / *                           * / ***************************** / *                           * / *    | HELP / THIS PROGRAM DIVIDES THE SEQUENTIAL DICTIONARY INTO PAGES / AND GENERATES AN INDEX.  AVAILABLE COMMANDS ARE: / NEW,<DBNAME>       MAKE INDEX FOR NEW DATA BASE / UPDATE,<DBNAME>    MAKE NEW INDEX FOR EXISTING DATA BASE / OVERRIDE DEFAULT VALUES FOR / INP | ESC: USER BREAK AT   53147B |
| INIT-DATA | FILENAVN ? | HELP / RECORDLENGDE ? | ESC: USER BREAK AT   31250B |
| INST-BASY-I05 | << Installation of Backup-System  version I >> / Wait..... / Undefined variable referenced / \^floppy_2S:=='<nd_nr><ver>-XX-02S' / \^ / Undefined variable referenced / \^floppy_3S:=='<nd_nr><ver>-XX-03S' / \^ / Undefined variable referenced / \^mode_file:=='BACKUP- | HELP / Undefined variable referenced / \^type >> Please specify which user you want the files BACKUP-SYS-<VER>:PROG and / \^ / >> Please specify which user you want the files BACKUP-SYS-:PROG and / Undefined variable referenced / \^ask svar >> BACKUP-SERV-<VER>:P | ESC: @ |
| INST-BG-500-C02 | (nothing) | (nothing) | ESC: USER BREAK AT    5221B |
| INST-ENCRYPT-A01 | WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK | (nothing) | ESC: USER BREAK AT    1722B |
| INSTALL-ADA-A00 | IMPORTANT NOTE: / Before the installation starts, make sure you have a user on the system / called ADA-COMMON. This user must have at least 70 available pages to / begin the installation. / All files relating to the ADA system which already exist in ADA-COMMON | HELP / Type "CR" to continue, or "ABORT" to abort the installation : | ESC: @ |
| INSTALL-DS-D | --->  Start Installation of  NOTIS-DS / Please Wait     (Copying Two Files) / Copying File  DS-XCOM:PROG       ... / "(210691D:F-U)DS-XCOM:PROG" / DIRECTORY NOT ENTERED / Error Message: / DIRECTORY NOT ENTERED / NO SUCH FILE NAME / NO SUCH FILE NAME / @ | HELP / COMMAND: | ends at @ by itself |
| INSTALL-FH-C01 | LOG.NO  USER            MODE    CPU-MIN OUT OF  LAST COMMAND / 1 SYSTEM           COMMAND      0     0  TERM-STAT,,,, / 670 SYSTEM           COMMAND      0     0 / ********** / If anyone is using or has just used the File Handling system / without entering a n | HELP / COMMAND: | ends at @ by itself |
| INSTALL-GAMES-NO | Innstallasjon av ND's spillpakke: / ND-10624A, ND-GAMES for ND-100/NORD-10 Norsk versjon. / Filer som kopieres markeres med ---> / Sp|rsm}l om innstallasjon av de enkelte spill besvares / med JA om man vil innstallere eller NEI hvis man ikke / vil innstallere  | HELP / COMMAND: | ends at @ by itself |
| INSTALL-TLX-B01 | (nothing) | (nothing) | ESC: USER BREAK AT    2121B |
| INSTALL-UNIQ | Illegal user name / \^ENTER def_user / \^ / First substring-expression equal to or less than zero! / \^@delete-user-files <fullname(pos+1:<_find(fullname(pos:),':')>-4)>,n / \^ / The first character in the symbol name must be a letter / \^@delete-user-files <fullna | HELP / DIRECTORY NOT ENTERED / ____________________________________________________________ / The user DIALOG-SYS must be created so that the installation / program may be loaded and executed from this user. / __________________________________________________ | ESC: @ |
| NFS-FSTAD-A00 | Return status from TAD-LOGIN module: / Terminal access not running or unknown port name / @ | HELP / COMMAND: | ends at @ by itself |
| NFS-PLACE-FS-A00 | NO SUCH USER NAME IN MAIN DIRECTORY / NFSFS RT : Error 39D / @ | HELP / COMMAND: | ends at @ by itself |
| NFS-PLACE-PC-A00 | NO SUCH USER NAME IN MAIN DIRECTORY / NFSPC RT : Error 39D / @ | HELP / COMMAND: | ends at @ by itself |
| NFS-PLACE-PM-A00 | NO SUCH USER NAME IN MAIN DIRECTORY / NFSPM RT : Error 39D / @ | HELP / COMMAND: | ends at @ by itself |
| OR-ADUTILITY-C00 | (nothing) | (nothing) | no @ after ESC (stuck) |
| OR-COMMAND-C00 | (nothing) | (nothing) | no @ after ESC (stuck) |
| OR-DISPLAY-C00 | (nothing) | (nothing) | no @ after ESC (stuck) |
| OR-EDITOR-C00 | (nothing) | (nothing) | no @ after ESC (stuck) |
| OR-INVEDIT-C00 | (nothing) | (nothing) | no @ after ESC (stuck) |
| OR-JULIE-C00 | (nothing) | (nothing) | no @ after ESC (stuck) |
| OR-MAIN-C00 | NO ROUTINEERROR HANDLER, ERRETURN=000056B / @ | HELP / COMMAND: | ends at @ by itself |
| OR-MAIN-EN-C00 | @ | HELP / COMMAND: | ends at @ by itself |
| OR-UTILITY-C00 | (nothing) | (nothing) | no @ after ESC (stuck) |
| PG-BATCH-1-K66 | NO SUCH SEGMENT NAME / @ | HELP / COMMAND: | ends at @ by itself |
| PG-BATCH-2-K66 | (nothing) | (nothing) | no @ after ESC (stuck) |
| PG-BATCH-3-K66 | (nothing) | (nothing) | no @ after ESC (stuck) |
| PG-EDITOR-K66 | (nothing) | (nothing) | no @ after ESC (stuck) |
| PG-JULIE-K66 | (nothing) | (nothing) | no @ after ESC (stuck) |
| PG-MAIN-NO-K66 | NO SUCH SEGMENT NAME / @ | HELP / COMMAND: | ends at @ by itself |
| PG-PAGINATE-K66 | (nothing) | (nothing) | no @ after ESC (stuck) |
| PG-UTILITY-K66 | (nothing) | (nothing) | no @ after ESC (stuck) |
| TELEFIX-A-RECE-C | (nothing) | (nothing) | no @ after ESC (stuck) |
| TELEFIX-A-TRAN-C | (nothing) | (nothing) | no @ after ESC (stuck) |
| TLX-RP0-B00 | NOTIS-RP Report Production  --  ND-100 version B02 -- 1985-06-20 / NO SUCH SEGMENT NAME / @ | HELP / COMMAND: | ends at @ by itself |
| TLX-RP1-B00 | (nothing) | (nothing) | no @ after ESC (stuck) |
| TLX-SERVICE-B01 | TELEX service program. Version B01 FEBRUARY 12, 1986 / TELEX INITFILE DOES NOT EXIST / CREATING INITFILE. / INPUT SYSTEM PARAMETERS. / TELEX LINE DEVICE NUMBER (oct.) : | HELP / -- ILLEGAL CHARACTER IN PARAMETER. / TELEX LINE DEVICE NUMBER (oct.) : | ESC: USER BREAK AT    2176B |

**WARNING (2026-12-22), for sections 5.34 to 5.39 and every call answer quoted from a guest MON trace on this page.**
In nd100x's guest MON trace a `[GRET]` line (the answer) can belong to another program on level 1: MON lane high
showed it on OR-MAIN-EN-C00, where the trace said 322B answered A=5 and the program really got 177777B. So every
"answers P+1 / skip, A=..." on this page that was read from a `[GRET]` line alone is NOT VALIDATED until it is
checked against the program's own next MON line or a memory dump. This covers in particular: the 322B answers in
5.35, 5.36 and 5.39 (A=5), the 321B function 7 answers of INSTALL-FH-C01 in 5.36, the 34B/33B/27B/323B answers of
the WP-SPOL-N09 loop in 5.38, and the answers in the 5.34 traces. The calls themselves (`[GMON]` lines: number,
P and registers at the call) and the memory dumps are not affected.

### 5.32 NOTIS-IR alone, and round 46's file stops and SINTRAN errors (lane 2, 2026-12-22)

**NOTIS-IR-SW-G alone.** This was a fresh boot of a private copy of ND5000.IMG. User NOTIS was added and holds every
file of the test root's NOTIS folder. Logged in as SYSTEM, `MODE (NOTIS)IR-100-DUMP-G:MODE,,,` ran to `@` (RT-LOADER,
then three DUMP-PROGRAM-REENTRANT lines). Then `NOTIS-IR-SW-G` was typed, then 53. Nothing else ran in that session.

- It asks the terminal type: "Available terminal types are:", the 20-entry list (2, 3, 6, 53 ... 135), then
  "What is your terminal type?".
- CORRECTED 2026-12-22: the bytes below are NOT what the program sent. They were read from the transcript, and
  `nd-session.sh` clean() deletes every `ESC [ digits ; letter` sequence and every CR before the transcript is
  written. MON lane high's guest MON trace of the same program with 5, 3, CR shows `ESC Q ESC [ 3 0 ; 7 ...` on
  lane 2, as on sintranx. So NOTIS-IR does send `ESC [` sequences on lane 2; the earlier line "it sends no `ESC [`"
  was wrong. What is left below is the transcript with those sequences removed:

  `1b 51 16 10 10 10 10 01` "NOTIS-IR-100 - Ver. G03 - 1987-11-01" `10 10 02` "(...:....1....:....2....:....3....:....4....:....5....:....6....:....7....:....)"
  `10 18` "16" and 76 spaces `10 02 10 01` "Formul{rsdatabasen finns inte" `10 01 1d 10 01 1d 10 01 1e 10 02 10 02 10 02 10 02 10` "IR:" `10 03 10 03 10 03 0a`

- It then waits at `IR:`. "Formul{rsdatabasen finns inte" is Swedish for "the form database does not exist"; which
  file it opens was not checked. LOGOUT at `IR:` gets "Ok{nt kommando" (unknown command).

**Round 46: the rows that stop on a file or end in a SINTRAN error (44 rows).** 20 already had a lane-2 run (round
43's other-endings section on the plan page, and sections 5.29 to 5.31 here). The other 24 were run on lane 2, one
boot each, as the row's user with only the row's own file put from round 46's copy of the test root. A `:BPUN` was
typed as `LOAD-BINARY NAME`, a `:DOM` as `ND NAME`.

| Row | Lane 2 | sintranx round 46 |
|---|---|---|
| BM-FILERE-B02, TEST-REAL | `FREE SEGMENT NOT FOUND` for the same SEG file | the same |
| COS-COSP-VSX-E02, COS-FSART-E02, XMSG-XROUT-L03 | `ILLEGAL MONITOR CALL` 142 at 10261, 20474, 21661 | the same |
| DEBUGGER-F01 | `ERROR 14 AT 7; OUTSIDE SEGMENT BOUNDS`, page 100 | the same |
| DMAC-1915E | `* DMAC-1915E *`, then HELP gives `ERROR 24 AT 126311; ILLEGAL INSTRUCTION` | the same |
| IDB-SIMULATOR, MELD-LINKER, NORA-LINKER, NORA-FRANZ-LINK, PICASSO-LINKER | the same `PICASSO-DABAS:DATA` open errors | the same |
| PICDISP-01, 02, 03, 05, 06, 08, 09, 11, 12, 22 | `Open error of TAG-NAMES-nn:TAGN`, `NO SUCH FILE NAME` | the same |
| TCPP-D02 (TCP-IP) | no error: the COSMOS TCP/IP Gateway banner, "No Eth. controller found in AIP-CONFIG file" and "SLinit : 20229", repeated through HELP and ESC | `ERROR 00 AT 102321; ILLEGAL MONITOR CALL` 125 |
| UE-PSERVER-C03 | "Cannot open the error message file: UE-ERMSG-EN-D:ERR", status 56, then `ILLEGAL MONITOR CALL` 105 at 146252 | "Make free(IS75B)-pool on user USER-ENVIRONMENT", status 73, then the same error |

UE-PSERVER-C03 is not a fair comparison yet: the lane-2 pack did not hold the ERR file. So TCPP-D02 is the one real
difference.

### 5.33 When SINTRAN writes a terminal's background segment (ndmonlib M45), PG-UTILITY-K66, recipe 13 (lane 2, 2026-12-22)

**Background segment.** All runs were on terminal 1, as SYSTEM, on private pack copies. The reader is MONSWSUB from
`reentrant-unwritten-page-2026-12-22.md`. Its column P2 (cases 2 to 6) and column P4 (case 4) show what is on the
background segment. There were two writer probes, built with `lane2-nd100.sh` and kept outside the repository.
Neither calls 323B:

- MWA writes 63001B-63004B at the start of pages 1-4 and ends with MON 0;
- MWB writes 64001B-64004B, prints W and waits in MON 1.

| Before the writer | Writer and how it ends | MONSWSUB P2 / P4 (case 4) after |
|---|---|---|
| disc at 0, fresh boot | MWA, normal end | 000000 / 000000 |
| disc at 0, fresh boot | MWB, ESC (`USER BREAK AT 14B`) | 000000 / 000000 |
| disc at 0, fresh boot | MWB, a key typed, normal end | 000000 / 000000 |
| disc at 0, fresh boot | MWA, then LOGOUT and log in | 000000 / 000000 |
| PMONFW in the same session | none | 062002 / 062004 |
| PMONFW in the same session | MWA, normal end | 062002 / 062004 |
| PMONFW in the same session | MWB, ESC | 062002 / 062004 |
| PMONFW in the same session | MWB, a key typed, normal end | 062002 / 062004 |
| PMONFW in the same session | none, then LOGOUT and log in | 062002 / 062004 |
| PMONFW in an earlier boot of the same pack (that session ended with LOGOUT) | none | 000000 / 000000 |

What this shows:

- A program's end does not write its pages to the background segment: not a normal end, not ESC, not LOGOUT. Only
  323B does.
- What 323B wrote stays through later programs and through log out and log in again.
- It does not survive a new boot. Why is not checked.
- Not measured: a swap-out while memory is short. No way to force one was found.

**PG-UTILITY-K66** (as SYSTEM, a fresh boot): it printed nothing. ESC, with a 20 s wait after it, gave no
`USER BREAK` and no `@`. sintranx breaks it at 271B.

**Recipe 13** (as SYSTEM, one fresh boot each: the name, 15 s, ESC, 20 s):

| Program | Lane 2 |
|---|---|
| ACC-S-32-203900A, ACC-S-48-203899B | `NO SUCH FILE NAME`, `@` (BAK01.66154B, 66164B) |
| AD-PROD-C00 | `NO ROUTINEERROR HANDLER, ERRETURN=000056B`, `@` |
| P-BACKUP-SERV-I | `(050011) Illegal execution mode`, `(050103) Stopping, Prerelease : 08C JUNE 9, 1987`, `@` |
| BEREGNING | `=== TERMINAL TYPE UNKNOWN ===`, `@` |
| SIMPLE-MAIN | `This is the main program` then `NO SUCH SEGMENT NAME` on the same line, `@` |
| ER-S3WD-MANA-D01 | its banner, then the prompt `WD-MAN: ` and a WARNING (1170B:1B ERS3WD, "SEC number has been reported for which no SSI is defined", SEC 117000B). It waits there; ESC gives `@` |

### 5.34 The UTILITY user's programs, recipes 14 to 20, and guest MON traces (lane 2, 2026-12-22)

**Repository probes rerun.** MWA.MAC, MWB.MAC and `lane2-commands/BGW.cmds` were run again exactly as committed
(the pack built with MONSW, MWA, MWB, MONFW in that order). The rows are those of 5.33: 062002 / 062004 after PMONFW
in every case; MWA's and MWB's words never show.

**The UTILITY user's 40 programs** (29 :PROG, 11 :BPUN), each on a fresh boot as SYSTEM, typed as `(UTILITY)NAME` or
`LOAD-BINARY (UTILITY)NAME`, with only the program's own file put. The name, 15 s, HELP, 4 s, ESC, 20 s. A first batch
ran while the WSL disc was full (06:50) and was thrown away; this is the rerun.

| Program | First screen | What HELP got | How it ends |
|---|---|---|---|
| BACKUP-H06:PROG | NO SUCH FILE NAME | (nothing) | ESC: USER BREAK AT    2176B / @ |
| BACKUP-SERV-I05:PROG | *E* 1988-12-16 09:34:45 DMA-SERVER / (050011) Illegal execution mode / *I* 1988-12-16 09:34:45 DMA-SERVER / (050102) Stopping, Version : C01 November  | HELP / COMMAND: | ends at @ by itself |
| BACKUP-SYS-I05:PROG | BACKUP-SYSTEM ver I05 881107 / Ba-sy: | HELP / Command name: | ESC: _ / * Last command ignored / Ba-sy: |
| COS-CONN-TO-E02:PROG | COSMOS CONNECT-TO PROGRAM VERSION - E02 , September 25, 1987 / C-T: | HELP / COMMAND: | ESC: @ |
| COS-COSP-VSX-E02:BPUN | ERROR 24 AT     67; PRIVILEGED INSTRUCTION / @ / ERROR   * 15B:44B * 1988-12-16 09:34:55 * BAK01.67B / SINTRAN III Runtime System / Privileged instruc | HELP / COMMAND: | ESC: @ |
| COS-FA-SERV-E04:PROG | (nothing) | (nothing) | ESC: USER BREAK AT      37B / @ |
| COS-FAU-VSX-E03:BPUN | - STACK OVERFLOW AT 027111B / @ | HELP / COMMAND: | ends at @ by itself |
| COS-FILE-TRA-E02:PROG | Error: No local system name defined. / @ | HELP / COMMAND: | ends at @ by itself |
| COS-FS-ADMIN-E02:PROG | COSMOS File Server Administrator - Version: E02 - OCTOBER 7, 1987 / FSA: | HELP / COMMAND: | ESC: USER BREAK AT    2176B / @ |
| COS-FSART-E02:BPUN | (nothing) | (nothing) | ESC: USER BREAK AT   77444B / @ |
| COS-SPOO-SER-E02:PROG | COSMOS Spooling Service program - Version E02 - 1987.10.07 09:34 / C-S-S: | HELP / Command-name? | ESC: USER BREAK AT    2176B / @ |
| COS-XFTRA-E02:PROG | (nothing) | (nothing) | ESC: USER BREAK AT   57163B / @ |
| ENCOS-MON-II-B01:PROG | ------------------------------------------------------------------------------ / COSMOS ETHERNET MONITOR / VERSION B01 / FOR ND-110063 ETHERNET II (NE | HELP / list available commands / NOTE: all commands are 4 letters and cannot be abbreviated / COMMANDS AVAILABLE ARE / stat  get statistics / trac  ma | ESC: USER BREAK AT   45166B / @ |
| ENCOS-SER-B0-B01:BPUN | END OF FILE / @ | HELP / COMMAND: | ends at @ by itself |
| ENCOS-SER-B1-B01:BPUN | END OF FILE / @ | HELP / COMMAND: | ends at @ by itself |
| ENCOS-SER-B2-B01:BPUN | END OF FILE / @ | HELP / COMMAND: | ends at @ by itself |
| ENCOS-SER-B3-B01:BPUN | END OF FILE / @ | HELP / COMMAND: | ends at @ by itself |
| ENCOSE0-DUMP:BPUN | END OF FILE / @ | HELP / COMMAND: | ends at @ by itself |
| ERFAR-S:PROG | COSMOS CONNECT-TO PROGRAM VERSION - F03 , July 9, 1988 / UNSUCCESSFUL CONNECT: / Unknown remote system name X6XX / @ | HELP / COMMAND: | ends at @ by itself |
| KBS-PAD-GATE-A00:PROG | COSMOS BYGG-PAD Program Version B02Prel June 27, 1990 / Special issue to test FUNCTION-KEY Filter. / X29-PAD: | HELP / Command name: | no @ after ESC (stuck) |
| OEB-FIRE1-A00:PROG | NO SUCH SEGMENT NAME / @ | HELP / COMMAND: | ends at @ by itself |
| OEB-FIRE2-EN-A00:PROG | (nothing) | (nothing) | no @ after ESC (stuck) |
| OWS-MAIN-B00:PROG | (nothing) | (nothing) | no @ after ESC (stuck) |
| OWS-UTIL-B00:PROG | (nothing) | (nothing) | no @ after ESC (stuck) |
| PC-FT-B00:PROG | NO ROUTINEERROR HANDLER, ERRETURN=041677B / @ | HELP / COMMAND: | ends at @ by itself |
| REMOTE2-B02:PROG | Vilken maskin ska du till ? | HELP / Ange sintran anv{ndare | ESC: USER BREAK AT    2176B / @ |
| SNA-3270-SW-C032:PROG | TERMINAL TYPES ARE: / 2:Teletype ASR 33                  3:TANDBERG-TDV2115 / 11:DEC LA36 (Decwriter II)         36:TANDBERG-TDV2215-EXTENDED / 52:TAN | TERMINAL TYPES ARE: / 2:Teletype ASR 33                  3:TANDBERG-TDV2115 / 11:DEC LA36 (Decwriter II)         36:TANDBERG-TDV2215-EXTENDED / 52:TAN | no @ after ESC (stuck) |
| TO-B06:PROG | COSMOS CONNECT-TO PROGRAM VERSION - F03 , July 9, 1988 / SPECIFY DESIRED SCRIPT PLEASE: | HELP / NAME NOT FOUND, AVAILABLE NAMES ARE: / X1XX / X2XX / X6XX / X701 / X702 / X703 / X704 / X705 / A103 / B104 / C103 / D1XX / D103 / E101 / X1XXOW | no @ after ESC (stuck) |
| XBU0001R:PROG | SYSTEM UNAVAILABLE | (nothing) | ESC: USER BREAK AT   33247B / @ |
| XCL001FD:PROG | 1988-12-16 09:34:54  132B / NO FILE OPEN WITH THIS NUMBER / 1757B / @ | HELP / COMMAND: | ends at @ by itself |
| XDA0002:BPUN | END OF FILE / @ | HELP / COMMAND: | ends at @ by itself |
| XIN0001U-A00:PROG | Available terminal types are: / 2: Teletype ASR 33                     3: Tandberg TDV 2115 / 6: DEC VT100 (80 columns)             53: Tandberg TDV 2 | Available terminal types are: / 2: Teletype ASR 33                     3: Tandberg TDV 2115 / 6: DEC VT100 (80 columns)             53: Tandberg TDV 2 | ESC: USER BREAK AT   72477B / @ |
| XMSG-FIDO-L03:PROG | 1988.12.16 09:34:45 XMFIDO: / Open_Ports, position: 2, error # 16963 / XMFIDO:  ABORTS, cannot initialize. / @ | HELP / COMMAND: | ends at @ by itself |
| XMSG-HDLC-TEST-L:PROG | HDLC / MEGALINK Test Program (1.13) **  (When in doubt type: x) / Sintran Log.Unit No for HDLC/MEGALINK input (oct.) (def=1360): | HELP / Sintran Logical Unit No (LUN) for HDLC-DMA or MEGALINK are : / 1360  for link 0   (octal) / 1362  for link 1 / 1364  for link 2 / etc. / Sintra | ESC: USER BREAK AT    2176B / @ |
| XMSG-IN-L03:PROG | ^Y / (Checking system information.)         ^\ / ^\**** ERROR DETECTED: Unrecoverable error. / You have a SINTRAN III VSX version, but this is NOT a C | HELP / COMMAND: | ends at @ by itself |
| XMSG-KERNEL-L03:BPUN | (nothing) | (nothing) | ESC: USER BREAK AT   61504B / @ |
| XMSG-XROUT-L03:BPUN | ERROR 00 AT  21661; ILLEGAL MONITOR CALL / 142 / @ / ERROR   * 15B:0B * 1988-12-16 09:34:57 * BAK01.21661B / SINTRAN III Runtime System / Illegal moni | HELP / COMMAND: | ESC: @ |
| ZSB0001:PROG | ZSB0001> Error in read / END OF FILE / USER BREAK AT    3616B / @ | HELP / COMMAND: | ends at @ by itself |
| ZST0001B:PROG | (nothing) | HELP | ESC: USER BREAK AT    2176B / @ |
| ZX-ALL:PROG | (nothing) | HELP | ESC: USER BREAK AT    2176B / @ |

**Recipes 14 to 20** (each on a fresh boot as SYSTEM, typed as `(USER)NAME`: the name, 15 s, ESC, 20 s):

| Program | Lane 2 |
|---|---|
| OWS-UTIL-B00, OES-NEXT-A00 | nothing printed; ESC gives no `USER BREAK` and no `@` (sintranx breaks at 22B and 23B) |
| OWS-MAIN-B00, OEB-FIRE2-EN-A00, SSY-SECO-A05 | nothing printed; ESC gives no `@` |
| OEB-BCKUP-A00 | the terminal-type menu; at ESC: NO SUCH FILE NAME, NO FILE OPEN WITH THIS NUMBER, "UE functions. Error in: DisableTrmh:UeIedtr", `Status: SSI-code: D  Status code: 202D`, NO TERMINATION HANDLING DEFINED, `@` |
| UE-ST-LAMU-C01 | `ERROR 00 AT 15; ILLEGAL MONITOR CALL` 342, `@` |
| TCPP-D02 (TCP-IP) | the gateway banner and "No Eth. controller found in AIP-CONFIG file", repeated; ESC: `USER BREAK AT 102321B` |
| TELNET-SERV-B05 | "TN: SLinit : Error when establishing contact with the protocol", "--- TELNET SERVER ABORTED ---", `USER BREAK AT 3201B`, `@` |
| WERRA-TEXT-PROC, run alone | nothing printed; ESC: `USER BREAK AT 120152B` |
| PICDISP-22, then WERRA-TEXT-PROC on the same terminal | PICDISP-22's open error, then WERRA: `ERROR 24 AT 120312; PRIVILEGED INSTRUCTION`, `@` |
| KALENDER (NO-GA) | `ERROR 24 AT 140351; PRIVILEGED INSTRUCTION`, `@` |
| MACMAN-48-NO, MASTERMIND-48-NO, DIGGER-48-NO (NO-GA) | `ERROR 24 AT 162606; PRIVILEGED INSTRUCTION`; `ERROR 24 AT 64104; ILLEGAL INSTRUCTION`; back to `@` with no text |
| ADVENTURE-RAW | `?`; ESC echoes and gives no `@` |
| KERMIT | "NTH Kermit for ND-10/100 Version 3.1e", `Kermit-ND>`; ESC gives no `@` |
| TPE-MON-100-B00 | "TPE Monitor, ND-100 series - Version: B00 - 1988-02-18", `TPE>`; ESC prints `TPE>` again |
| WP-MAIN-N09, WP-PRINT-N09, DS-BACKUP-SW-D04 (NOTIS, only the program's file put) | `NO SUCH SEGMENT NAME`, `@` |
| IR-MAIN-SW-G03 | back to `@` with no text |
| WP-SPOL-N09 | nothing printed; ESC gives no `@` |

**What the guest MON traces showed** (`ND100X_GUEST_MON_TRACE=1`; each trace holds the whole machine, and the
program's own calls start after the 1B that reads the CR of its name):

- WERRA-TEXT-PROC: read with LOOK-AT MEMORY after the break, all 103 words at 120140B-120320B, 072770B-073000B and
  100000B equal the file word at index (address - 026231B). Bank 1's first address in the header is 026231B, so
  SINTRAN puts the file's first word there, not at address 0. The file is not short. Lane 2's pack has no copy of
  its own (the one put: 60928 bytes, md5 fea745ab20012bddb3b248ad8786f437). DUMP after the break wrote only a
  60492-byte file, so it does not show that range.
- XCL001FD: two 50B calls (P=105635) with no answer line; 117B gives 126B; 1B gives 124B (P+1); 74B gives 132B,
  which is the 132B printed.
- OEB-BCKUP-A00 and UE-LOGIN-C03: ESC does not break them. The waiting 1B returns with a skip and A=000033, so the
  program reads ESC as a character. Both then try 257B/50B opens that give 56B, and print 56B and 132B with 64B.
- TCPP-D02: no 125B call at all, the system's own included. The program sends XMSG (200B) messages to `*TCPDSERVER`,
  and at the ESC it is waiting inside a 200B call.
- UE-LOGIN-NO-B00: it loops (34B, 312B, 33B, 71B, 312B, 321B, 341B, 143B, 312B, 262B, 143B, 13B), about 15200
  rounds, with no 16B call. sintranx's loop is 16B.

### 5.35 Raw-byte recheck, OR-MAIN with a trace, loaded NOTIS and OR segments (2026-12-22)

**The transcripts drop `ESC [` sequences.** `tools/image/nd-session.sh` clean() deletes every `ESC [ digits ;
letter` sequence, every CR, NUL and BEL before the transcript is written (a note now says so at clean()). The
NOTIS-IR bytes in 5.32 were wrong for that reason and are corrected there. Every row on this page that says a
program printed nothing, or quotes its screen, was checked against the raw `session.log` in fresh runs (one boot
per program, typed by SYSTEM, the program name, 15 s, HELP, 4 s, ESC, 20 s):

- None of the 21 audit rows and none of the 32 rows that were silent in 5.31 and 5.34 has any ESC byte after the
  echo. So no screen on this page lost a sequence, and "prints nothing" stands: OWS-MAIN-B00, OEB-FIRE2-EN-A00,
  SSY-SECO-A05, OWS-UTIL-B00, OES-NEXT-A00, the OR- and PG- programs and WP-SPOL-N09 send no byte at all, not even
  an `@`, until the run is stopped.
- ZSB0001 prints ` ZSB0001> Error in read`, then `END OF FILE`, then `USER BREAK AT    3616B`.
- ACC-S-32 and ACC-S-48 print `NO SUCH FILE NAME`, then error-device text `File-system error / No such file name`
  at BAK01.66154B and BAK01.66164B.
- MACMAN-48-NO gives `ERROR 24 AT 162606; PRIVILEGED INSTRUCTION`, MASTERMIND-48-NO `ERROR 24 AT  64104; ILLEGAL
  INSTRUCTION`, DIGGER-48-NO goes straight back to `@`. Recipe 19's "the same as sintranx" has no raw log left
  behind it; the application lane rechecks its side.
- TELEFIX-A-RECE-C and TELEFIX-A-TRAN-C send the control bytes 03, 06 and 15 (hex) and no ESC.

**OR-MAIN-EN-C00, guest MON trace.** With nothing loaded: 34B, 33B, 27B, 323B once, 1B (gets the CR), 262B, then
322B answers P+1 with A=5 and the program ends with MON 0. With the seven OR segment lines that 210636C00-IN-EN
writes typed first (DUMP-PROGRAM-REENTRANT ORDER (SYSTEM)OR-MAIN-EN-C ORMAIEN and six LOAD-REENTRANT-SEGMENT
lines; no error message): 322B still answers P+1 with A=5. Then 263B, 76B and 50B; it prints
`UE-ERMSG-EN-B:ERR missing, NTX-EDITOR terminated`, `NO SUCH FILE NAME`, `No scratch file opened, NTX-EDITOR
terminated` and `NO ROUTINEERROR HANDLER, ERRETURN=011035B`. Which name the 322B asks for: not read.

**Recipe 21, the NOTIS segments of SEGMENTS.JSON loaded first.** The first 24 of 36 lines load; from WPMAINN on
every line gives `NO FREE SPACE ON THE SEGMENT FILES` and `ERROR DETECTED BY RT-LOADER IN BUILDING SEGMENT`, so the
base pack's segment files are too small for all of NOTIS. DS-BACKUP-SW-D04 then prints `041102B: Unknown name (of
server or system)` and `Type one character to continue:`, the same as sintranx (ESC: USER BREAK AT 171665B).
WP-MAIN-N09 and WP-PRINT-N09 still give `NO SUCH SEGMENT NAME` (WPMAINN failed to load; WPPRINN did load);
IR-MAIN-SW-G03 goes back to `@` (its segments failed to load); WP-SPOL-N09 waits, as before.

### 5.36 Recipe 19 redone, WP-PRINT's segment, INSTALL-FH-C01, NC's linker lines typed into Nll, IN-NLL (2026-12-22)

All from the raw `session.log` of fresh boots, typed by SYSTEM (the program, 15 s or 60 s, HELP, ESC).

- **Recipe 19 with the right :PROG files.** MACMAN-48-NO: `ERROR 24 AT 162606; PRIVILEGED INSTRUCTION`.
  MASTERMIND-48-NO: `ERROR 24 AT  64104; ILLEGAL INSTRUCTION`. DIGGER-48-NO: straight back to `@`. KALENDER:
  `ERROR 24 AT 140351; PRIVILEGED INSTRUCTION`. The application lane checked: the same as sintranx.
- **WP-PRINT-N09** asks 322B at P=377 (D=047047), answered P+1 A=5, then `NO SUCH SEGMENT NAME`. The only
  SEGMENTS.JSON name inside its file is `WPMAINN'` (file words 1053 and 2355 octal); that the 322B asks for it is
  NOT VALIDATED (memory at D not read). WPMAINN is the one that did not fit on the segment files in recipe 21.
- **INSTALL-FH-C01:** lane 2 prints the TERMINAL-STATUS listing (from its 317B), the "If anyone is using ... File
  Handling system" banner, then `ERROR 24 AT  24373; PRIVILEGED INSTRUCTION`, the same stop as sintranx. Its 321B
  function 7 calls (D=13) answer skip with the registers unchanged.
- **Recipe 22.** NC-A06's link writes SCRATCH-00001:MODE (201 bytes): `@LINKAGE-LOADER`, `SET-DOMAIN,"APPC2:PROG",`,
  `OPEN-SEGMENT,"APPC2:PROG",,`, `LOCAL-TRAP-DISABLE,ALL`, `LOAD-SEGMENT,SCRATCH-00001:NRF`,
  `LOAD-SEGMENT,(CAT-NC-500)NC-LIB-A`, `LOAD-SEGMENT,(SYSTEM)CAT-LIB-B`, `EXIT`; no SCRATCH-00001:NRF is left after
  NC's exit. Typed into LINKAGE-LOAD-H02 (H.02): both `SET-DOMAIN,"APPC2:PROG",` and `SET-DOMAIN,APPC2:PROG,` give
  `Illegal character in parameter`; OPEN-SEGMENT gives `FILE ALREADY OPEN`, `FILE ALREADY EXISTS`, `Segment not
  available or ambiguous (open-file failed)`; the LOAD-SEGMENT lines fail; `ND APPC2` gives `NO SUCH DOMAIN`. The
  test root has no user CAT-NC-500 and no CAT-LIB-B (SYSTEM has CAT-LIB:NRF, NC-LIB:NRF, PLANC-LIB:NRF).
- **IN-NLL-XX-H02** (60 s): `SINTRAN file-error when calling file!`, `^callfile (210319:f)in-:init`, `DIRECTORY NOT
  ENTERED`, then `@` - the same end as sintranx.

### 5.37 Linking APPC2 by hand: Nll and the ND-500 linker, and NC's short library names (2026-12-22)

Fresh lane-2 boots, APPC2:C (the six-line `int main` returning 3) compiled with NC-A06, then the linkers typed by
hand. Raw `session.log` kept for every run.

- **Nll (LINKAGE-LOAD-H02), by name forms.** `SET-DOMAIN,"APPC2:PROG",` and `SET-DOMAIN,APPC2:PROG,` give `Illegal
  character in parameter`; `SET-DOMAIN,APPC2,` gives `No such (ambiguous) domain on the specified user`, and
  `OPEN-SEGMENT,APPC2,,` `No such (ambiguous) segment in this domain`; the LOAD-SEGMENT lines that follow give
  `Segment not available or ambiguous (open-file failed)`. No domain is made by these lines.
- **ND-500 linker (LINKER-B01).** It first asks for the terminal type and reads the next typed line as the answer.
  Answered 2, then `OPEN-DOMAIN "XA5"`, `LOAD APPC2` (Program 153B, Data 200B), `LOAD (SYSTEM)NC-LIB`
  (`NC-LIB-A06.FROM.890116`), `LOAD (SYSTEM)CAT-LIB` (`F64CAT-LIB-B06.FROM.890117`), `CLOSE`, `EXIT`. It then runs
  "C Auto Job - Link/load part." (loads NC-LIB and CAT-LIB again, DEFINE-ENTRY stack-space and heap-space 400000,
  REFER rts_stack_size and rts_heap_size). `XA5:DOM` is made and `ND XA5` prints `program APPC2 terminated`.
- **NC's short names.** With user CAT-NC-500 holding NC-LIB-A06:NRF and SYSTEM holding CAT-LIB-B06:NRF,
  `(CAT-NC-500)NC-LIB-A` and `(SYSTEM)CAT-LIB-B` find those files in LIST-FILES, in the linker's LOAD and in Nll's
  LOAD-SEGMENT; a domain linked with them runs. Without the user CAT-NC-500 the line gives `NO SUCH USER NAME IN
  MAIN DIRECTORY`.

### 5.38 A second segment file, all 36 NOTIS segments, and the five NOTIS programs again (2026-12-22)

Fresh lane-2 pack copy, NOTIS user with all its test-root files, typed by SYSTEM. The commands are those of the
System Supervisor manual (ND-30.003.7, 3.3.3, "B: Create a new, additional segment file"):

- `CREATE-FILE SEGFIL1:DATA,3000` (the quoted form `"SEGFIL1:DATA"` gives `ILLEGAL CHARACTER IN PARAMETER`);
- `SINTRAN-SERVICE-PROGRAM`, `DEFINE-SEGMENT-FILE Y Y`, number `1`, name `SEGFIL1:DATA`, `EXIT`;
- the first 24 NOTIS lines of SEGMENTS.JSON; then `RT-LOADER`, `SET-SEGMENT-FILE 1`, `EXIT` (without the DEFINE step
  this gives `SEGMENT FILE NO: 1 NOT DEFINED`); then the other 12. All 36 load with no message.

Then: DS-BACKUP-SW-D04 `041102B: Unknown name (of server or system)` / `Type one character to continue:` (ESC:
USER BREAK AT 171665B); WP-MAIN-N09 `You must log in via USER-ENVIRONMENT`; WP-PRINT-N09 `SPRINT not started.`;
IR-MAIN-SW-G03 the terminal-type menu - all four as on sintranx. WP-PRINT's 322B now succeeds, so the segment it
lacked before was one of the 12 that had not fitted (WPMAINN by the name in its file; memory not read).

WP-SPOL-N09 alone on the same set-up: after 50B, 113B, 167B, 315B, 117B, 43B, 4B and 3B it loops on 34B (A=0),
33B (A=240), 27B (A=3) and 323B (A=3), 10081 rounds in about 40 s, prints nothing, makes no 1B call, and the ESC
gives no answer. sintranx breaks this loop at ESC.

### 5.39 The segment name 322B is given, read from memory (2026-12-22)

`ND100X_GUEST_MON_DUMP=322@377:<file>` writes the program's memory (the normal page table view, then the data view)
at its first 322B with P=377. Fresh boots as SYSTEM, only the program's files put, no segments loaded. 322B takes
the address of its list in A (ndmonlib 322B YAML); both programs give A=3.

| Program | 322B | Data words 3-6 | Data words at 60 | Name |
|---|---|---|---|---|
| OR-MAIN-EN-C00 | P=377 A=3 D=047447, answer P+1 A=5 | 60, 21, 22, 23 | 047522 042504 044524 047447 | `OREDITO'` |
| WP-PRINT-N09 | P=377 A=3 D=047047, answer P+1 A=5 | 60, 21, 22, 23 | 053520 046501 044516 047047 | `WPMAINN'` |

D holds the name's last word, not an address. So OR-MAIN asks for the OR-EDITOR segment (OREDITO), not its own
ORMAIEN, and WP-PRINT asks for WPMAINN (measured now). On a fresh pack neither segment exists, which fits A=5. In
the earlier run with `LOAD-REENTRANT-SEGMENT (SYSTEM)OR-EDITOR-C OREDITO` typed first (no message), 322B still gave
A=5; why is not checked.

### 5.40 Six "prints nothing" rows, an RT program with no ring given, NC's include file, COBOL-100 (2026-12-22)

Fresh lane-2 boots as SYSTEM, test-root files put, raw logs kept. Calls are from the `[GMON]` lines; any answer
from a `[GRET]` line is NOT VALIDATED (see the warning above 5.32).

| Program | Lane 2 |
|---|---|
| UE-MEMAIN-NO-B01 | nothing; 34B, 33B, 27B, 323B, 34B, 33B, MON 0. No 322B at all (sintranx asks 322B for `UEMUNO'`) |
| UE-RENAME-A01 | nothing; 34B, 143B, 214B, then 215B 4048 times at P=043450, then MON 0 (as sintranx) |
| UE-RUN-NO-B02 | nothing; a loop of 312B, 321B, 13B, 34B, 33B, 260B, 262B, 143B, about 11600 rounds, no 317B; ESC: `USER BREAK AT  100164B` (sintranx: 312B, 317B, MON 0) |
| PICDISP-04 | nothing; 34B, 312B, 33B, MON 0 (as sintranx) |
| INSTALL-TLX-B01 | nothing; 34B/312B/33B, 229371 rounds in 60 s; ESC: `USER BREAK AT    1016B` |
| DS-BSSEG-D04 | not measured: a :BPUN, typing `(NOTIS)DS-BSSEG-D04` gives `NO SUCH FILE NAME` |

**RT program with the ring left empty.** RT-LOADER: `NEW-SEGMENT FSASG,,DM,,,,,` (`NEW SEGMENT NO:   132`),
`READ-BINARY (UTILITY)COS-FSART-E02 FSASG,,,`, `END-LOAD`, `DECLARE-PROGRAM FSART,,,`, `END-LOAD`, `EXIT-LOADER`:
`LIST-RT-DESCRIPTION FSART` gives `ILLEGAL PARAMETER`. After a second RT-LOADER with `CHANGE-RT-DESCRIPTION FSART 40
FSASG 0 0,,,,` it lists INITIAL 132B 0B, NPIT 1B, APIT 1B, RING 0, PRIORITY 40B. Whether the 0 comes from the empty
NEW-SEGMENT ring or the CHANGE line is not separated. WRITE-PROGRAMS asks `OUTPUT FILE:` and takes the next line.

**NC-A06, `#include <stdio.h>`.** Screen `preprocessing   : errors detected`; X:LIST: `Pre-Processor: can't find
include file  "stdio.h"`, 1 error - as sintranx. Seven ND-500 50B calls; their names are not in the monitor-call log.

**COBOL-100-H00** (floppy 10176H00-D files, APPCB:SYMB of eight lines). `COMPILE APPCB:SYMB,"APPCB:LIST",
"APPCB:BRF"`: the listing gets the heading and the eight source lines, then nothing; three 50B, a 76B, the listing
writes, then a fourth 50B at P=112602 (X=022233; the call that opens `(SYS)COBOL-100-H00:PROG` on sintranx,
where it gets 56B), then 34B, 117B and many 131B; ESC after 180 s: `USER BREAK AT  131522B`. The fourth 50B's
`[GRET]` line says skip A=104 (found), but by the warning above that answer is NOT VALIDATED. Correction: an
earlier draft said there was no fourth open; the application lane found it at trace line 10893.

### 5.41 COBOL's fourth open proven, DS-BSSEG-D04, UE-RUN-NO-B02 on terminal 39, NC open names, recipe 27 (2026-12-22)

- **COBOL-100-H00, fourth 50B.** A dump at its next file call (117B at P=113156, list at 113164) shows the list
  113171, 113172, 114514, 113173, 113174, 104, 0, 2001: the program passes file 104 on, the number the open answered.
  So lane 2 opens `(SYS)COBOL-100-H00:PROG` (sintranx: 56B). ESC this time: `USER BREAK AT  131504B`.
- **DS-BSSEG-D04** with `LOAD-BINARY (NOTIS)DS-BSSEG-D04`: nothing printed; 50B, 1B reads of file 101, then 220B
  38053 times at P=042647 with 34B/33B/262B about 6340 times each; ESC: `USER BREAK AT    2176B` (as on 2026-12-17).
- **UE-RUN-NO-B02 on terminal 39** (lane 2 has no terminal 15; the telnet server offers 39, 48, 49, 50; terminal 1
  types SET-AVAILABLE first): nothing printed, back to @ alone. 143B, then 13B with A=47, 263B, 16B, 312B, 321B,
  312B, 317B, 312B, 317B, MON 0. The 143B answer read from the next calls is 47 (terminal 39); on terminal 1 it was
  1 and the program loops (5.40).
- **NC-A06's seven 50B names: not read.** nd100x's file-name line (LANE2_MON_LOG=1) prints `length 128 at <address>`
  and no text, as it refuses lengths over 64; addresses 0x450, 0x4B0, 0x464, 0x270, 0x4EC, 0x3A8, 0x50C, access 3, 2,
  2, 3, 3, 2, 3. nd100x's debugger has no ND-500 memory access (its source has no ND-500 code), so it cannot read them.
- **Recipe 27** (application lane): BASIC prints ` 21 `; MAC-1628C assembles with ` **** 000000 DIAGNOSTICS **** `
  and PCKMW prints `M`; FORTRAN-100-F02 `- NO MESSAGES`, PCKF1 prints `  3`, `STOP 0`; FTN-2090I `5 LINES COMPILED`,
  PCKF5 prints `  3`, `000025 STOP    0`; NC-A06 all four passes `ok`, LINKER-B01 builds XCK5 and it prints `h=3`.

### 5.42 CC-100, PLANC-100 and PLANC-500 whole output, NC's include-file name (2026-12-22)

- **Recipe 28** (the application lane's app-check chains; sources from `tools/image/nd500-probes/HW.C` and
  `tests/oracle100/HELLO.PLNC`, CR LF, even parity): PCKC1 prints `HELLO WORLD` (CC-100-A `Errors:   none`,
  Code 14w, Data 13w); PCKP1 prints `HELLO, WORLD` (PLANC-100-A-I01 `8 Lines compiled.  No diagnostics.`);
  `ND CKP5` prints `HELLO, WORLD` (PLANC-500-G00 `9 LINES COMPILED.       0 DIAGNOSTICS.`, LINKER-B01's auto job
  loads `(SYSTEM)PLANC-LIB`, PLANC-LIB-F00).
- **NC-A06's seven opens** (nd100x with the 128-character 50B name log, nd100x 3088a3a): `NC-A:INIT`, `X:NRF`,
  `X:LIST`, `X:C`, `(CAT-NC-500)STDIO:H`, `X:LIST`, `X:C`, then MON 0. So `#include <stdio.h>` is looked for as
  `(CAT-NC-500)STDIO:H` only; the answers are not in the log line.

### 5.43 321B after a faulted program, short user names, GIVE-USER-SPACE, NC's calls before the include open (2026-12-22)

- **INSTALL-FH-C01 then PLANC-100-A-I01 on terminal 1.** INSTALL-FH ends with `ERROR 24 AT  24373; PRIVILEGED
  INSTRUCTION`; PLANC-100 then prints its banner, takes EXIT and ends normally. Its 321B calls (P=177227): functions
  1, 2 (X=010063, D=27), 7 (X=010036, D=11), and after EXIT 1, 2 again, then MON 0. A dump at the next call (12B at
  P=175261) shows function 7's 11-word buffer as 031064, 2, 024373, 0...: 024373 is where INSTALL-FH faulted.
- **Short user names** (`COPY-FILE "Qn:SYMB",(short)F:SYMB`, each F:SYMB naming its owner, read back):
  with SYSTEM and SYS-TEST but no SYS, `(SYS)` gives `AMBIGUOUS USER NAME`; with a user SYS as well, `(SYS)`
  reaches SYS. `(AB-CD)`, `(A-C-E)`, `(AB)` and `(A-C)` all reach AB-CD-EF; `(S)` is ambiguous on both packs.
- **GIVE-USER-SPACE** `SYS-TEST 9999999`: `NOT SO MUCH SPACE UNRESERVED IN DIRECTORY`.
- **NC-A06 between opening X:C and `(CAT-NC-500)STDIO:H`**: 76B, 41B, 76B, 62B, 120B (`#   1 X:C`), 73B, 73B,
  117B of file 0x41, then the include open. The answers cannot be paired with the calls in the log; the last one
  before the open is 22B (K=1), all others 0B.

### 5.44 Ring default with no ring given, GIVE-USER-SPACE that fits (2026-12-22)

- **Ring.** `NEW-SEGMENT FSASG,,DM,,,,,`, READ-BINARY COS-FSART-E02, `DECLARE-PROGRAM FSART,,,`, then in separate
  RT-LOADER sessions `CHANGE-RT-DESCRIPTION FSART 40 FSASG,,,,,`, `... FSASG 0,,,,` and `... FSASG 0 0,,,,`: each
  LIST-RT-DESCRIPTION shows RING 0, PRIORITY 40B, segment 132B. No ring given anywhere gives ring 0.
- **GIVE-USER-SPACE.** `GIVE-USER-SPACE SYS-TEST,9999999`: `NOT SO MUCH SPACE UNRESERVED IN DIRECTORY`.
  `GIVE-USER-SPACE SYS-TEST,100`: no text. DIRECTORY-STATISTICS PACK-ONE (output TERMINAL) goes from
  `4486 PAGES UNRESERVED AND 19347 PAGES UNUSED OUT OF 36945 PAGES` to `4386 PAGES UNRESERVED`, the rest unchanged.
  LIST-USERS SYS-TEST prints only `USER 9 : PACK-ONE:SYS-TEST`.

### 5.45 COBOL-100 left to run, DS-BSSEG-D04 as NOTIS, the COS programs as SYSTEM, NFS-PLACE's 27B buffer (2026-12-22)

- **COBOL-100-H00, 600 s with no ESC:** no @ in 600 s; ESC then gives `USER BREAK AT  131507B`. APPCB:LIST (435
  bytes) holds the heading and the 8 source lines only; **APPCB:BRF is 0 bytes**.
- **DS-BSSEG-D04 as NOTIS** (`LOAD-BINARY DS-BSSEG-D04`, 120 s): nothing printed; a loop of 220B at P=163676 (A=003137
  or 003577, D=1, T=2 or 3; 28008 calls), 34B, 33B and 262B (P=102062, D=13; about 4668 each); ESC: `USER BREAK AT
  2176B`. It never ends by itself.
- **As SYSTEM:** `LOAD-BINARY (UTILITY)COS-FSART-E02` prints nothing, no @ in 40 s, ESC `USER BREAK AT   77444B`;
  `LOAD-BINARY (UTILITY)COS-COSP-VSX-E02` gives `ERROR 24 AT     67; PRIVILEGED INSTRUCTION`.
- **NFS-PLACE-PC-A00 on terminal 39:** `NO SUCH USER NAME IN MAIN DIRECTORY`. Its 27B (P=044411, buffer 004633B),
  read by a dump at the next call: 0, 0, 0, 0, 1, 40, 1, 0, 15, 0, 1, 1, 1, 1, 0, 057511, 005015, 004662, 010000,
  061246, 0, 004623. U18 = 010000B, but U16 to U21 match the program's own B, X and L, so they may be words 27B did not
  write (NOT VALIDATED).

## 5.46 F32-MAC at P=0, COBOL's loop, the NFS-PLACE 27B buffer, GIVE-USER-SPACE edge, :PROG header and 325

Measured 2026-12-22 on lane 2, with nd100x's debugger where a stop is named.

**GIVE-USER-SPACE edge** (SYSTEM, 4486 pages unreserved on a fresh pack):
- asking for 4486 or 4485 answers "TWO PAGES MUST BE LEFT UNRESERVED", and the count stays at 4486;
- asking for 4484 prints nothing, and the count goes to "2 PAGES UNRESERVED".

**F32-MAC-1628C** (LANE2, `LOAD-BINARY F32-MAC-1628C`, answer "ERROR 24 AT 145622; PRIVILEGED INSTRUCTION"):
- At the stop at P=0 (PIL 1): A=0, B=000201, D=000124, T=1, X=000024, L=001027, STS=170444, PCR=004204.
- Page 0 is not mapped at that moment. After one step it is, and words 0-177B are all 0.
- The next stop at 145000B has the same registers, and EA=144777B. So there is no jump: the program runs the zero words up to 145000B.
- The program makes no MON call before 145622B.

**COBOL-100-H00 loop:** 131504B-131511B plus 131522B are one loop. P runs 131504, 131505, 131506, 131507, 131510, 131511, 131522, then back to 131504, the same on two turns.
- Each turn does p := word at p (B-137), then tests bit 14 of word p+7.
- At the stop, B=002234, so B-137 is data address 002075. Its word is 0, and data words 0-7 are 0, so p stays 0 for ever.
- Correction (second run, the same day): B-137 is a local slot of the stack frame, not a list head. Other COBOL routines write 002075 as well (write watch: P=002164 and P=114236, same PCR 004404). The loop is entered at 131476B with p := B-135 (002077), which held 061436, so the list is not empty. The walk follows the next words to 0 without finding the end item (bit 14 of word 7, or the B-131 test), and word 0 then points to itself. The list items were not read (the debugger cannot read 061436 under PIL 1).

**NFS-PLACE-PC-A00 27B** (terminal 39, the stop at the MON 27 instruction 044410B):
- A=004626 points at the list 004624, 004633, 0, 000032, 004626.
- The buffer at 004633 was filled with markers before the call.
- The call writes exactly 23 words, 004633-004661 (octal): 0, 001055, 0, 035745, 0, 0, 042105, 000403, 062443, 005177, 4, 005174, 4, 010000, 000140, 005364, 014567, 000401, 100016, 042312, 0, 0, 050300.
- The markers from 004662 on are untouched. So word 13 (010000) is written by 27B.

**:PROG header and WRONG FORMAT IN FILE:**
- The carve (L07 resident 013667B):
  - bank 1's last < first (header words 3 < 2, unsigned) loads 000325 (014027B) and stops with the error;
  - bank 2's last < first (words 4/5), or word 6 not 0, gives no bank 2 and no error.
- Lane 2 (words: start, restart, bank 1 first/last, bank 2 first/last):

| Header | Answer |
|---|---|
| all 0, no data | WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK, then it runs |
| 0,0,0,1,177777,0 | runs |
| 0,0,177777,0,0,1 | WRONG FORMAT IN FILE |
| 077777,0,0,1,177777,0 | no message, back to @ |
| 0,0,0,1,0,1 | prints "COMMAND: " |
| 0,0,5,4,177777,0 | WRONG FORMAT IN FILE |
| PAPPF5 run18 copy (0,0,0,005431,177777,0) | starts, "NAME?" |
| PAPPF5 run16 copy (0,0,177777,0,177777,0), read by the application lane | WRONG FORMAT IN FILE |

- The start address is not checked.
- Raw logs: in the lane-B keep folder (space-*, f32-*, cobol5-*, u18c-*, hdr-*).

## 6. Not measured

- Which words past the first `'` NewUser reads, decoded from the SUSCN bytes (5.8).
- What a device-0 read returns past the CR (5.1).
- When PROMAN closes PMA-ERS-BUFFER (5.3).
