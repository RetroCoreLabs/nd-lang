# Reading past the end of the input - measured 2026-10-14

What a PLANC-500 program sees when it reads past the end of its input, under SINTRAN III,
under nd500x, and on the host. Settles PLAN.md Q22 (owner, 2026-10-14: a terminal waits, an
input that has ended is the end of a file) and BUGS.md H16.

## 1. What the manual says

SINTRAN III Monitor Calls (ND-860228.2), the page of InByte (MON 1B):

- "The program waits if there is no bytes in the input buffer of the device." - a terminal
  waits; it has no end.
- InByte gives back a Standard Error Code (appendix A). Code 3 is end of file; on the ND-500
  the error return sets K and the code is in W1 ("ErrorCode in W1 register (3 if
  end-of-file)", the ASSEMBLY-500 example of CopyPage, 251B, in the same manual).
- Section 1.7, the MAC example, reads a file with MON 1 and leaves the loop at the error
  return: "Error return, e.g., end of file".

The manual has no "byte 0 at the end".

## 2. The probe

`EOF01.PLNC` reads the file `EOFDATA:DATA` - the 8 bytes `12`, CR, LF, `34`, CR, LF - past
its end three ways:

- A: `MONITOR_CALL('InByte', dev, ch)` 12 times, with `ON ROUTINEERROR` printing ERRCODE;
- B: `INPUT(dev,'I',n)` 4 times, with a handler printing ERRCODE, `n` set to -1 before each;
- C: the same as B with no handler, last in the program.

```
MODULE eof01
INTEGER ARRAY : stack(0:300)
INTEGER : dev, ch, n, k
BOOLEAN : done
ROUTINE VOID,VOID : parta
  ON ROUTINEERROR DO
    OUTPUT(1,'A','A ERRCODE')
    OUTPUT(1,'I4',ERRCODE)
    TRUE =: done
  ENDON
  FALSE =: done
  0 =: dev
  MONITOR_CALL('OpenFile', dev, 1, 'EOFDATA', 'DATA')
  0 =: k
  DO WHILE k < 12
    -1 =: ch
    MONITOR_CALL('InByte', dev, ch)
    OUTPUT(1,'I4',ch)
    k + 1 =: k
  ENDDO
  OUTPUT(1,'A','A END')
ENDROUTINE
ROUTINE VOID,VOID : partb
  ON ROUTINEERROR DO
    OUTPUT(1,'A','B ERRCODE')
    OUTPUT(1,'I4',ERRCODE)
  ENDON
  0 =: dev
  MONITOR_CALL('OpenFile', dev, 1, 'EOFDATA', 'DATA')
  0 =: k
  DO WHILE k < 4
    -1 =: n
    INPUT(dev,'I',n)
    OUTPUT(1,'I6',n)
    k + 1 =: k
  ENDDO
  OUTPUT(1,'A','B END')
ENDROUTINE
ROUTINE VOID,VOID : partc
  0 =: dev
  MONITOR_CALL('OpenFile', dev, 1, 'EOFDATA', 'DATA')
  0 =: k
  DO WHILE k < 4
    -1 =: n
    INPUT(dev,'I',n)
    OUTPUT(1,'I6',n)
    k + 1 =: k
  ENDDO
  OUTPUT(1,'A','C END')
ENDROUTINE
PROGRAM : main
  INISTACK stack
  parta
  OUTPUT(1,'A','$')
  partb
  OUTPUT(1,'A','$')
  partc
  OUTPUT(1,'A','$MAIN END')
ENDROUTINE
ENDMODULE
```

## 3. Lane 2: SINTRAN III (the 100% measurement)

The real PLANC-500 G, ND Linker B01 and PLANC-LIB under SINTRAN III VSX/500 L, booted on the
nd100x emulator with its ND-5000 from a copy of `ND5000.IMG`
(`tools/image/lane2-probes.sh`, `LANE2_LINK_ALL=1`, the data file put on the work user with
`LANE2_FILES`). 65 lines compiled, 0 diagnostics. `ND EOF01` printed:

```
  49  50  13  10  51  52  13  10A ERRCODE   3  -1A ERRCODE   3  -1A ERRCODE   3  -1A ERRCODE   3  -1A END
    12    34B ERRCODE   3     3B ERRCODE   3     3B END
    12    34
MAIN END
```

Read:

- A: the 8 bytes, then every read past the end is the error return with ERRCODE 3. The
  handler runs and the program goes on behind the call; `ch` keeps the -1 it had.
- B: 12 and 34, then ERRCODE 3; behind the handler `n` holds **3**, not the -1 it had
  before the INPUT. (Where the 3 is stored was not read in PLANC-LIB.)
- C: 12 and 34, then the routine `partc` ends at the INPUT that met the end: `C END` is not
  printed, nothing else is printed, and `main` goes on (`MAIN END`). No message, no wait.

## 4. Lane 1: nd500x (the real binaries, nd500x's own monitor calls)

The same probe through `tools/oracle/planc500-oracle.sh` (`SINTRAN_ROOT` the oracle root,
`EOFDATA.DATA` put in its user `GUEST` for the run and taken out again):

```
  49  50  13  10  51  52  13  10   0   0   0   0A END
    12    34     0     0B END
    12    34     0     0C END
MAIN END
```

Every read past the end gives the byte 0 and no error. That is ndmonlib's
`src/handlers/mon_1B_InByte.c` as built into nd500x: both the console branch and the file
branch had `byte_read = 0;  /* Return 0 on EOF */`. Not what the manual says (section 1).
Fixed in the ndmonlib repository on 2026-10-14 (commit `e99c7f9`, with a test). nd500x was
rebuilt with it on 2026-10-15; EOF01 under nd500x then printed exactly the lane-2 output of
section 3, and the lane-1 outputs of `IN01` and `IN02` were measured again (BUGS.md H16).

## 5. The host

`runtime/planc_mon_ndmon.c` with the fixed ndmonlib: standard input that has ended gives
InByte's error return with code 3, as SINTRAN III does at the end of a file; a terminal
still waits inside the read. EOF01 run natively (plancc `--emit c`, the runtime library,
`PLANC_SINTRAN_ROOT` a folder with `GUEST/EOFDATA.DATA`) printed exactly the lane-2 output
of section 3. Held by `tests/host/test_mon_binding.c`, `test_end_of_input` (fails on the
runtime before the change).
