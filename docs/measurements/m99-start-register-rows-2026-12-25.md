# M99: the rows whose stop depends on the start registers (2026-12-25)

Instruction lane (lane 9). This page lists every ND-100 row found where the registers a program starts with
(X T A D L B) change what it does, with the lane-2 values measured and where they were measured. It belongs
with ndmonlib BUGS M99. Read only: nothing was run on lane 2 for this page.

Marks: **[V]** read in the code or file, or measured; **[I]** inferred, not measured; **[OPEN]** not known.
"Lane 2" is SINTRAN III VSX/500 L on nd100x, the reference machine.

## What sintranx does

[V, nd100x 3e01c87 `src/ndmon/nd100_run.c`, `start_registers()`] A :PROG, a reentrant subsystem and a :BPUN
started by LOAD-BINARY get the registers the program before them left on that terminal. When no program ran
before, all registers stay 0. nd100x's own shell (RUN-PROGRAM) goes through the same code, so it also starts
the first program with every register 0.

## What lane 2 does (the base set)

- **First program after a boot, any user** [V]: X 24B, T 1, A 0, D 124B, L 1027B, B 201B. Probe PREGSA, which
  prints the registers it was started with (lane-c-round10-2026-12-14.md, lane-c-round11-2026-12-14.md runs A
  and B, lane-c-round5-2026-12-14.md section 1). These values come from the saved block on the disc pack
  (page 2942, word 330B), read by MON lane high (test-system-layout-2026-12-13.md, question 47).
- **After a program has run** [V]: the next program gets that program's end registers. Commands typed in
  between do not change them (lane-c-round10, round11, round12). sintranx does the same.
- **After ESCAPE at the @ prompt, or after an error end** [V]: the command processor's own registers, for
  example X 42, T 1, A 0, D 26125B, L 27034B, B 144200B (lane-c-round12-2026-12-14.md run L4; question 48).

## The rows

| # | Row | What depends on the registers | Lane-2 values measured | State, waits on |
|---|---|---|---|---|
| 1 | F32-MAC-1628C (BPUN) | It runs text as code, and that text reads and writes through X, B and D [V] | At 145000B: A 0, D 124B, T 1, X 24B, B 201B, L 1027B [V] (dmac-f32-error24-lane2-2026-12-17.md; nd100-instruction-diffs-2026-12-23.md section 1) | Settled: differs only by the start registers. Q47 |
| 2 | GRAFS (BPUN-FILES, LOAD-BINARY) | It returns through the start L, and jumps through the frame of the start B at 167244 [V, file] (grafs-start-registers-2026-12-25.md) | Into its first MON 167B: A 167130B, T 2000B, X 5, D 124B, B 201B, L 1027B; A, T and X are already set by the program [V]. sintranx: D, B, L 0 (nd100-instruction-diffs-2026-12-23.md, GRAFS table) | [OPEN]. Runs A, B and C are ready. Waits on D14 / Q95, then Q47 |
| 3 | DB-GRAFS (BPUN-FILES, LOAD-BINARY) | Words 0-5 jump to 001230B, a frame entry, and then `JPL I -175B,B` at 001243B [V, file]. With B 0 that reads its target from 177603B, outside the loaded block (0-067777B). That this loops back to 0 is [I] | ESC: 145000B (boot 66), 150B (earlier run); sintranx 0B [V]. Registers not measured | [OPEN]. sintranx cannot be traced (no trace switch, question 110; nd100x's shell refuses the file, which has no action word). Waits on lane-2 boot 90 (stops at 0B, 001230B, 001243B) |
| 4 | FORTRAN-500 install, module 4 | BACKUP-SYSTEM tests X at 171201 [V] (test-system-layout-2026-12-13.md, the Next line) | Not measured | [OPEN]. Waits on Q47, Q48 and a lane-2 row that reads X at 171201 |
| 5 | DMAC-1915E (PROG) | The registers differ, but the stop does not change | At its first MON (3B at 142620B): D 124B, T 1027B, X 24B, B 201B; sintranx D T X B 0 (lane-b-round7-2026-12-14.md). DMAC has moved L into T | Settled: stop SAME (nd100-instruction-diffs-2026-12-23.md section 2) |
| 6 | TAILT and PTMT (probes) | The ESC address follows the frame of the start B [V] (lane-c-round5-2026-12-14.md) | At TAILT 000103B: X 24, T 1, D 124, L 1027, B 201 (lane-c-round6-2026-12-14.md) | Measured; probes only. Q47 |
| 7 | Round-62 loop group (MON 27B, 323B, 34B, 33B; 49 rows) | Nothing on the screen [V] | B 201B on every call on lane 2, 515B in sintranx (boot 60; round62-sort-2026-12-25.md section 3.1) | Same screen. Register difference noted only |
| 8 | FILE-EXTRACT (CVS) | Not shown: the shell trace starts with all registers 0 and loops through words that are in the file [V] (round62-sort-2026-12-25.md section 3.2) | Not measured | [OPEN]. Lane-2 row L7 reads the start registers |
| 9 | FLOTE (SYSTEM, PROG) | Start 0; zero words up to 001400B; `MIN ,B 56` at 001403B adds 1 to word 000056B; `JPL I 67` at 002012B jumps to word 000056B, which runs as `STZ <count>`; at count 000456B that word is `STZ 56,B`, which with B 0 zeroes word 000056B itself, so the count starts again at 1. An endless loop with no MON call [V, nd100x af35eb6 shell trace]. With lane 2's B 201B both instructions address 000257B instead, so the path differs [I] | Lane-2 boot 97, FLOTE run first after the start-up job: `WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK`, 60 s, ESC gives `USER BREAK AT 101625B` and @ [V, `~/mlow-keep/b97-transcript.txt` lines 41-47]. sintranx m19 the same way (SYSTEM, fresh root): the same warning, ESC gives `USER BREAK AT 76761B` and @ [V, 2026-12-26] | Both loop with no MON call, and ESC breaks both back to @. The break address differs (101625B real, 76761B sintranx), so the loop runs elsewhere on lane 2. That the start registers (B) cause it is [I], not traced on lane 2. [OPEN] with M99 |

## Where the start registers come from (L07 carve, read 2026-12-26)

LOAD-BINARY and a `:PROG` start both end in the same resident start code. That code writes only P into
SINTRAN's saved register block ESCBL (144330B). It then loads level 1's whole register block from ESCBL
(`LRB 10` in XSETU 013571B). So X, T, A, D, L and B are whatever ESCBL held: after a boot, the block saved
on the pack (B 201B); after that, the previous program's end registers.

Sources: NDInsight `CARVE-ANSWER-LOAD-BINARY-START-STATE-2026-12-25.md` and
`command-processor/PROGRAM-START-REGISTERS-2026-12-25.md`, and for the `:PROG` path the bytes below.

- LOAD-BINARY: LOAD 071001B writes only ESCBL+0 (071035B LDX ESCBL, 071036B STA ,X 0) and clears STS bit 0. Then 070555B / 070556B JMP I to RCOM 014220B, then STUSE 014121B, then XSETU 013571B with `LRB 10` from ESCBL [V, carve page].
- `:PROG` (RECOVER 070374B on), read in `003-S3CP.asm` and `resident/SINTRAN-DATA_commoncode.dis` [V, read]:
  - 070377B MON 50 opens the file. 070416B MON 167B. 070421B MON 117 reads the file.
  - 070454B JPL I through pool 070522B goes to resident 013641B; 070461B JPL I through pool 070523B goes to 013637B. This is the resident program loader, with the `MON 64` warning at 013721B and `MON 43` at 013750B.
  - The loader leaves at 013754B-013755B: `LDA I -125`, then `JMP I 51` through pool 014026B = 014220B. That is RCOM, the same start code LOAD-BINARY uses.
  - The loader's pool words (014001B-014030B) do not include ESCBL (144330B). So no store into ESCBL was found in the loader except through RCOM.
- What is not read [I]:
  - The loader body from 013637B to 013755B was not followed instruction by instruction, so another way out of it is not ruled out.
  - Stores into ESCBL through a register that holds it are not ruled out.
  - The PREGSA measurement (a `:PROG` that prints its start registers, base set above) agrees with this reading.

## Not known

- What writes the saved block that LOAD-BINARY's start loads (LRB 10 loads all level-1 registers from it, with
  only P rewritten) before the load [OPEN] (nd100-instruction-diffs-2026-12-23.md, after the GRAFS table;
  NDInsight `CARVE-ANSWER-LOAD-BINARY-START-STATE-2026-12-25.md`).
- No lane-2 L, B or D was found for any other ND-100 row.
- FLOTE's first 512 bytes are not a normal program header: words 0-33 are rising pairs (000000 025455,
  000000 025456, ...) [V, file]. So the file may be data with a PROG name, not a program [OPEN]. Read as a
  header, they give start 0 and a data bank range that does not exist, hence sintranx's
  `WARNING; NO SUCH PAGE IN DATA BANK, PROGRAM STARTS AS 1-BANK` (nd100x's shell prints the same). Boot 97
  shows what real SINTRAN does with it.
