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

## Not in the MANIFEST

`ndinsight/CHATXMS.PLNC` is kept but not tested as a program: it names a type (`xrAddr`) that is
declared in `CHATLIB.PLNC`, and the chat system has no build script that compiles it alone
(there is a `:MODE` file for CHAT-CC, CHATKT, CHATMON, CHATSV, CHATTS, CHATUI, CHATVT and
KEYPROB only). There is no evidence that a real compiler accepted this file by itself, so the
tests may not demand that ours does.
