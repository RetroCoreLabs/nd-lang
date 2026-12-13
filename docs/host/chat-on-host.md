# The chat server and client on the host

Measured 2026-10-12, Debug build with `-fsanitize=address,undefined`, WSL Ubuntu, GCC 11.4 (and,
for section 6, MinGW GCC 16.2.0 from w64devkit on Windows). The compiler is the tree of that day.

## 0. Result

- **Both programs, compiled by `planc --emit c`, link and run on the host.** The server prints
  the line the real one printed, `CHATSV: room open, port      4 command      5 trunk      6`.
  The client, driven with the script of the real runs, writes a console stream that equals the
  stream the REAL client wrote on real SINTRAN, token for token, except for two named places
  (section 4).
- **Gate:** `e2e_chat_host` (ctest), 11 checks, 0 failed, 10 seconds. It starts `ndxmsgd`, the
  server and the client, feeds the client the script, and compares the stream.
- **What had to be written:** the XMSG library `ndlibxmsg` (`docs/host/ndlibxmsg.md`), the monitor
  call routines `MON1` ... `MN120` (`src/planc/runtime/planc_monlib.c`), the screen library `ndlibscreen`
  (VTM and PLANC-SCREEN-H, `src/planc/runtime/ndlibscreen`), a terminal module that can ask "is a byte
  there?" (`src/planc/runtime/planc_term.c`), and host handlers for five monitor calls ndmonlib has only
  a stub for (`src/planc/runtime/planc_monx.c`, owner question Q19).

## 1. What stopped them (the first link, before any of this existed)

`planc --emit c` went through for all four main sources. Linked with `libplanc.a` alone, every
name that was missing, from the linker's own list (`undefined reference to planc_p_NAME`):

| Program | Missing names | Kinds |
|---|---|---|
| Server (`CHATSV`, `CHATLIB`) | 21 | 7 monitor call routines (`MN113 MN117 MN120 MON11 MON2 MON43 MON50`), 14 XMP routines (`XMPBLET XMPFGET XMPFM2P XMPFMST XMPFP2M XMPFRCV XMPFREA XMPFREL XMPFWRI XMPINFC XMPOPCN XMPOPNM XMPROUT XMPSEND`) |
| Client (`CHAT`, `CHATARR`, `CHATLIB`) | 30 | 10 monitor call routines (`MN113 MON1 MON16 MON2 MON3 MON43 MON50 MON66 MON71 MON72`), 9 XMP routines (`XMPBLET XMPFGET XMPFMST XMPFOPN XMPFRCV XMPFREA XMPFREL XMPROUT XMPSEND`), 6 PLANC-SCREEN-H routines (`BLANKSCREEN BYTDIS FRAME FULLBAR INTDIS RESETSCREEN`), 5 VTM routines (`VTCREC VTDSCR VTINBT VTPCUR VTWBUF`) |

The monitor call routines are called MONn in the sources and are not `MONITOR_CALL`; they come
from the Monitor Call Package on the ND machines. Past the link, the programs make these
MONITOR_CALLs and routine calls that reach a monitor call, and ndmonlib has only a stub for
four of them and hands one over in a form `#MON_P` does not give:

| Call | Used by | State in ndmonlib (revision `f77cdbd`) | On the host now |
|---|---|---|---|
| 66B InBufferSpace | client (`MON66`, 5 places) | stub | host handler |
| 267B TimeOut | server and client (`MONITOR_CALL('TimeOut')`) | stub | host handler |
| 307B TerminalNoWait | client (2) | stub | host handler |
| 36B NoWaitSwitch | client (2, only if 307B fails) | stub | host handler |
| 214B GetUserName | client (1) | handler, refused by BUGS.md H1 | host handler (writes where the string descriptor points) |
| 512B, 513B XMSGCallA/B | the XMP routines of the ND-500 | no handler | not needed: the XMP routines are native C |
| the other six of H1 (22B 24B 122B 162B 313B 327B) | not used by the chat | refused | still refused |
| 104B SuspendProgram | `MN104` is imported by the client and never called | stub | not needed |

## 2. What was written

| What | Where | Test | Checks |
|---|---|---|---|
| Monitor call routines `MON1 MON2 MON3 MON4 MON11 MON16 MON17 MON43 MON50 MON66 MON71 MON72 MN104 MN113 MN117 MN120` | `src/planc/runtime/planc_monlib.c` | `host_unit_monlib` | 37 |
| The terminal: byte queue, "how many bytes are there", sleep that a key or a bell ends, raw mode on a tty | `src/planc/runtime/planc_term.c` | `host_unit_term` (POSIX) | 25 |
| Host handlers 36B 66B 214B 267B 307B | `src/planc/runtime/planc_monx.c` | `host_unit_monx` | 32 |
| XMSG: kernel, process `ndxmsgd`, client, XMP routines | `src/planc/runtime/ndlibxmsg/` | `host_unit_xmsg` | 191 |
| Screen: VT100 model, VTM, PLANC-SCREEN-H | `src/planc/runtime/ndlibscreen/` | `host_unit_screen` | 76 |
| The pair | `tests/host/e2e_chat_host.c`, `chat_host_server`, `chat_host_client` | `e2e_chat_host` | 11 |

`host_unit` (160) and `host_unit_mon` (72) are as before. The back end got one line: a routine
that nothing calls is declared `static __attribute__((unused))`, because the chat client has two
(`POLLKEY`, `TYPEDIS`) and the generated C is compiled with `-Wall -Wextra -Wpedantic -Werror`
(`src/planc/be-c/emit_c.c`). The test for that is that the client builds in `e2e_chat_host`.

## 3. How a run is done

```
ndxmsgd --port 4750 &                       # START-XMSG: once, first
PLANC_SINTRAN_ROOT=... PLANC_SINTRAN_USER=SYSTEM  chat_host_server &
PLANC_SINTRAN_ROOT=... PLANC_SINTRAN_USER=SYSTEM  chat_host_client      # at a terminal
```

`PLANC_XMSG_PORT` (default 4750) names the port of `ndxmsgd` for the programs; the system number
of the machine is `PLANC_XMSG_SYSTEM` (default 100, the measured machine was D100, which is where
`SYSTEM@D100` on the client's header comes from). The server needs no terminal. With no
`ndxmsgd` running the client's first XMP call answers 16933 (`XMXENRU`, XMSG not running), as on
SINTRAN without START-XMSG: the client prints `xmpfopn  status  16933 library error, XMX offset
37` and ends, the server prints `CHATSV: cannot open the room` and `SV: opn st= 16933` and ends
(both run, exit 0).

## 4. The screen stream against the real one

Script, the same as the ND-100 and ND-500 pair runs (`docs/chat/status.md` 5.5): `hello world`,
`/who`, a key, `/list`, a key, `/nick ANNA`, `second line`, `/topic the topic`, `/exit`.
Oracle: the console stream of the real ND-500 client with the real ND-100 server on SINTRAN III
(`tests/host/chat/real-client-console.bin`, the "C500" run of section 12 of `docs/chat/status.md`).
Both streams are cut into tokens (an escape sequence, a line drawing character, a line end, a
run of text). Real: 1410 tokens up to the program's last one; host: 1408. Everything is the
same except:

| Difference | Where | Why | Held by |
|---|---|---|---|
| The real stream has `ESC [ 13 ; 25 H` after the 31 blanks of row 13 and before `ESC [ 14 ; 25 H`. The host stream does not. | the two places where the chat clears a panel (`VTCREC` over 7 rows) | In both places it comes exactly 201 bytes after the start of the output (the `ESC [ 22 ; 4 H` of the call before, then 194 bytes of clearing). It looks like the real VTM's output buffer being flushed and a cursor position being sent after it; **that is a guess**. The frame, which is longer, has no such position. Not understood: BUGS.md H7 | the test allows exactly that token in exactly that place and requires exactly two |
| CR LF is LF | every line end of the program's own text | `planc_outbt` writes the host's line end (`docs/host/design.md` section 6) | made equal in the comparison |
| Date and clock | the header and the chat lines | the real run was 1988-12-16; the host clock is pinned (`ND500X_PIN_CLOCK`) so that the minute does not change | made equal in the comparison |
| `ESC [ 2 J` etc. at the end, then `@` | after the program | SINTRAN's own prompt, not the program | the compared part ends at the program's last token |

Not in the stream and not the same: the first run on a terminal on SINTRAN prints the menu of
terminal types and asks for one (14 types listed, "What is your terminal type?"). The host asks
nothing: ndmonlib's `16B` gives type 6 (`ND500X_TERMINAL_TYPE` changes it) and the screen library
knows only type 6; another type stops the program with a message that says so.

Also compared, other real runs of the same script (tokens of `RR`, `RO`, `OR`, `OO` of the real
runs, with `tools/host/screen-diff.py`): against `OO` and `C500` the host differs only in the two
cursor positions and the trailing prompt; against `RR`, `RO` and `OR` also in one redraw of the
header block where the clock minute changed during the real run (12 tokens).

## 5. Not verified

- **Only the one script.** `/join`, `/leave`, `/tell`, `/map`, `/w`, `/close`, a bare `/topic`,
  ctrl-W, function keys, paging back, a long line, a second window, the configuration file, a
  refused name, two clients, a client as another user: not typed on the host (the same list as
  `PLAN.md` phase 6 todo 1 for the ND machines).
- **A tty.** Every run was on pipes. Raw mode on a tty (`planc_term_raw`) and the keys VTM decodes
  from a real terminal (`vt_read_key`: cursor keys, page keys, PF1, backspace) are unit tested on
  bytes only, never with a terminal.
- **The server's long run, a second machine, the trunk.** No run past a few seconds; the trunk
  port is opened and nothing talks to it.
- **No-wait input.** `307B`/`36B` keep the flag; ndmonlib's `1B` does not return error 3 when
  no-wait is on and the buffer is empty. The chat asks `66B` before it reads, so it never meets
  that. A program that does is not served (`docs/host/ndmonlib-review.md` N11).
- **Other terminal types**, other screen sizes: stop with a message.
- **The real MONn routines and the real XMP code were not read** (the libraries are not on this
  machine in the form needed). They follow the manuals and the chat's own measurements
  (BUGS.md H6, H9).
- **macOS**: not built, no machine.

## 6. Windows (MinGW)

Done with w64devkit's GCC 16.2.0, CMake and Ninja, in a build directory of its own, without
sanitizers. `docs/host/windows-macos.md` has the commands.

| Part | Result |
|---|---|
| Configure | works, 234 handlers found |
| `planc`, `libplanc`, `ndlibxmsg`, `ndxmsgd`, `ndlibscreen`, the six host test programs, `chat_host_server`, `chat_host_client` | build; no `-Werror` stop on GCC 16 for these targets |
| `host_unit`, `host_unit_mon`, `host_unit_monlib`, `host_unit_monx`, `host_unit_xmsg`, `host_unit_screen` run natively | 160, 72, 37, 32, 191, 76 checks, 0 failed |
| The pair, started by hand, the client's keys paced from a command script | joins `LOBBY` as `SYSTEM@D100`, `hello world`, `/who` panel, topic, `bye`; exit 0. Not compared with the real stream: the script was not the same |
| `e2e_chat_host` | not run: it forks. It says NOT RUN and ends with 77 on Windows |

Three faults of this round were found only by building on Windows: `winsock2.h` has to come before
`windows.h` (`planc_term.c`); `libplanc` needs `ws2_32` (`select`); and `xn_recv_some` read
`WSAGetLastError` after another call had changed it (`xmsg_net.c`, the same order is right on
POSIX too).
