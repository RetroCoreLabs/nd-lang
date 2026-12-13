# The chat client and server on the ND-500: where they stand

Measured 2026-10-12. Compiler at commit `50a36bb` for every number and every run below,
except where a line says `313afc5` (the compiler was being changed by other work during the
day; section 8 has the second run).

## Result in six lines

- **Our chain builds both programs.** `planc`, `nd500-as -L` and `ndlink` compile, assemble
  and link the client (3 sources, 5 libraries) and the server (2 sources, 3 libraries) with no
  undefined name.
- **The linker is right for both.** `ndlink` fed the REAL compiler's objects writes the real
  ND Linker's domain file, every byte and the same length - since 2026-10-12 the link
  information area too (`docs/ndlink/link-information-format.md`; the test `ndlink_chat`
  compares the whole file with `tests/ndlink/chat/NAME.real-domain`).
- **On real SINTRAN both of ours run.** On SINTRAN III VSX/500 L with XMSG M00 (emulated
  ND-100 and ND-5000, real system software) our server opens its room and our client joins
  it, says lines, lists who is there, changes its name, sets a topic and leaves. The screen
  text is the same as with the real chain's two programs, for the script that was typed.
- **Under the standalone nd500x neither runs, and neither does the real one.** All six
  domains stop at their first XMSG call, monitor call 513B, which nd500x and ndmonlib do
  not have. The client stops after 12 instructions, the server after 174.
- **Not run:** a real ND-5000 (none at hand) and most of the client's commands (section 9). The
  host target runs since 2026-10-12 (section 13).
- A new test, `ndlink_chat`, holds the build and the header of both domains (section 7).

What "real" means in this document: PLANC-500 G, ND Linker B01, the libraries, SINTRAN III,
the ND-500 monitor, the swapper and XMSG are Norsk Data's own files. The machines under
them are emulated (`nd500x`, or `nd100x` with an ND-5000 CPU). No real iron was used.

---

## 1. What goes into what

From the build files of the chat system itself, in the NDInsight repository under
`SINTRAN/XMSG/SINTRAN-CHAT`. Every one of them is written for the **ND-100** (PLANC-100 F and
the BRF linker); the folder has no build file for the ND-500. The table gives the lines of
those files, not guesses from names.

| Program | Build file | Sources, in LOAD order | Libraries, in LOAD order (after `LIBRARY-MODE ON`) |
|---|---|---|---|
| **client** `CHAT:PROG` | `CHATCC.MODE` | `CHAT`, `CHATARR`, `CHATLIB` | `XMP-100-1-B02`, `INTRF1B`, `VTMR`, `VTMDATA`, `VTMARR`, `MON-CALL-1B-A00`, `PLANC-1BANK-F00` |
| **server** `CHATSV:PROG` | `CHATSV.MODE` | `CHATSV`, `CHATLIB` | `XMP-100-1-B02`, `MON-CALL-1B-A00`, `PLANC-1BANK-F00` |
| server control `CHAT-MON:PROG` | `CHATMON.MODE` | `CHATMON` (named `CHATMN` on the machine) | `XMP-100-1-B02`, `MON-CALL-1B-A00`, `PLANC-1BANK-F00` |
| codec test `CHATTS:PROG` | `CHATTS.MODE` | `CHATTST`, `CHATLIB` | `PLANC-1BANK-F00` |
| kernel loop test `CHATKT:PROG` | `CHATKT.MODE` | `CHATKT` | `XMP-100-1-B02`, `PLANC-1BANK-F00` |
| server send test `CHATVT:PROG` | `CHATVT.MODE` | `CHATVT`, `CHATSV`, `CHATLIB` | `XMP-100-1-B02`, `MON-CALL-1B-A00`, `PLANC-1BANK-F00` |
| screen window `CHATUI:PROG` | `CHATUI.MODE` | `CHATUI` | `INTRF1B`, `VTMR`, `VTMDATA`, `VTMARR`, `MON-CALL-1B-A00`, `PLANC-1BANK-F00` |
| key probe `KEYPROB:PROG` | `KEYPROB.MODE` | `KEYPROB` | the same six as `CHATUI` |

No build file names `CHATCTST.PLNC` or `CHATXMS.PLNC`. `CHATXMS` is a fragment (it uses a
type of another file; both compilers refuse it alone).

Include files the sources name: `XMP-B02:DEFS`, `XMP-B02:IMPT` (client and server) and
`SCREEN:SYMB` (client). `MONITOR_CALL` with a name needs `MON-CALL-NAMES-A:DATA` on SYSTEM.

How the authors start the two on the ND-100: the client with `@CHAT` at a terminal; the
server as an RT program (`@RT CHATSER`, said in `CHATMON.MODE`, and "the chat room server, as
a SINTRAN RT program" in the heading of `CHATSV.PLNC`).

### The ND-500 libraries that take their place

| ND-100 library | ND-500 library used here | Where it was settled |
|---|---|---|
| `XMP-100-1-B02:BRF` | `XMP-500-B02:NRF` | the same product, ND-10609 |
| `INTRF1B:BRF` (PLANC-SCREEN-H) | `INTERF:NRF` | `docs/be-nd500/vtm-library-search.md` 3.1 |
| `VTMR`, `VTMDATA`, `VTMARR` | `COBOL-85-LIB:NRF` (it holds the VTM modules) | the same, 3.1 |
| `MON-CALL-1B-A00:BRF` | `MON-CALL-LIB-A00:NRF` | Monitor Call Package ND-210913 |
| `PLANC-1BANK-F00:BRF` | `PLANC-LIB:NRF` (F00) | the real linker's own job file |

The order was kept: program modules, XMSG, screen, VTM, monitor calls, runtime.

One thing follows from that order and was measured, not chosen: `COBOL-85-LIB` holds copies
of the PLANC runtime and of the monitor call routines, and it comes first. For the client,
`MON-CALL-LIB-A00` and `PLANC-LIB` then give **nothing** - the load address does not move
when they are loaded (section 3). `#MON_P`, `MON1` and the rest of the client come out of
`COBOL-85-LIB`. For the server they come out of `MON-CALL-LIB-A00` and `PLANC-LIB`.

---

## 2. Compile

| | Real: PLANC-500 G under nd500x | Ours: `planc` |
|---|---|---|
| `CHATLIB` | 777 lines, 0 diagnostics, object 2 078 bytes | exit 0, no message |
| `CHATARR` | 1 069 lines, 0 diagnostics, 12 997 bytes | exit 0, no message |
| `CHAT` | 7 087 lines, 0 diagnostics, 39 900 bytes | exit 0, no message |
| `CHATSV` | 8 439 lines, 0 diagnostics, 44 793 bytes | exit 0, no message |

The real compile was done as `tools/oracle/planc500-oracle.sh` does it (`LIST ON`,
`OPTION OBLIST ON`, `COMPILE X,X:LIST,X:NRF`), in a private SINTRAN root with the three
include files in the user's directory. `CHAT.NRF` and `CHATSV.NRF` came out the same files
as the golden ones of the byte test (`tests/bytes/golden`), by md5 sum.

`nd500-as -L` took the text of all four with exit 0.

The sources compiled are the copies in `tests/corpus/ndinsight`; they are the same bytes as
the files in the NDInsight repository today (`cmp`, four files).

How far our code is from the real compiler's code is the byte test's subject
(`tests/bytes/OPEN`, lines CHAT and CHATSV; `docs/be-nd500/byte-differences.md` 11.6).

---

## 3. Link

### 3.1 The real linker's commands

Typed to ND Linker B01 under nd500x (`--monitor`, user of the private root). This is the
ND-500 form of the two LOAD lists of section 1:

```
LINKER-B01
OPEN-DOMAIN "RCHAT"
LOAD CHAT
LOAD CHATARR
LOAD CHATLIB
SPECIAL-LOAD (SYSTEM)XMP-500-B02 LIBRARY
SPECIAL-LOAD (SYSTEM)INTERF LIBRARY
SPECIAL-LOAD (SYSTEM)COBOL-85-LIB LIBRARY
SPECIAL-LOAD (SYSTEM)MON-CALL-LIB-A00 LIBRARY
SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY
LIST-ENTRIES UNDEFINED
CLOSE YES,NO
EXIT
```

and for the server `OPEN-DOMAIN "RCHATSV"`, `LOAD CHATSV`, `LOAD CHATLIB`, then
`XMP-500-B02`, `MON-CALL-LIB-A00`, `PLANC-LIB`. `CLOSE YES,NO` prints the load map and does
not run the job file, so every library in the domain is one that was named. The real linker
did link both under nd500x; `COMPRESS`, which fails there, is not needed.

Ours, the same files in the same order:

```
ndlink -o OCHAT.DOM CHAT.o CHATARR.o CHATLIB.o -l XMP-500-B02.NRF -l INTERF.NRF \
       -l COBOL-85-LIB.NRF -l MON-CALL-LIB-A00.NRF -l PLANC-LIB.NRF
ndlink -o OCHATSV.DOM CHATSV.o CHATLIB.o -l XMP-500-B02.NRF -l MON-CALL-LIB-A00.NRF -l PLANC-LIB.NRF
```

### 3.2 What each linker answered

Both linkers: **no undefined entry**, for both programs. The real linker says `Undefined
entries: None` twice (after `LIST-ENTRIES` and in the map) and `Defined entries: 333` for
the client.

The load address after each file, as both linkers print it (octal, program then data):

| Client, after | Real linker, real objects | `ndlink`, real objects | `ndlink`, our objects |
|---|---|---|---|
| `CHAT` | 41773B / 115474B | 41773B / 115474B | 42003B / 115474B |
| `CHATARR` | 53315B / 123400B | 53315B / 123400B | 53325B / 123400B |
| `CHATLIB` | 55257B / 123574B | 55257B / 123574B | 55267B / 123574B |
| `XMP-500-B02` | 57370B / 123574B | 57370B / 123574B | 57400B / 123574B |
| `INTERF` | 71663B / 142244B | 71663B / 142244B | 71673B / 142244B |
| `COBOL-85-LIB` | 140622B / 154164B | 140622B / 154164B | 140632B / 154164B |
| `MON-CALL-LIB-A00` | 140622B / 154164B | 140622B / 154164B | 140632B / 154164B |
| `PLANC-LIB` | 140622B / 154164B | 140622B / 154164B | 140632B / 154164B |

| Server, after | Real linker, real objects | `ndlink`, real objects | `ndlink`, our objects |
|---|---|---|---|
| `CHATSV` | 60307B / 41224B | 60307B / 41224B | 60305B / 41224B |
| `CHATLIB` | 62251B / 41420B | 62251B / 41420B | 62247B / 41420B |
| `XMP-500-B02` | 70244B / 41420B | 70244B / 41420B | 70242B / 41420B |
| `MON-CALL-LIB-A00` | 74277B / 43134B | 74277B / 43134B | 74275B / 43134B |
| `PLANC-LIB` | 77522B / 43234B | 77522B / 43234B | 77520B / 43234B |

The data column is the same in all three: our data areas have the real length. The program
column differs by the length of our code (8 bytes more in the client, 2 fewer in the
server, at `50a36bb`).

Modules taken from the libraries (`ndlink -v`): 83 for the client (16 from `XMP-500-B02`,
15 from `INTERF`, 52 from `COBOL-85-LIB`, none from the last two), 39 for the server (24, 3
from `MON-CALL-LIB-A00`, 12 from `PLANC-LIB`). The list is the same, module for module and
in the same order, whether the objects are ours or the real compiler's.

### 3.3 The domain files

| | Real linker | `ndlink`, real objects | `ndlink`, our objects |
|---|---|---|---|
| client, file length | 6 356 084 | 6 356 084 | 6 356 084 |
| client, bytes that differ from the real file | - | 2 in the header (D6H, D7H: the link information size) and the link information area from 202000H; **nothing else** | see the header table |
| server, file length | 6 318 748 | 6 318 748 | 6 318 748 |
| server, bytes that differ from the real file | - | the same two header bytes and the link information area; **nothing else** | see the header table |

So for these two programs, with five and three real libraries, `ndlink` writes what ND
Linker B01 writes: header, program segment, data segment and trap area. The table above is
of `50a36bb`; **since 2026-10-12 the link information is written too and no byte differs**:
with the real objects both files are the real linker's, all 6 356 084 and 6 318 748 bytes
(link information 209EH and 0A96H bytes; `docs/ndlink/link-information-format.md`). With
OUR objects the size of the link information agrees as well, and since the linker round of
2026-10-12 its bytes are compared: the server's domain from our whole chain is the real
file, and the client's is held to the exact places of its six written differences (item 12
below).

Header fields, real against ours (our objects, `50a36bb`):

| Field (file offset) | Client real | Client ours | Server real | Server ours |
|---|---|---|---|---|
| start address (D8H) | 08003D4CH | 08003D4CH | 080055CDH | 080055CBH |
| trap handler address (E0H) | 0800D874H | 0800D874H | 0800469CH | 0800469CH |
| program segment size (290H) | C192H | C19AH | 7F52H | 7F50H |
| data segment size (2ACH) | DC74H | DC74H | 4A9CH | 4A9CH |
| link information size (D4H) | 209EH | 0 | A96H | 0 |

Every other byte of the first 4096 is the same.

---

## 4. Run under the standalone nd500x

`nd500x --monitor` with the monitor call log on (`ND500X_MONLOG=1`, written to standard
error). Each domain was started by its name; nothing was typed after it.

| Domain | Made by | What was seen |
|---|---|---|
| `RCHAT` | real compiler, real linker | `Unimplemented MON` - log: `MON 513B (UNKNOWN) called`, return address 08005B53H (inside `XMPFOPN`), two arguments (10 and 0). `program exited (12 instructions)` |
| `NCHAT` | real compiler, `ndlink` | the same, 12 instructions |
| `OCHAT` | ours | the same, 12 instructions |
| `RCHATSV` | real compiler, real linker | the same call, `program exited (174 instructions)` |
| `NCHATSV` | real compiler, `ndlink` | the same, 174 instructions |
| `OCHATSV` | ours | the same, 174 instructions |

The first statement of the client after `INISTACK` and two stores is
`xmpfopn(0, myPort)` (`CHAT.PLNC` line 5670), and the return address of the call lies in
`XMPFOPN`, a routine of `XMP-500-B02`. The server's main program clears its tables in two
loops first (`CHATSV.PLNC` lines 6980 to 6988); which XMSG routine its first 513B comes from
was not read out of the log, only that the call has the same two arguments.

513B is the ND-500's way into XMSG: the NDInsight repository names 512B and 513B
`XMSGCallA` and `XMSGCallB` (`A5XMSG`, `B5XMSG`), one SINTRAN routine behind both
(`SINTRAN/ND500/ND500-STATUS-AND-INDEX.md`). nd500x prints "(UNKNOWN)" for it, and
ndmonlib has no handler file for 512B or 513B; its handler for the ND-100's XMSG call,
200B, is a stub.

**Nothing after the first XMSG call was reached under nd500x, by any of the six.** So the
bar set by the real client under nd500x is 12 instructions, and ours meets it exactly. The
screen library, the terminal table and every other monitor call were not exercised there.

---

## 5. Run on real SINTRAN

### 5.1 The machine

- `nd100x` 1.0.22 with an emulated ND-5000, started with `--pipe --boot=smd`, a
  configuration of my own (the `machine.ini` beside `ND-PLANC.IMG` with the pack name
  changed) and, for the runs with two terminals, `--telnet` on a port of my own.
- The pack: a fresh COPY of `ND-PLANC.IMG` for each boot (`docs/image/contents.md`). The
  image itself was only read.
- The domains were put on user SYSTEM of the copy before the boot with `ndtool --put`
  (3 104 and 3 086 pages each; `ndtool` stores every page).
- It prints `SINTRAN III - VSX/500 L`; the monitor is `ND-500/5000 MONITOR Version J04`.

### 5.2 Bringing it up

After the boot, as user SYSTEM at the console:

```
@ND
ND-5000: START-SWAPPER
ND-5000: EXIT
@SINTRAN-SERVICE-PROGRAM
*START-XMSG
OK: XMSG started.
1988.12.16 09:34:42 ** XROUT: XMSG version M00 (88.03.25) started **
*EXIT
@SET-AVAILABLE
```

So **XMSG is generated into this system** and one command starts it. Nothing was installed
and nothing was configured in XMSG (no name, no friend system, no link): the chat runs
inside one machine. `SET-AVAILABLE` is needed before a second terminal may log in
(without it the terminal answers `SYSTEM UNAVAILABLE`).

`DDBTABLES-E11:VTM` is on SYSTEM of the pack. Nothing was done to it.

### 5.3 The client alone

`@ND RCHAT` (the real chain's client), then the same with `OCHAT` (ours), at the console,
with no server running:

1. The first time on a terminal VTM prints `Available terminal types are:`, fourteen types
   (2 Teletype ASR 33, 3 Tandberg TDV 2115, 6 DEC VT100 (80 columns) ... 135 ANSI Standard
   Terminal) and `What is your terminal type?`. Answered `6`. The second program started on
   the same terminal is not asked. `SET-TERMINAL-TYPE` was not needed.
2. `joining (LOBBY) as SYSTEM`, `Type /HELP for help and command list`, then the full
   screen: a frame of line-drawing characters, ` NDCHAT 2.1 `, `SYSTEM`, `LOBBY`, `   0`,
   `here`, the date and time, `/help for commands`, `[1 no room yet]`, the prompt `>`.
3. A typed line `hello` is answered `not in the room yet`.
4. `/help` opens a panel headed `CHAT commands` with twelve command lines (`/join` to
   `/exit`) and `-- any key closes this --`; a key closes it.
5. `/exit` prints `bye`, clears the screen and SINTRAN's `@` comes back.

Ours did the same five things with the same text.

### 5.4 The server alone

`@ND RCHATSV` and `@ND OCHATSV`, each at the console: both print

```
CHATSV: room open, port      4 command      5 trunk      6
```

and keep running. ESCAPE ends them: `*** N500 USER BREAK WHEN EXECUTING MONITOR CALL AT:
1     73276B ***` for the real one and `73274B` for ours (in ours every library module lies
two bytes lower, section 3.2).

### 5.5 Server and client together

The server on the telnet terminal (terminal 39), the client on the console. The client was
given this script, one line at a time: `hello world`, `/who`, a key, `/list`, a key,
`/nick ANNA`, `second line`, `/topic the topic`, `/exit`.

What the client showed with the REAL server and the REAL client:

```
joining (LOBBY) as SYSTEM
 NDCHAT 2.1                    SYSTEM            [1 no room yet]
 NDCHAT 2.1                    SYSTEM@D100       [1 LOBBY]
LOBBY    1 here
09:42  SYSTEM        hello world
who is here / SYSTEM / -- any key closes this --
rooms / LOBBY(1) / -- any key closes this --
09:42  *             SYSTEM is now ANNA
09:42  ANNA          second line
09:42  *             topic: the topic
LOBBY # the topic    1 here
bye
```

(the texts in the order they were written, shortened: screen positions, the frame and
repeated redraws are left out; the whole byte stream of each run is kept, section 11).

The same script with **our server and our client**, with **the real server and our
client**, and with **our server and the real client**: the decoded screen text is the same
as the real pair's, line for line, when the clock time is left out. Two things differ and
neither is the program: the terminal type question (asked only the first time on a
terminal), and in one run one more redraw of the header line, at the moment the clock went
from 09:44 to 09:45.

So on this SINTRAN the client and the server made by our chain did everything the real
chain's did, for this script. That is all that was seen; section 9 lists what was not tried.

### 5.6 What was learnt about the lane

- A full-screen program CAN be driven from a script: the console through the emulator's
  `--pipe`, a second terminal through its telnet port. The console stream came through
  whole. The telnet stream lost bytes in the middle of screen redraws (seen with the real
  client too), so the client is compared on the console and the server sits on telnet.
- The telnet port offers one terminal (`Terminal 39`), although the configuration names
  terminals 5 to 8. Not looked into.
- The emulator wrote 19 and 20 lines `MFbus: ND-5000 ... write-back OVERWRITES ...` to its
  error output in the two boots. They come with the real programs as well. Not looked into.
- **The server was run as a foreground ND-500 program at a terminal.** That is not how the
  authors run it (an ND-100 RT program). How an ND-500 domain is started without a terminal
  on this system was not found out: the ND-500 monitor guide in the NDInsight repository
  speaks of processes that no terminal background program owns (`LIST-ACTIVE-PROCESSES`)
  and of monitor call 500B `StartProcess`, and a SINTRAN batch job could give `@ND CHATSV`;
  none of the three was tried.

---

## 6. Monitor calls

**How the table was made.** Under nd500x only one call was ever made (513B, section 4), and
the real SINTRAN lane has no monitor call log. So this is not a record of calls made in
order. It is what is IN the two linked domains, found three ways and put together:

1. every instruction in the program segment that calls into segment 31, the monitor
   (`CALLG` or `CALL` with the address F8000000H + number), with the library module it
   lies in (`ndlink -v` gives every module's address);
2. for each object and each loaded library module, the monitor call routines it refers to
   (`MON1`, `MN104` ..., `#MON_P`);
3. the `MONITOR_CALL` statements of the sources (a call through `#MON_P`, which makes the
   call whose number the program hands it).

Columns: **C** = the client's own code (`CHAT`, `CHATARR`), **S** = the server's own code,
**VTM** = VT modules of `COBOL-85-LIB`, **SCR** = `INTERF` (PLANC-SCREEN-H), **XMP** =
`XMP-500-B02`, **RT** = the PLANC runtime modules. The number in C and S is how many places
in the code refer to it. "ndmonlib" is the state in its own status file of 2026-09-30
(`metadata/mon_status.json`, revision `f77cdbd`).

| Call | Name | C | S | VTM | SCR | XMP | RT | ndmonlib |
|---|---|---|---|---|---|---|---|---|
| 0B | ExitFromProgram | end of program | end of program | | | | `#MON_X` | validated |
| 1B | InByte | `MON1` 5 | | yes | | | yes | validated |
| 2B | OutByte | `MON2` 4 | `MON2` 1 | | | | yes | validated |
| 3B | SetEcho | `MON3` 2 | | yes | | | | validated |
| 4B | SetBreak | | | yes | | | | validated |
| 11B | GetBasicTime | imported, never called | `MON11` 1 | | | | | validated |
| 13B | ClearInBuffer | | | yes | | | | validated |
| 16B | GetTerminalType | `MON16` 1 | | yes | | | | validated |
| 17B | SetTerminalType | | | yes | | | | validated |
| 36B | NoWaitSwitch | `MONITOR_CALL` 2 | | | | | | **stub** |
| 43B | CloseFile | `MON43` 2 | `MON43` 1 | yes | | | | validated |
| 50B | OpenFile | `MON50` 3 | `MON50` 4 | yes | | | | validated |
| 66B | InBufferSpace | `MON66` 5 | | | | | | **stub** |
| 70B | CallCommand | imported, never called | | | | | | stub |
| 71B | DisableEscape | `MON71` 1 | | | yes | | | in progress |
| 72B | EnableEscape | `MON72` 1 | | | | | | in progress |
| 74B | SetStartByte | | | yes | | | | validated |
| 104B | SuspendProgram | imported, never called | | yes | | | | **stub** |
| 113B | GetCurrentTime | `MN113` 2 | `MN113` 1 | | | | | validated |
| 117B | ReadFromFile | | `MN117` 1 | | | | | validated |
| 120B | WriteToFile | | `MN120` 1 | | | | | validated |
| 143B | ExecutionInfo | `MONITOR_CALL` 1 | | yes | | | | validated |
| 144B | DeviceFunction | | | yes (two places) | | | | in progress |
| 214B | GetUserName | `MONITOR_CALL` 1 | | | | | | in progress |
| 221B | CreateFile | `MONITOR_CALL` 1 | `MONITOR_CALL` 2 | | | | | validated |
| 262B | GetSystemInfo | | | yes | | | | validated |
| 263B | GetDeviceType | | | yes | | | | in progress |
| 267B | TimeOut | `MONITOR_CALL` 1 | `MONITOR_CALL` 1 | | | | | **stub** |
| 307B | TerminalNoWait | `MONITOR_CALL` 2 | | | | | | **stub** |
| 503B | InputString | | | `VTINST` | | | | validated (its source says PLACEHOLDER) |
| 504B | OutputString | | | `VTOUTS` | | | | validated |
| 511B | DeviceInputOutput | | | `VTSTOI` | | | | in progress |
| 512B | XMSGCallA | | | | | `XMPFWRI` | | **not in ndmonlib** |
| 513B | XMSGCallB | | | | | 8 routines (client), 11 (server) | | **not in ndmonlib** |

Notes to the table:

- **The first call that fails under nd500x is 513B**, for client and server, real and ours.
  It is the first monitor call either program makes.
- The names of `MONITOR_CALL('GetUserName' ...)` and the others were matched to numbers
  through ndmonlib's list of names, not through `MON-CALL-NAMES-A:DATA`.
- In the client `#MON_P` and every `MONn` routine come out of `COBOL-85-LIB` (section 1);
  in the server out of `MON-CALL-LIB-A00` and `PLANC-LIB`.
- `#MON_P` also has the numbers 251B and 503B standing as operands in its code. What it
  does with them was not read here (`docs/host/ndmonlib-review.md` section 5 describes
  `#MON_P`).
- "validated" is ndmonlib's own word for a handler. None of these handlers has been run
  under a VTM program built from these libraries, because no such program gets past 513B.
- For the native host seven calls are refused for another reason (`BUGS.md` H1); 214B is
  one of them.

---

## 7. The test

`ndlink_chat` (`src/ndtools/ndlink/tests/e2e_chat.c`, data in `tests/ndlink/chat`), run by ctest.
For the client and for the server:

- **A, the linker alone:** `ndlink` with the real compiler's objects and the real libraries
  must write the real linker's WHOLE domain file, byte for byte and to the same length
  (`tests/ndlink/chat/NAME.real-domain`, the real file packed). `tests/ndlink/chat/OPEN`
  names no header field any more.
- **B, our whole chain:** `planc` compiles every source, `nd500-as -L` assembles, `ndlink`
  links with no undefined name, and the header must agree in the same way. Two fields are
  printed and not judged in B: program segment size and start address follow the length of
  our code, which `bytes_nd500` judges.

It needs five variables, each the path of a real library: `NDLINK_PLANC_LIB`,
`NDLINK_MON_LIB`, `NDLINK_XMP_LIB`, `NDLINK_SCREEN_LIB` (`INTERF.NRF`), `NDLINK_VTM_LIB`
(`COBOL-85-LIB.NRF`), and `nd500-as` on the PATH or in `ND500_AS`. A program whose libraries
are not all given is reported `NOT RUN` by name and the test ends with 77, which ctest
shows as skipped, not as passed. The sources, the include files, the real objects and the
two real headers are in the repository.

It does not run the programs.

---

## 8. The same with the compiler of later in the day

The back end was being changed while this was measured. With the tree at `313afc5` plus the
uncommitted work of that hour:

| | Client ours | Client real | Server ours | Server real |
|---|---|---|---|---|
| program segment size | C19CH | C192H | 7F52H | 7F52H |
| start address | 08003D4EH | 08003D4CH | 080055CDH | 080055CDH |
| data segment size | DC74H | DC74H | 4A9CH | 4A9CH |

(no file of the ND-500 back end or the front end was changed in the tree at that moment, so
this is the compiler of `313afc5`). The server's code has the real length now; the client's
is 10 bytes longer and its main program starts 2 bytes later.

Both domains were built again with that compiler and run once more on real SINTRAN, on a
fresh pack copy and a fresh boot: our server on the telnet terminal, our client on the
console, the script of section 5.5. The decoded screen text is the real pair's, line for
line with the clock time left out, with one more redraw of the header line where the clock
went from 09:34 to 09:35. The test `ndlink_chat` passes with it.

---

## 9. Not verified

- **No real ND-5000.** Everything "on real SINTRAN" is real system software on emulated
  machines.
- **The native host** was not tried when this section was written (it ran from 2026-10-12:
  section 13). All four sources went through `planc --emit c` with exit 0.
- **Most of the client.** Typed and seen: a line, `/help`, `/who`, `/list`, `/nick`,
  `/topic <text>`, `/exit`. Not typed: `/join`, `/leave`, `/tell`, `/map`, `/w`, `/close`,
  `/topic` alone, ctrl-W, function keys, paging back, a line longer than the input field,
  a second window, the configuration file the client can write, a refused name.
- **One client only**, user SYSTEM, one room, one machine. Two clients in a room, a client
  as another user, a second machine and the trunk port were not tried.
- **Terminal type 6 only** (DEC VT100, 80 columns).
- **Short runs:** each about three minutes. The server's history file and its one-second
  sleep were not looked at; no run went past a clock hour.
- **The server without a terminal** (section 5.6).
- **Which monitor calls are made, in which order, on real SINTRAN:** not recorded. The
  table of section 6 is what is linked in.
- The other six programs of section 1 (`CHAT-MON`, the tests, `CHATUI`, `KEYPROB`) were
  not linked or run for the ND-500.
- The real compile and the real link were done under nd500x only, not on the pack under
  real SINTRAN.

---

## 10. What stands between today and "runs without fault"

In the order it has to be done. "Owner" is the part that has to change.

**On real SINTRAN with an ND-5000 (emulated today):** no fault was seen. What is left is to
look further, not to repair something known.

1. Type the rest of the client's commands and run two clients against one server, real
   pair beside ours (section 9). *Owner: this document's lane; any fault found goes to the
   compiler back end with its source line.*
2. Find out how the server runs without a terminal on the ND-500 (section 5.6).
   *Owner: SINTRAN set-up; an open question of `PLAN.md`, "The end goal", point 3.*
3. A real ND-5000. *Owner: the machine's owner.*

**Under the standalone nd500x:**

4. XMSG for an ND-500 program: monitor calls 513B and 512B. Nothing of either program runs
   before this. *Owner: ndmonlib and nd500x (and the planned `ndlibxmsg`).*
5. The four stubs the client's own code refers to - 36B NoWaitSwitch, 66B InBufferSpace,
   267B TimeOut, 307B TerminalNoWait - and 267B for the server. *Owner: ndmonlib.*
6. What VTM refers to and is not validated: 104B (stub), 144B, 263B, 511B (in progress),
   and 71B, 72B, 214B for the client and `INTERF`. *Owner: ndmonlib.*
7. Then, and only then, it can be seen whether VTM finds its terminal table
   (`DDBTABLES-E`) and draws under nd500x. *Owner: nd500x and ndmonlib; not known today.*

**On the native host:**

8. **Done 2026-10-12:** the same XMSG as a library for native programs, `ndlibxmsg`
   (`docs/host/ndlibxmsg.md`).
9. **Done 2026-10-12:** the screen, written again on a VT100 model from the bytes of the real
   run (`src/planc/runtime/ndlibscreen`).
10. **Partly done:** the monitor calls the chat uses on the host (66B, 267B, 307B, 36B, 214B) have
    host handlers (`src/planc/runtime/planc_monx.c`, Q19); the other six of `BUGS.md` H1 are still refused.

**For the same bytes as the real chain (the requirement, not needed to run):**

11. The code of `CHAT` and `CHATSV`. **State after round seven of the ND-500 back end
    (2026-10-12): the object of `CHATSV` is the real compiler's, byte for byte** - program
    24 771 bytes, data 17 040 bytes; it is in `tests/bytes/MATCH`. The object of `CHAT` has
    the real data area and differs from the real program (17 399 bytes) in SIX
    instructions of four bytes each that ours has and the real object has not, and in
    nothing else: `W2 AND 377B` in front of the `JUMPG` of a CASE at 2146B and 2774B,
    `W1 AND 377B` behind the out-value of `MON1` at 4740B, 37137B and 37511B, and - new
    in round seven - `W1 AND 377B` in front of `CALL MON2` at 6215B (`carriageRet =: b;
    b MON2(dev)`: the real compiler passes the whole word as the BYTE in-value). All six
    are places where the real program can go wrong and ours follows the manual; the
    test `bytes_nd500` holds the object to exactly these places and fails on any other
    byte (`tests/bytes/OPEN`, the line of `CHAT`;
    `docs/be-nd500/byte-differences.md` 13.5 and 13.6). *Owner: the owner's decision
    whether any of the six is to be given up; nothing else is left for the ND-500 back
    end here.* **Round eight (2026-10-12): the other programs of section 1 are in
    `bytes_nd500` too.** `CHATLIB`, `CHATARR`, `CHATCTST`, `CHATKT`, `CHATTST`, `CHATVT`,
    `KEYPROB` and `SPLITA` are the real compiler's objects byte for byte; `CHATMON`
    (3102B), `CHATUI` (6060B) and `TESTUI` (6310B) each differ in ONE instruction, the
    same `W1 AND 377B` behind the out-value of `MON1`, a written difference, and in
    nothing else. The domain of the chat server from our whole chain is the real file
    (`domains_nd500`). `HELLOP`, `ECHOPL`, `ECHOSH`, `ECHOUD`, `FINGER` and `SPLITB` are
    not compiled by PLANC-500 G (written for PLANC-100, or with an error), so they have
    no real object to compare with. **Round nine (2026-10-12)** built the record forms of
    the ND-500 back end (`docs/be-nd500/byte-differences.md` section 15); every chat
    program is as it was after round eight - the same objects match and the same written
    differences stand at the same places (`bytes_nd500` holds them). **Round ten
    (2026-10-12)** built routines declared inside a routine and FOR without the loop
    instruction (section 16 there); every chat program is again as it was. **One finding
    of that round touches the chat programs and waits for the owner:** both real
    compilers read the limit of a FOR that is a data-element at every round
    (`W LOOPI i,n`), and ours does the same in every such loop of these programs; the
    manual has the limit worked out once at the start of the loop (RM 7146, 7148). A
    loop whose body changes its own limit so ends early (`BUGS.md` C15, probe
    `tests/oracle/be/FR06`). To follow the manual there would take the real bytes away
    from the loops with a call in their body.
12. Same bytes: link information. **Done for the linker (2026-10-12).** The whole domain
    of the server from our whole chain is the real file. The client's domain differs from
    the real one in 46 439 bytes, and every one of them follows from the six instructions
    of four bytes its object has more (`BUGS.md` C8): the 16 places of
    `tests/bytes/OPEN` (the six instructions and ten jump distances over them), every
    program address behind the first of them - in the code, in the data, in the values of
    the program symbols of the link information - and two numbers of the header, the start
    address (D8H: `08003D5CH` for `08003D4CH`, four of the six lie in front of it) and the
    program size (290H: `C1AAH` for `C192H`, 24 more). Nothing else: the test
    `domains_nd500` holds the client's open line to exactly those places
    (`tests/bytes/DOMAINS`, "[places: ...]"; `tests/bytes/domains_nd500.c`, "the exact
    places of an open domain") and fails on any other byte of the file. What is left is
    the six instructions themselves. *Owner: the ND-500 back end, and the owner's decision
    on the written differences.*

---

## 11a. The ND-100 (PLANC-100 F and the BRF linker): where the twelve sources stand

Measured 2026-10-13 (`BUGS.md` nd100 D23; the gate `e2e_nd100`). The real objects and
program files were made with `tools/oracle/planc100-oracle.sh` on a copy of the oracle's
pack, each program loaded as its build file says (`ORACLE_LIBS`; the `$INCLUDE` files
`XMP-B02:DEFS`, `XMP-B02:IMPT` and `SCREEN:SYMB` lie on that pack under SYSTEM), and are
kept in `tests/nd100-golden`.

| source | the real PLANC-100 F | ours (`planc --target 100`) |
|---|---|---|
| `CHATLIB` | 777 lines, 0 diagnostics | the real object word for word (1232 words) |
| `CHATARR` | 1069 lines, 0 diagnostics | the real object word for word (5724 words) |
| `CHATKT` | 948 lines, 0 diagnostics | the real object word for word |
| `CHATVT` | 1001 lines, 0 diagnostics | the real object word for word (6325 words) |
| `CHATSV` (server) | 8439 lines, 0 diagnostics | compiles (round eight); first difference: which word of 5LEAV an early RETURN in `histOpen` takes (D36) |
| `CHAT` (client) | 7087 lines, 0 diagnostics (the summary says `PARITY ERRORS`: the pack's `SCREEN:SYMB` has no parity bits - measured; with them the object is the same) | handlers and `MONITOR_CALL` are built; refused: an array declared inside a routine (D13) |
| `CHATMON` | 1801 lines, 0 diagnostics | compiles; differs, not all analysed (D37) |
| `CHATTST` | 870 lines, 0 diagnostics | compiles; differs, not analysed (D37) |
| `CHATUI` | 1164 lines, 0 diagnostics (`PARITY ERRORS`, as CHAT) | refused: an empty text as an argument (D13) |
| `KEYPROB` | 219 lines, 0 diagnostics (`PARITY ERRORS`, as CHAT) | refused: a relation with AND on a 32-bit value (D20) |
| `CHATCTST` | 193 lines, 0 diagnostics | refused: an array declared inside a routine as an argument (D13) |
| `CHATXMS` | 8 errors, then it never finishes | the same first message (a fragment) |

**The real chain loads both programs on that pack.** `CHAT`, `CHATARR`, `CHATLIB` with
`XMP-100-1-B02`, `INTRF1B`, `VTMR`, `VTMDATA`, `VTMARR`, `MON-CALL-1B-A00`,
`PLANC-1BANK-F00`: no undefined entry, one message `Redefinition. First applies
VTI4DDB` (the build file says it is harmless), `CHAT:PROG` of 108 544 bytes. `CHATSV`,
`CHATLIB` with `XMP-100-1-B02`, `MON-CALL-1B-A00`, `PLANC-1BANK-F00`: no undefined entry,
`CHATSV:PROG` of 51 200 bytes. From OUR objects neither is loaded yet: `CHAT` does not
compile, and `CHATSV`'s object is not the real one (D36), so its program file cannot be
the real one; the gate can load a program with libraries of its own (`"NAME%LIB1,LIB2"`,
`e2e_nd100.c`) once it matches. Nothing was run on the ND-100 side.

## 11b. The ND-100, round ten (2026-10-12)

Measured with `planc --target 100`, nd100-as, `aout2brf`, compared as loaded images
(`brf_same_image` of the gate, and a work-folder sweep of every golden object).

| source | ours |
|---|---|
| `CHATCTST` | the real object word for word. Twelve BYTES of the main program, passed as arguments and filled with `'text' =: bytes`; the order in which the real compiler places them is the hash of the name (`docs/be-nd100/data-patterns.md` 2.15) |
| `CHAT` (client) | compiles (it stopped at source line 3150 on `BYTES : scratch(0:3)` of `putNum` before); 25 969 words against the real 25 968; five places differed (`BUGS.md` nd100 D42, closed in round eleven: section 11c). The two CASE statements of `showStatus` are tables like the real object's (`docs/be-nd100/case-patterns.md`), both of 256 words |
| `CHATLIB` `CHATARR` `CHATKT` `CHATVT` `CHATSV` `CHATMON` `CHATTST` `CHATUI` `KEYPROB` | the real object (since round nine; section 11a has the older text); `CHATXMS` is a fragment |

What was needed for `CHAT`, each measured on PLANC-100 F first: arrays and BYTES declared in a
routine or in the main program (D13), CASE as a jump through a table (D41), `RADD SX DA` for
`a + v` with v in X, `RSUB ST DA` for `x - k` with the named constant k in T (loaded by a
SAT). In round ten nothing was loaded from OUR objects with the real BRF-LINKER for `CHAT`,
because its object was not the real one yet, and nothing of the chat was run on the ND-100;
both were done in round eleven (section 11c).

## 11c. The ND-100, round eleven (2026-10-12): `CHAT` is the real object, loaded, and run

All numbers are measured in this round: the object from `planc --target 100`, `nd100-as` and
`aout2brf`; the loads from the gate `e2e_nd100` (the real BRF-LINKER on a copy of the oracle's
pack); the runs from `nd100x` booting a COPY of `ND-PLANC.IMG` (`tools/oracle/chat100-run`).

**Compile and load.**

| | ours | the real chain |
|---|---|---|
| `CHAT` object | 25 968 words, every word the real one | the object in `tests/nd100-golden` |
| `CHAT:PROG`, loaded by the real BRF-LINKER from `CHAT`, `CHATARR`, `CHATLIB` with `XMP-100-1-B02`, `INTRF1B`, `VTMR`, `VTMDATA`, `VTMARR`, `MON-CALL-1B-A00` | 108 544 bytes, md5 5819a6d0c7660d626397139fd9d754ba | the same file, byte for byte |
| `CHATSV:PROG` | 51 200 bytes, md5 041d50be7f2e72b3fa5520e674c35abb | the same |
| `CHATCTST` loaded with `CHAT`, `CHATARR`, `CHATLIB` and the same libraries | 114 688 bytes, md5 5e09f69bd35526e938faf05c3e981bfe | the same (the real file was made by the real linker from the real objects; no build file of the NDInsight repository loads this test program) |

The loads are probes of the gate (`CHAT+CHATARR+CHATLIB%...%norun`,
`CHATCTST+CHAT+CHATARR+CHATLIB%...%norun`); `tests/nd100-golden/CHATCTST.PROG` is new. Six
sources are loaded this way now (the chat server, the monitor program, the test program, the user
interface, the key probe, the client) and the test program of the cache.

**Run on real SINTRAN.** `nd100x` 1.0.22 booting a copy of `ND-PLANC.IMG`, a telnet port of
my own, the console on `--pipe`. After the boot, as SYSTEM: `SINTRAN-SERVICE-PROGRAM`,
`START-XMSG` (`XROUT: XMSG version M00 (88.03.25) started`), `EXIT`, `SET-AVAILABLE`. No
swapper: these are ND-100 programs. The program files were put on user SYSTEM with `ndtool` as
`RCHAT`, `OCHAT`, `RCHATSV`, `OCHATSV` (R: the real chain, O: ours). The server on the telnet
terminal (`@RCHATSV`), the client on the console (`@RCHAT`), the script of section 5.5:
`hello world`, `/who`, a key, `/list`, a key, `/nick ANNA`, `second line`, `/topic the topic`,
`/exit`.

- The server prints `CHATSV: room open, port      4 command      5 trunk      6` and keeps running;
  ESC stops it with `USER BREAK AT   53210B`, for the real file and ours alike.
- The client asks `What is your terminal type?` the first time on the terminal (14 types
  listed), answered `6`; then `joining (LOBBY) as SYSTEM`, the frame, ` NDCHAT 2.1 `,
  `SYSTEM@D100`, `[1 LOBBY]`, `hello world` shown as `SYSTEM hello world`, the panels `who is here /
  SYSTEM` and `rooms / LOBBY(1)`, `SYSTEM is now ANNA`, `ANNA second line`, `topic: the topic`,
  `/exit` and SINTRAN's `@` again. The same words as the ND-500 pair of section 5.5.
- Four pairs in one boot: real server and real client (RR), ours and ours (OO), real server
  and our client (RO), our server and the real client (OR). Decoded console text of RR against
  each of the others, clock times made equal: as sets of lines 32 and 32 lines in RR, OO and OR
  (RO has 34); the lines that only one side has are the terminal's start-up sequence (printed
  once, in the first run) and a partly echoed `/` or `/topic the` that a redraw showed once
  more. The two files of each pair are byte for byte the same, so the equal text is no proof of
  the compiler: it is the proof that the ND-100 pair runs, and that our chain's files are the
  files.

The files of these runs (console and telnet streams, decoded text of the four pairs, the gate log)
are in `~/npc-nd100-r11-work` on the WSL side, not in the repository; the pack copy was deleted.

**Not done.** More than one client; a client from another machine (no link configured);
a long run; the chat on a real ND-100 or ND-5000. The ND-100 programs run as foreground programs
at a terminal; how the authors start the server in the background was not looked into (same as
section 5.6 for the ND-500).

## 11. Where the files of this measurement are

Outside the repository, in `~/npc-chat` on the WSL side:

- `real/` - the real compiler's four objects and listings, the real linker's two domains
  (`RCHAT.DOM`, `RCHATSV.DOM`), its two load maps (`*.link.log`), and the two domains
  `ndlink` made from the real objects (`NCHAT.DOM`, `NCHATSV.DOM`).
- `ours/` - our assembly text, objects, the two domains and the `ndlink -v` logs.
- `root/` - the private SINTRAN root for nd500x (a copy of the oracle's root with
  `XMP-500-B02.NRF` and `INTERF.NRF` added to SYSTEM, user CHAT).
- `run/` - what each of the six domains printed under nd500x, and the monitor call log.
- `sin/run1`, `sin/run2`, `sin/run3` - one pack copy per boot with its configuration, the
  whole console stream (`session.log`), the telnet streams (`tn-*.log`, `*.srv.log`), the
  console stream of each pair (`*.con`) and its decoded text (`*.dec`).
- `sin/*.sh`, `sin/tn.py`, `sin/decode.py` - the scripts that drove the machine.
- `scripts/` - every script of this measurement: the real compile and link, our build, the
  comparison, the scan for monitor call instructions, the pack copy, the boot and the pair
  runs.

Nothing was written into the owner's SINTRAN root or images. In the repository only the
files of the test were added (section 7).

## 12. The mixed run: the ND-500 client with the ND-100 server on one machine (2026-10-12)

The question: does XMSG connect an ND-500 program to an ND-100 program on the same machine, and
does the chat client compiled by ours for the ND-500 work against the chat server compiled by
ours for the ND-100? Measured, not assumed. The run is `tools/oracle/chat100-run/mixed-run.sh`
(prepare: `prep-mixed.sh`, `build-ours500.sh`; boot: `start-mixed.sh`; pairs: `pair100.sh`).

**What ran.** `nd100x` 1.0.22 with the emulated ND-5000, booting a COPY of `ND-PLANC.IMG`, the
console on `--pipe`, a telnet port of my own. After the boot, as SYSTEM: `ND`, `START-SWAPPER`,
`EXIT`, `SINTRAN-SERVICE-PROGRAM`, `START-XMSG` (`XROUT: XMSG version M00 (88.03.25) started`),
`EXIT`, `SET-AVAILABLE`. Four files were put on user SYSTEM with `ndtool`:

| name on the pack | what it is | md5 |
|---|---|---|
| `RCHAT:DOM` | ND-500 client from the real PLANC-500 G and the real ND Linker | de176f3c2ee74d988a88c22775a2d869 |
| `OCHAT:DOM` | ND-500 client from ours (`planc`, `nd500-as -L`, `ndlink`, the shared tree while the ND-500 worker had edits in it, own Debug build with sanitizers) | 39e81e33a24f854dd8c8c6501ae835de |
| `RCHATSV:PROG` | ND-100 server, `tests/nd100-golden/CHATSV.PROG` (the real BRF-LINKER) | 041d50be7f2e72b3fa5520e674c35abb |
| `OCHATSV:PROG` | ND-100 server loaded by the real BRF-LINKER from OUR objects (section 11c) | 041d50be7f2e72b3fa5520e674c35abb |

The last two are the same file byte for byte (section 11c), so "our server" and "the real
server" are one program here; the mixed pairs differ only in the client. `OCHAT.DOM` is not
the real domain: 46 439 bytes differ from `RCHAT.DOM`, the written differences of the client
(`PLAN.md` Q1, `BUGS.md` C8, `domains_nd500` holds them to 16 places) and whatever else the
tree of that hour had; this section does not compare those bytes, it runs the file.

The server on the telnet terminal (terminal 39) as `@RCHATSV` / `@OCHATSV`; the client on the
console as `ND RCHAT` / `ND OCHAT` (answered `6` to the terminal type question the first time).
The script of 5.5: `hello world`, `/who`, a key, `/list`, a key, `/nick ANNA`, `second line`,
`/topic the topic`, `/exit`.

**The control: the real ND-500 client with the real ND-100 server.** Yes, XMSG connects an
ND-500 program to an ND-100 program on the same machine. Nothing was configured in XMSG beyond
`START-XMSG`. Without the server the client prints `not in the room yet` for a typed line
(seen once, by mistake, when the server's telnet driver failed to start). With the server the
client showed, in the order written (shortened as in 5.5: screen positions, frame and repeated
redraws left out):

```
joining (LOBBY) as SYSTEM
 NDCHAT 2.1                    SYSTEM            [1 no room yet]
 NDCHAT 2.1                    SYSTEM@D100       [1 LOBBY]
LOBBY    1 here
09:37  SYSTEM        hello world
who is here / SYSTEM / -- any key closes this --
rooms / LOBBY(1) / -- any key closes this --
09:37  *             SYSTEM is now ANNA
09:37  ANNA          second line
09:37  *             topic: the topic
LOBBY # the topic    1 here
bye
```

then SINTRAN's `@`. That is the text of the ND-500 pair of 5.5 (real server and client both
on the ND-500) and of the ND-100 pair of 11c, line for line. The server printed
`CHATSV: room open, port      4 command      5 trunk      6` and, stopped with ESC,
`USER BREAK AT   53210B` (the same address as in 11c).

**The four pairs, one boot** (server first, then client): RR real and real, RO real server with
our client, OR our server with the real client, OO our server with our client. Decoded console
text of RR against each of the other three, clock times made equal, as sets of lines: 30 lines
in each of the four, and no line that only one side has. The only two things that differ are
the name typed after `ND` (RCHAT, OCHAT) and the terminal start-up sequence (`ESC <  ESC [?3l ...`
and the terminal type question), which the first run on a terminal prints and the later ones
do not. Line by line (not as sets) there is one more difference: the header block (`LOBBY`, `1
here`, the date and the clock, `/help for commands`) is redrawn once in a different place of
the stream between runs. Same bytes as a stream: two separate boots of this section gave identical console
files for all four pairs (md5 of RR a72c85ce..., RO 6d025d10..., OR 0b8021f9..., OO b5fa5db4...),
so the run is repeatable to the byte.

What this shows, and what not:

- Shown: an ND-500 client and an ND-100 server on the same ND-100/ND-5000 machine meet through
  XMSG, the client joins `LOBBY` (`SYSTEM@D100`), sends and receives lines, and the commands
  `/who`, `/list`, `/nick`, `/topic`, `/exit` work, for the real client and for ours.
- Shown: our ND-500 client file does what the real one does for this script, against the ND-100
  server.
- NOT shown: that our ND-100 server differs from the real one in any way (it is the same file);
  more than one client; the server in the background; a long run; the other commands (see
  `PLAN.md` phase 6 todo 1). Nothing failed, so no monitor call log was read.
- The emulator wrote 19 lines `MFbus: ND-5000 ... write-back OVERWRITES ...` to its error
  output in each boot, as in 5.6. Not looked into.

**The gate.** `mixed-run.sh RUNDIR PORT` repeats all of it (about 14 minutes, one boot) and exits
1 when the control lacks a word of the session or when RR and another pair differ in any line
but the two named above. The first version of its check did not strip the escape bytes of the
start-up line and called all three pairs different; the corrected check was run on the console
files of the last boot (all three pairs the same), not as a whole new boot. The files of the three
boots (the control alone, then two of the four pairs; console and telnet streams, decoded text) are in `~/npc-x-r1-work` on the WSL side, not in
the repository; the pack copies were deleted.

## 13. The host: both programs run (2026-10-12)

Measured, Debug build with `-fsanitize=address,undefined`; `docs/host/chat-on-host.md` has the
whole account. The server and the client, compiled by `planc --emit c` and linked with
`libplanc`, `ndlibxmsg` and (client) `ndlibscreen`, run together on the host with `ndxmsgd` as
the message system. The test `e2e_chat_host` runs the script of 5.5 and compares the client's
console stream with the stream of the real ND-500 client against the real ND-100 server (the
"C500" run of section 12; the file is `tests/host/chat/real-client-console.bin`):

- the server prints `CHATSV: room open, port      4 command      5 trunk      6`, as the real one;
- the client's stream is the same token for token (1410 real, 1408 host) except two cursor
  positions, `ESC [ 13 ; 25 H`, that the real VTM sent in the two places where the chat clears a
  panel (BUGS.md H7), the line ends (the host writes LF), and the date and clock;
- the first run on a terminal on SINTRAN asks for the terminal type; the host does not.

Still not done on the host: the client's other commands, two clients, a tty, a long run
(`docs/host/chat-on-host.md` section 5). The libraries are not the real ones (BUGS.md H6, H9).
