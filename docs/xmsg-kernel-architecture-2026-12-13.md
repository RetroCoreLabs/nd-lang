# The XMSG kernel's state: what "architecturally correct" means (analysis, 2026-12-13)

Analysis only. Nothing in any repository was changed for it. Every point is marked **read** (seen in the code or
file named), **measured** (from a lane-2 measurement already in `docs/measurements/`), or **NOT VERIFIED**.

Words used below:

- **the kernel** - the part of an emulated SINTRAN that does XMSG: opens ports, hands out message buffers,
  queues messages, wakes waiting programs. In ndmonlib it is `src/support/mon_xmsg.c` (ndmonlib repository).
- **SINTRAN's tables** - the words real XMSG keeps in memory, as ND's own symbol files define them
  (NDInsight `SINTRAN/XMSG/nd-files/XMSG-POFTABS-L03.SYMB` and `XMSG-SYSTABS-L03.SYMB`).
- **lane 2** - real SINTRAN III L with real XMSG L03, running on an emulator; the reference for what SINTRAN does.
- **XFABR** - the XMSG function a privileged program uses to read XMSG's memory word by word. XMSG-COMMAND's
  LIST-PORTS and LIST-SYSTEMS are built on it.

## 1. What the kernel must do, and who calls it

Callers (read: the files that call `mon_xmsg_*` in ndmonlib):

| Caller | Where | What it needs from the kernel |
|---|---|---|
| ND-100 programs, MON 200B | `src/handlers/mon_200B_XMSGFunction.c` | every XMSG function: open, get buffer, write, send, receive, read, release |
| ND-500 programs | `src/handlers/mon_512B_XMSGCallA.c`, `mon_513B_XMSGCallB.c` (the ND-500 doors by their names; their contents NOT read for this) | the same functions, plus "opened by an ND-500 program" for XFM2P |
| XROUT (the name and routing task) | `src/support/mon_xrout.c` | letters to its routing port, names, remote systems |
| the network (HDLC / TCP links) | `src/net/mon_xmsg_net.c` | take a message out to send, put a received one in |
| built-in servers | `src/cosmos/mon_fa_service.c` (COSMOS file server), `src/tadadm/` (TADADM) | act as XMSG tasks inside the kernel |
| sintranx windows and tools | sintranx `src/net/xlink.c`, `src/tad/tad.c`, `src/system/sysinfo.c` (read: they mention XMSG) | links, terminal sessions, a status view |
| XMSG-COMMAND (a real ND program) | through XFSIN + XFABR | SINTRAN's tables, word for word |

Who owns the state (owner decisions 2026-12-06, 2026-12-10, 2026-12-13, memory notes): one XMSG kernel in
ndmonlib and one in C# RetroIO, no others; the kernel code is to live in a `kernel` folder of libxmsg; sintranx
only wires. The 2026-12-13 decision: "create struct objects that hold all this information for XMSG in the
KERNEL, then just do a lookup when needed and give out on MON calls" - one source of truth, read at call time.

The kernel runs only on the central SINTRAN thread (read: comment at the top of `mon_xmsg.c`), so the state needs
no locks there. That is a property any option must keep.

## 2. How real XMSG keeps its state

All from XMSG-POFTABS-L03.SYMB and XMSG-SYSTABS-L03.SYMB (read), with addresses from lane 2 (measured,
`docs/measurements/xfabr-lane2-2026-12-13.md`).

**The basefield** (177B words at 120200B): sizes, the start address of every table, the free-chain head and
use counts of each table, and a work area for the call in progress. Measured on lane 2: kernel in bank 6,
tables in bank 7.

**Fixed tables, each a free chain plus elements:**

- port elements, 7 words each, from X8PRT (126 of them): chain, status bits, owner task, check part of the
  magic number, message queue head, queue length, port-current message;
- task blocks, 42B words each, from X8TSK (80): chain, status bits (including 5TPRV "privileged task", 5TWAI
  "in I/O wait"), RT address, head of the task's own port chain, memory in use, task-current message, saved
  registers, user buffer and system buffer address of a transfer in progress, the two chains of free
  allocated messages (XTACH, XTUAC) with their sizes, memory limit;
- system elements, 9 words, in bank 7 from X8SIR (512), hashed on 16 heads: link, send and receive sequence
  numbers, status, hops;
- message table elements (5MLEN), **3 words each**, from X8MES (400B = 256 elements, measured): chain word
  plus a two-word physical address (bank, word) of the message's header. Bit 17 of the bank word = in use,
  bit 16 = is a port's current message.

**Messages live outside the tables.** The 3-word element points to a header block (XMTHD to XMPRT, 17 words
by the SYMB definition, counted, NOT VERIFIED against a dump) that holds: the transport header word, the status
word XMSTA, destination and source magic numbers, checksum, the buffer size XMSIZ, the **physical address of the
data bytes** XMDAB/XMDAW, the current length XMLEN, the read/write pointer XMSCR, a network timeout, the owner
task XMTPT, the task that allocated it XMALL, the port it is current for XMPRT. The first seven words go out over
the link as they are (the SYMB comment: "Next block is sent directly over link. Do NOT split up!").

**The message buffer pool** is one stretch of physical memory: measured on lane 2 bank 7, 052000B to 133760B
(061760B words, about 51 KB). The basefield's XBSAV/XBBSC are the buffer allocation routines' own words, so
buffers are cut from that pool by size, not given out as fixed slots (read from the comments; the allocator's
code NOT read).

**XMSTA status bits** (read) carry most of what a message "is": 5MRED whole message read, 5MRTN being returned
(not delivered), 5MSEC secure, 5MBNC, 5MHIP high priority, 5MROU sent by the routing program, 5MPRV sent by a
privileged task, 5MRND return on non-delivery, 5MWRI written into, 5MBUF space from XMSG's pool, 5MRCV received
(can be forwarded), 5MALL allocated (not freed by XFREL), 5MUAL exclusive.

**Chains, not arrays:** a port's queue is a chain through the message elements' XMCHN words; a task's ports a
chain through XPCHN; free elements of every kind are on free chains whose heads sit in the basefield.

What SINTRAN's tables do **not** show directly: the bytes of a message (they are in the pool, reached through
XMDAB/XMDAW), and anything only in the kernel's code or registers during a call.

## 3. Today's two copies in ndmonlib

Read in `mon_xmsg.c` (ndmonlib 902071b) and ndmonlib BUGS.md M131, M132.

**Copy A - the kernel's own C records** (since 9958c50, 2026-12-03). Why it is shaped this way (read, commit
text and comments): it was built from the COSMOS Programmer Guide's appendix A function by function, with the
magic number and random part carved from XMSG L03, "CPU-free and only for the central thread"; each record holds
"what the functions built so far need". So it is shaped by the *functions*, not by SINTRAN's memory:

- `XmsgPort` (128): open, owner, random part, queue head/tail as indexes, current message, wake bit and the
  function that set it, opened order (to find the default port), opened-by-ND-500 flag;
- `XmsgTask` (128): id, current message, allocated size, privileged flag;
- `XmsgMessage` (256): owner, next in queue, type, sender magic, the port it came from, secure, from-remote,
  routed-to port, return status, allocated-to, on-the-free-allocated-list and its order, size, length,
  position, whole-read, and **a fixed 2500-byte data array in every message** (about 650 KB, `MON_XMSG_MAX_MSG`).

**Copy B - SINTRAN's tables** (libxmsg `src/libxmsg/kernel/xmsg_tables.h`, libxmsg 315fbb6; filled by ndmonlib
20afbfb at the same points, the `tb_*` functions, 82 references). Basefield, 16 hash heads, 512 system elements,
126 port elements, 80 task blocks. **There is no message table and no buffer pool** in copy B: XFABR answers 0
for the message table from X8MES (read, header comment of `xmsg_tables_read`). Words with no value are 0 by the
owner's decision of 2026-12-13.

Where they differ:

| Thing | Copy A | Copy B / real SINTRAN |
|---|---|---|
| port count | 128 | 126 (X7PRT, measured) |
| task count | 128 | 80 (X7TSK, measured) |
| message count | 256 | 256 (X7MES 400B, measured) - equal |
| message bytes | 2500 fixed per message | one ~51 KB pool cut by size: real XMSG runs out of space where ours never does (the real error code for that NOT VERIFIED here) |
| queue | head/tail indexes | chain through 3-word message elements, length word |
| privileged | `XmsgTask.privileged` | bit 5TPRV of XTSTA |
| secure, returned, whole-read, from routing | separate ints | XMSTA bits 5MSEC, 5MRTN, 5MRED, 5MROU |
| allocated-to, owner | fields | XMALL, XMTPT |
| free allocated list and its order | `in_aaml`, `aaml_order` counter | chain XTACH / XTUAC in the task block (which end XFGET takes from: copy A takes the last put first; that this is the chain order is NOT VERIFIED) |
| default port | `opened_order` | the task's port chain XTPRT (that the default is the chain head is NOT VERIFIED) |
| function that set the wake bit | `wake_by` | no field found in the SYMB files (NOT VERIFIED that none exists) |
| opened by ND-500 | `opened_nd500` | no field found (the ND-500 side of XMSG is in N500-SYMBOLS, NOT read) |
| routed-to port, from remote system | fields | XMSTA 5MRCV and the source magic number cover part; the rest NOT VERIFIED |

Risks of keeping two copies:

1. **They can disagree and nothing fails.** Copy B is written at the same points by hand; one missed `tb_*` call
   and XMSG-COMMAND shows a port that copy A has closed. Only tests that read both catch it.
2. **The counts are already different** (128/126 ports, 128/80 tasks): a 127th port opens in copy A and has no
   element in copy B.
3. **Message state that real programs can see is not in copy B at all**, so LIST-PORTS' queue lengths and
   current messages depend on copy A being translated right.
4. **Buffer exhaustion is not emulated**: programs that handle "no space" (servers under load) never see it.
5. Each new feature has to be built twice.

## 4. Options

### Option 1 - SINTRAN's own memory model

XMSG's area becomes real 16-bit words: an emulated bank 6 (kernel area with the basefield at 120200B), bank 7
(tables, the system table and the 51 KB message pool), laid out exactly as lane 2 has them. The kernel's C code
reads and writes those words through small accessors (`port element n, field XPQHD`). Message bytes live in the
pool, allocated by size. XFABR becomes a plain copy of words. The C structs in `xmsg_tables.h` stay as the
*definition* of each layout (an accessor per field, or the struct overlaid on the word array).

- Changes: most of `mon_xmsg.c`, `mon_xrout.c`, `mon_xmsg_net.c`; the libxmsg kernel folder grows a word
  memory, a free-chain allocator and a buffer-pool allocator; the side facts with no SINTRAN home (ND-500 flag,
  wake-by, opened order) still need somewhere to live - a small side array, or found in the real kernel.
- Repositories: libxmsg (hdlcgw session owns it), ndmonlib, then the reference moves in nd100x, nd500x, sintranx.
- Cost: large, the biggest of the four. The buffer allocator has to be the real one (rule: emulate the
  mechanism), which means reading XMSG's BUFALLOC code first; that code is NOT read yet.
- Risk: highest change risk, but it removes the "two copies" class of fault for good; also makes running out
  of buffer space, chain order and element reuse behave as real.
- ND-500: no change in principle; the ND-500 doors call the same kernel. Real ND-500 XMSG goes through the
  ND-100's XMSG (memory note lane2-shares-nd500x-cpu says lane 2 shares the CPU; how real ND-500 XMSG data
  crosses is NOT VERIFIED here).
- WebAssembly: plain words in a C array; no problem.
- RetroIO: RetroIO's C# kernel (read: `XmsgKernel.cs`) is shaped like copy A - `Port` with a `List<Buffer>`,
  `Buffer` with a byte buffer, and kernel-wide `_privileged` and `_taskCurrent` (so one task's view per kernel).
  It has no basefield or tables (read: XFABR only appears as a name in an enum and a coverage test). Option 1
  moves ndmonlib further from RetroIO's shape; alignment would then be at the level of function results and
  wire bytes, not data structures, unless RetroIO follows.

### Option 2 - SINTRAN-layout structs as the one source, plus a side record per element

Copy B becomes the kernel's state. Copy A's records go away; what SINTRAN has a word or bit for moves into
that word or bit (privileged -> 5TPRV, secure -> 5MSEC, queue -> chain and XPLEN, owner -> XMTPT and so on). A
message table (3-word elements) and message headers in XMSG's layout are added. What has no SINTRAN home goes
into a small side record beside each element (port: ND-500 flag, wake-by; message: the bytes, until a pool
exists). Counts set to SINTRAN's (126 ports, 80 tasks).

- Changes: `mon_xmsg.c` rewritten around the structs; libxmsg gains the message element and header structs.
  Bytes can stay as a per-message array at first and move to a pool later without changing the API.
- Repositories: libxmsg, ndmonlib, then the pins in nd100x, nd500x, sintranx.
- Cost: medium. Most functions keep their logic; only where they keep state changes.
- Risk: medium; the side record must stay small and every field in it named with why SINTRAN has no home for
  it (or the real home found). Buffer exhaustion is still not real until the pool is added.
- ND-500 / WebAssembly: as option 1.
- RetroIO: same distance as option 1 in data shape; same alignment on results.

This is what the owner's 2026-12-13 sentence describes, read literally: struct objects in the kernel, looked up
at call time.

### Option 3 - keep the C model, build SINTRAN's words on demand

Copy B is dropped as live state. When XFABR asks, the words are computed from copy A at that moment.

- Changes: small; remove the `tb_*` upkeep, add a builder for the read.
- Cost: small.
- Risk: the words XMSG-COMMAND sees are an imitation built from a different model - chain order, free-chain
  heads, element addresses after reuse are guessed rather than kept. That is the "compute the same answer a
  shorter way" pattern the global rules forbid, and it goes against the owner's 2026-12-13 decision.
- RetroIO: closest to RetroIO's shape.

### Option 4 - stay as now (two copies kept in step)

Listed for completeness: it is BUGS.md M132's "step before the merge". Cost nothing now, all risks of section 3
stay, and every feature is built twice.

## 5. Recommendation

**Option 2 now, written so that option 1 is the next step and not a rewrite.** Why:

- it is the owner's decision of 2026-12-13 taken literally: one set of kernel structs in SINTRAN's layout,
  looked up at call time, and it removes the two-copies risk at once;
- most of copy A's "extra" facts already have a home in SINTRAN (section 3 table: status bits, owner,
  allocated-to, chains); the side record is left with a few items, each to be named and searched for in the real
  kernel before it is accepted;
- the message table and header structs are needed anyway; putting the data address (XMDAB/XMDAW) in them means
  a real buffer pool (option 1's main gain: running out of space as real XMSG does) can be added behind the same
  API later;
- option 3 is ruled out by the global rule against imitation and by the owner's decision; option 1 in one step
  needs the XMSG buffer allocator read first, which has not been done.

Before any of this is built: decide the counts (SINTRAN's 126 / 80, or ours), read XMSG L03's buffer allocator
and the code behind XTACH/XTPRT order, and tell the RetroIO session that ndmonlib's kernel will no longer share
RetroIO's data shape (alignment stays on function results and wire bytes, lane 2 decides).
