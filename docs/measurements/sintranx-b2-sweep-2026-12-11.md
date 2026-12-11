# sintranx used as its owner uses it: B2 sweep (2026-12-11)

What was run: sintranx master `ee80675` (pins nd100x `aa6fca7`, ndmonlib `30d355f`), its own `build/`,
headless (SDL dummy video, software renderer), logged in as SYSTEM. `src/tests/test_console_sweep.py`, all
five parts (programs with 4 jobs, the others with 1), each sintranx on a private copy of the B1 root
(`~/sintranx-b1/root`: 538 :PROG, 242 :BPUN, 18 :DOM in SYSTEM) on a free port. A full sintranx build and test
run (valgrind entries) ran on the same machine during part of the programs part, so the 20 s "no output" limit
was measured under load. Done by an AI session in WSL; no real ND hardware. What SINTRAN III shows for each
line was not compared in this round.

Previous round: `sintranx-b2-sweep-2026-12-10.md` (sintranx `a9d7209`, 8 jobs).

## 1. Totals against the last round

| Part | 2026-12-10 | 2026-12-11 |
|---|---|---|
| everyday | 17 of 17 | 17 of 17 |
| desktop | 16 of 16 | 16 of 16 |
| MODE jobs | 14 of 14 with a fault line | 14 of 14 with a fault line (the same 14 files) |
| commands, full names (252) | 184 not in sintranx yet, 10 not done, 58 answer or ask | the same three numbers |
| commands, abbreviations | 80 `AMBIGUOUS COMMAND` | 80 `AMBIGUOUS COMMAND` |

Programs (798):

| Result | 2026-12-10 | 2026-12-11 |
|---|---|---|
| stopped | 340 | 326 |
| still running after 6 s with text on the screen (waits for input) | 207 | 215 |
| no output, still running after 20 s | 131 | 130 |
| ended (with an error text / without) | 114 (67 / 47) | 121 (69 / 52) |
| the name is a command | 6 | 6 |

## 2. What the 326 stops are (the sweep's own text, grouped by the first cause found)

| Cause | Programs |
|---|---|
| `ERROR 24 ... PRIVILEGED INSTRUCTION` / `ILLEGAL INSTRUCTION` | 103 |
| a loader refusal (Could not load, no start address, a :BPUN that does not start by itself) | 103 |
| 70B CallCommand | 25 |
| 321B function 7 after an earlier stop | 21 |
| 60B | 11 |
| 332B TerminalLineInfo (terminal other than 1) | 10 |
| 254B, 200B | 7 each |
| 347B, 343B | 5 each |
| 336B | 4 |
| `invalid instruction 0x00` at address 0 (the four NFS :DOM files, row 26) | 4 |
| 104B, 105B | 3 each |
| 217B, 315B | 2 each |
| 306B, 67B, 257B, 64B, 221B, 65B, 260B, 205B, a directory part `(DIR:USER)` | 1 each |
| two :DOM files that name a segment file not in the root | 2 |

## 3. New in this round

- A host path on the user's screen: `SIBAS-SERV-MH-D:BPUN` printed
  `/tmp/.../root/SYSTEM/SIBAS-SERV-MH-D.BPUN: a :BPUN that does not start by itself (action 47040)`, and the
  two :DOM files above print their host path before the missing segment name. Fixed for the :BPUN text in
  sintranx `9244174`; the other texts are listed in sintranx BUGS S76.
- 332B on a terminal other than 1 is now the stop of UTBILDNING, ERFAR-S and STOP-OSEBERG (they called 227B
  before; sintranx PLAN C7). ndmonlib stops 332B on every terminal other than 1 by name.

## 4. Used by

sintranx `src/docs/PLAN.md` B2 and C7, `src/docs/BUGS.md` S76.
