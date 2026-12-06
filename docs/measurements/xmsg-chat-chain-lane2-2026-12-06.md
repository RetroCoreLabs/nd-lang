# The chat chain's XMSG traffic on lane 2, and where sintranx parts from it (2026-12-06)

Lane 2: SINTRAN III VSX/500 L on nd100x, console logged in as SYSTEM, run with
`tools/image/lane2-commands.sh` by Claude for the owner. No real ND hardware. The same job in sintranx (its
own root, ndmonlib 01be728, `--mon-log`) for the comparison.

## What ran

Files put on the pack as SYSTEM: CHATSV:BRF and CHATLIB:BRF (`NDCHAT-INSTALL-2026-09-02.img`, the same
bytes as `/tmp/ndchat-inst`), XMP-100-1-B02:BRF, MON-CALL-1B-A00:BRF, PLANC-1BANK-I01:BRF, CHAT-MON:PROG,
CHAT:PROG, and ndchat's CHATRT:MODE (ndchat `src/dist/floppy-files/CHATRT.MODE.txt`, `PLANC-1BANK-F00` changed
to `PLANC-1BANK-I01`, CR LF, even parity), as run RTL3 had them (`rt-commands-lane2-2026-12-06.md`).
Commands: `MODE CHATRT,,`, then `LIST-RT-DESCRIPTION CHATSER`.

The trace: nd100x `ND100X_GUEST_MON_TRACE=1` prints every MON a level-1 program gives (`[GMON n]`, the
registers at the call) and what it got back (`[GRET n]`). For this run it also prints the bytes of MON 200B
XFWRI at the call (`[GXFWRI]`) and of XFREA at the answer (`[GXFREA]`): D bytes at A in the program's D
space (nd100x `cpu_guest_mon_xmsg_bytes`). SINTRAN III runs RT programs on level 1 too, and lane 2's XROUT
is itself a level-1 program (P near 002600B), so the trace shows both sides of every XROUT letter. An XFREA
dump shows D bytes; past the length that was read the buffer is stale. XMSG function = T bits 5-0.

## The console

The job ran to its end with no error: CHATSER RT-loaded and started, `CHAT-MON` answered
`this machine is now FJELL`, `trunk added` twice, `LIST-TRUNKS` printed `102 unknown` and `103 unknown`,
`EXIT`. CHATSER printed `CHATSV: room open, port      9 command     10 trunk     11` after the job.

LIST-RT-DESCRIPTION CHATSER right after RT (inside the job):
`START ADDRESS:  41102B   LAST STARTED:    26 BASIC TIME UNITS`, `ND-100 CPU TIME USED:    1 BASIC TIME UNIT`,
state `ACTIVE     I/O-WAIT`. After the job, while CHATSER waited in the time queue:
`IN TIME QUEUE, TIME LEFT:     6 BASIC TIME UNITS`, state `PASSIVE    ........  ......  RTWT  ....  .....  TMOUT`,
and the START ADDRESS line had NO `LAST STARTED` field: `START ADDRESS:  41102B` alone, then
`ND-100 CPU TIME USED:    2 BASIC TIME UNITS`.

## The XMSG traffic, in order (CHATSER P 047xxxB, CHAT-MON P 010xxxB, XROUT P 002xxxB)

1. CHATSER opens three ports. On each it writes an XROUT letter and sends it with XFROU (XFSND T 002014B):
   `53 50 00 10 FF 05 "*CHAT" 00 02 02 00 10 03 02 00 01` (XSCRS, 16 seats), then
   `53 42 00 0C FF 0A "CHAT-ADMIN"` and `53 42 00 0C FF 0A "CHAT-TRUNK"` (XSNAM). XROUT reads each and
   answers `53 00 00 00` (XRSOK) with XFSND T 004014B. CHATSER reads the 2 bytes `53 00`.
2. CHAT-MON SET-NAME: an XSLET to CHAT-ADMIN, written in two parts:
   `7B 41 00 0C FF 0A "CHAT-ADMIN"` and `27 04 "OPER" 00 05 "FJELL"` (29 bytes). XROUT delivers it.
   CHATSER reads 29 bytes and sends `21 00 00 19 "this machine is now FJELL"` to the sender (XFSND T 001014B).
3. CHATSER then gets a new message and writes `00 51 00 04 01 02 00 01`: serial 0, service 121B XSNSP,
   parameter 1 = 1, the seat back for the letter it took. XROUT answers `00 00 00 00` (XRSOK).
4. START-TRUNK 102: CHAT-MON's XSLET `7B 41 00 0C FF 0A "CHAT-ADMIN" 23 04 "OPER" 00 03 "102"` (27 bytes).
   CHATSER reads it and, from its trunk port, sends an XSLET with XFROU alone (T 002014B), written in two
   parts: `7B 41 00 12 FF 0A "CHAT-TRUNK" FE 04 "D102"` and `30 00 00 06 00 "FJELL"` (32 bytes; the
   declared length 18 covers the first 22). XROUT reads 32 bytes and writes `7B 21 ...` - the whole letter
   with byte 1 = 41B = 33 = XRUKS ("Unknown remote system name or number", XMSG-PL-VALUES-L.INCL line 279) -
   and sends it back (T 004014B). CHATSER sends `21 00 00 0B "trunk added"` to CHAT-MON and its XSNSP
   (answered XRSOK), and later reads the returned letter on its trunk port: 32 bytes, XROUT type 2.
5. CHATSER goes on sending the trunk letter, to `D100` (twice in the 32-byte form, then in a 26-byte form
   ending `31 00 00 00` / `32 00 00 00`), and after START-TRUNK 103 to `D103`. Every one came back XRUKS,
   whole. Nine such letters in this run; none reached a port.

## Where sintranx parts from lane 2 (ndmonlib 01be728)

sintranx's CHATSER MON-LOG (`CHATSER-...-RT-1.LOG`) gives steps 1 to 3 with the same bytes and answers.
At step 4 the same 32-byte letter to `-1 CHAT-TRUNK -2 D102` (calls #234-#238) was delivered by ndmonlib's
XROUT to the holder of CHAT-TRUNK, which is CHATSER's own trunk port: ndmonlib read parameter -1 and never
looked at parameter -2. The next XSNSP (calls #243-#246) then stopped at `XROUT: service 000B is not built`,
and CHAT-MON at `XROUT: still holds a letter it could not answer` after `xmpfrea st = 16907`. Built from
this measurement in ndmonlib: an XSLET with parameter -2, not secure, comes back whole with XRUKS.

Not measured here: a secure XSLET with parameter -2; what lane 2 does with a remote system it knows.
