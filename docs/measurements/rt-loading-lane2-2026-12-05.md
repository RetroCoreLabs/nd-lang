# RT loading on lane 2: RT-LOADER, RT, LIST-RT-DESCRIPTION, ABORT, CHAT-MON, and device 1 in an RT program (2026-12-05)

Lane 2: SINTRAN III VSX/500 L on nd100x with its ND-5000, a private copy of `ND5000.IMG`, logged in as
SYSTEM on the console (terminal 1). Run by Claude for the owner with `tools/image/lane2-commands.sh`
(ND_WORK_USER=SYSTEM). No real ND hardware. Three runs; each line typed and its answer are in the
transcripts below, cut to what was typed and printed.

Files put on the pack (SYSTEM): `CHATSV:BRF`, `CHATLIB:BRF`, `CHAT-MON:PROG` from the install floppy
NDInsight `SINTRAN/XMSG/dist/NDCHAT-INSTALL-2026-09-02.img`; `XMP-100-1-B02:BRF` from NDInsight
`Installation/Software/ND-10609/files/`; `MON-CALL-1B-A00:BRF`, `MON-CALL-NAMES-A:DATA` and
**`PLANC-1BANK-I01:BRF`** from the ND archive (`c3/2024/x/`). CHATRT:MODE names `PLANC-1BANK-F00`; no
F00 was found on the pack or in the archive, so I01 was loaded in its place - a difference from the
install file. The probes `tools/image/nd100-probes/DEV1A.MAC` and `DEV1B.MAC` were assembled on the
pack with FMAC-1408D (no diagnostics).

Sources for what the commands are: SINTRAN III Real Time Loader ND-60.051.8 (NDInsight
`Reference-Manuals/`), NDInsight `Developer/Languages/Application/PLANC-RT-AND-REENTRANT-PROGRAMS.md`
(the D100 install of CHATSER, 2026-08-18).

## 1. Run 1 - the lines of CHATRT:MODE as written

```
@LIST-RT-DESCRIPTION CHATSER          -> ILLEGAL PARAMETER         (no such RT program yet)
@ABORT CHATSER                        -> ILLEGAL PARAMETER
@RT-LOADER                            -> REAL TIME LOADER,  SINTRAN III VSX - L
                                         *                          (the loader's prompt)
*HELP                                 -> COMMAND:                   (HELP asks which command;
                                         the next line, RELEASE-SEGMENT 2529, was taken as its answer:
                                         NO SUCH FILE NAME / PARAMETER NO.  2 IS ILLEGAL)
*NEW-SEGMENT 2529,2,,,                -> NEW SEGMENT NO:   132
*LOAD CHATSV,2529,                    -> NO PRIORITY IN:  CHATSER
*Y                                    -> *                          (no answer)
*LOAD CHATLIB,2529,                   -> *
*LOAD XMP-100-1-B02,2529,             -> *
*LOAD MON-CALL-1B-A00,2529,           -> *
*LOAD PLANC-1BANK-I01,2529,           -> *
*END-LOAD                             -> *
*CHANGE-RT-DESCRIPTION
 RT-PROGRAM: CHATSER
 PRIORITY: 75
 SEGMENT ONE: 2529
 SEGMENT TWO:                         (blank)
 START ADDRESS:                       (blank)
 RING:                                (blank)
 INITIAL PAGE TABLE: 2
 ALTERNATIVE PAGE TABLE:              (blank)  -> *
*RELEASE-SEGMENT 2530                 -> SEGMENT NOT USED
*NEW-SEGMENT 2530,2,,,                -> *                          (no NEW SEGMENT NO line)
*LOAD DEV1A,2530,                     -> *
*END-LOAD                             -> *
*CHANGE-RT-DESCRIPTION  DEV1A ...     -> NO SUCH RT-PROGRAM NAME    (a MAC BRF makes no RT program)
*EXIT-LOADER                          -> @
@LIST-RT-DESCRIPTION CHATSER
PASSIVE    ........  ......  ....  ....  .....  .....  .....  .....
       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY
INITIAL  :    132B      0B            2B   1B   2      75B
ACTUAL   :      0B      0B            0B   0B   0      75B
START ADDRESS:  41102B
ND-100 CPU TIME USED:    0 BASIC TIME UNITS
   P      X      T      A      D      L      S      B
 000000 000000 000000 000000 000000 000000 000000 000000
@RT CHATSER                           -> @ then, on the console:
ERROR   * 15B:15B * 1988-12-16 09:36:37 * CHATSER.41102B
          SINTRAN III Runtime System
          Page fault for non-demand
          Page number...........220B
@LIST-RT-DESCRIPTION CHATSER          -> PASSIVE, ACTUAL 132B 0B 2B 1B 2 75B, LAST STARTED: 3 SECS,
                                         P 041102, the other registers 0
@ABORT CHATSER                        -> @                          (no text)
```

What run 1 shows:

- **CHANGE-RT-DESCRIPTION asks eight questions in this order:** RT-PROGRAM, PRIORITY, SEGMENT ONE,
  SEGMENT TWO, START ADDRESS, RING, INITIAL PAGE TABLE, ALTERNATIVE PAGE TABLE. CHATRT:MODE has three
  blank lines after the segment, so **its `2` is the answer to INITIAL PAGE TABLE, not to RING**:
  LIST-RT-DESCRIPTION shows NPIT 2B and RING 2 (RING left blank also gave 2). Its own comment and the
  D100 install say "ring 2".
- **PRIORITY is read in octal:** 75 typed, 75B shown.
- NEW-SEGMENT with 2529 (not an octal number) gave segment 132B; LIST-RT-DESCRIPTION shows 132B.
  What NEW-SEGMENT does with its first parameter is not settled by this run.
- `LOAD` of the PLANC BRF makes the RT program and names it (`NO PRIORITY IN:  CHATSER`); a MAC BRF
  makes none (`NO SUCH RT-PROGRAM NAME`).
- CHATSER loaded this way **died at its start**: "Page fault for non-demand", page 220B.

## 2. Run 2 - prompts the first run did not show

Lines typed in the wrong place, kept because the answers are the machine's:

```
*LIST-FREE-SEGMENTS                   -> OUTPUT FILE:
*DECLARE-PROGRAM DEV1A                -> RT-DESCRIPTION ADDRESS:
*WRITE-PROGRAMS                       -> OUTPUT FILE:
*WRITE-REFERENCES                     -> OUTPUT FILE:
*END-LOAD                             -> WARNING;  ALLOCATING AN EMPTY SEGMENT!   (nothing loaded)
*CHANGE-RT-DESCRIPTION ...            -> THIS COMMAND IS NOT ALLOWED NOW         (before END-LOAD)
*LIST-FREE-RT-DESCRIPTIONS given as an OUTPUT FILE answer -> TOO LONG PARAMETER / PARAMETER NO.  1 IS ILLEGAL
*a command name given as an OUTPUT FILE answer           -> NO SUCH FILE NAME / PARAMETER NO.  1 IS ILLEGAL
*LIST-RT-DESCRIPTION / RT inside the loader               -> NO SUCH COMMAND
```

## 3. Run 3 - every prompt answered on its own line

```
*NEW-SEGMENT 132,2,,,                 -> *
*DECLARE-PROGRAM DEV1A
 RT-DESCRIPTION ADDRESS:              (blank)  -> *
*LOAD DEV1A,132,                      -> *
*END-LOAD                             -> *
*CHANGE-RT-DESCRIPTION  DEV1A / 50 / 132 / blank / blank / RING 2 / blank / blank -> *
   (the same for DEV1B on 133)
*NEW-SEGMENT 134,2,,,                 -> *
*LOAD CHATSV,134,                     -> NO PRIORITY IN:  CHATSER
*LOAD CHATLIB,134,  XMP-100-1-B02,134,  MON-CALL-1B-A00,134,  PLANC-1BANK-I01,134,   -> * each
*WRITE-REFERENCES
 OUTPUT FILE: TERMINAL                -> *                          (nothing listed: nothing unresolved)
*END-LOAD                             -> *
*CHANGE-RT-DESCRIPTION  CHATSER / 75 / 134 / blank / blank / RING 2 / blank / blank -> *
*WRITE-PROGRAMS
 OUTPUT FILE: TERMINAL                -> one line per RT program: name, RT description address,
                                         two numbers; the last lines:
 DEV1A    15123   132     0
 DEV1B    15151   133     0
 CHATSER  15177   134     0
*EXIT-LOADER                          -> @
@LIST-RT-DESCRIPTION DEV1A            -> PASSIVE, INITIAL 132B 0B 1B 1B 2 50B, ACTUAL 0B 0B 0B 0B 0 50B,
                                         START ADDRESS: 0B
@RT DEV1A                             -> see section 4
@ABORT DEV1A                          -> @   (it had ended; LIST-RT-DESCRIPTION unchanged)
@RT CHATSER                           -> @CHATSV: room open, port      9 command     10 trunk     11
@LIST-RT-DESCRIPTION CHATSER
IN TIME QUEUE, TIME LEFT:    18 BASIC TIME UNITS
PASSIVE    ........  ......  RTWT  ....  .....  TMOUT  .....  .....
       SEGMENTS 1  AND  2    REENT  NPIT APIT RING PRIORITY
INITIAL  :    134B      0B            1B   1B   2      75B
ACTUAL   :    134B      0B            1B   1B   2      75B
START ADDRESS:  41102B
ND-100 CPU TIME USED:    1 BASIC TIME UNIT
   P      X      T      A      D      L      S      B
 053210 052512 000343 002260 052013 153267 000100 002451
@CHAT-MON                             -> CHAT-MON - type ? for commands
C-M: SET-NAME FJELL                   -> this machine is now FJELL
C-M: START-TRUNK 102                  -> trunk added
C-M: LIST-TRUNKS                      -> 102                    unknown
C-M: STATUS                           -> SEATS 0/16  build S02-1340  default 200  disk 0KB  empty 3 bounce 0
                                         relay 0 fwd 0 fwdbad 0 dupe 0 refuse 0
C-M: EXIT                             -> @
@ABORT CHATSER                        -> @   (no text)
@LIST-RT-DESCRIPTION CHATSER          -> PASSIVE, ACTUAL 134B 0B 1B 1B 2 75B, LAST STARTED: 1 SECS,
                                         ND-100 CPU TIME USED: 2 BASIC TIME UNITS, the registers as above
```

What run 3 shows:

- With RING 2 given at the RING prompt and INITIAL PAGE TABLE blank (NPIT 1B, as on D100), CHATSER
  **started and waits** (IN TIME QUEUE, RTWT, TMOUT), printing its start line on the console. Run 1
  differed in NPIT (2B) and in the segment (132B, from the 2529 lines) and died with a page fault.
  That NPIT 2 is the cause is not shown by these two runs alone.
- A MAC program becomes an RT program with `DECLARE-PROGRAM` before its `LOAD`; START ADDRESS left
  blank gave 0B, and the program ran from there (the probes start at their first word).
- `ABORT` of a running RT program answers nothing and leaves it PASSIVE.

## 4. Device 1 in an RT program (DEV1A, DEV1B)

The console (terminal 1) was logged in as SYSTEM at the @ prompt while both ran. Each prints, on
device 1, the return (S skip, N P+1) and A of each call; DEV1B first the A of its two 122B calls.

```
@RT DEV1A
@A
S 000101 N 000005
@RT DEV1B
@B
177777 177777 S 000102 N 000005
```

- **Without a reservation, OUTBT (2B) to device 1 writes to the console**: the `A` came out after the
  `@`, skip return, A kept (101B). INBT (1B) from device 1 took the error return at once with A 5:
  "Device not reserved" (Monitor Calls, NDInsight `Developer/MON/Monitor Calls.md` line 22741).
- **RESRV (122B) of device 1, output part and input part, wait flag 1, gave -1 both times** with the
  console logged in (the same answer as a background program's MONOV, `terminal-numbers-2026-12-02.md`
  section 9). After it OUTBT still wrote (`B`, skip, A 102B) and INBT still gave error 5.
- Both programs ended by themselves at their MON 0 (PASSIVE, LAST STARTED 3 SECS).
- Not measured: the same with nobody logged in on the console (whether 122B then gives 0 and INBT
  reads); an RT program's output to device 1 when the console is in a running program.

Transcripts: the three runs' console text was read from the lane-2 session (`transcript.txt` of each
OUT-DIR); they were not kept in the repository.
