# The host back end and its runtime library

`planc --emit c` turns the intermediate form (`src/planc/ir/ir.h`) into one C99 file
(`src/planc/be-c/emit_c.c`). That file is linked with `libplanc` (`src/planc/runtime/`). The program must print
what the same source prints when the real PLANC-500 G compiler and the ND Linker build it for
the ND-500. The gate is the ctest target `e2e_host` (`tests/host/e2e_host.c`).

Measured facts this design rests on are in `docs/host/measurements.md` ("HM n").

## 1. Storage: one address space, ND-500 byte order

- The runtime owns one byte array, `planc_mem`. A PLANC address is a 32-bit offset into it. It is
  never a host pointer. Addresses below `planc_mem_top` are valid; anything else stops the
  program with a message (`planc_bad_address`).
- The data of a module is one stretch of that array (`planc_place`), on a multiple of four.
  Inside it every data-element lies at the offset the front end gave it (`ir_var.offset`). After
  the data-elements come the string literals, each as: the text, zeros up to a multiple of four,
  and 12 bytes for its descriptor - the layout `src/planc/be-nd500/emit.c` writes. (The byte after a
  format text matters: the real number reader looks one byte past the text, HM 5.)
- A data-element is read and written only with `planc_ld1/2/4` and `planc_st1/2/4`
  (`src/planc/runtime/planc_rt.h`), which put the most significant byte first. No data-element is a C
  variable. So equivalence, `FORCE`, records, BYTES over other data and monitor call parameters
  see the bytes the ND-500 has.
- The first 256 addresses hold no data, so `NIL` (0) is the address of nothing declared. A read
  or write there stops the program with PROTECT VIOLATION (exit status 4), as SINTRAN III stops it
  for an address in segment 0 (HM 4; BUGS.md H18; owner, PLAN.md B5, 2026-10-15).
- The stack array (`INISTACK`) and every heap array (`NEW ... IN array`) are data-elements, so
  frames and heap blocks are inside the same address space.
- A routine address (`ADDR routine`) is a number the runtime gives out for a C function
  (`planc_routine_address`), from `E0000000H` up, never 0, the same number for the same routine.
  `planc_call_pointer` turns it back; any other value stops the program.

## 2. Registers

What a program can see across a call are globals of the runtime: `planc_w1` (in-value,
out-value, error value), `planc_w2`, `planc_w3` (parameters of `#APPD` and `#REMV`),
`planc_tos`, and `planc_k`, the flag K. K is a real flag as on the machine, not a C return
value, because code that is not a call changes it too: a text store leaves it (`SMOVE`), a fill
sets it (`SFILL`), a routine inside a routine clears it (`CLRK`).

Inside one expression, register 1 is a C temporary `t[n]` of type `uint32_t`: the value in the
low bytes, the rest zero after a narrow load or a narrow operation, as the manual says for the
register (ND-500 Reference Manual lines 2718, 4636, 4680, 5006).

## 3. Routines, frames and the two exits

A routine is `void f(uint32_t pb)`; `pb` is the frame of the caller. On entry it does what `ENTS`
does (`planc_ents`): the new frame lies where the caller's `B.10B` points, `PREVB` and the new
`B.10B` are written, and the C variable `B` holds its address. The frame layout is the ND-500's:
PREVB 0, RETA 4, FREES 10B, ERRCODE 14B, N 20B, parameters from 24B, then value slot and locals
at the offsets of the front end. `RETA` is not written: the host has no return address.

- A call stores the parameters at `R + offset` with `R = B.10B`, puts the in-value into
  `planc_w1` and calls the C function. Values that need code are worked out first.
- `RETURN` is `planc_k = 0; return`; `ERRETURN` puts the value into `planc_w1` and is
  `planc_k = 1; return` (`RET` and `RETK`).
- After a call: `if (planc_k) return;` - `IF K RET`, which returns with K still set (manual line
  8158), so an error goes up through every routine that has no handler.
- In the main program `IF K RET` with K set is a stack underflow. That is a trap condition and
  no trap is enabled: nothing happens, the program goes on with K set (HM 3). The C code has
  nothing there.
- Handlers, routines inside routines and the bodies of `FOR` over a list are code inside the
  same C function. A call of one sets the C variable `ret` to the number of the place to come
  back to and jumps; the entry stores `ret` into its slot of the frame, where the ND-500 stores
  the return address; the return loads the slot and goes through one `switch` at the end of the
  function. No `setjmp`, no signals.
- A routine with `INISTACK` of its own does `ENTM` (`planc_entm`) and puts `TOS` back before
  every way out.
- A `STANDARD` routine and `#MON_P` get addresses: the caller writes the count into `N` and
  the addresses from `24B` on of the frame to come - what `CALL` with operands and the entry
  instruction do together. A value passed that way is first stored into a word of the caller's
  frame after the front end's part of it.

Stack overflow is not tested: on the ND-500 it is a trap condition that is not enabled, and the
program writes on. The host does the same inside the address space.

## 4. Arithmetic

`+ - *`, negate and invert are done on `uint32_t` and cut to the size of the operation.
Divide, MOD, `**`, SHIFT and ABS are runtime routines (`src/planc/runtime/planc_arith.c`) that give the
ND-500 result in every case, also where C has none (HM 1). Compares pick the sign with
`planc_s1/2/4` or `planc_z1/2/4`.

The order in which operands are worked out and the moment storage is read are those of
`src/planc/be-nd500/emit.c`, function by function.

## 5. The library

One C routine for each entry of the ND library the compiler calls; each names the ND entry and
says where its behaviour comes from. The algorithms are the real library's, read from its
machine code (HM 5), not the manual's wording.

| C routine | ND entry | |
|---|---|---|
| `planc_uti4`, `planc_utby`, `planc_utbo` | `#UTI4`, `#UTBY`, `#UTBO` | `src/planc/runtime/planc_io.c` |
| `planc_demand`, `planc_new`, `planc_dispose` | `#DEMAND`, `#NEW`, `#DISPOSE` | `src/planc/runtime/planc_lib.c` |
| `planc_appd`, `planc_remv` | `#APPD`, `#REMV` | |
| `planc_fata` | `#FATA` | prints `(HOST)` in place of the address (BUGS.md H2) |
| `planc_mon_p` | `#MON_P` | `src/planc/runtime/planc_mon_ndmon.c`: the real routine, then ndmonlib (section 5a) |
| `planc_leave` | `CALL 37'0B,0B` | monitor call 0, made in ndmonlib |

The library routines keep no frame on the PLANC stack (the real ones do), except `#MON_P`,
whose frame holds what the monitor is handed addresses of.

## 5a. Monitor calls

`MONITOR_CALL` is two layers on the ND-500 and two layers here (`src/planc/runtime/planc_mon_ndmon.c`):

1. **`#MON_P`**, the library routine the compiler calls. It belongs to ND's Monitor Call
   Package, not to the monitor. It is written out as it was read from its machine code: a table
   says for each call number which operands are single values, texts or arrays; a text is copied
   onto the stack, its blanks at the end cut and an apostrophe put behind; the monitor is called;
   a result the monitor gave in register W1 is stored into a parameter. After a call that went
   well W1 is 0 and K is clear; after an error K is set and W1 holds the code.
2. **The monitor.** That is ndmonlib (`external/ndmonlib`, built into `libplanc.a`). The binding
   fills in its call record as the ND-500 emulator does, with functions that read and write the
   program's byte array a byte at a time.

A call ndmonlib has only a stub for, a call that needs something a native program does not have
(segments, an RT description, a command processor), and a call where ndmonlib's handler and
`#MON_P` do not fit stop the program with a message that names the call by number and name.
The list, call by call, is `docs/host/ndmonlib-review.md` section 4.

**Start and stop.** `planc_start` starts the monitor library (`planc_mon_start`) before any code
of the program runs; a monitor call before that, or after the stop, ends the program with a
message. `planc_mon_stop` closes every file the program left open and deletes its scratch
files. It is registered with `atexit`, so it runs at the end of the main program, at monitor
call 0 and at the runtime's own stop. It does not run when the program is killed from outside
or calls `abort`.

**Where the settings come from.** Environment variables, read once at the start:

| Variable | Meaning | Without it |
|---|---|---|
| `PLANC_SINTRAN_ROOT` | the host directory that holds one directory for each SINTRAN user | `.`, the current directory |
| `PLANC_SINTRAN_USER` | the user whose directory a file name without `(USER)` means | `GUEST` |
| `PLANC_COMMAND_LINE` | the text logical device 0 gives (the command the program was started with) | empty: the first byte read is a carriage return |
| `PLANC_SCRATCH_FILE` | `1`: file number 100B is opened as a scratch file at the start | no file 100B |
| `PLANC_MON_LOG` | `1` to `5`: ndmonlib's log on standard error (1 errors ... 5 everything) | no log |
| `PLANC_MON_OUT_FILE` | a host file that gets every byte the program passes to monitor calls 2B OutByte and 504B OutputString, as passed (bit 7 and 0 bytes kept), any device, and every byte the OUTPUT routines send to device 1 (the real library sends those with 2B). Used by the screen gate (BUGS.md P40) | not written |
| `PLANC_ECHO_FILE` | a host file that gets the terminal driver's echo of typed keys (and the BEL for a dropped key) instead of the terminal; the program's own output stays on the terminal | the echo goes to the terminal with the rest |

So with nothing set, the file `(USER)NAME:TYPE` is `./USER/NAME.TYPE` and `NAME:TYPE` is
`./GUEST/NAME.TYPE`. Two things to know: ndmonlib makes the user's directory the first time a
name is looked up, also when the file is not there; and a name that is not found in the user's
directory is looked for in `./SYSTEM`, as SINTRAN looks on user SYSTEM. A program that makes
no file call touches no directory.

**Where this is not SINTRAN.**

- On SINTRAN every terminal has the scratch file 100B open. Here it is off unless asked for,
  because ndmonlib would make a directory `SCRATCH` in the root for every program that runs.
  A program that uses file 100B without it gets error 132B (no file opened with this number).
- The time of call 11B counts from the start of the program, not of the system.
- The user, the root and the command line are settings of the host, not a log-in.
- ndmonlib also reads three variables of its own, named after the emulator:
  `ND500X_PIN_CLOCK` (a fixed clock), `ND500X_KEEP_SCRATCH`, `ND500X_TERMINAL_TYPE`.

**The terminal.** Logical device 1 is standard output and standard input. Output goes through
`planc_outbt` (section 6). On input a line feed is handed to the program as a carriage return,
the line end key of an ND terminal. A program that reads when no byte is there waits in the C
library's read - on the ND-500 the monitor makes it wait; seen from the program it is the same.
When standard input has ended and the program still reads, it stops with a message. ndmonlib
takes the byte 33B (escape) from the terminal as the break key and ends the program, unless
the program switched that off with monitor call 71B. Input was tried with the chat client over pipes
(`docs/host/chat-on-host.md`), not on a tty.

## 5b. The monitor call routines MONn

A program that declares `IMPORT (ROUTINE VOID,BYTE (INTEGER) : MON1)` calls a routine of the
Monitor Call Package, not `MONITOR_CALL`. `src/planc/runtime/planc_monlib.c` has 16 of them (the ones in
ND-60.117.5 appendix E that the chat and VTM use). Each builds the operands #MON_P would get and
calls `planc_mon_call`, so a MONn call goes through the same two layers and a stub in ndmonlib
stops the program with a message that names it. The real routines' machine code was NOT read
(the library is not on this machine in a form to disassemble): signatures from the manual, the
order of the monitor call's parameters from ndmonlib's handlers (BUGS.md H6).

## 5c. The terminal, input side

`src/planc/runtime/planc_term.c` is the one reader of standard input. It keeps a queue of bytes, answers
"how many bytes are there" without waiting (what 66B InBufferSpace needs), sleeps for a time that a
key or a message ends early (what 267B TimeOut needs), and puts a tty into raw mode (no echo, no
line editing; the signal keys stay). The sleep watches one descriptor, the connection to the
message system (`docs/host/ndlibxmsg.md`). Tried with pipes and files; a tty only by reading.

## 5d. Host handlers (optional)

`src/planc/runtime/planc_monx.c`, an object that is linked only into programs that want it, registers host
handlers for 36B, 66B, 214B, 267B and 307B (ndmonlib has stubs, and for 214B a form `#MON_P` does not
give). Owner question Q19. `docs/host/ndmonlib-review.md` N10 and N11 have what each does.

## 5e. XMSG and the screen

`src/planc/runtime/ndlibxmsg` (`docs/host/ndlibxmsg.md`) is the XMSG library for native programs and
`src/planc/runtime/ndlibscreen` the VTM and PLANC-SCREEN-H routines of the chat client, for a VT100
(terminal type 6). `docs/host/chat-on-host.md` says how the chat runs on them and what was
compared with the real runs.

## 6. The terminal

Device 1 is standard output. Bytes are written as the library sends them, with two changes
(`planc_outbt`): a carriage return directly followed by a line feed is not written - the pair is
the ND line end, the host's is the line feed - and the byte 0 is not written (HM 6). For any
other device the OUTPUT routines make monitor call 2B OutByte with it through ndmonlib, as the
real `#OUTBYT` does (since 2026-10-14, BUGS.md A10); ndmonlib's console takes devices 0 to 77B.
Through a monitor call a program can open files and write to them (section 5a).

## 7. Modules

All modules of one source file go into one C file and are placed together, in source order, the
first time an exported routine or the main program runs. `EXPORT` of a routine gives the C
function the name `planc_p_NAME`, of a data-element the function `planc_x_NAME`, which gives its
address; `IMPORT` uses those names. The C linker joins the files.

## 8. Refused

The back end stops with a message for: `ERRETURN` in the main program, a main program without
`INISTACK`, a `STANDARD` routine inside a routine or called through a pointer, a `WRITE`
parameter that is not a plain data-element, and any node kind it does not know. `INPUT` and
`REAL` never reach it: the front end refuses them.

## 9. Not checked

- Windows (MinGW GCC from w64devkit): the host targets build and the unit programs pass; macOS: not
  built (`docs/host/windows-macos.md`). The core of the runtime uses C99 and the C library; the
  terminal (`planc_term.c`) and `ndlibxmsg` also use sockets, `poll` and `termios` (POSIX), and
  Winsock on Windows.
- A big-endian host: the code does not depend on the host's byte order, but it was not run on one.
- What an uninitialised local holds differs from the ND-500 (other leftovers on the stack).
