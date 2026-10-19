# Corpus of real PLANC programs

`ndinsight/` - programs from the NDInsight repository (case studies, the SINTRAN chat system,
test programs). They were compiled with the real ND compilers.

`include/` - the files those programs name with `$INCLUDE`: `XMP-B02:DEFS` and `:IMPT` (the
XMSG library for PLANC), `SLIBF00:DEFS` and `SLIB:IMPT` (the TCP/IP socket library),
`SCREEN:SYMB`.

`include/MON-CALL-NAMES.DATA` is not an `$INCLUDE` file. It is the names file of the SINTRAN III
Monitor Call Package (ND-210913; `MON-CALL-NAMES-A:DATA` on its floppy), byte for byte. The real
compilers read it from user SYSTEM when a program writes `MONITOR_CALL('name', ...)`; ours asks
for it as `(SYSTEM)MON-CALL-NAMES:DATA` through the same look-up as `$INCLUDE`. The same file
lies beside the probes in `tests/oracle/be`.

`MANIFEST` lists the programs the unit tests run.

One repair was made to the copies here: `XMP-B02.DEFS` and `XMP-B02.IMPT` had every line ended
by CR CR LF (the first CR with the parity bit set). SINTRAN text has CR LF; the extra CR came from
a host tool that turned the bare LF of the original into CR LF. With it, every continuation mark
`&` was followed by an empty line, which PLANC rejects (probe LEX32). The extra CR was removed.
The parity bits were left as they are - the front end ignores them.

## Which machine the corpus is compiled for

The unit test `corpus.compiles_and_assembles` compiles every program of the `MANIFEST` with 500
as what `$TARGET-MACHINE` gives, because the code that is written is ND-500 code. The programs
were written for the ND-100, but a compiler that reads a source as ND-100 text and writes ND-500
code from it is neither of the real compilers, and nothing could be measured against it.

One program is in error on the ND-500, and the test expects exactly that: `ndinsight/SPLITB.PLNC`
imports an array without bounds (`IMPORT (BYTES : shrTxt)`, line 26). The real PLANC-100 F gives
the same message on that line (measured 2026-10-19 on the file itself), so the program is in error
on both machines (`tests/unit/test_corpus.c` expects it for the ND-100). The real PLANC-500 G answers `ARRAY BOUNDS MISSING "SHRTXT"` on line 26 and makes no code (measured
by running the file as it is through the oracle harness and by probe `tests/oracle/be/BE34.PLNC`;
`docs/measurements/backend-2026-10-11.md` 1.21). The test holds our compiler to that one message
on that line, no other message, and no code. Every other program must compile and assemble.

## Not in the MANIFEST

`ndinsight/CHATXMS.PLNC` is kept but not tested as a program: it names a type (`xrAddr`) that is
declared in `CHATLIB.PLNC`, and the chat system has no build script that compiles it alone
(there is a `:MODE` file for CHAT-CC, CHATKT, CHATMON, CHATSV, CHATTS, CHATUI, CHATVT and
KEYPROB only). There is no evidence that a real compiler accepted this file by itself, so the
tests may not demand that ours does.
