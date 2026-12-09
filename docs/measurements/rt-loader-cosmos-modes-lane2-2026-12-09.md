# The RT LOADER lines of the COSMOS MODE files - lane 2, 2026-12-09

Lane 2: SINTRAN III VSX/500 L on nd100x, console logged in as SYSTEM, run with
`tools/image/lane2-commands.sh` and `tools/image/lane2-commands/RTM1.cmds`. No real ND hardware.
The pack: a private copy of the nd100x repository's ND5000.IMG with user COSMOS-BASIC added
(`ndtool --useradd COSMOS-BASIC 6000`) holding COS-COSP-VSX-E02:BPUN, COS-FSART-E02:BPUN,
COS-XFTRA-E02:PROG and COS-FAU-VSX-E03:BPUN (the files of the sintranx test root, put as they are).

The lines are those of COS-COSP-VSX-E02:MODE, COS-FSART-E02:MODE, COS-XFTRA-E02:MODE and
COS-FAU-VSX-E03:MODE, typed by hand at the `*` prompt, not run as a job. Every byte below is from the
run's raw console log (parity bit masked). The echo of a typed line ends CR LF and is not shown; what
is shown is what followed it.

## 1. Answers

| Line typed | Answer after the echo |
|---|---|
| (empty) | `*` |
| `CLEAR-SEGMENT NOSUCHSG` | `\r\nILLEGAL PARAMETER TYPE\r\n*` |
| `DELETE-PROGRAM NOSUCHRT` | `\r\nILLEGAL PARAMETER TYPE\r\n*` |
| `CHANGE-RT-DESCRIPTION COSPO,,0,,,,,,,` (COSPO is on the pack) | `*` |
| `CLEAR-SEGMENT COSPOOL` (no such segment) | `\r\nSEGMENT NAME NOT DEFINED\r\n*` |
| `SET-PAGE-TABLE 1` | `*` |
| `NEW-SEGMENT COSPOOL,2,DM,,,,,,,` | `NEW SEGMENT NO:   132\r\n*` |
| `READ-BINARY (COSMOS-BASIC)COS-COSP-VSX-E02,COSPOOL,,,` | `*` |
| `END-LOAD` | `*` |
| `WRITE-SEGMENT COSPOOL,,,,` | the table of section 2 |
| `CHANGE-RT-DESCRIPTION COSPO,,COSPOOL,,,,,,,,` | `*` |
| `DELETE-PROGRAM FSART` (not there) | `\r\nNO SUCH RT-PROGRAM NAME\r\n*` |
| `CLEAR-SEGMENT FSASG` (not there) | `\r\nSEGMENT NAME NOT DEFINED\r\n*` |
| `NEW-SEGMENT FSASG,,DM,,,,,` | `NEW SEGMENT NO:   133\r\n*` |
| `READ-BINARY (COSMOS-BASIC)COS-FSART-E02 FSASG,,,` | `*` |
| `END-LOAD` | `*` |
| `DECLARE-PROGRAM FSART,,,` | `*` |
| `CHANGE-RT-DESCRIPTION FSART 40 FSASG 0 0,,,,` | `*` |
| `END-LOAD` (no load operation open) | `*` |
| `CLEAR-SEGMENT XFTRAD` (not there) | `\r\nSEGMENT NAME NOT DEFINED\r\n*` |
| `YES` | `*` |
| `NEW-SEGMENT XFTRAD,2,,,,,,,,,,,,,,,` | `NEW SEGMENT NO:   134\r\n*` |
| `READ-PROGFILE (COSMOS-BASIC)COS-XFTRA-E02,,,,,` | `*` |
| `END-LOAD` | `*` |
| `DECLARE-PROGRAM XFTRAD,,` | `*` |
| `CHANGE-RT-DESCRIPTION XFTRAD 30 XFTRAD,,0,,,,,,` | `*` |
| `WRITE-SEGMENT FSASG,,,,` | the table of section 2 |
| `WRITE-PROGRAMS`, `TERMINAL` | the list; it had `XFTRAD 15151 134 0`, `COSPO 13547 132 0`, `FSART 15123 133 0` |
| `DELETE-PROGRAM FSART` (there) | `*` |
| `CLEAR-SEGMENT FSASG` (no RT program on it) | `*` |
| `YES` | `*` |
| `CLEAR-SEGMENT XFTRAD` (XFTRAD on it) | `\r\nRT-PROGRAMS ON SEGMENT:\r\n\r\n XFTRAD \r\n\r\nDELETING THIS RT-PROGRAM(S)? ` |
| `YES` | `*` |
| `CLEAR-SEGMENT COSPOOL` (COSPO on it) | `\r\nRT-PROGRAMS ON SEGMENT:\r\n\r\n COSPO  \r\n\r\nDELETING THIS RT-PROGRAM(S)? ` |
| `NO` | `*` |
| `EXIT-LOADER` | `\r\n@` |

After the loader: `LIST-RT-DESCRIPTION XFTRAD` answered `\r\nILLEGAL PARAMETER\r\n\r\n@` (deleted by the
YES). `LIST-RT-DESCRIPTION COSPO` showed it still there: INITIAL 132B 0B, NPIT 12B, APIT 7B, RING 2,
PRIORITY 54B; ACTUAL 0B 0B 1B 1B 2 54B; START ADDRESS 54760B.

A second RT-LOADER:

| Line typed | Answer after the echo |
|---|---|
| `READ-BINARY (COSMOS-BASIC)NOSUCHF,22` | `\r\nNO SUCH FILE NAME\r\n\r\nPARAMETER NO.  1 IS ILLEGAL\r\n*` |
| `RT-LOADER` | `NO SUCH COMMAND\r\n*` - the loader had gone on |
| `READ-BINARY (COSMOS-BASIC)COS-FAU-VSX-E:BPUN 22` | `\r\nCHANGING EXISTING SEGMENT? ` |
| (empty) | `\r\nCHANGING EXISTING SEGMENT? ` |
| `RT-LOADER` | `\r\nCHANGING EXISTING SEGMENT? ` |
| `READ-BINARY (COSMOS-BASIC)COS-FAU-VSX-E:BPUN 22` | `\r\nCHANGING EXISTING SEGMENT? ` |
| `Y` | `*` |
| `END-LOAD` | `*` |
| `EXIT-LOADER` | `\r\n@` |

So, typed by hand outside a job: PARAMETER NO. 1 IS ILLEGAL from READ-BINARY does not end the loader, and
an answer to CHANGING EXISTING SEGMENT? other than Y does not end it either: the question is asked again.
What READ-BINARY does with a missing file inside a job was not measured (LOAD inside a job ended the
loader, `rt-start-lane2-2026-12-06.md` run RTL6).

Parameters are split by spaces as by commas: `FSART 40 FSASG 0 0,,,,` set FSART to priority 40B on
FSASG (WRITE-PROGRAMS `FSART 15123 133 0`), and `COS-FSART-E02 FSASG,,,` loaded onto FSASG.

The two 8-character names NOSUCHSG and NOSUCHRT gave ILLEGAL PARAMETER TYPE where 7-character names not
there gave SEGMENT NAME NOT DEFINED and NO SUCH RT-PROGRAM NAME. That the length is the reason was not
checked.

## 2. WRITE-SEGMENTS

```
\r\n\r\n
  SEG.  SEG.    LOWER  UPPER  MASS  SEG. RING PIT SEG.  SEG.\r\n
  NO.   NAME    ADDR.  ADDR.  ADDR. FILE          PROT  TYPE\r\n
\r\n
   132 COSPOOL      0  43777 17763    0    2   1  RFW   DEMAND\r\n
*
```

and for FSASG `   133 FSASG        0 101777 20005    0    0   1  RFW   DEMAND`. MASS ADDR. is the
segment's place in SINTRAN III's segment file.

## 3. The files

Checked byte for byte with a script on the files of the run:

- The three BPUN files are one text part (parity set, ending at the first `!`), then one binary block:
  address, word count, the words, and the sum of the words modulo 2^16, big-endian, with nothing after
  the sum. COS-COSP-VSX-E02: address 0, count 44000B, sum 2140B. COS-FSART-E02: address 0, count
  100122B, sum 26033B. COS-FAU-VSX-E03: address 26000B, count 130000B, sum 117036B. Each sum matched.
- WRITE-SEGMENTS' UPPER ADDR. is the block's last word rounded up to the end of its 1K-word page:
  COSPOOL 43777B (count 44000B from 0), FSASG 101777B (last word 100121B).
- COS-XFTRA-E02:PROG is one bank: header words 2 to 6 are 0, 77000B, 177777B, 0, 177777B; Bank 1 is
  0 to 77000B and the file (65026 bytes) ends with its last word.
