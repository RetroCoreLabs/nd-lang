# RT, ABORT, LIST-RT-DESCRIPTION and a MODE file into the RT LOADER - lane 2, 2026-12-06

Lane 2: SINTRAN III VSX/500 L on nd100x, console logged in as SYSTEM, run with
`tools/image/lane2-commands.sh`. No real ND hardware. Raw console bytes from each run's `session.log`.

| Run | Commands file | What it does |
|---|---|---|
| RTL3 | `tools/image/lane2-commands/RTL3.cmds` | `@MODE CHATRT,,` with ndchat's CHATRT:MODE (ndchat ee7fec4, `PLANC-1BANK-F00` changed to `PLANC-1BANK-I01`, the library on the pack), then LIST-RT-DESCRIPTION, ABORT, LIST-RT-DESCRIPTION of CHATSER |
| RTL4 | `tools/image/lane2-commands/RTL4.cmds` | CHATSER loaded by hand onto segment 134 (RING 2), then LIST-RT-DESCRIPTION before RT, RT, LIST-RT-DESCRIPTION, ABORT, LIST-RT-DESCRIPTION, RT NOSUCHRT |

Files given to the work user SYSTEM: CHATSV, CHATLIB, XMP-100-1-B02, MON-CALL-1B-A00, PLANC-1BANK-I01
(:BRF), and for RTL3 also CHAT-MON:PROG (from `NDCHAT-INSTALL-2026-09-02.img`) and CHATRT:MODE
(CR LF, even parity).

## 1. Unknown names

Bytes after the echo (the echo of a typed line ends CR LF):

- `RT NOSUCHRT` (RTL4): `\r\nILLEGAL PARAMETER\r\n\r\n`
- `ABORT CHATSER` before CHATSER existed (RTL3, the MODE file's first line): `\r\nILLEGAL PARAMETER\r\n\r\n`
- `LIST-RT-DESCRIPTION XYZ` (bak corpus third, line 08): the same.

## 2. RT and ABORT

- `RT CHATSER` (RTL3 inside MODE, RTL4 at the prompt): `\r\n`. In RTL4 CHATSER then wrote
  `CHATSV: room open, port      9 command     10 trunk     11` CR LF straight after the `@` prompt.
- `ABORT CHATSER` while CHATSER waited in the time queue (RTL3, RTL4): `\r\n`.
- ABORT of a passive program was not tried.

## 3. LIST-RT-DESCRIPTION

Never started (RTL4, after EXIT-LOADER), the whole text after the echo:

```
\r\n
PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....\r\n
\r\n
       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY \r\n
INITIAL  :    134B      0B            1B   1B   2      75B\r\n
ACTUAL   :      0B      0B            0B   0B   0      75B\r\n
\r\n
START ADDRESS:  41102B\r\n
ND-100 CPU TIME USED:    0 BASIC TIME UNITS\r\n
\r\n
   P      X      T      A      D      L      S      B      \r\n
 000000 000000 000000 000000 000000 000000 000000 000000\r\n
\r\n
```

After RT (RTL4): the first line is `IN TIME QUEUE, TIME LEFT:    15 BASIC TIME UNITS`, the state line
`PASSIVE    ........  ......  RTWT  ....  .....  TMOUT  .....  .....`, ACTUAL as INITIAL, registers
`053210 052512 000343 002260 052013 153267 000100 002451`.

After ABORT (RTL4): the state line back to all dots, `START ADDRESS:  41102B   LAST STARTED:     1 SECS`,
the registers kept from before.

Inside MODE right after RT (RTL3): `ACTIVE     I/O-WAIT  ......` and so on,
`LAST STARTED:    22 BASIC TIME UNITS`, `ND-100 CPU TIME USED:    1 BASIC TIME UNIT` (singular for 1), and
after the registers `RESERVED   DATAFIELDS  LOGICAL UNIT        FIRST WAITING` /
`               42777B     516B  INPUT      `. RTL3 put CHATSER on segment 132B.

## 4. A MODE file into the RT LOADER (RTL3)

The MODE file's lines go to the loader as its input, one line each, prompt `*` then the line:

- an `@` command line is echoed `LINE` CR CR LF (as for any MODE line);
- a loader command or an answer to a loader question is echoed `LINE` CR LF;
- the `Y` line after the first LOAD was taken as a loader command and printed nothing (`*Y` CR LF, then
  `*`); the loader asked no question there;
- RELEASE-SEGMENT 2529 of a segment not there: CR LF `SEGMENT NAME NOT DEFINED` CR LF;
- NEW-SEGMENT 2529,2,,, gave `NEW SEGMENT NO:   132`;
- the CHANGE-RT-DESCRIPTION answers, blank ones included, were taken from the file:
  `RT-PROGRAM: CHATSER`, `PRIORITY: 75`, `SEGMENT ONE: 2529`, `SEGMENT TWO: `, ... `ALTERNATIVE PAGE TABLE: `;
- EXIT-LOADER: CR LF, then the job's next `@` line.

The whole job ran through to CHAT-MON's EXIT; CHAT-MON (SET-NAME FJELL, START-TRUNK 102, 103,
LIST-TRUNKS) answered `this machine is now FJELL`, `trunk added` twice and two `unknown` trunks.

## 5. Command names in the RT LOADER (RTL5)

`tools/image/lane2-commands/RTL5.cmds`, no files. Bytes after the loader's start text, each line typed
after the `*` prompt and echoed with CR LF:

```
*Y\r\n*N\r\nAMBIGUOUS COMMAND\r\n*YES\r\n*W\r\nAMBIGUOUS COMMAND\r\n*E\r\nAMBIGUOUS COMMAND\r\n
*L\r\nAMBIGUOUS COMMAND\r\n*Q\r\nNO SUCH COMMAND\r\n*Z\r\nNO SUCH COMMAND\r\n*WRITE-L\r\nSEGMENT: 
```

`Y` and `YES` print nothing. The only command in the manual's list that starts with Y is YES, and the
manual says a YES with no question open is ignored (ND-60.051.8, YES). `N`, `W`, `E` and `L` start
several commands, `Q` and `Z` none. `WRITE-L` starts only WRITE-LOAD-ADDRESS, which asked `SEGMENT:`.
The tool then typed EXIT-LOADER as the answer: CR LF `ILLEGAL PARAMETER TYPE` CR LF. Not tried: a
shortened name with a hyphen that would match otherwise part by part (WR-LO), or YES with text after it.
