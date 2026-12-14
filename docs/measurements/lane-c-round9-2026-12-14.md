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
