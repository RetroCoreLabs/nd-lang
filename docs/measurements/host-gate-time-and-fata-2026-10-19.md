# Host gate time (H5) and the address of #FATA (H2), 2026-10-19

Both entries of `docs/BUGS.md` are closed with the numbers below. No compiler or runtime
code changed; one comment in `runtime/planc_lib.c` and one line in `docs/setup-new-machine.md`.

## H5: why `e2e_host` once took 512 seconds

Machine: WSL on Windows, 20 cores, Debug build with sanitizers, 140 programs in `e2e_host`
(each: `planc_driver`, `cc`, link with `libplanc.a`, run). Sources on the Linux disk.

| build directory | machine | wall time of `ctest -R '^e2e_host$'` |
|---|---|---|
| Linux disk | idle, load 0.7 | 67.52, 63.99, 62.02 s |
| Windows disk (seen from WSL) | idle | 480.81 s |
| Linux disk | 20 busy loops added (started and stopped by PID), load 24 before | 713.36 s |

`time` of the idle Linux runs: user 10.5 s, sys 6 s of 62 to 68 s. The test is a serial loop of
short processes, so the rest is waiting for file reads and writes.

One program's compile and link (BE01, `cc -g -fsanitize=address,undefined`, library 2.7 MB,
executable 0.96 MB), library and output on:

| library | output | time |
|---|---|---|
| Windows disk | Windows disk | 1.72 s |
| Windows disk | Linux disk | 0.83 s |
| Linux disk | Windows disk | 1.28 s |
| Linux disk | Linux disk | 0.27 s |

Cause of the 512 s: the build directory was on the Windows disk. Not repaired in code; the
rule is in `docs/setup-new-machine.md`. Under the full load of the machine the same gate takes
11 times as long as idle.

## H2: what the real #FATA prints

`tools/oracle/planc500-oracle.sh tests/tutorial/ch11/T1106.PLNC` (PLANC-500 G, ND Linker B01,
nd500x), raw console log: after `before the ASSERT` and its line end comes
`ASSERT VIOLATION AT 01000000103` and straight behind it the emulator's own
`[ENTF] Using fixed data area at B=0x08000530, args=0, ret=0x08000043`.
01000000103 octal = 0x08000043 = the `ret=` value: the place behind the call of `#FATA` in the
linked domain (placement line: `domain 1, start 0x08000004`). No other byte is between the two
texts in the console log, so the "two bytes before the text" are not seen there (not
verified where else they go).

The host program has no ND-500 code (the ND-500 back end writes assembler text), so it has no
such place and prints `(HOST)`; the real `.out` of the program also holds the emulator's
`[ENTF]` text, so the line cannot be equal. `ch11/T1106` stays in `tests/tutorial/HOST-OPEN`.
