# Terminal echo and break settings at program end, and the ESCAPE message (2026-12-07)

Measured on lane 2: real SINTRAN III VSX/500 L on nd100x (`--pipe` console), on a private copy of
the nd100x repository's `ND5000.IMG`, user SYSTEM. The probes are ND-100 MAC programs, assembled by
the real MAC (`FMAC-1408D`) and loaded by the real `BRF-LINKER-C01` with
`tools/image/lane2-nd100.sh`. All seven assembled with `000000 DIAGNOSTICS`. The experiments were a
second boot of the pack the build left, driven by `tools/image/nd-session.sh`. Every byte quoted
below is the raw console stream between two log offsets, printed with Python `repr`.

For sintranx bugs S60 (echo) and S61 (break, ESCAPE message).

## Answers

| # | Question | Answer (measured) |
|---|---|---|
| 1a | `3B` SetEcho -1 on device 1, then `0B`: is a key echoed when the NEXT program reads it with `1B` on device 1? | **Yes.** The echo mode does not outlive the program. |
| 1b | ... is a key echoed at the `@` command prompt? | **Yes.** |
| 2 | `4B` SetBreak 0, then `0B`: does it outlive the program? | **Not visible**: the default mode already gives `1B` every key at once, so `4B 0` cannot be told from the default. The control case `4B 1` (break on control characters only) **does not** outlive the program either (BRKB, BRKC below). |
| 3 | `3B` -1, then the program is stopped with ESCAPE while in `1B`: echo afterwards? | **Echo is back** at `@` and for the next program's `1B`. |
| 4 | ESCAPE while a program waits in `1B`: what is printed? | `\r\nUSER BREAK AT       1B\r\n@`. **n is the address of the `MON 1` instruction itself**, not the one after it (3 programs, 3 addresses). |

Further facts measured on the way:

- Inside the program that set it, `3B -1` works: the key typed while ECHC waits in `1B` was not
  echoed (step R1-C3 below).
- With the default settings (the baseline, before any probe ran), `1B` on device 1 returns at the
  first key, here `Q`. RETURN is not needed. A = `000321B` = `Q` (121B) with bit 7 set (even parity).
- Inside the program that set it, `4B 1` holds `1B` back until a control character arrives: `Q` was
  echoed, nothing returned; after RETURN, `1B` gave `000321B` (the `Q`). The RETURN was then read by
  the command processor as an empty command line (an extra `\r\n\r\n@`).
- ESCAPE typed at the `@` prompt prints `\r\n@`.
- The echo of a typed command line ends with `\r\n`, CR echoed as CR LF (`PECHB\r\n`).

Rule for sintranx/ndmonlib, as measured: **the echo strategy (3B) and the break strategy (4B) of the
terminal go back to the defaults when the program ends, whether by `0B` or by ESCAPE.** NOT MEASURED:
whether the reset happens at program end or when the command processor reads its next line (the two
cannot be told apart with these probes). Also NOT MEASURED: an RT program, a device other than 1,
strategies other than -1 (3B) and 0 / 1 (4B), and the ESCAPE text when the break comes outside a MON call.

### The address in USER BREAK AT

| Program | Code before the `MON 1` (words from 0) | `MON 1` at | Printed |
|---|---|---|---|
| WAIT1 | `SAT 1` (0) | 1B | `USER BREAK AT       1B` |
| ECHC | `LDT` `LDA` `LDX` `MON 3` `SAT 1` (0-4) | 5B | `USER BREAK AT       5B` |
| BRKC | `LDT` `LDA` `COPY` `LDX` `LDA` `MON 4` `JMP` (0-6), table 7B-16B, `SAT 1` (17B) | 20B | `USER BREAK AT      20B` |

How the addresses were read: the MAC listing with addresses is **NOT MEASURED**. `)9ASSM WAIT1:MAC,1,"WLST:BRF"`
printed only the source text, with no addresses. The addresses come from the program text (one word
per instruction) and from the BRF-LINKER `LOAD` line, which shows where the program ends. WAIT1 has
no literals and four instructions, and the linker printed `FREE: P 000004-177777`, so it occupies
words 0-3 with `MON 1` at word 1. The three programs give three different addresses, and each one is
the `MON 1` instruction.

The format: CR LF, `USER BREAK AT`, the octal address right-aligned so the text between `AT` and
`B` is 8 characters (`       1`, `      20`), `B`, CR LF, then the `@` prompt.
Hex of the WAIT1 case: `0d 0a 55 53 45 52 20 42 52 45 41 4b 20 41 54 20 20 20 20 20 20 20 31 42 0d 0a 40`.

## Console transcripts (exact bytes)

`typed` is what went into the keyboard; `\r` is RETURN (0Dh), `\033` ESCAPE. Each line holds all
the bytes printed after that key until 3-4 s of quiet.

### Run 1 (pack built in the same session; baseline, then cases 1, 2)

```
B0  @, typed ABC         b'ABC'
B0  typed \r             b'\r\n"ABC"\r\nNO SUCH FILE NAME\r\n\r\n@'
B1  typed PECHB\r        b'PECHB\r\n'
B1  typed Q              b'Q\r\nS 000321\r\n\r\n@'
B1  typed \r             b'\r\n\r\n@'
C1  typed PECHA\r        b'PECHA\r\n\r\n@'
C1  typed PECHB\r        b'PECHB\r\n'
C1  typed Q              b'Q\r\nS 000321\r\n\r\n@'          <- Q echoed: echo is back
C1  typed \r             b'\r\n\r\n@'
C1b typed PECHA\r        b'PECHA\r\n\r\n@'
C1b @, typed ABC         b'ABC'                             <- echoed at @
C1b typed \r             b'\r\n"ABC"\r\nNO SUCH FILE NAME\r\n\r\n@'
C1c typed PECHB\r, Q, \r b'PECHB\r\n' / b'Q\r\nS 000321\r\n\r\n@' / b'\r\n\r\n@'
C2  typed PBRKA\r        b'PBRKA\r\n\r\n@'
C2  typed PECHB\r        b'PECHB\r\n' + PROMAN lines (below)
C2  typed Q              b'Q\r\nS 000321\r\n\r\n@'
C2  typed \r             b'\r\n\r\n@'
C2b typed PBRKA\r        b'PBRKA\r\n\r\n@'
C2b @, typed ABC         b'ABC'
C2b typed \r             b'\r\n"ABC"\r\nNO SUCH FILE NAME\r\n\r\n@'
C2c typed PECHB\r, Q, \r b'PECHB\r\n' / b'Q\r\nS 000321\r\n\r\n@' / b'\r\n\r\n@'
R1-C3 typed PECHC\r      b'PECHC\r\n'
R1-C3 typed Z            b'\r\n@'                           <- Z not echoed; 1B returned, program ended
R1-C3 typed \033 at @    b'\r\n@'
R1-C3 @, typed ABC       b'ABC'
R1-C3 typed \r           b'\r\n"ABC"\r\nNO SUCH FILE NAME\r\n\r\n@'
C4  typed PWAIT1\r       b'PWAIT1\r\n'
C4  typed \033           b'\r\nUSER BREAK AT       1B\r\n@'
C4  typed PECHB\r, Q, \r b'PECHB\r\n' / b'Q\r\nS 000321\r\n\r\n@' / b'\r\n\r\n@'
```

The PROMAN lines in C2 (and in run 2 at C7) are a SINTRAN background message that arrives about 90 s
after boot on this machine (`ERROR * 1010B:25B ... Nucleus not started`, `FATAL * 1050B:16B ...`,
`INFO * 1050B:46B ... Server stopped`). They are not caused by the probes. `lane2-lib.sh` explains
them: the machine that `lane2-nd100.sh` writes has `cpu = 100`, not ND120CX.

### Run 2 (a fresh pack copy; ESCAPE case and break control case)

```
B1    typed PECHB\r       b'PECHB\r\n'
B1    typed Q             b'Q\r\nS 000321\r\n\r\n@'
B1    typed \r            b'\r\n\r\n@'
C3    typed PECHC\r       b'PECHC\r\n'
C3    typed \033          b'\r\nUSER BREAK AT       5B\r\n@'
C3    @, typed ABC        b'ABC'                            <- echoed after ESCAPE
C3    typed \r            b'\r\n"ABC"\r\nNO SUCH FILE NAME\r\n\r\n@'
C3c   typed PECHB\r       b'PECHB\r\n'
C3c   typed Q             b'Q\r\nS 000321\r\n\r\n@'         <- echoed for the next program
C3c   typed \r            b'\r\n\r\n@'
C5    typed PBRKC\r       b'PBRKC\r\n'
C5    typed Q             b'Q'                              <- echoed, 1B does not return
C5    typed \r            b'\r\r\nS 000321\r\n\r\n@\r\n\r\n@'
C5c   typed PECHB\r       b'PECHB\r\n'
C5c   typed Q             b'Q\r\nS 000321\r\n\r\n@'         <- default break again
C5c   typed \r            b'\r\n\r\n@'
C6    typed PBRKB\r       b'PBRKB\r\n\r\n@'
C6    typed PECHB\r       b'PECHB\r\n'
C6    typed Q             b'Q\r\nS 000321\r\n\r\n@'         <- 4B 1 did not outlive 0B
C6    typed \r            b'\r\n\r\n@'
C7    typed PWAIT1\r      b'PWAIT1\r\n' + PROMAN lines
C7    typed \033          b'\r\nUSER BREAK AT       1B\r\n@'
```

The build runs of `lane2-nd100.sh` (ESCAPE typed after 10-15 s by the script) printed the same
messages: WAIT1 `USER BREAK AT       1B`, ECHC `USER BREAK AT       5B`, BRKC `USER BREAK AT      20B`.

## DEL at the @ prompt (for libxmsg BUGS B3, hdlcgw)

A third boot on a fresh private copy of the nd100x `ND5000.IMG` (md5 `7fa5fbba0c905ca2b828267d0d7e5fd8`),
the `lane2-lib.sh` machine, console of nd100x (`--pipe`), logged in as SYSTEM, no program run before.
Keys typed one at a time at `@`. The bytes are everything SINTRAN printed after each key, until 3 s of quiet:

| Key typed (hex) | Echoed (hex) | Echoed (text) |
|---|---|---|
| `a` 61 | `61` | `a` |
| `b` 62 | `62` | `b` |
| DEL 7F | `5e` | `^` |
| `c` 63 | `63` | `c` |
| CR 0D | `0d 0a 22 41 43 22 0d 0a 4e 4f 20 53 55 43 48 20 46 49 4c 45 20 4e 41 4d 45 0d 0a 0d 0a 40` | `\r\n"AC"\r\nNO SUCH FILE NAME\r\n\r\n@` |
| `x` 78 | `78` | `x` |
| DEL 7F | `5e` | `^` |
| DEL 7F, line now empty | `07` | BEL |
| CR 0D | `0d 0a 0d 0a 40` | `\r\n\r\n@` |

Rule: at the `@` prompt DEL echoes one byte, `^` (5Eh). It does not echo backspace-space-backspace,
and the deleted character stays on the screen. The character is taken out of the line: the command
processor read `AC`, so `b` was removed. DEL on an empty line echoes BEL (07h) and nothing else.
NOT MEASURED: DEL inside a program's `1B` read, other echo strategies, and terminals other than the
console (a telnet or HDLC terminal could differ if its terminal type differs).

## BS (08h) and CTRL-A (01h) at the @ prompt (for libxmsg BUGS B3, hdlcgw)

A fourth boot on a fresh private copy of the nd100x `ND5000.IMG` (md5 `7fa5fbba0c905ca2b828267d0d7e5fd8`),
the `lane2-lib.sh` machine, console of nd100x (`--pipe`), logged in as SYSTEM (the log in was the line
typed before the first test). Keys typed one at a time at `@`; the bytes are everything SINTRAN printed
after each key, until 3 s of quiet. The lines were typed in this order, so each "previous line" is the
one above it.

| Key typed (hex) | Echoed (hex) | Echoed (text) |
|---|---|---|
| `a` 61 | `61` | `a` |
| `b` 62 | `62` | `b` |
| BS 08 | `53 54 45 4d` | `STEM` |
| `c` 63 | `63` | `c` |
| CR 0D | `0d 0a 22 41 42 53 54 45 4d 43 22 0d 0a` + `NO SUCH FILE NAME` `0d 0a 0d 0a 40` | `"ABSTEMC"` ... `@` |
| BS 08, empty line | `41 42 53 54 45 4d 43` | `ABSTEMC` |
| CR 0D | as above, `"ABSTEMC"` | |
| `x` 78 | `78` | `x` |
| BS 08 | `42 53 54 45 4d 43` | `BSTEMC` |
| BS 08 again (at the end of the previous line) | `07` | BEL |
| CR 0D | `... 22 58 42 53 54 45 4d 43 22 ...` | `"XBSTEMC"` |
| `a` 61, `b` 62 | `61`, `62` | |
| CTRL-A 01 | `5e` | `^` |
| `c` 63 | `63` | `c` |
| CR 0D | `0d 0a 22 41 43 22 0d 0a` + `NO SUCH FILE NAME` `0d 0a 0d 0a 40` | `"AC"` |
| CTRL-A 01, empty line | `07` | BEL |
| CR 0D | `0d 0a 0d 0a 40` | |

Rule: at the `@` prompt BS (08h) is NOT a delete. It copies the rest of the previous input line,
from the current column to its end, into the line and echoes it (the first test: `ab` + the
previous line `SYSTEM` from column 3 = `ABSTEM`). On an empty line it copies the whole previous
line. With nothing left to copy it echoes BEL (07h). CTRL-A (01h) is a delete and behaves exactly as
DEL (7Fh): echo `^`, the character leaves the line, BEL on an empty line. The command line is read
in capitals (`a` became `A` in the quoted name).
NOT MEASURED: whether the BS copy stops at a shorter previous line in other ways, BS or CTRL-A inside
a program's `1B` read, and terminals other than the console.

## Probes

In `tools/image/nd100-probes/`:

| Probe | What it does |
|---|---|
| `ECHA.MAC` | `3B` with T=1, A=177777B (-1, no echo), X = 8-word table, then `0B` |
| `ECHB.MAC` | `1B` with T=1, prints CR LF, `N` (P+1 return) or `S` (skip return), A in octal, CR LF, then `0B` |
| `BRKA.MAC` | `4B` with T=1, A=0 (strategy 0), D=0, X = 8-word table, then `0B` |
| `BRKB.MAC` | as BRKA with strategy 1 (break on control characters only), then `0B` |
| `BRKC.MAC` | `4B` strategy 1, then the body of ECHB |
| `ECHC.MAC` | `3B` -1 as ECHA, then `1B` on device 1, then `0B` |
| `WAIT1.MAC` | `SAT 1`, `MON 1`, `JMP *+1`, `MON 0` |

The calling forms are from the MAC examples of the manual (ND-860228.2, `3B_SetEcho.yaml` and
`4B_SetBreak.yaml`): `3B` T = device, A = strategy, X = table; `4B` adds D = the number of characters.
Started with `lane2-nd100.sh OUT ECHA.MAC ECHB.MAC BRKA.MAC ECHC.MAC WAIT1.MAC BRKB.MAC BRKC.MAC`
(program names are `P` + the probe name). The experiment steps were typed by a throw-away script
through `nd-session.sh keys` / `quiet`. It is not kept.
