# `**` on a REAL that needs rounding, and four of the seven refused monitor calls (2026-11-29)

Run by the nd-lang session with `tools/oracle/planc500-oracle.sh` (PLANC-500 G, ND Linker B01, the program run
under nd500x: lane 1). Every number below is what nd500x printed. nd500x is an emulator: its
`F AXI` / `D AXI` and its monitor calls (ndmonlib) are its own code, so none of these numbers is
the machine's or SINTRAN III's answer. They are kept so a later run on lane 2 can be compared.

## 1. `r ** n`: the compiler does not call a library routine

The object of every `**` on a REAL or REAL8 is one machine instruction, in line: `F2 AXI F1` /
`F3 AXI F1` for a REAL, `D2 AXI D1` / `D3 AXI D1` for a REAL8 (listing lines of probes RX30, RX31;
the same in `tests/bytes/golden/RX01.LIST` and `R8X01.LIST`). No `CALL` is made, so there is no
library code to read: the multiply order and the rounding are inside the CPU's `AXI`, and the
manual (ND-05.009.4 12.1) does not give them (BUGS.md H21 item 2).

Probe RX30 (REAL), source:

    MODULE rx30
    INTEGER ARRAY : stack(0:300)
    REAL : a, r
    INTEGER : n
    PROGRAM : main
    INISTACK stack
    3 CONVERT REAL =: a
    -2 =: n
    a ** n =: r
    OUTPUT(1,'E16.9',r) ; OUTPUT(1,'A','$')
    11 CONVERT REAL / 10 CONVERT REAL =: a
    7 =: n
    a ** n =: r
    OUTPUT(1,'E16.9',r) ; OUTPUT(1,'A','$')
    3 CONVERT REAL / 10 CONVERT REAL =: a
    5 =: n
    a ** n =: r
    OUTPUT(1,'E16.9',r) ; OUTPUT(1,'A','$')
    ENDROUTINE
    ENDMODULE

Probe RX31 is the same with `REAL8` for `REAL` and `E24.17` for `E16.9`.

| case | RX30 (REAL) under nd500x | RX31 (REAL8) under nd500x |
|---|---|---|
| `3 ** -2` | ` 1.111111045E-01` | ` 1.11111104488372802E-01` |
| `1.1 ** 7` | ` 1.948715925E+00` | ` 1.94871711730957027E+00` |
| `0.3 ** 5` | ` 2.430000342E-03` | ` 2.42999987676739692E-03` |

The REAL8 lines carry only single precision: OUTPUT of a REAL8 goes through `D FCONR d,F1`
(real-compiler-faults.md 1.37), so they do not show the last bits of `D AXI`.

Result: nothing here settles the algorithm. `**` that needs rounding stays stopped by name on
the host (REAL) and refused when compiling (REAL8).

## 2. Monitor calls 22B, 24B, 162B, 214B under lane 1

Probe MC22, source:

    MODULE mc22
    INTEGER ARRAY : stack(0:300)
    INTEGER : dev, st, n
    BYTES : msg(0:9)
    BYTES : nm(0:31)
    PROGRAM : main
    INISTACK stack
    1 =: dev
    -7 =: st
    'ABCDEFGH' =: msg
    OUTPUT(1,'A','22B:[')
    MONITOR_CALL(22B, dev, msg)
    OUTPUT(1,'A',']$24B:[')
    MONITOR_CALL(24B, dev, msg)
    OUTPUT(1,'A',']$162B:[')
    MONITOR_CALL(162B, dev, msg, 5, st)
    OUTPUT(1,'A',']$st=') ; OUTPUT(1,'I12',st)
    MONITOR_CALL(214B, nm)
    OUTPUT(1,'A','$214B:[') ; OUTPUT(1,'A',nm) ; OUTPUT(1,'A',']$')
    ENDROUTINE
    ENDMODULE

PLANC-500 G: 0 diagnostics. Printed under nd500x (control bytes as `^X`, `M-` for the top bit):

    22B:[]
    24B:[
    ^H^DM-D]
    162B:[ABCDE]
    st=  -134217614
    214B:[]

This is what `docs/host/ndmonlib-review.md` section 6 says ndmonlib does with what `#MON_P`
hands over: 24B prints the eight bytes of the descriptor (the count and the address) and not the
text; 162B prints the text and leaves W1 as it was, so the status is -134217614 = F8000072H, the
address of the call; 214B writes nothing into `nm`. It shows the mismatch is real in ndmonlib; it
does not show which side SINTRAN III agrees with.

## 3. Lane 2 (SINTRAN III on nd100x with its ND-5000): not reached

A private copy of the pack `ND5000.IMG` (from the nd100x repository, copied, the original not
touched) with `MC22:PLNC` put on it by `ndtool --put`, booted with a copy of `config/ND5000.ini`
(floppy and SCSI switched off). SINTRAN III started (`SINTRAN III RUNNING`, MTAD server started),
but the telnet terminal (port 9000, terminal 39) answered `SYSTEM UNAVAILABLE` to ESC for a
minute, so no login was made and the probe was not compiled there. Not found out: whether the
pack is saved in that state or the system needs more time or a console command first. The pack
has `PLANC-500-G00:DOM`, `LINKER-B01:DOM` and `PLANC-LIB:NRF`, and no `MON-CALL-LIB`, so calls by
number are the ones that can be tried there.

## 4. Lane 2 reached, 2026-11-30: MC22 under SINTRAN III

Run by the nd-lang session. SINTRAN III VSX/500 L (the real system software) on nd100x with its ND-5000
(both emulators: lane 2, no real ND hardware). A private copy of `ND5000.IMG` (no image called
`SMD1.IMG` is on this machine; searched in WSL and on C:, D:, E:), with floppy and SCSI switched off
in a copy of `config/ND5000.ini`. What made login possible: on the console, `SYSTEM` (blank
password) and `SET-AVAIL`; after that the telnet terminal (port 9000, terminal 39) answered
`ENTER` and took `SYSTEM`. The pack has no `MON-CALL-LIB`, so `MON-CALL-LIB-A00:NRF` (the real
library, from the gate root `~/npc-oracle-root/SYSTEM`) was put on the copy with `ndtool --put`;
without it `#MON_P` stays undefined and the program stops on its first call.

Steps typed: `@ND-500`, `PLANC-500-G00`, `COMPILE MC22,TERMINAL,MC22:NRF` (22 lines, 0 diagnostics),
`LINKER-B01` (asks for a terminal type: 6), `OPEN-DOMAIN "MC22"`, `LOAD MC22`,
`LOAD (SYSTEM)MON-CALL-LIB-A00`, `CLOSE` (runs `LINKER-AUTO-PLNC:JOB`, which loads PLANC-LIB-F00),
`EXIT`, `MC22`. Right after boot `@ND-500` answered `ND-500(0) reserved for special use`; a few
minutes later it worked. The program printed:

    22B:[ABCDEFGH]
    24B:[ABCDEFGH]
    162B:[ABCDE]
    st=           0
    PROTECT VIOLATION
    At program address:        1      2171B
    Logical address:          37 777777777B
    MEMORY MANAGEMENT STATUS:  20000000010B
    DATA  Read request

Against lane 1 (ndmonlib, section 2): **22B** prints the text (ndmonlib prints nothing);
**24B** prints the eight characters, not the descriptor's eight bytes; **162B** prints the first
5 bytes and gives status 0 (ndmonlib leaves W1, F8000072H); **214B** with `BYTES : nm(0:31)` as
its one parameter stops with a protect violation reading logical address 37777777777B at
program address 2171B (not looked at further: whether that address is in the program or in
`MON-CALL-LIB-A00`, and which parameter form 214B wants, is open). These are SINTRAN III's
answers as far as the emulators run it right. ndmonlib is not changed here.
