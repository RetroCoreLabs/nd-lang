# Monitor calls 2B, 22B, 162B: the error answers on both CPUs (2026-11-30)

Run by the nd-lang session. SINTRAN III VSX/500 L on the nd100x emulator (lane 2; no real ND hardware), each run
on a private copy of `~/repos/nd100x/ND5000.IMG`. Follows `moncalls-nd100-first-2026-11-30.md`
section 5 and ndmonlib `docs/BUGS.md` M10, which left open whether an ND-500 program gets the
same error codes as an ND-100 program.

## 1. The probes

- **ND-500**: PLANC-500 programs MC47 and MC48 through `tools/image/lane2-probes.sh` with
  `LANE2_LINK_ALL=1` (PLANC-500-G00, LINKER-B01, run on the emulated ND-5000). Each call sits in a
  routine with `ON ROUTINEERROR DO 1 =: r; ERRCODE =: ec ENDON`, so r = 1 means the call took the
  error return (K set). Printed per test: test, device, r, ERRCODE (decimal), st (set to -5 first).
  MC48 is MC47 with 65 (101B) in place of 64 (100B). Kept only for the run; the source is below.
- **ND-100**: MAC programs MONP2 to MONP5 through `tools/image/lane2-nd100.sh` (FMAC-1408D,
  BRF-LINKER C01), the subroutines of MONP1: after each MON, `N` = no skip (P+1), `S` = skip
  (P+2), then A, D, T, X in octal; after an `N` SINTRAN's 64B text for A. Kept in
  `tools/image/nd100-probes/`.

MC47:

    MODULE mc47
    INTEGER ARRAY : stack(0:400)
    INTEGER : r, ec, st, n, dev
    BYTES : txt(0:7), b8(0:7)
    ROUTINE VOID,VOID (INTEGER) : p(v)
      OUTPUT(1,'I8',v)
    ENDROUTINE
    ROUTINE VOID,VOID : nl
      MONITOR_CALL(2B, 1, 13)
      MONITOR_CALL(2B, 1, 10)
    ENDROUTINE
    ROUTINE VOID,VOID : t2
      ON ROUTINEERROR DO 1 =: r; ERRCODE =: ec ENDON
      MONITOR_CALL(2B, dev, 65)
    ENDROUTINE
    ROUTINE VOID,VOID : t22
      ON ROUTINEERROR DO 1 =: r; ERRCODE =: ec ENDON
      MONITOR_CALL(22B, dev, b8)
    ENDROUTINE
    ROUTINE VOID,VOID : t162
      ON ROUTINEERROR DO 1 =: r; ERRCODE =: ec ENDON
      MONITOR_CALL(162B, dev, txt, n, st)
    ENDROUTINE
    ROUTINE VOID,VOID (INTEGER) : show(t)
      nl
      p(t)
      p(dev)
      p(r)
      p(ec)
      p(st)
      nl
    ENDROUTINE
    ROUTINE VOID,VOID (INTEGER) : clr(d)
      0 =: r
      0 =: ec
      -5 =: st
      d =: dev
    ENDROUTINE
    PROGRAM : main
    INISTACK stack
    'KLMNOPQR' =: txt
    'ABCDEFGH' =: b8
    5 =: n
    clr(1)
    t2
    show(0)
    clr(511)
    t2
    show(1)
    clr(64)
    t2
    show(2)
    clr(511)
    t22
    show(3)
    clr(64)
    t22
    show(4)
    clr(511)
    t162
    show(5)
    clr(64)
    t162
    show(6)
    clr(1)
    t162
    show(7)
    MONITOR_CALL(0B)
    ENDROUTINE
    ENDMODULE

## 2. ND-500 (PLANC-500 on the ND-5000)

MC47 printed (`A` from test 0, `KLMNO` from test 7; columns test, device, r, ERRCODE, st):

    A
           0       1       0       0      -5
           1     511       1      83      -5
           2      64       1      83      -5
           3     511       1     160      -5
           4      64       1     160      -5
           5     511       1      83      -5
           6      64       1      83      -5
    KLMNO
           7       1       0       0       0

MC48 printed the same lines with 65 in place of 64. Both compiled with 0 diagnostics, linked and ran.

| Call | Device | Error return | ERRCODE | Printed | st |
|---|---|---|---|---|---|
| 2B | 777B | yes | 83 = 123B | nothing | - |
| 2B | 100B, 101B | yes | 83 = 123B | nothing | - |
| 22B | 777B, 100B, 101B | yes | 160 = 240B | nothing | - |
| 162B | 777B, 100B, 101B | yes | 83 = 123B | nothing | -5 (not written) |
| 162B | 1, count 5 | no | 0 | KLMNO | 0 |

## 3. ND-100

MONP2 (22B to 100B; 2B to 777B with 1102B in A), MONP3 (162B lists), MONP4 (22B and 2B to 101B),
MONP5 (50B, 2B, 43B):

    0N 000240 041504 000100 043510   ILLEGAL DEVICE TYPE            MONP2 22B T=100B
    1N 000123 041504 000777 043510   NOT OPEN FOR SEQUENTIAL WRITE  MONP2 2B T=777B, A=1102B

    0N 140002 003777 000001 027514                                  MONP3 162B 777B, count 3
    RST
    1N 000000 003777 000001 027514                                  MONP3 162B device 2, count 3
    2N 140002 003777 000001 027514                                  MONP3 162B 100B, count 0

    0N 000240 041504 000101 043510   ILLEGAL DEVICE TYPE            MONP4 22B T=101B
    1N 000123 041504 000101 043510   NOT OPEN FOR SEQUENTIAL WRITE  MONP4 2B T=101B

    0S 000101 003777 000002 000176                                  MONP5 50B 'M5MACIMG','DATA', T=2
    1N 000123 003777 000101 000176   NOT OPEN FOR SEQUENTIAL WRITE  MONP5 2B to that file (101B)
    2S 000123 003777 000100 000176                                  MONP5 43B T=100B
    3N 000123 003777 000100 000176   NOT OPEN FOR SEQUENTIAL WRITE  MONP5 2B T=100B after the close

(The text on the right was added here; the probes print the register line and SINTRAN's text on
the lines after it. MONP3 printed no text after `140002`, only line ends.)

- **2B** gives 123B to 777B, to 101B (not open), to a file opened with access 2 (random read or
  write) and to 100B after it was closed. With MONP1 test 3 (100B, 123B), every case is 123B.
- **The scratch file 100B is open when the program starts**: 43B on 100B worked (skip), and 50B
  gave the next file, 101B. So the 100B of MONP1 test 3 and MC47 was the open scratch file, not
  "no file open" as `moncalls-nd100-first-2026-11-30.md` section 5 says.
- **22B** gives 240B to 100B and 101B as well as to 777B.
- **162B** gives 140002B in A, no skip, nothing printed, for 777B with count 3 and for 100B with
  count 0, with lists other than MONP1's; device 2 printed `RST` and gave 0. What 140002B means is
  not known. D came back 003777 in MONP3 and MONP5; what sets D there was not looked at.
- **50B** in the manual's ND-100 form: X = address of the name, A = address of the type, T = access
  code; it skipped and gave the file number in A.

## 4. What changed in ndmonlib

| Call, device | SINTRAN III (both CPUs) | ndmonlib before | ndmonlib now |
|---|---|---|---|
| 2B, 777B | 123B | 030B | 123B |
| 2B, 100B (scratch, access 2) | 123B | wrote the byte | 123B |
| 2B, 101B (not open) | 123B | 132B | 123B |
| 22B, 777B / 100B / 101B | 240B | 030B / 174B / 174B | 240B |
| 162B, ND-500, 777B | K, 123B | printed, status 0 | K, 123B |
| 162B, ND-500, 100B / 101B | K, 123B | 174B, 52 to a fourth argument | K, 123B, fourth argument left alone |
| 162B, ND-100, 777B / 100B | no skip, A = 140002B | printed / A = 52 | no skip, A = 140002B |

The work parts of 2B, 22B and 162B are shared by both CPUs; the ND-100 value 140002B is in the
YAML (`calling.nd100.return.error_status` of 162B) and the generator writes it into the ND-100
return. 2B now takes a byte only for a file open with access 0, 4 or 5 (access 2 measured; 4 and 5
from their names). Tests: ndmonlib `test/unit/test_calling.c`, one check per measured line above.
Open (ndmonlib BUGS.md M10): the meaning of 140002B; whether 162B writes a fourth CALLG argument on
an error; other device numbers and access codes.
