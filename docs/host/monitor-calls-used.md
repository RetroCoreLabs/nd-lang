# The monitor calls the corpus and the tutorial use (PLAN.md A16)

Counted on 2026-10-14 in `tests/corpus` and `tests/tutorial` (the `.PLNC` and `.SYMB` files): a
`MONITOR_CALL` by name or number, and a call of a MON routine of the Monitor Call Package (`MON1`,
`MON66`, ... - the routine of call n is `MONn`, src/planc/runtime/planc_monlib.c). Names and numbers from
`tests/oracle/be/MON-CALL-NAMES.DATA`; the ndmonlib status from its own table
(`external/ndmonlib/src/core/mon_registry.c`, the status word of each entry). "Host handler": a
handler of `src/planc/runtime/planc_monx.c`, linked only by programs that ask for it (PLAN.md Q19, on hold with
XMSG). Most used first.

| call | name | uses | ndmonlib | host handler |
|---|---|---|---|---|
| 2B | OutByte | 14 (MON2 9, by name or number 5) | validated | - |
| 1B | InByte | 13 (MON1 12, by name 1) | validated | - |
| 50B | OpenFile | 10 (MON50) | validated | - |
| 66B | InBufferSpace | 10 (MON66) | not implemented | yes |
| 3B | SetEcho | 8 (MON3) | validated | - |
| 72B | EnableEscape | 7 (MON72 6, by name 1) | in progress | - |
| 267B | TimeOut | 6 (by name) | not implemented | yes |
| 43B | CloseFile | 5 (MON43) | validated | - |
| 16B | GetTerminalType | 5 (MON16) | validated | - |
| 221B | CreateFile | 5 (by number 3, by name 2) | validated | - |
| 71B | DisableEscape | 4 (MON71) | in progress | - |
| 36B | NoWaitSwitch | 2 (by name) | not implemented | yes |
| 214B | GetUserName | 2 (by name) | in progress | yes |
| 307B | TerminalNoWait | 2 (by name) | not implemented | yes |
| 0B | ExitFromProgram | 1 | validated | - |
| 32B | OutMessage | 1 | validated | - |
| 143B | ExecutionInfo | 1 | validated | - |
| 44B | GetUserEntry | 1 (MON44, `FINGER`) | not implemented | - |
| 70B | CallCommand | 1 (MON70, `CHAT`) | not implemented | - |
| 100B | StartRTProgram | 1 (by name, `CHATMON`) | not implemented | - |
| 151B | GetRTAddress | 1 (by name, `CHATMON`) | not implemented | - |
| 330B | TerminalStatus | 1 (by number, `FINGER`) | not implemented | - |

**What A17 has to fill, in this order** (each to be checked on real SINTRAN before it is built):
71B and 72B (in progress in ndmonlib; the chat client, `KEYPROB`, `TESTUI`), then 44B and 330B
(`FINGER`), 70B (`CHAT`), 100B and 151B (`CHATMON`, an RT program). 36B, 66B, 214B, 267B and 307B
have host handlers that wait for Q19.

Not counted: the calls the runtime itself makes for a program (`#INBYT` and `#OUTBYT` make 1B and 2B;
the XMSG library makes its own), and calls made by a routine of a library the program links.
