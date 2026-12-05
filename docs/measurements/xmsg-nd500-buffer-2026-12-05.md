# XFWRI and XFREA through MON 512B/513B (2026-12-05)

Lane 2: SINTRAN III VSX/500 L on nd100x with its ND-5000, the real PLANC-500 G and ND Linker B01
(`tools/image/lane2-probes.sh`). Probes `tools/image/nd500-probes/G513C.PLNC` and `G513D.PLNC`, run
with `LANE2_LINK_ALL=1 LANE2_LINK_PRE='DEFINE-ENTRY XMB 37000000513B P|DEFINE-ENTRY XMA 37000000512B P|DEFINE-ENTRY XMB4 37000000513B P|DEFINE-ENTRY XMA4 37000000512B P'`.
No real ND hardware. Columns: case, N (normal return), ERRCODE, function value, p2, p3 (only when
not a buffer), p4, p5 p6 (with six parameters), then for a read ` :` and four words of the
buffer from the element passed. All octal. 515 and 674 are the presets 333 and 444; the read
buffer is preset to 5AH bytes (13226455132). Written from 'ABCDEFGHIJKLMNOP'.

## G513C

```
  1 N 0 1 11 0 0 515 674                                     XFOPN: port 11B
  2 N 0 1 310 161616 0 515 674                               XFGET 200: message 161616B
  3 N 0 1 161616 11 0 515 674                                XFSCM
  4 N 0 1 10 0                                               XFWRI 4 par, 8 bytes at 0 (512B)
  5 N 0 1 4 10 4 674                                         XFWRI 6 par, 4 bytes from wb(2) at 8
  6 N 0 1 14 0 14 674 : 10120441504 10521443510 11122445514 13226455132   XFREA 12 at 0
  7 N 0 1 4 4 : 10521443510 13226455132 ...                  XFREA 4 par, 4 at 4: EFGH
  8 N 0 1 3 1 3 674 : 10321042532 13226455132 ...            XFREA 3 at 1: BCD, 4th byte kept
  9 N 0 1 24 0 14 674 : ABCD EFGH IJKL 5A5A5A5A             XFREA 20 at 0: 12 bytes
 10 N 0 37777777753 10 304 515 674                           XFWRI 8 at 196: -21 XEILM
 11 N 0 1 10 304 0 674 : (untouched)                         XFREA 8 at 196: 0 bytes
 12 N 0 37777777741 10 310 515 674                           XFWRI 8 at 200: -31 XEIDP
 13 N 0 1 0 0 0 674 : (untouched)                            XFREA 0
 14 N 0 37777777742 4001 0 515 674                           XFWRI 4001B bytes: -30 XEITL
 15 N 0 1 20 0 0 674 : (untouched)                           XFREA 16 at 0: 0 bytes (!)
 16 N 0 1 161616 0 0 515 674                                 XFMST: length (p4) 0
```

## G513D (all six parameters)

```
  4 N 0 1 14 0 14 674                       XFWRI 12 at 0
  5 N 0 37777777753 10 304 515 674          XFWRI 8 at 196: XEILM
  6 N 0 1 20 0 14 674 : ABCD EFGH IJKL 5A   XFREA 16 at 0: 12 bytes
  8 N 0 37777777741 10 310 515 674          XFWRI 8 at 200: XEIDP
  9 N 0 1 20 0 14 674 : ABCD EFGH IJKL 5A   12 bytes
 11 N 0 37777777742 4001 0 515 674          XFWRI 4001B: XEITL
 12 N 0 1 20 0 14 674 : ABCD EFGH IJKL 5A   12 bytes
 14 N 0 1 4 3 4 674                         XFWRI 4 bytes at 3
 15 N 0 1 20 0 14 674 : 10120441400 10120441504 11122445514 5A   ABC 0, ABCD at 4, IJKL
 16 N 0 1 161616 0 14 515 674               XFMST: length 14B (12)
```
(Cases 1-3, 7, 10, 13 as in G513C.)

## What it shows

- The buffer is the bytes at the address of p3; p2 is the count, p4 the displacement.
- XFWRI writes p5 = the count (XMRETMASK 020B), XFREA p5 = the bytes read; with four
  parameters nothing is written back. The normal return every time.
- A read is cut at the message length, and writes only the bytes read.
- An odd XFWRI displacement is rounded up and the byte passed over is 0, as on the ND-100 (MONXD).
- XFWRI past the end: XEILM (-21); at the end: XEIDP (-31); over 4000B bytes: XEITL (-30); none of
  them changes the message (G513D).
- Not settled: in G513C something among cases 9-14 left the message with length 0. G513D rules out
  the refused writes alone; a read at 196 (past the length) or a read of 0 bytes is left
  (ndmonlib BUGS.md M69).

Used in ndmonlib `src/handlers/mon_200B_XMSGFunction.c` (the door), `src/support/mon_xmsg.c`.
