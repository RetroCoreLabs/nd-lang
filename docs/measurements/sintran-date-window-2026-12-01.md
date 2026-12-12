# SINTRAN III's date window, and the one date rule in ndmonlib (2026-12-01)

Who and where: the nd-lang session. Lane 2 = SINTRAN III VSX/500 L on nd100x with its emulated ND-5000, a private
copy of ND5000.IMG (`tools/image/lane2-commands.sh`, logged in as SYSTEM). Lane 1 = nd500x
`--monitor`. Carved code: NDInsight `tools/sintran-segment-carver/versions/L-VSX-500/segments/`,
disassembled with `nd100-dis`. No real ND hardware.

Follows `year-1926-2026-12-01.md`. The measurements stand; the rule built from them (whole decades) was replaced on
2026-12-02 by 30 years, fixed (`src/docs/analysis-sintran-dates.md` in the sintranx repository section 6, `dates-built-2026-12-02.md`).

## The window: 1 January 1982 to 31 December 2000

UPDAT (111B, the `@UPDAT` command) is at `041147B` (SYMBOL-1-LIST `UPDAT=041147`) in the RT-level PIT
segment `016-S3SRPIT` (load address `032000B`); the same address in `003-S3CP` and the resident
common code is a pointer pool and data. Just before the entry is the limit table, two lists of five
words, one per parameter (minute, hour, day, month, year):

```
041135B..041141B  lower:  0  0  1  1  003676B (1982)
041142B..041146B  upper: 73B 30B 37B 14B 003720B (2000)    = 59 24 31 12 2000
```

The loop at `041150B..041174B` takes each parameter (`LDA ,X ,B 25`, X from -5) and skips the error
only when it is at least the lower (`LDT I ,X 46` -> pool word `041221B` = `041142B`, post-indexed,
`SKP IF DA GRE ST`) and at most the upper (`LDT I ,X 44` -> `041222B` = `041147B`, `SKP IF DT GRE
SA`). Hour 24 is taken only with minute 0 (`041162B..041172B`). Then the day is checked against the
month (`JPL I 25` -> `041223B`).

Measured on lane 2 (two boots, clock at 16 December 1988):

| `UPDAT` | result |
|---|---|
| `5,1,1,12,` 1970, 1975, 1979, 1980, 1981 | `ERROR 11 ... ILLEGAL PARAMETER IN UPDAT` |
| `5,1,1,12,` 1982, 1985, 1990, 1998, 2000 | taken; DATCL then printed that year |
| `59,23,31,12,2000` | taken: `23.59.01 31 DECEMBER 2000` |
| `0,0,1,1,2001` | refused |
| `0,0,1,1,1981`, `59,23,31,12,1980` | refused |
| `0,12,29,2,1998` | refused (no 29 February in 1998) |
| `0,12,29,2,1988`, `0,12,29,2,2000` | taken |

The manuals do not agree with the code: ND-60.133.02A says 1950:2013, the Users Guide (ND-60.050.06)
says below 1976 is illegal, ND-60.133.02A also says later than 1 January 1981. The code and the
machine say 1982 to 2000; these are written here as what they are.

The limit is only on SETTING the clock. Set to 23.59 on 31 December 2000, the clock ran on by itself
to `00.00.15 1 JANUARY 2001`.

## The file date

`006-S3FS` at `034335B..034360B`: `MON 113`, then year minus 1950 (`SUB` of the pool word `034367B`
= `003636B`), then shifted left through AD by 4, 5, 5, 6, 6 places with month, day, hour, minute and
second added. So the year sits in bits 31-26 as the low 6 bits of year minus 1950, with no check
(1950 to 2013 read back as they were). The file date is taken from the clock, whatever it holds:
measured, `CREATE-FILE` with the clock at 1 December 1996 gave `CREATED 12.00.03 DECEMBER 1, 1996`,
and after the clock ran into 2001, `CREATED 00.00.17 JANUARY 1, 2001`.

## The rule built (owner's decision 2026-12-01)

ndmonlib 7b4b4b1: `mon_clock_decade_shift_for(year, month, day)` gives the smallest whole number of
decades (0, 10, 20, ...) that puts the date in 1982..2000 as a real date (29 February only in a leap
year, as UPDAT checks it); -1 when none fits (a year before 1982). `mon_clock_breakdown` moves every
year it hands out back by today's shift, so 113B, 142B and the file dates (`mon_file_table.c`) all
take it from one place. `mon_init` stops with a plain message when no decade fits. The old rule in
`mon_file_table.c` (file years after 2013 folded back in steps of 10) is removed.

Today, 1 December 2026, is 1 December 1996 (shift 30). On 29 February 2028 the shift is 40 (1988),
because 1998 has no 29 February.

Tests: ndmonlib `test/unit/test_calling.c` `test_decade_shift` (1982, 31 December 2000, 2001, 2010,
2011, 2026, 2030, 2031, 29 and 28 February 2028, 1981; 113B on the ND-100 and ND-500 paths).

## LINKAGE-LOAD-H02 again (lane 1)

nd500x 0ae1554 (ndmonlib 7b4b4b1), the domain from a private root:

```
ND-Linkage-Loader -  H.02   3. March      1988 Time: 16:48
Nll entered:                1. December   1996 Time:  8:23
```

The build before printed `Nll entered: 1. December 1926`.

## Not changed

nd100x's front panel clock (`src/devices/panel/panel.c`, `update_machine_time`) has its own rule:
the host year minus a fixed 30. It is not a monitor call and does not go through ndmonlib (nd100x
builds without ndmonlib for WASM). Today it gives the same year (1996); from 2031 the two differ.
