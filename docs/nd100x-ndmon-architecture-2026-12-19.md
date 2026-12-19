# nd100x `src/ndmon`: what it is, who uses it, and what belongs where (2026-12-19)

Written for Ronny, who asked: "there is a ndmon folder in nd100x which is growing. I am confused
by the architecture ... analyse in regards to running nd100x alone, in the browser, in shell mode,
in sintranx mode." This page is an analysis only. **Nothing has been moved, removed or changed.**
Every "proposal" below is a question for Ronny, not a plan.

What was read, at these commits (all in WSL `~/repos/...` unless named otherwise):

| Repository | Commit | Read |
|---|---|---|
| nd100x | `a2b6673` (2026-12-19) | every file in `src/ndmon/`, the front ends `src/frontend/nd100x/nd100x.c`, `nd100x_shell.c`, `src/frontend/nd100wasm/`, the CPU's MON and IOT code, the CMake files, `docs/RUN-PROGRAM-LIBRARY.md`, the HDLC and Ethernet device folders (headers and top comments) |
| nd500x | the copy carried by nd100x | only the folder list of `src/mon/` (to compare) |
| ndmonlib | `80b8b90` (2026-12-19) | `src/net/mon_xmsg_net.c` (top), CMake |
| sintranx | `18de008` (2026-12-19) | `src/subsys/nd100/nd100.c` (includes and calls), `src/net/xlink.c` (top), CMake |
| libxmsg | `72aef6e` (2026-12-17, Windows checkout) | `xmsg_ports.h`, `xmsg_node.h/.c` (the LAPB and framing calls), `lapb.h`, `xmsg_tcp.h`, README, `extras/docs/libraries/architecture.md` |
| RetroIO | Windows checkout | the XMSG link seam (`ILink`, `IXmsgTransport`, `LinkXmsgTransport`), `NdLinkLayer`, `NdLinkHeader`, `EthernetLinkWire` (top comments) |
| RetroServer | `8754a43` | README only |

## 1. The short answer

`src/ndmon` is **not machine emulation**. It is the code that lets nd100x run one ND-100
program **without SINTRAN**, with ndmonlib playing SINTRAN's part when the program gives a
monitor call. It is three libraries in one folder:

| Part | Files | Lines | What it does |
|---|---|---|---|
| The MON glue (library `nd100_mon`) | `nd100x_ndmon.c`, `nd100x_ndmon.h` | 1362 + 300 | When the CPU runs a MON instruction, hands the registers and the program's memory to ndmonlib, and puts the answer back in the registers. Also the shell's SINTRAN commands, the batch job (MODE), the call log. |
| The run library (library `nd100_run`) | `nd100_run.c`, `nd100_run.h` | 1021 + 271 | Load one :PROG, :BPUN or RT program into the machine and run it until it ends; say how it ended (normal end, fault, ESCAPE, input ended). |
| Machine start | `nd100_run_machine.c` | 112 | Set up the machine (CPU model, memory, paging, FPP, clock) and call `machine_init`. Used by **every** mode of the nd100x program, not only the shell. |
| Dump of an ended program | `nd100_dump.c/.h`, `nd100_dump_load.c/.h` | 270 + 36 + 380 + 49 | Write a dump when a fault ends a program; load one again for the debugger (`--dump FILE --dap PORT`). |
| Build file | `CMakeLists.txt` | 42 | Makes the libraries `nd100_mon` and `nd100_run`. |

Total today: **3843 lines in 10 files**.

When SINTRAN is booted, none of the MON glue runs: the MON instruction traps to level 14 and
SINTRAN answers it, exactly as before the folder existed. Evidence in section 4.

## 2. Each file: what it does, when and why it came, who calls it

Commit counts are `git log -- <file>` in nd100x. "Added" is the first commit with
`git log --follow --diff-filter=A`.

| File | Added | Why (the commit's own words) | Commits | Called by |
|---|---|---|---|---|
| `nd100x_ndmon.c` | 2026-11-30, `8b911ad`, as `src/frontend/nd100x/nd100x_ndmon.c`; moved to `src/ndmon` 2026-12-01, `a977655` | "Shell mode answers monitor calls through ndmonlib; normal execution is unchanged" | 49 (6 in November at the old path, 43 in December) | the CPU's MON instruction through `cpu_set_mon_handler_ctx` (set at `nd100x_ndmon.c:803` and `:1336`, and by `nd100_run.c:786`); the front end `nd100x.c` (`nd100x_ndmon_enable` at line 2221); `nd100x_shell.c` (commands); sintranx `nd100.c:166` (`nd100_mon_glue_call`) |
| `nd100x_ndmon.h` | same as above | same | 19 | the same callers |
| `nd100_run.c` | 2026-12-01, `a977655` | "Run one program as a library call; MON handler with a context; glue as a library" - asked by the sintranx session (`docs/RUN-PROGRAM-LIBRARY.md`, first line) | 34 | `nd100x.c` shell loop (`nd100_run_execute`, line ~2290), `nd100x_shell.c:488-497` (`nd100_run_can_open`, `nd100_run_load`), sintranx `nd100.c` (lines 130-142, 441, 502, 574, 1052, 1141, 1152) |
| `nd100_run.h` | same | same | 17 | same |
| `nd100_run_machine.c` | 2026-12-01, `a58c427` | "The machine set-up is a library call: nd100_run_machine_start" | 3 | `nd100x.c:514` (`initialize()`, every mode), `nd100x.c:1546` (`--dump`), sintranx `nd100.c:279-305` |
| `nd100_dump.c/.h` | 2026-12-02, `c547167` | "A program that a fault ended leaves a dump (ndmonlib mon_dump)" | 2 | `nd100_run.c` (only when built with ndmonlib) |
| `nd100_dump_load.c/.h` | 2026-12-02, `9539769` | "A debugger on the dump of an ended program (--dump FILE --dap PORT)" | 1 | `nd100x.c:1546` |
| `CMakeLists.txt` | 2026-12-01, `a977655` | same | 5 | top `CMakeLists.txt:475-476`, only when **not** a WebAssembly build |

Tests that use the folder: `tests/test_ndmon_shell.c` (`tests/CMakeLists.txt:909`),
`test_run_end` (`:495-498`), `tests/link_subproject` (a parent project built the way sintranx
builds), `tests/run_many`.

### How it grew

Lines in the glue file and `src/ndmon` together, read from the tree at the last commit of each
day (`git rev-list -1 --before=<day>`, then `wc -l` on every file):

| Date | Lines |
|---|---|
| 2026-11-30 | 283 (only the glue file, still in the front end folder) |
| 2026-12-01 | 1103 |
| 2026-12-05 | 2817 |
| 2026-12-10 | 3430 |
| 2026-12-15 | 3759 |
| 2026-12-19 | 3843 |

Per month: **November 2026**: 6 commits (glue file only). **December 2026**: 59 commits touching
`src/ndmon`, 4092 lines added, 249 removed.

The busiest days (commits touching `src/ndmon`, lines added / removed): 12-01: 4 (+1111/-8),
12-02: 14 (+1561/-120), 12-09: 5 (+347/-22), 12-13: 5 (+235/-45), 12-14: 6 (+116/-13). Since
12-15 the growth is small (8 commits, +95/-11).

What the growth is made of, read from the commit messages: the shell's monitor calls one by one as
SINTRAN III was measured on lane 2 (323B reentrant segments, 33B/34B page tables, 205B, ESCAPE
handlers, protect violations, page faults, ERROR 24 and ERROR 14 lines), and sintranx needing the
same code as a library (contexts, several CPUs in one process, the input wait on the program's
thread).

## 3. The four ways nd100x runs

### 3.1 nd100x alone, booting real SINTRAN from a disc

Path: `main()` (`nd100x.c:1594`) -> `initialize()` -> `nd100_run_machine_start()` (`nd100x.c:514`,
the file `src/ndmon/nd100_run_machine.c`) -> devices added (HDLC at `nd100x.c:2036-2045`,
Ethernet at `:597`) -> the normal run loop (`machine_run`, `nd100x.c:2353`).

The MON handler is never set in this mode: the only places that set it are
`nd100x_ndmon_enable()` (shell only, `nd100x.c:2205-2221`) and `nd100_run_execute()` (shell loop
and sintranx). With no handler, `opcode_mon_monitor_call` (`src/cpu/cpu_instr.c:7254-7270`)
takes the `else` branch: a trap to level 14 for SINTRAN. The IOT-as-MON rule added for the
shell (`shell_mon_from_iot`, `cpu_instr.c:7084-7090`) also returns at once when no handler is set.

| Piece | Used? | Evidence |
|---|---|---|
| src/ndmon: machine start | **yes** | `nd100x.c:514` |
| src/ndmon: MON glue | linked in, never called | handler stays NULL (above) |
| src/ndmon: run library | linked in, not called | only the shell branch calls `nd100_run_execute` (`nd100x.c:2283-2295`) |
| ndmonlib | linked in when built. **One real use**: `ndlib_open_image()` opens a program image with ndmonlib's `mon_host_open` (`src/ndlib/ndlib.c:37-49`), used by the BPUN and :PROG loaders (`load_bpun.c:64`, `load_prog.c:207,285`). A disc boot does not go through these; a `--boot=bpun` of a file does (NOT VALIDATED by a run, read in code only). | |
| libxmsg | no | nd100x has no XMSG protocol code; `NDMONLIB_WITH_LIBXMSG` is never set by nd100x and defaults OFF for a host (ndmonlib `CMakeLists.txt:132-146`) |
| HDLC and Ethernet devices | **yes**, when configured | `--hdlc`, `--eth0=SPEC` |

### 3.2 In the browser (WebAssembly)

Entry point: `src/frontend/nd100wasm/nd100wasm.c`. Its `main()` (line 3024) does nothing; the page
calls the exported C functions (`_Init`, `_Boot`, `_Step`, ... listed in
`src/frontend/nd100wasm/CMakeLists.txt`). The machine is set up by calling `machine_init`
**directly** (`nd100wasm.c:389-392`), not through `nd100_run_machine_start`.

| Piece | Used? | Evidence |
|---|---|---|
| src/ndmon (all of it) | **no, not even built** | top `CMakeLists.txt:475`: `if(NOT BUILD_WASM) add_subdirectory(src/ndmon)` |
| ndmonlib | not built | top `CMakeLists.txt:301,306` (`NOT BUILD_WASM`) |
| libxmsg | no | |
| HDLC device | yes; frames go to and from the page through `_HDLC_InjectRxFrame` / `_HDLC_PollTxFrame` (exports) and `HDLC_QueueTxFrame` (`modem.c`, under `__EMSCRIPTEN__`) | |
| Ethernet device | yes; frames through `_Nd100_Eth_InjectRxFrame` / `_Nd100_Eth_PollTxFrame`; the page carries them to `tools/nd100-gateway` (`eth_net.h` top comment; `docs/GATEWAY-PROTOCOL.md` NOT read) | |

So the browser runs only the machine. SINTRAN answers every MON.

### 3.3 `--shell` mode (a program with no SINTRAN, ndmonlib answers MON)

Path: `main()` -> `initialize()` -> `nd100_run_machine_start()` (same as 3.1) ->
`nd100x_ndmon_enable()` (`nd100x.c:2221`; sets the MON handler `nd100_mon_glue_call` and starts
ndmonlib) -> `nd100x_shell_run()` (`nd100x_shell.c`, the command line) -> RUN-PROGRAM loads
with `nd100_run_load()` (`nd100x_shell.c:497`) -> back in `main()`, the loop
`nd100_run_execute()` with `host_tick` between slices (`nd100x.c:2283-2295`) -> each MON:
`nd100_mon_glue_call` -> ndmonlib `mon_nd100_dispatch` (`nd100x_ndmon.c`, `glue_call`, around
line 493).

The front end keeps the console side itself: the input buffer and the terminal callbacks
(`nd100x.c:792-900`).

| Piece | Used? |
|---|---|
| src/ndmon: machine start, MON glue, run library, dump | **all yes** |
| ndmonlib | **yes** (every MON) |
| libxmsg | no. A program's XMSG calls (MON 200B) are answered by ndmonlib's own kernel inside this one machine; there are no links to other systems, since nd100x does not build `mon_xmsg_net` |
| HDLC and Ethernet devices | can be configured, but no SINTRAN driver runs, so nothing drives them (NOT VALIDATED by a run) |

### 3.4 Inside sintranx (nd100x as a linked library)

sintranx adds nd100x with `add_subdirectory` (sintranx `src/CMakeLists.txt:99`). As a subproject,
nd100x builds libraries only (`ND100X_LIBRARIES_ONLY`, `docs/RUN-PROGRAM-LIBRARY.md` item 6) and
uses sintranx's own `mon` target, so there is one ndmonlib in the process (nd100x top
`CMakeLists.txt:301-305`). sintranx links `nd100_run` and `mon` (`src/CMakeLists.txt:143`).

Path in sintranx `src/subsys/nd100/nd100.c`: `nd100_run_machine_start()` (line 279-305), then per
program `nd100_run_load()` / `nd100_run_load_reentrant()` / `nd100_run_load_rt()` (lines 140-142,
1052) on the kernel thread, `nd100_run_execute()` (line 441) on the program's thread, and every MON
as `nd100_mon_glue_call(&m->glue, m->mon)` (line 166) on sintranx's kernel thread, with a
`Nd100MonGlue` of its own.

| Piece | Used? | Evidence |
|---|---|---|
| src/ndmon: machine start, MON glue, run library | **yes** | above |
| src/ndmon: the shell's own parts of the glue (commands, MODE job, terminal types) | partly: sintranx calls `nd100x_ndmon_set_command_text` and `nd100x_ndmon_program_loaded` (`nd100.c:119,133`) | |
| ndmonlib | **yes**, sintranx's copy | |
| libxmsg | **yes**: sintranx turns on `NDMONLIB_WITH_LIBXMSG` (sintranx `src/CMakeLists.txt:65`); ndmonlib's `mon_xmsg_net` makes one libxmsg node per link; sintranx `src/net/xlink.c` carries the bytes over TCP with `libxmsg_tcp` | |
| HDLC and Ethernet devices | compiled into the nd100x libraries; whether sintranx's virtual machine files (`src/vm/vm_file.c` reads an `hdlc` list) start them was NOT VALIDATED | |

### 3.5 All four side by side

| | alone (SINTRAN) | browser | --shell | sintranx |
|---|---|---|---|---|
| src/ndmon machine start | yes | no (own `machine_init` call) | yes | yes |
| src/ndmon MON glue | linked, idle | not built | yes | yes |
| src/ndmon run library | linked, idle | not built | yes | yes |
| ndmonlib | linked; image open only | not built | yes | yes (sintranx's) |
| libxmsg | no | no | no | yes, through ndmonlib |
| HDLC / Ethernet devices | yes | yes, to the page | idle | NOT VALIDATED |

## 4. What belongs where - Claude's judgement, for Ronny to decide

Rule used: **machine emulation belongs in nd100x; running SINTRAN's part belongs in ndmonlib;
the glue between them belongs to whoever owns the CPU's insides, or to a host.**

**Correct:**

1. **The MON glue lives in nd100x.** It reads and writes the CPU's registers, page tables and
   memory (`ndmon_read_word`, `ndmon_pit_write`, `ndmon_swap_write` and the rest,
   `nd100x_ndmon.c:147-395`). Only nd100x knows those insides. nd500x does the same thing in the
   same way: `nd500x/src/mon/nd500_mon_glue.c` and `nd500_run.c`. Moving it into ndmonlib would
   make ndmonlib depend on nd100x's CPU headers.
2. **Normal SINTRAN runs are untouched by it.** The handler is NULL unless the shell or a run
   library set it (section 3.1).
3. **The run library is shared** by the nd100x shell and sintranx, so the two run programs the
   same way. That was the reason it was made a library (`docs/RUN-PROGRAM-LIBRARY.md`).
4. **nd100x holds no XMSG protocol code.** Its HDLC and Ethernet folders are the card hardware
   (COM5025 chip, DMA, LANCE, the 68000 on the Ethernet card) plus the host side of the wire (TCP,
   UDP, serial, TAP, pcap). This matches Ronny's decision of 2026-12-19.

**Looks misplaced (evidence, then the question):**

| # | What | Evidence | Question for Ronny |
|---|---|---|---|
| M1 | **Machine start sits in the "ndmon" folder** although every mode uses it, the SINTRAN boot included | `nd100_run_machine.c` calls only CPU, machine and device functions (its includes, lines 12-21); `nd100x.c:514` uses it for every start | Move it to `src/machine/`? It has nothing to do with monitor calls. |
| M2 | **Two machine set-up paths**: the browser calls `machine_init` itself, everything else goes through `nd100_run_machine_start` | `nd100wasm.c:389-392` vs `nd100x.c:514` | Should the browser use the same call, so all four modes set the machine up one way? |
| M3 | **SINTRAN III's behaviour is written in nd100x** - what SINTRAN prints and does when a program ends or faults: the ERROR 24 and ERROR 14 lines, the 310B warning for a missing Bank 2, the terminal echo and break strategies put back at the end, the registers after ESCAPE | `nd100_run.c:160-180, 636-660, 675-700, 799, 866-907` | This is the operating system's part, not the machine's. Should it move into ndmonlib (which already plays SINTRAN), with nd100x keeping only "the CPU stopped, here is why"? nd500x likely has the same split question (NOT VALIDATED, its run library was not read). |
| M4 | **The shell's command-line features live in the shared glue library** that sintranx also links: SINTRAN commands at the @ prompt, SET-/GET-TERMINAL-TYPE, the MODE batch job, SHELL-DUMP, SHELL-PARITY, the call log | `nd100x_ndmon.c:816-1133` (the `nd100x_ndmon_command`, `_job_next`, `_terminal_types`, `_call_log` functions) | Split them out of the library: keep the per-call glue in `nd100_mon`, put the shell's own parts in the front end next to `nd100x_shell.c` (or in ndmonlib if they are SINTRAN's commands)? |
| M5 | **Fields for the shell inside the CPU's own record and instruction code**: `mon_cpu_reported`, `program_started`, `in_mon_call`, `mon_call_fault` in the CPU struct; the IOT 161000B-161177B as MON rule in the CPU instruction; `cpu_reset_keep_memory`, `mms_dma_read_physical_memory` added for the run library | `src/cpu/cpu_types.h:2553, 2579-2582, 2629-2630`; `cpu_instr.c:7084-7104`; commits `2d5712a`, `1c792da`, `c1b3283`, `4bc4294`. In the period since 2026-11-29, 52 commits touched `src/cpu` or `src/machine`; about 25 of them name the shell, the run library or ndmonlib in their message | Each is guarded (does nothing without a MON handler), so SINTRAN boots are not changed. But this is the part of nd100x Ronny said should not be changed for this work. Should these hooks be gathered behind one small "program host" interface in the CPU, so the CPU changes once and the rest stays outside? |
| M6 | **The name.** "ndmon" reads as "a copy of ndmonlib". It is not: it is the host side of ndmonlib plus a program runner plus machine start | the table in section 1 | Rename, for example `src/runhost/`, or split as M1 and M4 propose? |
| M7 | **The ND-100 debug traces in the CPU know XMSG**: `ND100X_GUEST_MON_TRACE` prints XMSG buffers of MON 200B | `cpu_instr.c:7139-7152`, `cpu.c:1410-1414` | A debugging aid only (environment variable). Keep, or move to the glue? |

Nothing here is wrong in the sense of "does not work": the tests pass on CI according to the
commits (NOT VALIDATED by Claude in this round - no test was run). The questions are about where
code should live so the machine part stays the machine.

## 5. Where XMSG, HDLC and Ethernet code lives today

| Where | What it has | Evidence |
|---|---|---|
| **nd100x** `src/devices/hdlc/` | The HDLC card: COM5025 chip, DMA engine, receiver and transmitter, frame FCS. The wire to the outside: `modem.c` - TCP (client or server) or a host serial port, on a worker thread; the TCP bytes are an RFC 1662 style byte stream (flag `0x7E`, escape `0x7D`, FCS-16, `hdlc_frame.h:33-34`). 15 `.c` files, 8337 lines. | `wc -l`, top comments |
| **nd100x** `src/devices/ethernet/` | The Ethernet II card: LANCE, the card's own 68000 (Musashi), MFP, card memory. Host backends `net/eth_net.c`: none, UDP multicast, TCP (`RETH` + version greeting, then 2-byte big-endian length + frame), TAP, a browser gateway, pcap (`eth_pcap.c`). Ported from RetroCore. | `eth_net.h:1-60` |
| **nd100x** XMSG | none. Only comments, a debug trace of MON 200B buffers, and the `Ctrl+Space` key. | `grep -ril xmsg src` |
| **libxmsg** (Windows `libxmsg`, GitHub RetroCoreLabs/libxmsg) | `libhdlc` (byte framing, FCS); `libxmsg`: LAPB in the ND dialect, the node (datagrams, Flags1, fragments, reachability), XROUT, TAD, console, the XMSG kernel tables; `libxmsg_tcp` (the HDLC byte stream over TCP, the same stream nd100x `--hdlc` speaks); `libcosmos` (file client and server). **No Ethernet link layer at all.** | file list; `grep -i ethernet src/**/*.c` finds nothing |
| **ndmonlib** | The XMSG kernel as SINTRAN has it inside a machine (`src/support/mon_xmsg.c`, 2034 lines; `mon_xrout.c`, 1263), the MON 200B/512B/513B handlers, and `src/net/mon_xmsg_net.c` (896 lines): links to other systems, one libxmsg node per link, built only with `NDMONLIB_WITH_LIBXMSG`. ndmonlib opens no sockets; the host gives the bytes. | ndmonlib `CMakeLists.txt:132-170`, `mon_xmsg_net.c:1-30` |
| **sintranx** | `src/net/xlink.c` (524 lines): one XMSG link over TCP using `libxmsg_tcp`, feeding `mon_xmsg_net`. HDLC only - no Ethernet. | `xlink.c:1-40` |
| **RetroIO** (C#) | A full XMSG node with both kinds of link behind one interface, `ILink` (`RetroIO.Protocols.Xmsg.Node/src/Seam/ILink.cs`): `Start`, `Stop`, `SendData(one information field)`, events `PayloadReceived` and `StatusChanged`. HDLC/LAPB links (`RetroIO.Link`), and the ND Ethernet link layer `NdLinkLayer` (1385 lines: 802.3 + LLC SAP `0xA8`, an 11-byte ND link header, sequence numbers, acknowledgements, a send window of 6) with UDP, TCP and loopback backends. Also an XMSG Ethernet hub with pcap writing. | the files named |
| **RetroServer** (C#) | Hosting only: runs RetroIO's XMSG hub and XMSG node as a service. | README |

**Judgement:** the split already follows Ronny's rule. Card emulation is in nd100x, the
protocol is in libxmsg and ndmonlib. The gap is that the **C** side (libxmsg) has only the HDLC
link and no Ethernet link, and its node is wired straight to LAPB with no link interface. The C#
side (RetroIO) has the interface and both links. The design for closing that gap is in
`xmsg-link-interface-2026-12-19.md` (this folder).

Not checked in this round (NOT VALIDATED): nd500x's own split (`src/mon`), sintranx's virtual
machine files, `docs/GATEWAY-PROTOCOL.md`, `docs/NDMONLIB_DUAL_ARCH_SEAM_PLAN.md` in nd100x, and
RetroServer's code.
