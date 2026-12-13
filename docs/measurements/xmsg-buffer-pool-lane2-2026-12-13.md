# XMSG's table sizes, buffer pool and free-chain order on lane 2, and in XMSG L03's code (2026-12-13)

Questions (from `docs/xmsg-kernel-architecture-2026-12-13.md` section 7): (a) why lane 2 has 126 ports where
ND's default is 128; (b) the real buffer pool's size and place, 16 words short of 25 pages; (c) how real XMSG
hands out buffers and in what order its free lists give elements back. Run by Claude for the owner; no real ND
hardware. Octal everywhere.

Sources:

- the lane-2 pack (`ND5000.IMG` of the nd100x repository), its file `(SYSTEM)XMSG-SYMBOL-LIST:SYMB`, read with
  `ndtool -x` (parity bit stripped);
- the XMSG kernel code `XMSG-KERNEL-L03.BPUN` (NDInsight `SINTRAN/XMSG/nd-files`; one block, 56000B words loaded
  at 120000B; the flat copy `SINTRAN/XMSG/DOC/COSMOS-RE/carve/XMSG-KERNEL-L03_flat.bin`), disassembled with
  `nd100-dis -a -b 0120000`; routine addresses from `XMSG-SYMBOL-L03.SYMB`
  (`xmsg-kernel-l03-symbols-decoded.txt` in the same folder);
- two lane-2 runs with `tools/image/lane2-commands.sh`, user SYSTEM, XMSG-COMMAND in advanced mode
  (probe X17B: `SET-ADVANCED-MODE`, `LIST-GENERATION-VARIABLES`, `LIST-MESSAGES`); the basefield words of
  `xfabr-lane2-2026-12-13.md`.

**Note on versions.** XMSG-COMMAND on lane 2 prints "XMSG kernel version 1988.04.12 (Release M)", and
LIST-GENERATION-VARIABLES gives version M00. The code read below is L03, from NDInsight. The lane-2 numbers
below fit the L03 code. That the M kernel's allocator code is the same as L03's is NOT VERIFIED.

## (a) 126 ports: lane 2 was generated with 126

- `(SYSTEM)XMSG-SYMBOL-LIST:SYMB` on the lane-2 pack: `X5PRT=000176` (126). NDInsight's shipped L03 symbols:
  `X5PRT=000200` (128). The other sizes are the same in both: `X4TSK=000120` (80), `X4MES=000400` (256),
  `X4MMX=004704` (2500), `X4BPG=000031` (25).
- LIST-GENERATION-VARIABLES on lane 2 (probe X17B) prints `X5PRT, Maximum number of ports ... 126`, and
  X4TSK 80, X4MES 256, X4MMX 2500, X4BPG 25, X5MTS 12500, X4SIR 512.
- In the kernel image the basefield word X7PRT (120214B) holds 200B; lane 2's live X7PRT is 176B. So the
  number is set when XMSG is loaded from the generation values, not kept back by the kernel.

Answer: XMSG keeps no ports back. Lane 2's SINTRAN was generated with X5PRT = 126. The pack has no
`(UTILITY)XMSG-SYS-DEF-L:SYMB`; `ndtool -t` lists only four XMSG files, all under SYSTEM.

## (b) The pool: 25 pages, the last 16 words are the stop unit

ZBINI (132766B), called with X = XBDES, the address of XBBNK:

- 132770B-133000B: XBSTR is rounded up to a 16-word unit (`+17`, `AND 177760B`);
- 133001B-133003B: XBEND is rounded down to a 16-word unit (`AND 177760B`);
- 133004B-133027B: refuses with A=2 when the end is before the start or the size is 32 words or less, and with A=1
  when the size is more than 177774B units of 4 words;
- 133030B-133047B: the first word at XBSTR = size in units of 4 words, plus bit 0 (free). The word at XBEND = 2.
  The two words before XBEND = bank and XBSTR.

Lane 2: XBBNK 7, XBSTR 052000B, XBEND 133760B. 25 pages from 052000B end at 133777B. Rounded down, that gives
133760B. So the space is 25 pages exactly, and its last 16-word unit (133760B-133777B) is the stop unit, not
buffer space: 061760B = 25584 words are usable. The raw end that XMSG's start-up hands ZBINI was not read. Any
value from 133760B to 133777B gives lane 2's XBEND.

## (c) Buffer allocation and free-chain order

**Buffers** (ZBGET 133054B, ZBREL 133263B; read instruction by instruction, comments in libxmsg
`src/libxmsg/kernel/xmsg_pool.c` carry each address):

- A block is a whole number of 16-word units. Its header word holds the size in units of 4 words, plus two flags:
  bit 0 = the block is free, bit 1 = the block before it is free. A free block's last two words hold its own bank
  and start (the boundary tag).
- A message of N bytes takes `(ceil(N/2) + 16)` words rounded down to 16, header included
  (133060B-133065B). The data starts at header + 1, and XMDAB/XMDAW point there.
- ZBGET walks from XBSTR in address order every time and takes the first free block that is big enough. The
  buffer is cut from the low end of that block and the rest stays free after it. "No space" = T=0 at the skip
  return. A=3 = the walk left the pool.
- ZBREL joins the freed block with a free block after it, and with a free block before it (found through the
  tag). A=4 = not a buffer header, or already free.
- Two scratch words stay in memory: ZBGET writes the taken block's address into word 2 of the rest (133216B), and
  ZBREL writes bank and end into words 1-2 of the joined block (133362B).
- Blocks that cross a bank boundary have their own code (133130B-133173B). It was not read.

Check on lane 2 (probe X17B, LIST-MESSAGES after start-up): three 100-byte messages of ERS3WD had their buffers at
`1652001`, `1652101`, `1652201` (bank 7, 052001B, 052101B, 052201B). 100 bytes = 50 words + 16 = 66, rounded down
to 64 = 100B words. Back to back from XBSTR, data at header + 1: as the code says. The libxmsg test
`three_100_byte_buffers_as_lane2` repeats this.

**Free chains** (ZRALL 132617B, ZRREL 132652B, ZRREX 132665B; X+B = a four-word descriptor: head, use, max,
limit):

- ZRALL takes the head. With no head, the use count must equal the limit ("full", A=0); anything else is a plain
  return (the chain and the count disagree).
- ZRREL puts the element back at the head: the last given back is the first given out again. Message release
  (130624B-130632B, X = 127B = XMFRE) and port release (131421B-131431B) call ZRREL. This fits probe MONXC for
  ports.
- ZRREX puts an element back in address order. A search for its address as a constant found no caller. That is
  not proof that it has none.
- After start-up the free heads on lane 2 are the element just after the ones in use: ports XPFRE 160122B with
  XPUSE 9 (element 10), tasks XTFRE 153035B with XTUSE 5 (element 6), messages XMFRE 161621B with XMUSE 4
  (element 5). So the chains start in address order. The code that builds them is outside the kernel image and
  was NOT read.

## Files

- Probe command files: in the session's temporary folder only (X17A, X17B). Not kept in the repository.
- Code that follows this: libxmsg `src/libxmsg/kernel/xmsg_pool.c`, `xmsg_chain.c`, `xmsg_gendef.c`, test
  `extras/tests/test_xmsg_pool.c`.
