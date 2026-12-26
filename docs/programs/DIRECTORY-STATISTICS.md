# DIRECTORY-STATISTICS - pages free and used on a directory (command)

[Program index](index.md) - [Manual test plan](manual-test-plan.md)

**Source of the real results:** lane 2 (SINTRAN III VSX/500 L on nd100x, the base pack, as SYSTEM), boots 129,
151, 152 and 185, transcripts kept by the MON lane. The manual test is test 130.

**What it does:** for each directory that matches the name, prints its index, device, unit and name, then the
pages unreserved, the pages unused, the size, and the largest unused area.

## Questions and answers on real SINTRAN III

| Typed | Real SINTRAN III printed |
|---|---|
| `DIRECTORY-STATISTICS` | `DIRECTORY NAME:`; `PACK-ONE`; `OUTPUT FILE:`; `TERMINAL`; two empty lines, `DIR INDEX 0 : DISC-75MB-1 UNIT 0 : PACK-ONE`, `      (MAIN AND DEFAULT DIRECTORY)`, `      4986 PAGES UNRESERVED AND 19273 PAGES UNUSED OUT OF 36945 PAGES`, `      MAXIMUM UNUSED CONTIGUOUS AREA ON DIRECTORY 11756 PAGES`, `@` (boot 185) |
| `DIRECTORY-STATISTICS PACK-ONE,TERM` | the same as above (TERM is taken as TERMINAL) |
| `DIRECTORY-STATISTICS PACK-ONE,LINE-PRINTER` | an empty line, `NO SUCH LOGICAL UNIT`, `@` |
| `DIRECTORY-STATISTICS ,TERMINAL` | every entered directory, PACK-ONE first, then each floppy (boot 129) |
| `DIRECTORY-STATISTICS QQNONE,TERMINAL` | two empty lines, `@` (boot 151) |
| `DIRECTORY-STATISTICS 2,TERMINAL`, `... 21,TERMINAL` (two floppies entered) | both floppies (INDEX 40 and 41) (boots 151, 152) |
| `DIRECTORY-STATISTICS 211093,TERMINAL` | only INDEX 41: `1 PAGES UNRESERVED AND 2 PAGES UNUSED OUT OF 616 PAGES`, `MAXIMUM UNUSED CONTIGUOUS AREA ON DIRECTORY 2 PAGES` |
| `DIRECTORY-STATISTICS 210691D04-XX-01DX,TERMINAL` | an empty line, `TOO LONG PARAMETER`, `@` (boot 129) |
| `DIRECTORY-STATISTICS ,(SYSTEM)MHDS-A:TEMP` | only `@`; the file holds the terminal text, starting with two empty lines, every byte with even parity (boot 185, the file read off the pack). For `QQNONE` the file holds only the two empty lines. |

In boot 185 the file said 19277 pages unused and a later terminal listing 19273. Why they differ was not measured.

## In sintranx

Build m23, as SYSTEM, no floppy entered (its PACK-ONE is 100000 pages, so the numbers are its own):

- `DIRECTORY-STATISTICS` then `PACK-ONE` and `TERMINAL`; `PACK-ONE,TERM`; `,TERMINAL`: two empty lines and the four
  lines (`59723 PAGES UNRESERVED AND 74717 PAGES UNUSED OUT OF 100000 PAGES`). The same form.
- `PACK-ONE,LINE-PRINTER`: `NO SUCH LOGICAL UNIT`. The same.
- `QQNONE,TERMINAL`: two empty lines and `@`. The same.
- `210691D04-XX-01DX,TERMINAL`: `TOO LONG PARAMETER`. The same.
- Not run: the floppy steps (no floppy in sintranx). Output to a file: see manual test 130 (m22).

## Open

- Where each number comes from in a disc image is being worked out by the core lane; size and largest free area
  were not read yet.
- `COPY-FILE TERMINAL,<file>` answers `NOT MASS STORAGE FILE` on real SINTRAN III, so the files were checked only
  by reading the pack afterwards.
