# Memory shared between programs: where it should live (2026-12-18)

Ronny, on option 4 of `free-page-architecture-2026-12-18.md`: "ndmonlib is meant for emulating MON
calls for one nd100x instance. If we need shared memory we need to analyse that." This page is
that analysis. No code was changed, and nothing is proposed for removal or moving. Every claim
names where it was read; anything not read is marked NOT VALIDATED.

**Ronny's decision (2026-12-18):**
- ndmonlib keeps the system-wide tables, as built since 2026-12-01.
- Shared memory (option B) waits until a program really needs it. The page stays as written.

## 1. SINTRAN features that need memory shared between programs

On a real ND-100 every program runs in the same physical memory, so these features share it
simply by mapping the same physical pages into more than one program's page table.

| Feature | What is shared | Must writes be seen by others? | Use in the test system |
|---|---|---|---|
| LAMU (MON 315B) | Pages reserved from the memory map (MON 61B function 5), connected into RT programs' page tables (`SLAMU`) | Yes: that is the point of a system LAMU | Run time: only TELNET-SERV-B05 and XBU0001R call 315B (`mon-usage-ranking-2026-12-17.md`, "Programs per call"). Static: the word 153315B is in 12 more files; not read whether they are real calls. |
| RT common | An area of physical memory "where RT programs may exchange data" (manual text in ndmonlib `mon_406B_AccessRTCommon.c`). The ND-100 side maps it into page tables; the ND-500 side uses MON 406B | Yes | 406B: an unbuilt stub in ndmonlib. ndmonlib keeps no RT common (`mon_rt_loader.c`: "ndmonlib keeps no RTCOMMON"). Which RT programs in the test system map RT common: NOT VALIDATED (not visible in a MON-call scan). |
| RT LOADER segments shared by several RT programs | One segment in several RT programs' page tables | Yes, for a data segment | ndmonlib keeps the RT LOADER's segments (`MonSystem.rt`). Whether two RT programs in the test system share a writable segment: NOT VALIDATED. |
| Reentrant subsystems (MON 323B) | The segment's pages, one copy for every program | No. A write gives the program its own copy of the page (SINTRAN's WREENT, built in nd100x `ndmon_page_own_copy`) | 323B is call 11 in the ranking: 81 files, 69 at run time. Works today with one copy per CPU (section 2). Sharing would only save memory. |
| Fixed segments and reserved areas (MON 115B, 160B, 61B, 116B) | Pages fixed in physical memory, mostly for DMA or for the ND-500 | Seen by devices, and by the ND-500 | Static: 6, 6, 9 and 8 files. At run time: none (ranking). |
| ND-100 and ND-500 shared memory (the 5MPM, message blocks, swapper) | The MPM-5 memory both CPUs see | Yes | Booted machines only: nd100x `mfbus_bridge.c` joins "one array of bytes, reached from two machines". The run libraries (shell mode, sintranx) do not use it. |
| XMSG buffers | Message text | No sharing needed in the emulation. Programs reach XMSG only through monitor calls (XFWRI, XFREA ...), which copy the words. ndmonlib holds the XMSG tables in `MonSystem.xmsg`. | Many (XMSG, COSMOS). Already works without shared memory. |
| ND-500 shared segments between domains | Segments linked from other files (ranking notes "segment(s) linked from other files") | Not read whether writable | NOT VALIDATED. |

So writable memory shared between programs is needed for three things: LAMUs, RT common, and
writable segments shared by RT programs. The ND-500 and fixed areas belong with booted machines.
Reentrant segments and XMSG work without it.

## 2. What each layer holds today

- **ndmonlib: `MonSystem`** (`include/ndmon/mon_session.h`), one record per process
  (`mon_system()`). It holds system-wide SINTRAN state, all of it bookkeeping and none of it
  program memory:
  - device reservations and open files, shared by every user, as in SINTRAN III;
  - the clock;
  - the terminal list and device records;
  - the background and SINTRAN RT descriptions;
  - the segment table (SEGMENTS.JSON);
  - the RT LOADER's segments and RT descriptions;
  - the XMSG tables;
  - the TADs, the batch processes, the debugger slots;
  - the ND-500 started state;
  - every session (`sessions`, `serving`).

  Why: these are things one SINTRAN has once, and every program sees the same value of them (a
  file opened by one user is seen as open by another; one XMSG port table). The comments cite lane
  2 for each. Program memory itself is never in ndmonlib: it reaches it only through the host's
  hooks (`read_word`, `nd100_segment_in_memory`, `nd100_pit_write`, in `mon_types.h`).
- **Conflict to put to Ronny:** sintranx `src/core/core.h` quotes an owner decision of 2026-12-01
  (`src/docs/os-design.md`): "one ndmonlib and one SINTRAN core, shared by nd100x and nd500x
  programs, every console and every user". So ndmonlib's `MonSystem` already serves many CPUs in
  sintranx. Ronny's answer today says ndmonlib is for "one nd100x instance". Both cannot be the
  whole rule. The likely reading is: bookkeeping may be system-wide, physical memory is not
  ndmonlib's. That reading is NOT VALIDATED and needs Ronny's word.
- **nd100x:** one `Nd100Cpu` per CPU (`src/cpu/cpu_types.h`). Each has its own registers, its
  page tables and its own memory bank table: "Nothing in here is shared by two CPUs".
  - In shell mode the run library loads one program at a time and clears the memory at each load.
  - Pages are fixed in layout: the program's two banks at 0-177B, reentrant segments from 200B
    (`nd100x_ndmon.c`).
  - Memory not in local RAM can already back part of the physical address space:
    `mms_memory_bank_register_backed` and `_over_local`. This is how the MPM-5 window
    (`mfbus_bridge.c`) and the Ethernet II card's memory are reached. `mms_set_tset_lock` gives a
    test-and-set lock across CPUs for such memory.
- **nd500x:** the run library runs one :DOM per call (`src/mon/nd500_run.h`: load, execute,
  release "its memory"). For booted machines there is a shared memory with several CPUs on it
  (`Nd500MemoryShare` in `src/cpu/nd500_tlb.h`: "one bitmap per memory ... the pool of the ND-5000
  CPUs"), and the MFbus pool joined to the ND-100 (`ndbus_window.c`).
- **sintranx kernel:** one kernel thread runs every ndmonlib call (`sx_kernel_call`), and starts
  and stops the one `MonSystem` (`src/core/core.h`).
  - Every ND-100 program, every terminal's kept memory and every RT program has a CPU of its own,
    with its own memory (`src/subsys/nd100/nd100.c` header; commits 06b9550 and 2952962).
  - ND-500 programs run on nd500x the same way (`src/subsys/nd500`).
  - The kernel holds no program memory today.

## 3. Where shared physical memory should live

Two parts must be kept apart:

- **(a) The bookkeeping:** which LAMU or area exists, how many pages, which programs connect it at
  which logical pages, and the page numbers SINTRAN answers (500B). This is SINTRAN state seen
  through monitor calls.
- **(b) The words:** one host buffer that every connected CPU reads and writes at those physical
  pages.

What each setting needs:

- **plain nd100x --shell:** one CPU, one program at a time. (b) can be that CPU's own memory. A
  second program to share with never exists at the same time, so nothing is shared in practice.
  Whether the area must outlive the program (a LAMU lives until deleted, an RT common until the
  system stops) matters only across runs. NOT VALIDATED whether any shell-mode test needs that.
- **sintranx:** many CPUs at once. (b) must be one buffer outside every CPU, owned by something
  that outlives each program and sees them all. That is the sintranx kernel, the one place that
  already outlives programs and is not tied to one CPU.

## 4. Options

| | (a) bookkeeping | (b) words | nd100x --shell | sintranx | What changes / could break |
|---|---|---|---|---|---|
| **A** | ndmonlib (`MonSystem`) | ndmonlib owns the buffers; nd100x maps them | works | works | Puts memory into ndmonlib, against Ronny's answer today. |
| **B** | ndmonlib | the host: a new hook "give me shared area N of n pages at physical page p"; sintranx's kernel keeps one buffer per area and maps it into each connected CPU with `mms_memory_bank_register_over_local`; nd100x's shell host maps its own RAM (or a buffer it keeps) | works: one CPU | works | ndmonlib keeps only numbers, as it already does for files and XMSG. The hook is new; nothing is removed. A host without the hook stops by name. |
| **C** | sintranx kernel | sintranx kernel | 315B etc. stop by name, or nd100x needs its own copy of the logic | works | The SINTRAN logic of 315B/61B/RT common is then written twice (sintranx and, for the shell, nd100x), or the shell has none. |
| **D** | nd100x (a memory "pool" layer like the MFbus pool, shared by CPUs of one process) | nd100x | works | works if sintranx makes all its CPUs use one pool | nd100x's rule "nothing shared by two CPUs" changes for those pages. A pool across CPUs exists already for booted machines (MFbus), so the mechanism is not new, but its owner would be nd100x. |

## 5. Recommendation

**Option B.** It keeps each layer as it is described today:

- ndmonlib keeps SINTRAN's answers and tables (system-wide, like files and XMSG), but never
  program memory. Its contact with memory stays a hook, as with `nd100_segment_in_memory`.
- The words live with the host that owns the CPUs:
  - in sintranx, the kernel. This is Ronny's earlier hint "move it up the stack to the sintranx
    kernel": the memory moves up, and the SINTRAN logic does not have to be written twice;
  - in nd100x --shell, the single CPU.
- The joining of a host buffer into a CPU's physical memory already exists in nd100x (the
  bank-table functions used by MPM-5 and Ethernet II), so no new mechanism is needed in the CPU.
- Nothing is removed or moved.

Before any build, Ronny should decide:

1. The conflict in section 2: may `MonSystem` keep system-wide bookkeeping (as it does now for
   files and XMSG) that spans CPUs, or should that move to sintranx too?
2. Whether shared memory is wanted now at all. Today only two programs call 315B at run time
   (TELNET-SERV-B05 and XBU0001R). TELNET-SERV-B05 cannot get further on lane 2 without TCP-IP,
   and XBU0001R gets ERROR 31 PERMIT VIOLATION on lane 2 (`monb5-2026-12-14.md`). RT common and
   shared RT segments have no measured user yet.
