# 2B with a byte element, and 13B under a script (2026-11-30)

Run by the nd-lang session. "Lane 1" is the real PLANC-500 G and ND Linker B01 under the nd500x emulator
(`tools/oracle/planc500-oracle.sh`); "lane 2" is SINTRAN III VSX/500 L on the nd100x emulator with
its emulated ND-5000 (`tools/image/lane2-probes.sh`, on a private copy of nd100x's `ND5000.IMG`).
Both are emulators; no real ND hardware was used.

## 1. 2B OutByte with a BYTES element as the value (probe MCB7)

```
MODULE mcb7
INTEGER ARRAY : stack(0:300)
BYTES : fn(0:7) := 'ABCDEFGH'
INTEGER : i, dev
PROGRAM : main
  INISTACK stack
  1 =: dev
  OUTPUT(1,'A','[')
  MONITOR_CALL(2B, dev, fn(0))
  OUTPUT(1,'A',']$[')
  MONITOR_CALL(2B, dev, fn(1))
  OUTPUT(1,'A',']$[')
  MONITOR_CALL(2B, dev, fn(4))
  OUTPUT(1,'A',']$[')
  2 =: i
  MONITOR_CALL(2B, dev, fn(i))
  OUTPUT(1,'A',']$')
ENDROUTINE
ENDMODULE
```

| where | fn(0) | fn(1) | fn(4) | fn(i), i = 2 |
|---|---|---|---|---|
| lane 2, SINTRAN III (compiled, linked and run there) | D | E | H | F |
| lane 1, real PLANC-500 G under nd500x | D | E | H | F |
| nd-lang's compiler, `planc-run --on 500` (nd500x) | D | E | H | F |
| nd-lang's compiler, `planc-run --on host` | D | E | H | F |

The real compiler hands `#MON_P` the byte address of `fn(i)` (`BY2 LADDR`, listing lines 11 and
18). The monitor reads the 32-bit word that starts there and writes its low byte, the fourth
byte: `fn(i+3)`. SINTRAN III does that too, so it is not a fault of the compiler, of ndmonlib or of
nd500x, and nothing was changed. The object our compiler makes is the real one (lane 2's report
line: `NRF=same`). The 2B YAML file (NDInsight `Developer/MON/calls/2B_OutByte.yaml` and ndmonlib's
copy) has the rule and this measurement in its OutputValue note, with a `changes:` entry.

The lane 2 script logs in as SYSTEM on the console and starts the swapper; it did not type
`SET-AVAIL`, and the console login did not need it.

## 2. 13B ClearInBuffer under a script: LINKER-B01 lost its commands

With ndmonlib b623bfd, `planc500-oracle.sh` under nd500x stopped at the link: LINKER-B01 printed
its `NDL(ADV):` prompt and ended. Its monitor calls in order (instruction trace, the `CALL` to
segment 37B): `262B 143B 013B 016B 050B ...`. 13B ClearInBuffer is the third. In b623bfd 13B read
the console until nothing was left; under nd500x `--monitor` the console is standard input, here
a pipe with every command of the link, so 13B read them all away, and the linker's first read
found the end of the input.

SINTRAN III drops the bytes typed ahead at a terminal (probe MC26,
`moncalls-lane2-break-2026-11-30.md` section 2). The lines of a pipe, a file or a MODE file are not
typed ahead: the ND Linker calls 13B at its start and is run from MODE and job files. What SINTRAN
III does with 13B while the program reads a MODE file was not measured.

ndmonlib fb8bfc8 gives the console a `discard_typeahead` call: the stdio console drops the waiting
bytes only when standard input is a terminal, nd500x's telnet console drops the bytes in its ring,
the MODE console and a pipe keep them. The host runtime's console (`runtime/planc_mon_ndmon.c`)
drops them for a keyboard and for the test hook, and keeps them for a pipe or a file.

## 3. 313B and 66B under nd500x (probe MCB6)

A probe that types `ABCDEFGHIJ` (harness input) and calls 313B until it sees the bytes, then 66B,
SetBreak 1, 21B, 13B and 1B with 307B and 36B No Wait, run on lane 1 with the fixed nd500x:

| call | printed |
|---|---|
| 313B in a loop of 3,000,000 calls | n1 0, n2 0 to the end |
| 66B | raised 0, ERRCODE 0, value 0 |
| 21B after SetBreak 1 | raised 0, ERRCODE 0, 8 bytes `ABCDEFGH` |
| 13B, then 307B No Wait and 1B | 1B gives `I` (the pipe's bytes are kept, section 2) |
| 36B No Wait and 1B | 1B gives `J` |

21B read the eight bytes that 313B and 66B had said were not there. Both count ndmonlib's own queue
(the one the unit tests fill), not the console in use (ndmonlib `docs/BUGS.md` M7). With the old
ndmonlib (51a3e6e) the same probe stopped at 66B (`Unimplemented MON 66B`). The host runtime
refuses 313B and 66B by name until M7 is fixed (`BUGS.md` H1).
