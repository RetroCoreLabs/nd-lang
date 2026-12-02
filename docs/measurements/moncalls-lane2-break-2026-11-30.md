# Break characters, 313B, 21B, 13B and 214B under SINTRAN III (lane 2), 2026-11-30

Run by the nd-lang session. "SINTRAN III" here is SINTRAN III VSX/500 L (the real system software) on the
nd100x emulator with its emulated ND-5000: lane 2. Both are emulators; no real ND hardware was
used. Follows `moncalls-lane2-2026-11-30.md`.

## 1. How the runs were made

As in `moncalls-lane2-2026-11-30.md` section 1: a private copy of nd100x's `ND5000.IMG` (it holds
`MON-CALL-LIB-A00:NRF`), the SMD-only machine of `tools/image/lane2-probes.sh`, the probe put on
the copy as `(SYSTEM)NAME:PLNC` with CR LF line ends. On the console: ESC, `SYSTEM` with a blank
password, `SET-AVAIL`, `ND` until it answers `ND-5000: `, `START-SWAPPER`, `EXIT`; then
`ND PLANC-500-G00`, `COMPILE NAME,TERMINAL,"NAME:NRF"`, `EXIT`; `ND LINKER-B01`, terminal type
`6`, `OPEN-DOMAIN "NAME"`, `LOAD NAME`, `LOAD (SYSTEM)MON-CALL-LIB-A00`, `CLOSE`, `EXIT`;
`ND NAME`. The probes were first compiled and run on lane 1 (nd500x) to check they compile.

Input to a running program: the probe prints `R<k>` on a line of its own and then calls 313B
over and over until the bytes it waits for are in the buffer (at most 3,000,000 calls). The
driver waits for `R<k>` on the console and only then types the bytes. So every byte below was
typed while the program was running, after any SetBreak it made before `R<k>`. Typed bytes were
not echoed while unread.

Every number below is printed by the program with `OUTPUT(1,'I8',...)` or `'I12'`. `313B` is
`MONITOR_CALL(313B, 1, n1, n2)`; `#MON_P` makes the 2-argument call, so n1 is NoInBuffer (W1)
and n2 is NoUntilBreak (`moncalls-lane2-2026-11-30.md` section 4).

## 2. Probe MC26: break characters, 313B, 13B, 21B

The program, in order: for each step, `R<k>`, wait, print `n1 n2`, then `MONITOR_CALL(13B, 1)`
(ClearInBuffer) and 313B again. SetBreak is `MONITOR_CALL(4B, 1, s, tbl, 0)` with `tbl` 8 zero
words; it took no error return for 0, 1 and 2.

| step | SetBreak before | typed | n1 n2 | after 13B |
|---|---|---|---|---|
| R0 | none | `QW` | 2 1 | 0 0 |
| R1 | none | `AB` CR `C` | 4 1 | 0 0 |
| R2 | none | `A.B;` | 4 1 | 0 0 |
| R3 | none | `ab` ctrl-A `cd` | 5 1 | 0 0 |
| R4 | 1 | `QW` | 2 0 | 0 0 |
| R5 | 1 | `AB` CR `C` | 4 3 | 0 0 |
| R6 | 1 | `ab` ctrl-A `cd` | 5 3 | 0 0 |
| R7 | 0 | `QW` | 2 1 | 0 0 |
| R8 | 2 | `AB CD` | 5 0 | 0 0 |

Then with SetBreak 1, `MONITOR_CALL(21B, 1, nb, big)` (`BYTES : big(0:15)` filled with `.`, `nb`
-7 before), in a routine with `ON ROUTINEERROR`:

| step | typed | n1 n2 before | raised | nb | big(0..15) | n1 n2 after |
|---|---|---|---|---|---|---|
| R9 | `ABCDEFGHIJ` CR | 11 11 | no | 8 | 101 102 303 104 305 306 107 110B, then `.` x 8 | 3 3 |
| R10 | `XY` CR | 3 3 | no | 3 | 330 131 215B, then `.` x 13 | 0 0 |

(The bytes are printed in decimal by the probe: 65 66 195 68 197 198 71 72 and 216 89 141; shown
here in octal.) SINTRAN III echoed the bytes when 21B read them (`ABCDEFGH`, `XY`).

What it settles:

- **Before any SetBreak every character is a break character** for an ND-500 program's
  terminal: NoUntilBreak 1 for letters, punctuation and control characters alike, the same as
  strategy 0. Who set that (the ND-500 monitor, the PLANC runtime or SINTRAN) was not looked at.
- **Strategies 0, 1 and 2 break as SINTRAN's tables BRK0, BRK1 and BRK2 say** (SINTRAN III/VSX
  System Documentation, ND-820023-1 EN, section 12.9.3): 1 breaks on CR and ctrl-A, not on
  letters; 2 does not break on space. NoUntilBreak counts up to and including the first break
  character, 0 when there is none.
- **13B ClearInBuffer empties the buffer.**
- **21B InUpTo8Bytes** takes the [count][address] descriptor `#MON_P` makes of a BYTES
  parameter, writes at most 8 bytes where the address points and nothing after them, ends after a
  break character, puts the byte count in its second parameter, and takes no error return. The
  bytes carry the terminal's even-parity bit in bit 7.

The table words of strategy 2 have bit 11 of word 2 set, which is `$`; the manual's text for
BRK2 does not list `$`. `$` was not typed, so it is not settled which is right; ndmonlib uses the
words.

## 3. Probe MC25: 214B GetUserName

`MONITOR_CALL(143B, mo, idv, odv, ui)` (ExecutionInfo) for user SYSTEM printed `0 1 1 0`: user
index 0. Then 214B in routines with `ON ROUTINEERROR DO TRUE =: failed; ERRCODE =: ec ENDON`,
`BYTES : nm(0:31), rs(0:63)` filled with `.`, `rf` -7:

| call | raised | ERRCODE | written |
|---|---|---|---|
| `MONITOR_CALL(214B, nm, 0, 0)` | yes | 268435888 (2000000660B) | nothing |
| `MONITOR_CALL(214B, nm, 0, 0, rf, rs)` | yes | 176 (260B) | nothing, `rf` still -7 |
| `MONITOR_CALL(214B, nm, 0, 0)` again | - | - | protect violation, logical address 12B, P 3205B |

Error 260B is "File-access reentrant segments not loaded" (SINTRAN III Monitor Calls, appendix A).
P 3205B lies in MON-CALL-LIB (the linker put the program at 0..1647B and the library after it).
On lane 1 (nd500x with ndmonlib) the same probe raised on the first call too and trapped on the
same call at address 12B, so the trap comes from the library's routine, not from the monitor.

So from a PLANC-500 program no form tried names a user on this pack. ndmonlib is not changed for
214B: the ND Linker calls 214B and runs under SINTRAN III, so its own call form is answered, and
that form was not measured (ndmonlib `docs/BUGS.md` M3).

## 3b. Probe MC27: 66B, 1B, 71B, 267B, 307B, 36B

Run on a second fresh copy of the pack, same steps. Each call in a routine with
`ON ROUTINEERROR`; printed: raised (1/0), ERRCODE, the output parameter.

| call | typed | printed |
|---|---|---|
| `MONITOR_CALL(66B, 1, v)` | nothing | 0 0 0 |
| R0, then 313B | `QWE` | 3 1 |
| `MONITOR_CALL(66B, 1, v)` | | 0 0 3 |
| `MONITOR_CALL(1B, 1, v)` three times | | 0 0 321B; 0 0 327B; 0 0 305B |
| 66B again | | 0 0 0 |
| `MONITOR_CALL(71B, 1)`, R1, then 313B | `A` ESC `B` | 3 1 |
| 1B three times | | 0 0 101B; 0 0 33B; 0 0 102B |
| `MONITOR_CALL(72B, 1)`; `MONITOR_CALL(267B, 10, 1, r)` | | 0 0 0 |
| `MONITOR_CALL(267B, 1, 2, r)` | | 0 0 0 |
| `MONITOR_CALL(307B, 1, 0, 1)`; 1B; `MONITOR_CALL(307B, 1, 0, 0)` | nothing | 0 0; 1 3 -7; 0 0 |
| `MONITOR_CALL(36B, 1, 0, 1)`; 1B; `MONITOR_CALL(36B, 1, 0, 0)` | nothing | 0 0; 1 3 -7; 0 0 |

So: 66B gives the bytes waiting, with no error; 1B gives the bytes with the even-parity bit; after
DisableEscape an ESC is an ordinary byte (33B) and the program goes on; TimeOut gives
RestartReason 0 (how long it waited was not measured); with No Wait on, 1B with nothing typed
takes the error return with error 3 and leaves its parameter alone, for 36B and 307B alike.

## 4. What changed in ndmonlib

ndmonlib commit 32d1f2a (not pushed; nd-lang's submodule pointer is not moved):

- `mon_is_break_char` uses BRK0..BRK6 and, before any SetBreak, breaks on every character; 313B
  NoUntilBreak counts with it (ndmonlib BUGS.md M1 closed).
- 21B is implemented as above (it was a stub); a device other than the own terminal is refused.
- 13B empties the own terminal's typed-ahead input (it did nothing); other devices are refused.
- 503B InputString keeps its own older break rule; it was not measured (ndmonlib BUGS.md M5).

ndmonlib commit b623bfd (not pushed): 66B, 36B and 307B implemented as in section 3b for the own
terminal's input (they were stubs; other devices and the output part are refused by name), and
1B gives error 3 with No Wait on. 267B is still a stub. NDInsight commit fd0a4cff and ndmonlib's
copy hold the YAML notes of 1B, 36B, 66B, 71B, 267B and 307B.

The YAML files of 4B, 13B, 21B, 214B and 313B (NDInsight `Developer/MON/calls`, commit 5a6dfc8a,
and ndmonlib `metadata/calls`) say the same, each with a `changes:` list.
