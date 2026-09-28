# Map File Generation (nd500-as)

`nd500-as` can write a map file that ties source line numbers to text-segment
addresses. `nd500-ld -m` reads these files and writes one relocated map for the
linked program (see `../../docs/toolchain/tools/ND500-LD.md`).

## Turning it on

Any one of these enables the map file:

| Method | Where it is read |
|---|---|
| `-am` on the command line | `as.c` flag loop, `case 'a'` |
| environment `ND500_GENERATE_MAPS=1` | `as.c:102-104` |
| environment `ND500_AS_MAP=1` | `as.c:105-107` |

The environment variables are only compared against the exact string `"1"`.
Any other value (including `"0"`) is ignored; it does NOT switch the map off if
another variable or `-am` has switched it on. `ND500_GENERATE_MAPS` is also read
by `nd500-ld`.

```bash
nd500-as -am -o output.o input.s      # writes output.o and output.map
```

## Map file name

The map file name is the object file name with its last extension replaced by
`.map` (`pass2.c:264-280`): `-o output.o` gives `output.map`. Without `-o` the
object file is `a.out` (`globals.c:37`), so the map file is `a.map`.

## Format

Three header lines, then one line per mapped source line (`pass2.c:284-286`,
`pass2.c:549-583`):

```
; Map file for output.o
; Format: filename:line -> address (octal)
;
input.s:3 (T) -> 000000  # TEXT - _start
input.s:4 (T) -> 000002  # TEXT - _start
```

- The second header line still shows the old short format; the entries
  themselves use `filename:line (T) -> address  # TEXT[ - label]`.
- The address is 6-digit octal (`%06o`), an offset in the object's text segment.
- `(T)` / `# TEXT`: only text-segment lines are written. Lines from the data and
  bss intermediate file are skipped (`pass2.c:485-487`).
- `- label` is the most recent label seen on a label-only line (`name:` with
  nothing after it); it is left out until the first such label.
- `filename` is the name from the last `.file` directive if the source has one,
  otherwise the assembler input file name (`pass2.c:545`).
- When the source's stab directives (C debug info from `cc1 -Xg`) give a C
  line for the current address, an extra line with the C file name and C line number
  follows the assembly line (`pass2.c:566-583`).

## Lines that are NOT written

Lines that start (after leading blanks) with any of these are skipped
(`pass2.c:504-519`): `#` comments, empty lines, `.text`, `.data`, `.bss`,
`.stabs`, `.stabn`, `.stabd`, `.comm`, `.lcomm`, `.globl`, `.align`, `.org`,
`.space`, `.fill`. No other lines are filtered, so other directives in the text
segment get an entry.

## Implementation notes

- Pass 1 writes source lines (`S` records) into the intermediate files when the
  map is on (`parse.y:1057-1065`); pass 2 reads them and writes the map entries
  (`pass2.c:465-590`).
- Before the text file is processed, pass 2 scans the stab intermediate file for
  C line information (`pass2.c:161-166`).
- While writing map entries pass 2 also prints `[MAP-DEBUG] ...` lines to
  stderr (`pass2.c:549,558`).
