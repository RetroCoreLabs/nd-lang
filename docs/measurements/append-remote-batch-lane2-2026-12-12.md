# APPEND-REMOTE-BATCH between two lane-2 SINTRANs (2026-12-12)

What COSMOS File Transfer's APPEND-REMOTE-BATCH sends between two SINTRAN L07 machines on nd100x
(A = system 100 LANEA, B = system 200 LANEB, HDLC over TCP through a logging relay), and what B needs
before it answers. Script: `tools/image/lane2-rbatch.sh WORKDIR [WAIT_SECONDS]`.

**State: the job ran on B in run rb6 (2026-12-13).** What made it run: B's XFTRAD was given its remote
batch device with `LOOK S XFTRAD` / `61465/1241` as COSMOS's MODE file does (item 4 below). Run rb5, the same
in every other step and without the LOOK, got status 25h, `No remote batch service available here`.

## Set-up

Both packs: nd100x `ND5000.IMG`, B set to CPU 200. Put on both with ndtool: `(SYSTEM)RBA:BATC` on A /
`(SYSTEM)RBB:BATC` on B (`@ENTER SYSTEM,,,` CR `@CREATE-FILE RBx-RAN:DATA,0` CR `@LOGOUT` CR ESC ESC,
even parity), `(SYSTEM)COS-FILE-TRA-E02:PROG` and `(SYSTEM)COS-XFTRA-E02:PROG` (from the sintranx test
root). XMSG-COMMAND as `lane2-drop.sh` MSG=1 (local system, remote names, START-LINK, friend system), then
START-TADADM on both.

## What B needs

1. **The `*XFTRA` server.** APPEND-REMOTE-BATCH is a command of the File Transfer program, not of SINTRAN
   (ND-60.163.4, "The APPEND-REMOTE-BATCH command"); at the @ prompt `APPEND-REMOTE LANEB,(SYSTEM)RBA:BATC`
   answered `NO SUCH FILE NAME` with no frame on the line (run rb1). XFTRAD is not in this image: `ABORT XFTRAD`
   and `RT XFTRAD` answer `ILLEGAL PARAMETER`. Without it B's XROUT does not know the name: A printed
   `*** Error in accessing: LANEB(SYSTEM).(SYSTEM)RBA:BATC` / `XMSG Routing/Naming error: Unknown name (of server
   or system)` (run rb2). The script loads it as COSMOS's `COS-XFTRA-E02:MODE` does (RT-LOADER: CLEAR-SEGMENT,
   NEW-SEGMENT XFTRAD,2, READ-PROGFILE, END-LOAD, DECLARE-PROGRAM, CHANGE-RT-DESCRIPTION XFTRAD 30), then
   `RT XFTRAD`; READ-PROGFILE and END-LOAD answered `*` on both sides and `RT XFTRAD` gave `@` on B (run rb3;
   the other loader lines were not read one by one).
2. **Batch process 2 running.** `COS-XFTRA-E02:MODE` sets XFTRAD's remote batch device, the word at 61465B, to
   1241 and says `0=no batch, 1237=batch 1, 1241=batch 2`. After a boot this pack has batch 1 IDLE and 2-5
   PASSIVE; one `BATCH` on B gave `BATCH NUMBER = 2` and LIST-BATCH-PROCESS `2 IDLE, NO USER LOGGED IN` (rb3).
   That a job goes nowhere while process 2 is PASSIVE is NOT MEASURED: rb6 had process 2 IDLE.
3. **The input file on B.** The input file is read on B, not sent from A: with `(SYSTEM)RBA:BATC` (on A only)
   B's answer was status 16h with parameter 46 (`NO SUCH FILE NAME`); A printed `Sintran file system error:` /
   `NO SUCH FILE NAME` (rb3).

4. **XFTRAD's remote batch device set.** `COS-XFTRA-E02:MODE` (COSMOS-BASIC in the sintranx test root) ends
   with `@CC Remote batch logical device at address 61465:` / `@CC 0=no batch, 1237=batch 1, 1241=batch 2,
   etc.` / `@CC Timeoutvalue at address 61641 (in seconds, octal value)` / `@LOOK S XFTRAD` / `61465/1241` /
   `61641/1130` / `.`. On B in rb6 LOOK printed `READY:`, `61465/ 000000 1241`, ` 044133`, `61641/ 000074
   1130`, ` 170474`, `.`, `-END`: the word was 0 after the load (no batch) and the time-out 74B (60 s).
   rb5 had no LOOK, and B answered A's letter with status 25h and no parameter (frames below); A printed
   `*** Error in accessing: LANEB(SYSTEM).(SYSTEM)RBB:BATC` / `XMSG Routing/Naming error: No remote batch
   service available here`.

## Run rb6: the job ran (2026-12-13)

Set-up as above with the LOOK on B before `RT XFTRAD`; then `BATCH` on B (`BATCH NUMBER = 2`, LIST-BATCH-PROCESS
`1 IDLE`, `2 IDLE`, `3`-`5 PASSIVE`), `CREATE-FILE RBOUT:SYMB,0` on B, and on A in COS-FILE-TRA-E02:
`APPEND-REMOTE-BATCH`, `Batch system and user name?` `LANEB(SYSTEM)`, `Input file?` `(SYSTEM)RBB:BATC`,
`Output file?` `RBOUT:SYMB`, and A printed `OK`. Every frame after the command, from relay.log:

```
318.330 A>B 09 00  21 13 00 19 00C8 0064 FFFF 0001 DDA6        19h reachability ask
318.430 B>A 09 20  21 13 00 13 0064 00C8 FFFF 0001 DDAC        13h answer
318.532 A>B 09 22  21 13 00 0E 00C8 0064 0000 0080 DD32        0Eh, Flags1 0000
                   21 00 86 E4 | 00C8 0000 | 0064 05E6 | 0080   to 200 port 0 (XROUT), from 100 port 05E6
                   01 41 0048 FF 06 "*XFTRA" FE 05 "LANEB" 00 F4 06 "SYSTEM" 0D 02 0000
                   F8 10 "(SYSTEM)RBB:BATC" F7 04 "SYMB" 0A 02 0400 0B 02 0003 F0 0A "RBOUT:SYMB"
318.633 B>A 09 42  21 13 00 03 0064 00C8 0000 0001 DDBC        03h, ACK of the letter
318.733 B>A 09 44  21 13 00 0E 0064 00C8 0000 0080 DD32        0Eh, the reply
                   21 00 86 84 | 0064 05E6 | 00C8 059F | 0080   to A's port 05E6, from B's port 059F
                   01 00 0000 FF 06 82 A0 "RBB'" 00 00 00 00 00 00 00 00 00 00 00 00 "BATC" 00 5C 00 5C
                   04 F7 00 08 02 40 00 00 00 5C 00 02 00 02 BB 1A 18 F1 9B 20 99 26 BB 1A 18 F1
                   00 00 00 01 00 00 00 36 40 00 46 B0         (then the HDLC check D8 04)
318.733 A>B 09 41                                              LAPB RR
318.833 A>B 09 64  21 13 00 03 00C8 0064 0000 0001 DDBC        03h, ACK of the reply
        A>B 09 66  21 13 00 0E 00C8 0064 0001 0006 DDAB        0Eh, Flags1 0001
                   21 00 82 84 | 00C8 059F | 0064 05E6 | 0006   to B's port 059F
                   00 43 00 00 00 36
318.934 B>A 09 86  21 13 00 07 0064 00C8 0001 FFED DDCA        07h, error FFED = XEIMA (-19), for Flags1 0001
319.034 A>B 09 81                                              LAPB RR
```

- The reply has status 00 (accepted), the form the xmsg-decode skill gives as success
  (`01 00 0000 FF 06 9000 ...`); the bytes after `FF 06` differ from the skill's (82A0 here, 9000 there) and
  were not decoded.
- A's next message goes to the port the reply came from (059F) and gets XEIMA, invalid magic: that port was no
  longer open. A printed `OK` all the same. The skill notes an XEIMA ending of the same kind in its capture
  `ETH-BATCH-SUCCESS-2026-08-09`. What A's 6-byte message `00 43 00 00 00 36` is was not read.
- **The job ran on B.** Taken off B's pack copy after the run with ndtool: `(SYSTEM)RBB-RAN:DATA` exists (not on
  the original pack, not on rb5's B), and `(SYSTEM)RBOUT:SYMB` (414 bytes) holds the batch log:
  `--- SINTRAN III BATCH PROCESSOR ---`, `USER SYSTEM ENTERED AT 09.36.38 16 DECEMBER 1988`,
  `MAXIMUM TIME IS 1 MINUTES`, `@CREATE-FILE RBB-RAN:DATA,0`, `@LOGOUT`, `ILLEGAL COMMAND`,
  `*** BATCH JOB ABORTED ***`, `BATCH USER LOGGED OUT AT 09.36.38 16 DECEMBER 1988`. So `@LOGOUT` inside a batch
  job is `ILLEGAL COMMAND` and ends the job as aborted; the job file's two ESC are the end of a job (skill rule 3).
- LIST-BATCH-PROCESS on B after the run: `2 IDLE, NO USER LOGGED IN` again. On the B console nothing was printed
  for the job.

### Run rb5 (no LOOK): the reply

```
785.551 A>B 09 22  ... 0Eh, the same letter (input file (SYSTEM)RBB:BATC)
785.652 B>A 09 42  21 13 00 03 ...                              03h, ACK
        B>A 09 44  21 13 00 0E 0064 00C8 0000 0080 DD32
                   21 00 86 00 | 0064 05DB | 0064 05DB | 0080
                   01 25 0000                                  status 25h, no parameter
785.753 A>B 09 64  21 13 00 03 ...                              03h, ACK of the reply
```

## The frames of run rb3, in order

Every frame of the exchange, A>B and B>A, from relay.log; HDLC address byte, control byte, then the frame.
Decoded per the xmsg-decode skill.

```
936.308 A>B 09 00  21 13 00 19 00C8 0064 FFFF 0001 DDA6        19h reachability ask, 100 -> 200
936.409 B>A 09 20  21 13 00 13 0064 00C8 FFFF 0001 DDAC        13h reachability answer
936.509 A>B 09 22  21 13 00 0E 00C8 0064 0000 0080 DD32        0Eh data, Flags1 0000
                   21 00 86 E4 | 00C8 0000 | 0064 059B | 0080   (sub-header: to 200 port 0, from 100 port 059B)
                   01 41 0048                                  serial 01, service 41h XSLET, 72 bytes
                   FF 06 "*XFTRA"                              server name
                   FE 05 "LANEB" 00                            target system (pad byte)
                   F4 06 "SYSTEM"                              remote user
                   0D 02 0000
                   F8 10 "(SYSTEM)RBA:BATC"                    input file
                   F7 04 "SYMB"
                   0A 02 0400
                   0B 02 0003
                   F0 0A "RBOUT:SYMB"                          output file
936.610 B>A 09 42  21 13 00 03 0064 00C8 0000 0001 DDBC        03h, the ACK of the letter
        B>A 09 44  21 13 00 0E 0064 00C8 0000 0080 DD32        0Eh data, the reply
                   21 00 86 00 | 0064 059B | 0064 059B | 0080
                   01 16 0004 01 02 002E                       serial 01, status 16h, param 1 = 46
936.710 A>B 09 64  21 13 00 03 00C8 0064 0000 0001 DDBC        03h, ACK of the reply
936.810 B>A 09 61                                              LAPB RR
```

- The meaning of tags `0D` (the empty value after the user), `F7`, `0A` (0400h = 1024) and `0B` (3) is not
  read; the skill names p9 `"SYMB"`, p10 1024 and p11 constant and their meaning UNKNOWN as well.
- The reply's sub-header has our own system and port (0064 059B) as both addresses.
- The reply form matches the skill's failed reply `01 16 0004 01 02 002E`. The success form
  `01 00 0000 FF 06 9000 ...` (the one rcl-61 gets from the D100 copy, with serial 1B) did not come in any run.

## For the RetroIO report (their letter gets `1B 00 0000 FF06 9000` and the job never runs)

Their answer is the accepted form, so B's XFTRAD took the letter. In rb6 an accepted letter (`01 00 0000 FF 06
82A0 ...`) was followed by the job running on B, with B's batch process 2 IDLE and XFTRAD's word 61465B = 1241;
without that word (rb5) the letter was not accepted at all (status 25h), so a far side that ACCEPTS but never
runs the job is not the rb5 case. What happens on B after an accepted letter in their run was not seen here. Two things in this page can make a job never run while the letter is accepted, both NOT MEASURED as the
cause: B's XFTRAD hands jobs to batch process 2 when its 61465B word is 1241 (the COSMOS MODE file's value),
and process 2 is PASSIVE after a boot until `BATCH` is typed twice; and the skill's other rules (the job file
starts with `@ENTER`, ends with two ESC, the output file exists).

## Line-up with the D100 copy

Nothing here was run against the D100 or its copy.

## Files

- `tools/image/lane2-rbatch.sh` (this page's runs; INPUT=RBA repeats rb3's input file; the LOOK step since rb6,
  RBDEV= gives another device word).
- Logs `/tmp/xm7/rb1` .. `/tmp/xm7/rb4`, `/tmp/xm9/rb5`, `/tmp/xm9/rb6` on the Linux disk, not kept.
