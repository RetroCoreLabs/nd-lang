# Plan: SINTRAN state for the shells

Next: build step 1 (the RT description and its register block) so MON 27B answers from real shell
state; then step 2 (one session per terminal).

Owner request, 2026-12-01: find every SINTRAN structure the monitor calls expect, make C structs for
them, have the shell set-up fill them, and let the monitor calls read them. Several users over TCP,
each with their own state; on the ND-100 each user has a reusable area of 2 x 64K words.

This is an analysis and a plan. No code was written for it.

## 1. Why

Today ndmonlib answers a call from whatever the handler can reach: a global variable, a config file,
a fixed value, or a measured answer copied in. Examples, all in ndmonlib (commit 26f1dd0):

- 30B GetOwnRTAddress builds its own 26-word RT description at a made-up ND-500 address
  (segment 31, offset 1000H) the first time it is called.
- 143B ExecutionInfo returns fixed values for the mode and the input and output devices; only the
  user index comes from the config.
- 262B GetSystemInfo returns 24 bytes measured on lane 2.
- 27B GetRTDescr is a stop by name: the shell has nowhere to take the saved registers, the time
  words, the queue links and the status bits from (nd-lang docs/measurements/
  nd100-compilers-shell-2026-11-30.md section 16).

Every such answer is right for one program in one session. With two users, two programs or a
program started by another program, they are wrong in ways no test sees. The fix is the one the
owner described: the shell keeps the same records SINTRAN keeps, and the calls read them.

## 2. What the shells keep today

| Thing | Where | Per user? | Notes |
|---|---|---|---|
| Open files | ndmonlib `mon_file_table.c`: `open_files[]`, `reservation_table[]` | no, one global table | Has a nesting "generation" so a program started by 317B/70B closes only its own files. Holds host `FILE*` and an object-entry copy. |
| Terminal modes | ndmonlib `mon_terminal_state.c`: `terminal_states[]` by device number, echo/break tables, no-wait flags, 321B UE data | per device number, one process | Close to SINTRAN's terminal datafield already (echo and break tables are SINTRAN's). |
| Console I/O | ndmonlib `console_io` (one `ConsoleIO`), type-ahead ring, command buffer | no | One console per process. |
| Current user | ndmonlib `mon_config.c`: `g_current_user`, user index from a file under the SINTRAN root | no | `LOGIN` in the shell sets it. |
| Clock | ndmonlib `mon_clock.c`: system start, session start | no | 114B time used is "since session start". |
| Domain / run number | ndmonlib `mon_config.c`: `g_domain`, `g_run_number` | no | ND-500 only. |
| RT description | 30B's private 26 words | no | Made up, see above. |
| TCP | nd500x `nd500x_telnet.c`, nd100x `src/ndlib/telnetserver.c` | **one client** | nd500x's file says it is single-terminal on purpose. No fork, no per-connection state. |
| ND-100 program memory | nd100x `nd100x_shell.c`: bank 2 of a two-bank :PROG at the second 64K words of physical memory, page tables reset per program | one program at a time | The 2 x 64K word area exists, once. |

The clash: **every piece of state in ndmonlib is a file-scope `static`**. One process = one user =
one running program. Nothing can be "per user" until that is changed. This is the first thing that
has to move, before any new structure is worth adding, because a struct filled once per process
would just be a new global.

## 3. The structures

Sources, in order of trust: the carved L07 image (NDInsight `tools/sintran-segment-carver/
versions/L-VSX-500/`), the L07 symbol lists (NDInsight `SINTRAN/NPL-SOURCE/SYMBOLS/L07/`, names cut
to 5 characters), the manuals, then NDInsight write-ups. Marks: **[V]** read from carved bytes or a
lane-2 measurement; **[S]** offsets from a symbol list, use not carved; **[I]** inferred;
**[OPEN]** not known.

### 3.1 RT description (one per RT program; background programs have one per terminal)

Internal layout, 22 words (`5RTSI=26B`), offsets from SYMBOL-1-LIST, the same in K03, L07, M06
(NDInsight `SINTRAN/SINTRAN Structures/SINTRAN-STRUCTURES.md` section 2) **[S]**:

| Word (octal) | Name | Meaning |
|---|---|---|
| 0 | TLINK | time queue link |
| 1 | STATU | status bits |
| 2 | INPRI | initial priority |
| 3 | PRITY | priority (also TYPRI) |
| 4, 5 | DTIM1, DTIM2 | time of next start (32 bits) |
| 6, 7 | DTIN1, DTIN2 | interval (32 bits) |
| 10 | STADR | start address |
| 11, 12 | SEGM1, SEGM2 | segments |
| 13 | WLINK | execution or waiting queue link |
| 14, 15 | ACT1S, ACT2S | active segments |
| 16 | INIPR | initial page-table/ring bits |
| 17 | ACTPR | active page-table/ring bits |
| 20 | BRESL | reservation chain head |
| 21 | RSEGM | reentrant segment |
| 22 | BUFWI | buffer window |
| 23 | TRMWI | terminal window |
| 24 | N5WIN | ND-500 window |
| 25 | RTDLG | address of the register block |

Register block (pointed to by RTDLG) **[S]**: P, X, T, A, D, L, S, B in words 0..7, then a bitmap.

What the caller of 27B gets (26 words) and how each comes from the internal one: **[V]**, carved
from 016-S3SRPIT worker RDSC 037404B and measured with probe MONRA on lane 2 (nd-lang
docs/measurements/nd100-compilers-shell-2026-11-30.md section 16). Words 0..7 copy S0, packed S1/S16/S3,
S4..S7, S10, packed S11/S12; 8..15 copy the register block; 16..22 come from S13, packed S14/S15,
packed S17 with S1 bits, S20, S21, 0, S25; 23..25 are not written. A is the number of connected
devices (CNCNT on S+4 and S+23).

Note: the internal words that 27B reads at S+4 and S+23 for the device count are by offset the
time word and TRMWI; how a count comes out of them is **[OPEN]** until CNCNT 037350B is read.

### 3.2 Queues

All are links through RT descriptions or datafields, with heads at fixed addresses **[S]**
(SINTRAN-STRUCTURES.md section 7; NDInsight `SINTRAN/OS/02-QUEUE-STRUCTURES-DETAILED.md`):

| Queue | Head | Link | Order |
|---|---|---|---|
| time queue | BTIMQ 004012B | TLINK (RT word 0) | earliest first |
| execution queue | BEXQU 004013B | WLINK (RT word 13B) | priority, circular |
| monitor queue | MQUEU 004011B | MLINK (datafield word 5) | first in, first out |
| waiting queue of a device | BWLIN (datafield word 2) | WLINK | |
| reservations of a program | BRESL (RT word 20B) | RESLI (datafield word 0) | circular back to the owner |

In the shell these are not a scheduler. Only one program runs per session, so the execution queue
has the running program and nothing else; the time queue is empty unless 101B..103B/126B..130B are
built; a device waiting queue holds a program only while it is blocked in a read.

### 3.3 I/O datafield (one per device; a terminal has an input and an output half)

Standard 7-word head **[S]** (SINTRAN-STRUCTURES.md section 8.1): RESLI, RTRES (owner RT), BWLIN,
TYPRI (type and ring bits), ISTAT, MLINK, MFUNC.

Terminal part: the background fields sit at **negative** offsets from the datafield address. From
SYMBOL-1-LIST **[S]**: DFLAG -12B, ECHOT -11B, BRKTA -10B, BRKMA -15B (also in FILSYS-SYMBOLS and
RTLO-SYMBOLS with the same values). Many other names share these small negative values (they are
offsets in other datafield kinds), so the full terminal layout is **[OPEN]** and must be carved
from the terminal driver, not taken from the symbol list by value.

Warning: the "Terminal Datafield" table in `02-QUEUE-STRUCTURES-DETAILED.md` section 2.4 (BUFST,
SPEED, PARITY, DATABITS, ...) gives no source and does not match the symbol list. Do not use it.

### 3.4 File system: open files, object entries, user entries

- Object entry and user entry on disk: **[V]** NDInsight `SINTRAN/Filesystem/on-disk-format/
  object-entry.md` and `user-entry.md`. ndmonlib's `ObjectEntry` already follows the object entry.
- The open-file table in memory: FOFT 066072B / SOFT 066123B (find / set an open-file slot) and
  FOPEN 067432B in 006-S3FS **[I]** (NDInsight `SINTRAN/Filesystem/code-logic/s3fs-code-map.md`).
  An open file is a mass-storage file datafield; ndmonlib already copies one of its words (word 21B,
  the max byte pointer of a sequential write). The full layout is **[OPEN]**.
- User index and directory index: today from a config file under the SINTRAN root.

### 3.5 Segment table and page tables

Segment table entry, 8 words, **[V]** on L07 (NDInsight `SINTRAN/OS/
22-READING-RT-AND-SEGMENT-TABLES-FROM-MEMORY.md` section 3, read live over DAP). In the ND-100
shell the page tables are the emulator's real ones; in the ND-500 shell the domain's segments and
the process descriptor (N500DF, NDInsight `SINTRAN/OS/N500DF-STRUCTURE-COMPLETE-REFERENCE.md`).

### 3.6 Time

System clock words and the time used per program (TUSED 041303B in SYMBOL-1-LIST) **[S]**. The
format the calls return is measured (11B, 113B, 114B are built and measured). The RT description
time words DTIM1/DTIM2 hold the next start time in basic time units **[I]** (MONRA's word 3 changed
between runs).

### 3.7 System record

262B's 24 bytes, 340B ReadSystemRecord, 143B's mode: one table per shell, filled at start from the
system it stands in for (lane 2's measured values). Not per user.

## 4. Which calls read or write which structure

Method: the handler code in ndmonlib for the calls that are built, and the call's function for the
rest. Only 27B is carved down to the field level; for the others the column says which record the
call is about, not which words it touches. A keyword search of the YAML files was tried and gave
noise (every file mentions files, devices and ND-500), so it was not used.

| Structure | Calls (built in ndmonlib in **bold**) |
|---|---|
| RT description | **30B**, 27B, **100B**, 101B, 102B, 103B, **104B**, 105B, 106B, 107B, 110B, 126B, 127B, 130B, 134B, 135B, 136B, 137B, 151B, 152B, 406B, 207B; **0B**, **400B** (end the program) |
| register block | 27B, 165B, 166B, 420B; the trap and break paths |
| execution / time queues | 100B..107B, 126B..130B, 134B..137B, **104B** (suspend), 267B, 514B |
| device datafield, reservation | **122B**, **123B**, 124B, 125B, 140B, 141B, **144B**, **263B**, 330B, 332B, **45B** |
| terminal datafield | **1B**, **2B**, **3B**, **4B**, 13B, 14B, **16B**, **17B**, **21B**, **22B**, 23B, **24B**, 26B, **32B**, **35B**, **36B**, **52B**, 63B, **66B**, **67B**, **71B**, **72B**, 161B, **162B**, 227B, 230B, 275B, 276B, 277B, **300B**, **301B**, 302B, 303B, 306B, **307B**, **310B**, **313B**, 325B, **336B**, **405B**, **503B**, **504B**, **511B** |
| open-file table | 5B, 6B, 7B, 10B, **25B**, **41B**, **42B**, **43B**, **50B**, **62B**, **73B**, **74B**, 75B, **76B**, 77B, **117B**, **120B**, 121B, **220B**, **221B**, 231B..236B, 237B, 252B, 253B, **257B**, 272B, **351B**, **412B**, **413B** |
| user and directory entries | 44B, 56B, 57B, **143B**, 213B, **214B**, 215B, 216B, **217B**, 241B..250B, 273B, 274B, 311B, **320B**, **321B**, **327B**, 326B |
| segments, page tables | 33B, 34B, 53B, 115B, 116B, 132B, 133B, 157B, 160B, 164B, 167B, 212B, 222B, 322B, 323B, 337B, 341B, 350B, 404B, 410B, 411B, 417B, **421B**, **422B**, 440B, **441B** |
| ND-500 process | **60B**, 425B, 426B, 427B, 436B, 437B, 500B..507B, **510B** |
| time | **11B**, **113B**, **114B**, 111B, 112B, **142B**, 267B |
| system record | **262B**, 340B, 343B, 344B |
| command processor state | **12B**, **15B**, **70B**, **317B**, 254B |

## 5. The plan

### 5.1 Shape

One C header per SINTRAN structure in ndmonlib, word layout as SINTRAN has it (`uint16_t w[22]`
with named offsets from the symbol list, not a C struct with C field types, so the bytes can be
copied out exactly as SINTRAN copies them). A session record owns them:

```
MonSession          one per connected user (TCP or the local console)
  user, user index, directory index
  terminal datafield (input half, output half)   <- today's TerminalState, moved in
  open-file table                                <- today's open_files[], moved in
  console I/O, type-ahead, command buffer
  clock: logged-in time
  program stack                                  <- today's file "generation"
    MonProgram      one per running program (a program started by 317B/70B is a second one)
      RT description (22 words) + register block (8 words + bitmap)
      reservation chain
      time used
      ND-100: its 2 x 64K word memory area; ND-500: its domain and process descriptor
MonSystem           one per shell process
  system record, clock base, device datafields that are not terminals,
  execution queue and time queue heads
```

`MonContext` gets a pointer to the session; every handler reads `ctx->session` instead of a global.

### 5.2 What fills what

| Field | Filled from | Counterpart today |
|---|---|---|
| RT STADR, SEGM1/2, ACT1S/2S | the loader: start address and segments of the :PROG or domain | yes, the shells know them |
| RT register block | the CPU registers, saved at the moment SINTRAN would save them (a monitor call, a break, a wait) | yes, the emulator has them; when to save is **[OPEN]** (see 6) |
| RT STATU, PRITY, INPRI, INIPR, ACTPR | the program's kind (background, on terminal N), ring, page tables | partly; bits **[OPEN]** until carved |
| RT TLINK, WLINK, BRESL | the queues in MonSystem / MonSession | WLINK: execution queue of one; BRESL: from today's reservation table |
| RT DTIM1/2, DTIN1/2 | time queue | no counterpart until the start calls are built |
| RT BUFWI, TRMWI, N5WIN, RSEGM | windows and reentrant segment | no counterpart |
| terminal datafield DFLAG, ECHOT, BRKTA, BRKMA | today's terminal state | yes |
| terminal datafield TYPRI, RTRES, BWLIN | device kind, owner RT, a reader blocked on it | yes, once RT descriptions exist |
| open-file entries | today's open-file table | yes |
| user entry fields | the user file under the SINTRAN root, then the directory | partly |
| memory area (ND-100) | one 2 x 64K word area per session, reused by each program in it | one area exists, for one session |

### 5.3 Order

1. **RT description and register block, one session.** Add `MonProgram` with the 22 words and the
   register block. The shell loader fills it at program start; the CPU state is copied in at each
   monitor call. Rebuild 30B on it (drop its made-up block) and build 27B by the carved packing.
   Lane-2 probe MONRA is the test: every word 27B returns must be traced to a shell field or named
   as SINTRAN-only state. First, measure on lane 2 what the saved registers hold (section 6, Q1).
2. **Session record.** Move the file-scope state of `mon_file_table.c`, `mon_terminal_state.c`,
   `mon_config.c` (user) and `mon_clock.c` (session start) into `MonSession`, one instance, no
   change in behaviour. All ndmonlib unit tests and the shell gates must stay as they are. This is
   a large mechanical change and the one that makes everything after it possible.
3. **Terminal datafield.** Carve the terminal datafield layout (negative offsets) from the
   terminal driver; turn `TerminalState` into the datafield words. 336B, 306B, 330B, 332B then read
   it.
4. **Several sessions over TCP.** nd500x and nd100x accept more than one client, one `MonSession`
   each, logical terminal numbers from SINTRAN's list. Each needs its own CPU and memory: on the
   ND-100 one 2 x 64K word area per session; on the ND-500 one process and domain per session.
   Whether that is one emulator process per connection or several CPUs in one process is the owner
   question below.
5. **Open-file table** as SINTRAN's file datafields (FOFT/SOFT carved first), per session; 257B,
   351B, 41B read it.
6. **User and directory entries** from the directory image, for 44B, 213B..216B, 241B..250B.
7. **Queues and the start calls** (100B..110B, 126B..137B, time queue), only when a program that
   needs them is on the list.

### 5.4 All at once, or as we go

**Recommendation: steps 1 and 2 now, as one piece of work; the rest as we go, each when a real
program stops on a call that needs it.**

- Step 2 (the session record) has to be done once and early. Every handler added on globals makes
  it bigger; done later it touches more code and is more likely to break a measured answer.
- Building every structure now means guessing at fields no program reads yet. The status bits, the
  windows and the queue links can only be checked against lane 2 when a call returns them; without
  that they would be values nobody can test.
- "As we go" works only if the place for the state exists. With the session and program records
  in place, a new call adds fields to an existing record instead of a new global.

## 6. Open questions (measure or carve before building)

1. The register block words of 27B: in the MONRA run they were the same in two calls and not the
   registers at the call. Which moment does SINTRAN save them at for a background program (the
   last time the program was taken off the CPU, the last break)? Measure on lane 2: call 27B after
   setting known registers, after a terminal wait, and after a time slice.
2. D came back 116B after 27B in both cases. Where it comes from: read RDSC's exit.
3. The count of connected devices (A): read CNCNT 037350B.
4. The STATU and ACTPR bits for a background program on a terminal: read from lane 2's 27B answer
   and the manual (ND-60.062.01 Fig. 3.3), then decide which the shell sets.
5. Several users: one emulator process per TCP connection, or several CPUs in one process sharing
   one MonSystem? This is the owner's choice; it decides whether queues across users exist at all.
