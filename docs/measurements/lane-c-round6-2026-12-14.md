# Lane C, round 6 (2026-12-14): the registers a program starts with, XROUT and PED-ENG-J on sintranx, TLX init file

Lane 2 is SINTRAN III VSX/500 L on nd100x with its emulated ND-5000 (`tools/image/lane2-commands.sh`, a
private pack copy per run, `LANE2_TELNET_PORT=auto`). nd100x was the round-5 Release build (nd100x 5ff5e99),
run once with its DAP debugger (`--debugger-no-pause`, a private port) and with the guest MON trace
(`ND100X_GUEST_MON_TRACE`, every MON instruction on level 1 with its registers). Runs `r1`..`r6` under
`~/lc6-work` (WSL). Done by an AI session; no real ND hardware.

## 1. The registers a program starts with (ndmonlib BUGS M99)

The block at 144330B (ESCBL in the L07 symbol list) holds P X T A D L S B. It is read through the alternative
page table of the command processor, so it is the terminal's own copy.

- **A program starts with words 1-7 of the block.** Run `r2`, breakpoint on level 1 at 014124B (the word after
  the start's MON 3B, whose X is 144330B): the block was P 000100, X 000024, T 000001, A 000000, D 000124,
  L 001027, S 000044, B 000201. At TAILT's word 000103B (its first instructions change only A) the CPU had X 24,
  T 1, D 124, L 1027, B 201. P is written by the start code.
- **A log-in does not change the block.** In `r2`, breakpoints on ESCQE 042300B and MENTR 017045B (level 1,
  with the word itself in the condition) did not stop during the boot or the log-in. In `r1` (user LANE2):
  PTMT, then TAILT, then LOGOUT and a new log-in, then TAILT: that TAILT started with X 002000, the X of the
  TAILT before it at its MON 0. In `r6` (user SYSTEM) TAILT after a log-out and a log-in got the same values as
  the TAILT before it.
- **After a boot the block holds what the pack holds.** The eight words X 24 ... B 201 are on the base pack
  `ND5000.IMG` itself: 2048-byte page 2942, word 0330B of that page (the low ten bits of 144330B). The block is
  in the command processor's data for the terminal. So "the first program after a boot" on lane 2 starts with
  the words that page holds, for TAILT, PTMT, COS-FAU-VSX-E03 and XMSG-XROUT-L03 alike, and for LANE2 and SYSTEM
  alike. (Corrected 2026-12-23: this page said "which SINTRAN keeps on the disc" and "what the last program
  left before the pack was saved". Neither was read: page 2942 is in none of the segments `ndtool --segments`
  lists, and how the words got there and why a boot does not set them up again is NOT VALIDATED.)
- **Who writes it.** Run `r5`, a write watch on word 4 of the block (D), every stop read:
  - ESCOP, `SRB 10` at 002175B, at a program's MON 0: the program's registers. X is written over at 002177B
    with the program's own X (ESCOP keeps it at 002170B first). This is the case ndmonlib builds as "the
    registers at MON 0".
  - At 027106B, in the segment of PCR 021606B, `X := B+7; LRB; LDX; SRB 40` with B 144450B: the background
    record's words 144457B on copied into the block. These are the same steps as MENTR (017055B) and ESCQE
    (042301B). Seen twice at the boot, for the start-up job.
  - A clearing loop at 002040B and code at 001432B and 147705B in other page tables: other programs' own
    words at the same virtual address (the watch is virtual and does not tell page tables apart).
- **The REGSA values in BUGS M99 "after a log-in"** (000042 000001 000000 026125 027034 144200) were not right
  after a log-in: that run (`~/lc2-work/l2-regsa`) assembled REGSA with MAC and linked it with BRF-LINKER before
  running it, so the block held what those left.

Not measured: a second terminal (terminal 39 answered `SYSTEM UNAVAILABLE` in `r1`); which program ends use the
027106B copy; whether another user on the same terminal also gets the block (measured with the same user only).

Built in ndmonlib bc5e5bf: a log-in no longer clears the block. Test `test_command_files` "a new log-in: the
block of the last MON 0 is kept" failed before. ctest Debug and Release -O3 -Werror 54 of 54 (3 skipped as
before).

What is still different on sintranx: it has no pack page for a terminal, so the block starts at 0 at the start
of the app. COS-FAU-VSX-E03 as the first program reports `027765B` there, lane 2 `027111B`, because lane 2's
block comes from its pack. Rerun on sintranx built against ndmonlib bc5e5bf (own root copy, as SYSTEM, the first
program after the log-in): `- STACK OVERFLOW AT 027765B`, as before.

## 2. XMSG-XROUT-L03 and PED-ENG-J on sintranx

sintranx 685b7bf built against nd100x 5ff5e99 and ndmonlib 6d84200 (the checkouts in `~/repos`, with other
sessions' uncommitted changes), own root copy of `~/sintranx-test/root`, MCP port 5891, as SYSTEM:
- `LOAD-BINARY (UTILITY)XMSG-XROUT-L03:BPUN`: `ERROR 00 AT  21661; ILLEGAL MONITOR CALL`, `142`, then `@`. Lane 2
  gave the same (round 5).
- `(SYSTEM)PED-ENG-J`: `'DDBTABLES-C     :VTM' FILE DOES NOT EXIST`, `MAIN - No such file name`, the banner
  ` - ND Program Editor - Version J - 1983-06-30` and `PED:`, waiting for input. Whether lane 2 prints the two
  file lines too was not checked this round.

## 3. TLX-SERVICE-B01's init file

The round-4 run (`~/lc4-work/cmp2`) loaded TLX-SERVICE-B01 from `~/lc3-work/root`, a lane C work root, not the
owner's `~/sintranx-test/root` (which has no `TLX-B.INIT`). The file it made was `SYSTEM/TLX-B.INIT` (0 bytes)
and its `.xat`, both dated 2026-12-14 02:46; both deleted by name (one link each).

## 4. BACKGAMMON

Not done this round.
