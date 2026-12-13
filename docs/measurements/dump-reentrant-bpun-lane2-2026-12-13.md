# DUMP-REENTRANT from a :BPUN, and the RT LOADER's buffer (2026-12-13)

Why: DUMP-REENTRANT (`DUMP-REENTRANT BACKUP-SYSTEM-B 0 0 (SYSTEM)BACKUP-SYSTEM-B` on BIGDISK0-L, the NOTIS
`WP-DUMP-K` lines with `-1,-1`) was only a name in ndmonlib's command list. What the segment holds was not read
(`reentrant-other-user-define-lane2-2026-12-13.md` section 4).

Where: lane 2 = SINTRAN III VSX/500 L on nd100x, a private copy of the base pack `ND5000.IMG`, run by Claude with
`tools/image/lane2-commands.sh`, ND_WORK_USER=SYSTEM. Command files `lane2-commands/DRB.cmds`, `NTS.cmds` (its last
part), `SHB.cmds`. Probes made by `tools/image/nd100-probes/make-dump-reentrant-bpun.py`:

| Probe | Block | Words |
|---|---|---|
| DRA | 002100B-002111B, preamble start 002100B | a program that prints `A` and ends, then 111005B-111011B |
| DRF | 000000B-003777B | 055555B (placed with PLACE-BINARY to see whether the terminal's memory is used) |
| DRH | 012345B-012347B | 122000B-122002B |
| DRC | 003770B-004007B | 133000B-133017B (across a page end) |

The segments were read afterwards with `ndtool --segments -v` and `ndtool --export-segment`.

## 1. What was typed and listed (run DRB)

| Typed | Screen | LIST-REENTRANT | Segment |
|---|---|---|---|
| `DUMP-REENTRANT DR1 0 0 (SYSTEM)DRA` (first after the boot) | empty line, `@` | `0B 0B 132B DR1` | 132B, no name, base 002000B, 1 page, LOGAD 101B |
| `PLACE-BINARY (SYSTEM)DRF` | empty line, `@` | | |
| `DUMP-REENTRANT DR2 5 6 (SYSTEM)DRA DRS2` | empty line, `@` | `5B 6B 133B DR2` | DRS2, base 002000B, 1 page |
| `DUMP-REENTRANT DR3 -1 -1 (SYSTEM)DRA` | empty line, `@` | `177777B 177777B 134B DR3` | no name, base 002000B |
| `DUMP-REENTRANT DR4 0 1 (SYSTEM)DRH` | empty line, `@` | `0B 1B 135B DR4` | no name, base 012000B, LOGAD 105B |
| `DUMP-REENTRANT,DR5,0,1,(SYSTEM)DRA:BPUN` | empty line, `@` | `0B 1B 136B DR5` | no name, base 002000B |
| `DR3` | `A`, `@` | | |
| `DUMP-REENTRANT DRQ` | `START ADDRESS (OCT): `, answered 0; `RESTART ADDRESS (OCT): `, 0; `FILE NAME:`, `(SYSTEM)DRA`; empty line, `@` (no question for a segment name) | `0B 0B 137B DRQ` | no name |

FLAG 000121B and SGSTA 160000B on every segment, as for DUMP-PROGRAM-REENTRANT.

## 2. The pages

- The segment is the pages from the block's first page to its last one: DRA and DRH one page each, DRC two pages from
  002000B (run NTS, DRS7), BACKUP-SYSTEM-B (0, 65536 words) 64 pages, all equal to the file (NTS, BSBS).
- The block's words are at their addresses. The other words of those pages are NOT the terminal's memory (DRF's
  055555B is nowhere). They are the RT LOADER's buffer: DR1, the first load after the boot, had 0 there; DR4's page
  had DRA's words at 002100B-002111B (as buffer words 100B-111B) and its own at 012345B-012347B; DR5 and DRQ had
  DRH's words at 002345B-002347B.
- **One buffer for :PROG and :BPUN** (run SHB): `DUMP-PROGRAM-REENTRANT CONNECT-TO (SYSTEM)COS-CONN-TO-E02:PROG CCT`
  (one bank of 48247 words, so buffer words 0 on hold its words), then `DUMP-REENTRANT DR8 0 0 (SYSTEM)DRA DRS8`: all
  1014 words of DRS8 outside DRA's block equal COS-CONN-TO-E02's words 0-1777B, 14 of them not 0 (for example 000167B
  at 002123B).
- So the rule is the :PROG one (`reentrant-segments-short-bank1-2026-12-09.md`): the block goes into the buffer from
  word (first address AND 1777B), and whole pages are written.

## 3. A bank inside a page that needs two buffer pieces (run NTS)

`DUMP-PROGRAM-REENTRANT IR-UPDATE-SW-G, (SYSTEM)IR-UPDATE-SW-G,IRUPSWG`, the NOTIS IR load file's line, on
IR-UPDATE-SW-G03:PROG (Bank 1 0-122436B, Bank 2 005000B-176573B, 62332 words): listed `11B 11B 133B`, 128 pages.
Simulated over the run's loads in order (NCALC-S1-SW-D03 first):

- first piece = the 47640 words from buffer word 1000B, later pieces from buffer word 0: all 128 pages equal, every word;
- every piece from buffer word 1000B: 508 words differ.

NCALC-S1-SW-D03 (two banks, Bank 2 from 002000B, 52416 words) was equal by the same rule.

## 4. Open

- Where a subsystem listed with start -1 starts. DR3 printed `A`, but its page holds only zeros below DRA's program,
  so running from 002000B through the zeros would also reach it. Not told apart; ndmonlib stops such a start by name.
- The questions of DUMP-REENTRANT (measured in section 1, not built), a name already used, another user.

## Used by

ndmonlib cf082ec: `mon_segment_dump_binary` and `bank_through_buffer` (`src/support/mon_segments.c`),
`run_dump_reentrant` (`mon_command_line.c`); tests command_line `dump_reentrant_bpun` and `two_piece_bank`.
