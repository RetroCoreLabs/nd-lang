# Lane C, round 9 (2026-12-14): XMSG-KERNEL-L03's break address, NOTIS-IR on sintranx 5c874e0

sintranx runs: sintranx master 5c874e0 built in lane C's own folder from the sintranx checkout as it is (nd100x
94f2f2e, ndmonlib 19a3bfb in its submodules), no window, MCP port 5891, as SYSTEM, on copies of the owner's root
with the XMSG link taken out. Lane 2 = SINTRAN III VSX/500 L on nd100x (`tools/image/lane2-commands.sh`), each run
in its own folder, second terminal port `auto`.

## 1. XMSG-KERNEL-L03 as the first program after log-in: no difference

Lane B round 5 saw ESCAPE give USER BREAK AT 105462B on lane 2 and 75424B on sintranx, and the first difference
was to be found from a trace of each side.

The program's own path, nd100x --shell (`RUN-PROGRAM XMSG-KERNEL-L03`, from the root's UTILITY, CPU trace `-t`,
2,210,000 instructions read):

- it starts at 120000B with every register 0 and runs 120000B..120607B (about 300 instructions, no monitor
  call), then `JMP I ,B ,X -167` goes to 054001B;
- from 054001B every word is 0, which is `STZ 0`, so the CPU walks through the empty memory up to 117777B and
  comes back to 120000B; one lap is about 18,730 instructions;
- the trace has 118 laps, and each lap goes through 120000B, 075424B and 105462B once (118 hits each);
  breakpoints `-B 075424` and `-B 0105462` stop it after 9,282 and 13,408 instructions.

So the program never ends and never calls the monitor, and the address ESCAPE prints is only where the lap is at
that moment. Checked on lane 2 by two more runs (`~/lc9-work/l2-xkc`, `l2-xkd`): ESCAPE after 15 s gave USER
BREAK AT 61121B, after 40 s 65532B; both are in the empty-memory part of the lap, as 105462B and 75424B are.
Same as lane 2. Not a float-unit matter: the lap has no float instruction. Nothing to fix.

The round 8 note "the first 300,000 instructions go round 120000B through 120607B" was wrong: the jump at
120607B leaves that range each lap.

## 2. NOTIS-IR-SW-G on sintranx 5c874e0

On each root copy: `MODE (NOTIS)IR-100-DUMP-G:MODE,TERMINAL` (the load file: RT-LOADER, LOAD-REENTRANT-SEGMENT,
DUMP-PROGRAM-REENTRANT), then `NOTIS-IR-SW-G`. Lane 2: `lane2-commands/NIR.cmds` on a copy of ND5000.IMG with user
NOTIS and the five IR-*-SW-G03:PROG files put there, SYSTEM (`~/lc9-work/l2-nir`).

| Terminal type (root's DEVICES.JSON) | Lane 2 | sintranx |
|---|---|---|
| none (MON 16B gives 0) | `Available terminal types are:`, the list, `What is your terminal type?` | the same list and question, byte for byte; answered 93, the same as the next row |
| `{"terminal_type": 93}` | (lane 2's console asks; after 93:) | no question |
| after type 93 | ESC Q, ESC PL10..PL40, banner `NOTIS-IR-100 - Ver. G03 - 1987-11-01` on row 2, ruler on row 3, `16` on row 25, `Formul{rsdatabasen finns inte` on row 2, `IR:` on row 1 | the same bytes in the same order |

The banner is written to row 2 and then overwritten by `Formul{rsdatabasen finns inte` on both, so the screen does
not show it. Same as lane 2.

## 3. Two rows from the test lane: both programs run their own data, not code

The test lane's round 13 ("Seven rows on lane 2") gave two CPU-level differences.

**F32-MAC-1628C:BPUN** (BPUN-FILES; sintranx ERROR 24 PRIVILEGED INSTRUCTION AT 145316, lane 2 the same error at
145622). Decoded from the file: the octal text loader, then after `!` load address 145000B, 13,824 words (033000B),
checksum 170676B, and the start word 0. So the program is started at 000000B, below what it loads. The nd100x shell
(`RUN-PROGRAM`, trace `-t`) shows the same as sintranx: from 0 every word is 0 (`STZ 0`), the CPU walks up to
145000B and then runs the program's first words, which are text (020040B, 020112B, ...), until `IOT` at 145315B
gives ERROR 24 AT 145316; 51,918 instructions, the same with `--fpp=32` and `--fpp=48`, so the float unit is not
involved. Not measured: what lane 2 holds in 000000B-144777B of the program's memory. If it is not all zero, the walk
on lane 2 runs other words and stops elsewhere (145622B). That is a GUESS, NOT VALIDATED; the next step is to read
that memory on lane 2 after LOAD-BINARY.

**DMAC-1915E:PROG** (SYSTEM; after `HELP` sintranx gives ERROR 24 AT 126311 ILLEGAL INSTRUCTION, lane 2 prints
nothing and ESCAPE gives USER BREAK AT 126155B). The program file (start 137036B, its image placed from 124004B)
holds text at 126140B-126317B: words such as 020040B (two spaces) and the letters of instruction names. Both
126311B and 126155B are inside that text, so on both machines DMAC has jumped into its own text after `HELP`.
sintranx's MON log: `HELP` reached the program by MON 1B as 110B 305B 314B 120B 215B (H, E, L, P, CR, with the
eighth bit as even parity). The nd100x shell gives DMAC `HELP` without that bit and DMAC answers `ILL. CHARACTER`
three times, so the shell does not show the sintranx path, and the path into the text was not traced. Not known:
what lane 2 gives DMAC for the same keys, and the instruction where the two runs part.
