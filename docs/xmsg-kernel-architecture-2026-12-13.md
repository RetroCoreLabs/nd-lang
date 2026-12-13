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

## 6. Owner's question 1: one real sintranx structure, SINTRAN's tables made on demand

The owner's words: "Why can't we have a real sintranx structure and create SINTRAN objects on demand?
Preferably in a way that doesn't copy memory around."

**Short answer: we can, and it fits the 2026-12-13 decision. It is faithful only when the live structure
already keeps every fact the program can read.** The danger is not "on demand". The danger is a view that has
to invent a word because the live structure does not keep it.

### 6.1 What the design is

- One set of live kernel objects in C. This is the master state: ports, tasks, systems, messages, plus the
  message buffer pool (section 6.3).
- Each object sits at a fixed index, and the index gives a fixed SINTRAN address. Port n is at
  X8PRT + 7*n, task block n at X8TSK + 42B*n, and so on. This rule is already in `mon_xmsg.c` (`TB_ELEM_PORT`,
  `TB_ELEM_TASK`, read).
- XFABR (bank, address, count) works out which object and which field each asked-for word belongs to. It then
  writes that word straight into the caller's buffer, at the moment of the call. Nothing is copied to a second
  table first, so there is no second copy to keep in step.
- The C structs in libxmsg `xmsg_tables.h` stay the definition of each layout, so the field order and offsets
  are checked when the code is compiled. They are no longer a second store.

This is option 2 of section 4 with the stored tables replaced by a view.

### 6.2 When "on demand" is faithful and when it is a fake

Faithful: each word the view gives is a field the kernel really keeps. It keeps it because the kernel's own
work needs it, and the view only reads it out. Then the view shows the same state real XMSG would hold, at the
same moment.

A fake (forbidden by the global rule against shortcuts): the view works a word out from a model that does not
keep it. Two examples:

- making up a free-chain order from a list that has no order;
- filling in a queue chain word from a host list after the fact, when the kernel itself never chained the
  messages that way.

The output can look right while the mechanism is missing.

So a view is only allowed over a live state that is SINTRAN-shaped wherever a program can look. Concretely:

- the free chains really are chains, with the order lane 2 shows (port reuse was already measured last-closed,
  first-given: nd-lang probe MONXC);
- queues are chains through message elements;
- the status bits are the state, not a translation of separate C booleans.

Copy A's records (section 3) do not meet this today. That is why section 4's options 2 and 1 change them.

The "0 for words we keep no value for" rule (owner decision 2026-12-13) is not a fake, provided each such word
stays named in the code and in BUGS.md. It does become one if a program's behaviour depends on that word.

### 6.3 Cases where a program could see something wrong, and what real XMSG does

| Case | Real XMSG | Live objects with a view |
|---|---|---|
| A program keeps an element's address and reads it again later | The element stays at that address; the program sees what is there now, possibly reused by another port | Same, because addresses come from fixed indexes. Correct only if elements are reused in real XMSG's order, which is a live-state rule, not a view rule |
| Two reads that must agree, for example XMSG-COMMAND reading the basefield and then the port table | Two separate XFABR calls; XMSG can change between them, so real readers already live with that (the real kernel's own locking during a call is NOT VERIFIED) | The same between calls. Within one call the view is consistent, because the kernel runs only on the central thread (read) |
| A word changed by XMSG between two reads | The new value is shown | The new value is shown, because there is no stale copy. A stored second copy (today's copy B) is the design that can show an old value |
| The kernel's work area (caller's task block XCTPT, function XFUNC, status XSTAT) | Holds the call now running, which during XFABR is the reader's own call (NOT VERIFIED on lane 2) | Must be filled from the call in progress, or named as 0 |
| A header's data address (XMDAB/XMDAW) read, then that bank read | The message bytes are there | Correct only if the bytes really live in a pool at that address (section 6.4). With bytes in C arrays per message, the view would have to invent an address: a fake |
| A program writes into XMSG's area | XFABR only reads. Whether any MON call lets a privileged program write XMSG's memory is NOT VERIFIED | With a view there is nothing to write into; such a write must stop by name, never be dropped silently |

### 6.4 Message data once, with no extra copies

- **One pool.** One array the size of the real pool (X4BPG pages; lane 2: bank 7, 052000B-133760B). Each
  message's header gives its bank and word (XMDAB/XMDAW) inside it. The bytes exist once. XFABR or a physical
  read of that bank reads the same array.
- **ND byte order.** The pool holds 16-bit ND words: high byte first, independent of the host. Access goes
  through a word or byte accessor, never a host `uint16_t` cast over bytes. This is the global rule that host
  types are not the machine's types.
- **Program to pool (XFWRI, XFREA).** Real XMSG copies here too: the task block's user buffer XTUBF, system
  buffer XTSBF and count XTCNT describe that transfer (read, SYSTABS). This one copy is the mechanism, so it
  stays.
  - ND-100: copied from the program's memory through the page tables.
  - ND-500: copied from the ND-500 program's memory by the ND-500 door. How real ND-500 XMSG data reaches
    the ND-100's pool is NOT VERIFIED; N500-SYMBOLS was not read.
- **Send on the same system.** No copy. The message element is chained onto the destination port's queue,
  and its owner word changes. RetroIO's C# comment says the same ("the send TRANSFERS the buffer rather than
  copying it", read).
- **Send over HDLC.** The first 7 header words go out exactly as they lie in memory (the SYMB file's warning,
  read), followed by the data from the pool. The link layer can take the two pieces in place, header then
  data, and compute the checksum over them without building a joined copy. Whether libxmsg's framing accepts
  pieces today is NOT VERIFIED.
- **Receive.** Frames land in receive frame buffers (X8FBF, read) and are put together into a pool message.
  That is one copy on real XMSG too (NOT VERIFIED in code).

### 6.5 What it means for ND-500, WebAssembly and RetroIO

- **ND-500 (nd500x):** the same kernel and the same view. The only difference is the program-to-pool copy in
  the ND-500 door.
- **WebAssembly:** a pool array and fixed-size object arrays sit in one block of memory with no pointers into
  host memory. This suits WebAssembly better than today's 256 x 2500-byte arrays.
- **RetroIO:** C# can do the same with one `byte[]`/`Memory<byte>` pool and spans over it. Today it keeps one
  `XmsgMessageBuffer` per message and no tables (read). Alignment stays on what functions return and on wire
  bytes; lane 2 decides.

## 7. Owner's question 2: table sizes as configuration. Does S3-CONFIG set them?

**Checked: S3-CONFIG does not appear to; the XMSG installation program does.**

- In NDInsight, `Installation/OS/04-S3-CONFIGURATION.md` is an empty stub (a heading and "TODO").
  `SINTRAN/XMSG/nd-files/S3-CONFIG-E00.CNFG` is a 4396-byte binary file with no "XMSG" text in it (read with
  the parity bit stripped). No NDInsight source ties S3-CONFIG to XMSG's sizes. This is not a proof that
  S3-CONFIG cannot; it is all NDInsight holds.
- The XMSG product description ND-210373L (NDInsight
  `Installation/Installation-Description/ND-210373L-EN.md`, section 10.5, read) says the sizes are "XMSG
  generation variables":
  - they are changed with the installation program `(UTILITY)XMSG-IN-L`, menu item 3 "Redefine XMSG
    generation variables";
  - that program prompts for each variable, or reads them from `(UTILITY)XMSG-SYS-DEF-L:SYMB`, and rewrites
    the XMSG product files (BPUN);
  - "Your modifications will be effective when XMSG is later (re)loaded and (re)started". They are fixed
    while XMSG runs.
- The file itself (NDInsight `SINTRAN/XMSG/nd-files/XMSG-SYS-DEF-L.SYMB`, read) is text, one variable per line
  in the form `NAME, meaning____(old: v):v`. The value after the last colon is the one used. Relevant lines:
  X4TSK tasks 80, X5PRT ports 128, X4MES message elements 256, X4MMX largest message 2500 bytes, X4BPG
  buffer space 25 pages. Also present: names 768, systems 512, links 4, task space 12500 bytes. Full table:
  NDInsight `SINTRAN/XMSG/DOC/XMSG-GENERATION-VARIABLES-2026-08-07.md`.
- XMSG-COMMAND's LIST-GENERATION-VARIABLES and the XROUT service XSGSG give these values to programs
  (ND-210373L sections 5.16 and 7.9, read). So sintranx must answer them from the same configuration.

Open differences (NOT VERIFIED, to measure):

- Lane 2 has X7PRT 126 while the generation default is 128. The D100 machine's LIST-UTILIZATION gave 128
  (the NDInsight document above). Either lane 2 was generated with other values, or XMSG keeps 2 ports back.
  The fix is to read lane 2's own XMSG-SYS-DEF-L file or run LIST-GENERATION-VARIABLES there.
- Lane 2's pool is 061760B = 25584 words against 25 pages = 25600 words: 16 words short, cause unknown.

Where sintranx should read them from: the same file real SINTRAN uses, `XMSG-SYS-DEF-L:SYMB` under user
UTILITY in the SINTRAN root sintranx runs on, read when the kernel starts (as real XMSG takes them at load).
When the file is missing, use ND's shipped defaults, named as such. A separate sintranx setting is not needed
for these. Adding one would make a second place for the same fact. Whether sintranx roots carry that file today
is NOT VERIFIED.

## 8. Recommendation after the owner's two points

- Build what the owner describes:
  - one live kernel structure in C, SINTRAN-shaped wherever a program can look: chains, status bits, element
    reuse order, and one buffer pool with the headers pointing into it;
  - side records only for facts SINTRAN has no word for, each named;
  - XFABR as a view that writes the asked-for words straight from the live objects, with no stored second
    table.
- Drop copy B as a store, and change copy A into that shape. Sizes come from XMSG-SYS-DEF-L:SYMB at kernel
  start.
- Work to do before building:
  - read XMSG L03's buffer allocator;
  - read how the free chains are ordered;
  - measure the 126-against-128 ports question on lane 2.

## 9. Measured and read, 2026-12-13 (round 17)

Evidence: `docs/measurements/xmsg-buffer-pool-lane2-2026-12-13.md`.

- **126 ports:** lane 2's SINTRAN was generated with X5PRT = 126 (its `(SYSTEM)XMSG-SYMBOL-LIST:SYMB`, and
  LIST-GENERATION-VARIABLES). XMSG keeps no ports back. ND's shipped value is 128.
- **The pool:** 25 pages from 052000B in bank 7. ZBINI rounds the end down to a 16-word unit, and that last unit
  (133760B) is a stop marker, not buffer space. This is the 16 words.
- **Buffers:** a boundary-tag allocator in 16-word blocks. It is first fit from XBSTR in address order, and each
  buffer is cut from the low end of the block it uses. Freed blocks are joined with free neighbours on both sides.
  Lane 2's buffer addresses after start-up agree.
- **Free chains:** start in address order (measured). Elements are taken from the head and given back at the
  head (ZRREL), so the last one given back is the first one given out.
- Built from this in libxmsg `src/libxmsg/kernel/`: `xmsg_pool`, `xmsg_chain`, `xmsg_gendef`, tested.
  **Not done yet:** moving ndmonlib's `mon_xmsg.c` onto them, the message table and header structs, and serving
  XFABR as a view.
- Test roots: the lane-2 pack has no `(UTILITY)XMSG-SYS-DEF-L:SYMB`, so the defaults would apply there.
