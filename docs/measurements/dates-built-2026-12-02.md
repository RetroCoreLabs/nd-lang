# The date decisions, built (2026-12-02)

What was built from section 6 of `src/docs/analysis-sintran-dates.md` in the sintranx repository, and the runs that show it. nd500x and nd100x on the host
(shell mode) and lane 2 = SINTRAN III VSX/500 L on nd100x, private pack copy. No real ND hardware. "Inference" marks what
was not run or read.

## What was built

| Where | Commit | What |
|---|---|---|
| ndmonlib | 691f18a | one function pair, `mon_date_host_to_sintran` and `mon_date_sintran_to_host`; hand-placed files get dates and open count at the first open; `ndfs.host_created`, `ndfs.host_written`; a later host edit counts as a write; `mon_file_info` gives the host times (BUGS.md M51, M48) |
| nd500x | d23efc9 | the pin |
| nd100x | a702c38 | the pins; the panel clock by the same rule |
| norskdata-ndfs | on main, not pushed | the rule in C, Python, TypeScript; `ndtool --put --xat` takes the three dates from the .xat file; the host keys kept |
| RetroIO | on main, not pushed | the rule (`NdDateTime.HostToSintran`); the two keys; a side file copied between host folders keeps its numbers as numbers |

The rule: 30 years back, fixed; 29 February without a match is the 28th; before 1982 is 1 January 1982, 00.00.00; the
32-bit file date runs round after 2013 (2014 is 1950). A pinned clock is SINTRAN's date as it is.

## Measured

- Panel clock before: the half day was added from 11 hours, the seconds were 0 before 11 and wrapped in the hour from
  11; 4 of 4 read checks of `test_panel_time` failed (example: 13091 half days and 61953 s for 13090 and 39617). Now 0
  failures.
- `ndtool --put --xat`, old and new program, a .xat file with created 3108412132, read 3108412134, written 3108412135:
  old stored 3137652139, 0, 3137652139 (the moment of the copy); new stored the three given.
- Compilers that call 41B, old and new programs, clock pinned: every file equal (NC-A06, ND-Ada, CC-100-A, COBOL-85-K01).
  Clock not pinned: NC HD.NRF, COBOL CIO1.NRF, ADA ADA-TEST-0000001.NRF and CC-100-A HELLO.BRF byte-equal; HD.LIST,
  CIO1.LIST and TEST.ALIB differ, the files that hold the date.
- Files of that run after their first open: created and written from the host time 30 years back, read at the open,
  open count 1, the two host keys (17 side files).
- Lane 2 with the new nd100x: boot, swapper, PLANC-500 compile, link and run of BE01 as with ec6d261 (the same report
  line). SINTRAN's date stays 16 December 1988 there: this pack does not take the panel's date.

## Open

- RetroIO's COSMOS listing (`FaFolderEntry.ToListingDate`) keeps the rule of 2026-11-07: it gets dates of host files and
  of files on disk images by one path, and a disc's own 1996 date must not move. The two rules agree for host dates of 2014
  to 2043. A host file dated before 2014 is listed with its own year there.
- A host copy made by `ndtool -x --xat` over a side file that had the host keys does not keep them (the file is
  written new); ndtool does not apply the other keys (access, device) on `--put --xat`.
- PLANC's `$DATE` in this repository still gives the host's year (`src/fe/lexer.c`).
- FILE-STATISTICS is not a command in the shells, so its text was not compared with lane 2; the facts are tested in
  ndmonlib `test_file_info`.
- The list in ndmonlib BUGS.md M51 and M48.
