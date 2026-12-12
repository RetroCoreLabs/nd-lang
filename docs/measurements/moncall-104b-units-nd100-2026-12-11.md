# MON 104B SuspendProgram from an ND-100 program: a negative count, unit types 0, above 4 and -1 (2026-12-11)

Question (sintranx PLAN.md H10, `src/docs/not-implemented-stops.md` in the sintranx repository row 19): what SINTRAN III does with 104B from an
ND-100 program for unit type 0, a negative count and a unit type above 4. ndmonlib stopped all three by name;
PICDISP-02 and FTPRT-D02 reached those stops.

Run by an AI session on lane 2 (SINTRAN III VSX/500 L on nd100x, a private copy of the base pack ND5000.IMG, no
telnet port; no real ND hardware), logged in as SYSTEM, two boots.

## 1. Probe and runs

- `tools/image/nd100-probes/MONQW.MAC`: MONQV (A the address of a list of two addresses, TimeUnits and UnitType;
  D T X loaded 2 3 4; 11B before and after) with other cases. Per case: the number, ` N` (P+1) or ` S` (skip),
  A D T X after the call, the basic time units gone (octal).
- Run 1: MONQW as committed, case 1 (1,5) first.
- Run 2: four copies with another first case, made only for the run and not kept: (1,177777B), (177777B,1),
  (100000B,2), (1,0). Each program ends at the first case that ends it, so each such case is first in its own.

## 2. What it printed (the raw console bytes, bit 7 off)

    @PMONQW\r\n1\r\n  ERROR 12 AT     30; ILLEGAL TIME PARAMETER\r\n\r\n\r\n@
    @PTQWB\r\n1\r\n  ERROR 12 AT     30; ILLEGAL TIME PARAMETER\r\n\r\n\r\n@
    @PTQWC\r\n1 N 000121 000002 000003 000004 000000\r\n2\r\n  ERROR 12 AT     30; ILLEGAL TIME PARAMETER\r\n\r\n\r\n@
    @PTQWD\r\n1 N 000121 000002 000003 000004 000000\r\n2\r\n  ERROR 12 AT     30; ILLEGAL TIME PARAMETER\r\n\r\n\r\n@
    @PTQWE\r\n1\r\n  ERROR 12 AT     30; ILLEGAL TIME PARAMETER\r\n\r\n\r\n@

| values (count, unit) | result |
|---|---|
| 1, 5 | the program ended: CR LF `  ERROR 12 AT     30; ILLEGAL TIME PARAMETER`, three line ends, `@` |
| 1, 177777B | the same |
| 1, 0 | the same |
| 177777B, 1 | P+1 at once, A D T X as loaded (121B is the list's address), 0 units gone |
| 100000B, 2 | the same |

30B is the address after the MON instruction (the probe's MON 104 is at 27B, counted from the listing order).
On the error device SINTRAN also wrote `ERROR * 15B:14B * 1988-12-16 09:34:26 * BAK01.30B`,
`SINTRAN III Runtime System`, `Illegal time parameter`.

The earlier probe MONQV (`nd100-compilers-shell-2026-11-30.md` section 14) gave "(1,0) did not come back within
150 s" as its fifth case. That was not seen again: here (1,0) ended the program at once. Why the two runs differ
is not known.

## 3. Built

ndmonlib ca384c4 (`src/handlers/mon_104B_SuspendProgram.c`, test `test_mon_handlers`: 5 checks failed before, 0
after): from an ND-100 program the count is a signed word; a negative count with unit 1 to 4 comes back at once; a
count above 0 with unit 0 or above 4 ends the program with the ERROR 12 line. Still stopped by name: a count of 0
or below with a bad unit, and everything not measured from an ND-500 program; the error-device report is not
written (as for 65B). YAML 104B in both copies (NDInsight 6718c360). Pins: nd500x 35f75b0, nd100x 0bcb8df.
