# Free real-memory pages: where the list should live (2026-12-18)

Ronny asked for an analysis before anything is built: "analyse what would be the best architectural
way to solve this, to support this in sintranx but also in nd100x running alone in shell mode."
No code was changed for this page. Every claim below names the file it was read in; anything not
read is marked NOT VALIDATED.

The program that needs it: TELNET-SERV-B05 calls MON 315B (LAMU) function 12B with (0, 6, 272B).
On lane 2 SINTRAN answered with a skip return, Para2 177774B (LAMU number -4) and Para4 500B
(`docs/measurements/monb5-2026-12-14.md` section 1). It is the only measured call that hands out
real memory pages.

## 1. How SINTRAN III does it (read in the sources and the carve)

- **One memory map for the whole machine.** SINTRAN keeps a table with one 4-word element per
  physical page (`CORMAP`, bank `CORMBANK`, up to `ENDPAGE`). A page's element says whether it can be
  used (`5CMMASK` bits). Free pages are linked into the "dummy segment" free list (routine
  `IDUMLINK`, "free page link"). Pages that swapped segments hold are part of the same pool.
  Read in NDInsight `SINTRAN/NPL-SOURCE/NPL/RP-P2-MONCALLS.NPL`, routines `1F500` and `2F500`.
- **MON 61B (FIXC5), function 5 reserves a run of pages.** Its parameters are the number of pages
  and the first and last legal physical page. Its skip return gives A = the first physical page and
  T = a table index. It keeps at least `MINSWPAGES` pages for swapping (`CHNSWPAGES`). Errors:
  A = 0 (area occupied), 1, 2 (no free table element) or 3. Function 6 gives the area back by
  index; function 7 gives back everything one RT program reserved. This is the header comment
  of `FIXC500` in `RP-P2-MONCALLS.NPL`.
- **Not read:** the body of function 5 (`5F500`). I read function 1 (`1F500`), which reserves
  contiguous pages for the ND-500. It works like this:
  - it sorts the free list;
  - it walks the map up from the first legal page and takes the first run of usable pages that
    is long enough;
  - it links that run to the ND-500 (`SGFIXC`).

  That function 5 does the same is NOT VALIDATED.
- **315B function 12B calls MON 61 function 5 with first page 100B and last page 177777B.**
  - It then writes the LAMU entry: word 0 = the answer, word 1 = the pages, word 2 = 140000B.
  - It connects the LAMU to the calling RT program, which writes {LAMU number, first logical
    page} into the program's access table (`RCOL`).
  - Source: NDInsight `.../re/mon-analysis/315B-LAMUFunction/README.md`.
  - That word 0 is the first physical page, which would make 500B the physical page, is NOT
    VALIDATED.
- **The page table is filled by `SLAMU`**, each time a program's segments are set up
  (`IP-P2-SEGADM.NPL` 035072B). For each connected LAMU it writes {protection, first physical
  page + i} at the connected logical pages. `CLAMU` clears these entries again.
- **A system LAMU is shared memory.** Several RT programs can connect the same LAMU, and they then
  see the same physical pages. That is what a LAMU is for (manual: "logically addressed memory
  unit"). Whether TELNET-SERV-B05's LAMU is connected by a second program on lane 2 is NOT
  VALIDATED.

So in SINTRAN one owner (the swapping system, under `SRESER`) hands out every real page of the
machine. Segments, fixed segments, ND-500 areas and LAMUs all come out of that one map.

## 2. How nd100x and sintranx hand out real pages today (read in the code)

- **Each ND-100 CPU has its own real memory.**
  - `Nd100Cpu` (nd100x `src/cpu/cpu_types.h`) holds its own registers, its page tables, and its
    own table of memory banks (`memory_banks[ND_MEMORY_BANK_MAX]`).
  - The comment there says: "Nothing in here is shared by two CPUs".
  - The memory size (`g_nd_memsize`) is one value for the whole process. The default is 2097152
    words (`src/cpu/cpu.c`); `nd100_run_machine.c` sets it from the settings.
- **sintranx gives every run a CPU of its own.**
  - Every program, the memory a terminal keeps between commands, and every RT program run on
    their own CPU (sintranx `src/subsys/nd100/nd100.c`, file header and `kept_new_cpu`).
  - The reason, from commit 06b9550 (2026-12-02): "Every ND-100 program runs on a CPU of its own:
    two :PROG windows run at the same time". Commit 2952962 (2026-12-06) did the same for RT
    programs.
  - So in sintranx, "physical page 500B" means a different memory in every CPU.
- **nd100x places pages in a fixed layout, per CPU** (`src/ndmon/nd100x_ndmon.c`):
  - pages 0-177B hold the program's Bank 1 and Bank 2 (`ND100_RUN_BANK2_PHYS_BASE`);
  - reentrant segments (MON 323B) are put from page 200B upward, one copy for each segment
    number on that CPU (`ndmon_segment_in_memory`). It holds at most 8 segments, and it stops by
    name when the memory runs out;
  - everything is forgotten at each program load (`nd100x_ndmon_reentrant_forget`).
  - The comment says why: "Where SINTRAN puts them is its core map's choice and is not visible to
    the program". Commit 3f743b4 (2026-12-04) built it that way.
- **ndmonlib never chooses a physical page.** It asks the host through two hooks in
  `include/ndmon/mon_types.h`:
  - `nd100_segment_in_memory`, which puts a segment's words in memory and returns its first page;
  - `nd100_pit_write`, which writes one page-table entry.
- **nd100x can already give part of a CPU's memory a backing other than its own RAM.**
  - `mms_memory_bank_register_backed` / `_over_local` (`cpu_types.h`) back a range of physical
    words with read and write functions.
  - The ND-5000 shared memory window (MPM-5) and the Ethernet II card's memory use this.
  - A test-and-set lock across CPUs exists for such memory (`mms_set_tset_lock`).

## 3. What this means for the question

The question as first put ("who keeps the list of free real pages") takes for granted one real
memory, as on a real ND-100. Neither emulator has that:

- **nd100x --shell:** one CPU and one program at a time, and the memory is cleared at each load.
- **sintranx:** many CPUs, each with a private memory.

What SINTRAN-wide does exist in both is ndmonlib's `MonSystem`, one record per emulated SINTRAN.
Its LAMU table, RT programs and segments are already one set for all CPUs.

So two separate things are needed:

1. **The bookkeeping:** which page numbers are free or reserved, the answer 500B, the LAMU entry,
   and giving pages back at functions 6 and 7 and when the program ends. This is SINTRAN state,
   and it belongs to one SINTRAN.
2. **The words:** the memory that every program connected to the LAMU must see as the same
   memory. In sintranx this has to be one host buffer that every connected CPU sees at those
   pages; in nd100x --shell it can simply be the one CPU's memory.

## 4. The options compared

| | Who owns real memory | What changes | What could break |
|---|---|---|---|
| **1.** nd100x reports its size and the pages it uses; ndmonlib hands out the rest | ndmonlib from then on, nd100x before | A new "pages in use" report; ndmonlib's list | Each CPU uses its pages differently and the reentrant pages change at every load, so the report goes stale. In sintranx, which CPU's report counts? A LAMU's words are still in one CPU only, so it is not shared. |
| **2.** ndmonlib's list covers only pages above what nd100x ever uses | Split by a fixed line | A line agreed by both sides; ndmonlib's list | Only works while nd100x's use stays below the line (reentrant segments grow from 200B up, with no top). The words are still per CPU, so not shared. |
| **3.** nd100x asks ndmonlib's list for every page it needs | ndmonlib for everything | nd100x's fixed layout (Bank 1/2 at 0-177B, reentrant from 200B) and `ndmon_segment_in_memory` go through ndmonlib | The run library and its `--shell` tests lean on the fixed layout (for example `test_segment_above_page_777`). Bank 1/2 is each program's own memory, so one list across CPUs would hand pages that never meet in one memory. It is a large change to working code, for no gain in sintranx. |
| **4. (new)** ndmonlib keeps the SINTRAN memory map (the bookkeeping); nd100x only maps the words in, through one new hook | ndmonlib: the page numbers and who holds them, one map for each SINTRAN. nd100x: what each CPU sees at those pages. | ndmonlib: one module with a map like `CORMAP`, MON 61B function 5/6/7, and 315B function 12B on top of it. A new hook, something like `nd100_shared_pages(id, first_page, pages)`: nd100x registers a backed bank at those pages over local RAM, pointing at one buffer that ndmonlib owns (`mms_memory_bank_register_over_local`). `SLAMU`'s page-table entries go through the existing `nd100_pit_write`. | nd100x's own layout is not touched. The map must keep clear of the pages nd100x uses in each CPU; ndmonlib can start the map above them, as SINTRAN keeps its own resident pages out of the pool. Data races: the shared words need the test-and-set lock that the MPM-5 window already uses. Not yet built: the hook, and the bank in each CPU, which must be added at load and removed at the end. |

## 5. Recommendation

**Option 4.** It follows SINTRAN's own split: one map for the whole system, held where the rest of
the SINTRAN state already lives (ndmonlib's `MonSystem`, in one module), while the physical memory
stays with the program that sees it.

- **nd100x --shell:** the hook puts the buffer into the one CPU. The behaviour is the same as one
  real memory, because only one program runs.
- **sintranx:** every CPU that connects the LAMU gets the same buffer at the same page numbers. So
  the memory really is shared, which options 1-3 cannot give.
- **Moving it up the stack later** (Ronny's note): the map module and the buffers move together to
  sintranx's kernel. The hook stays as it is.
- **Removes nothing:** the existing hooks and nd100x's fixed layout stay.

Before building, two readings are needed:
- the body of MON 61B function 5 (`5F500`): which run it picks, and why lane 2 got 500B;
- that word 0 of the LAMU entry is the first physical page (`LMPP`).

If the map picks pages the way `1F500` does, then 500B is simply the first free run of 6 pages
at or above 100B on lane 2's machine. ndmonlib can only give the same number if its map starts
with the same pages in use, which needs its own measurement. Until then the number is a
reproduction target, NOT VALIDATED.

A program only learns where a LAMU's pages are physically through 315B function 12B's Para4.
Whether TELNET-SERV-B05 uses that value is NOT VALIDATED.
