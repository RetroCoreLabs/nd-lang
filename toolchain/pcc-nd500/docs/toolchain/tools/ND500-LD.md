# nd500-ld - ND-500 Linker

**Source:** `src/nd500-ld/ld.c`
**Binary:** `bin/nd500-ld`
**Origin:** NDIX-C linker ("Version: 2.3", `ld.c:478`), BSD-style two-pass loader

`nd500-ld` combines ND-500 object files (`.o`) and archive members into one
a.out file, resolving symbols and relocating text, data and bss.

## Output format

| Case | Magic | Text file offset | Source |
|---|---|---|---|
| default | ZMAGIC (0413) | 2048 (text starts on the first 2048-byte page) | `ld.c:1372`, `a.out.h` `N_TXTOFF` |
| `-i` | IMAGIC (0411) | 32 (right after the header) | `ld.c:1372` |
| `-r`, or undefined symbols left | IMAGIC (0411) | 32 | `ld.c:1215-1218` |

- `nd500-ld` never writes OMAGIC (0407): the only magic assignment is
  `iflag ? IMAGIC : ZMAGIC` (`ld.c:1372`).
- ZMAGIC rounds `a_text` up to a multiple of 2048; the data size is also rounded
  when `-z` is in effect (`ld.c:1373-1375`).
- The header, symbol table and relocation records are written big-endian
  (`ld.c:1392-1397` header, `ld.c:1911` relocations, `ld.c:2247` symbols; pack helpers in `src/include/nd500/a.out.h`).
- Relocation records are only kept with `-r` (or when symbols stay undefined):
  otherwise `a_trsize` and `a_drsize` are 0 (`ld.c:1391-1392`).
- `a_entry` is the value of the `-e` symbol, or 0 when there is no `-e`
  (`ld.c:1383-1389`).
- When the output is not relocatable, 40 bytes are added to the text size; the
  source comment says this is 10 words for an "extra data" field used by system
  calls (`ld.c:720-728`).
- Without `-o` the output is written to `l.out` and then renamed to `a.out`
  (`ld.c:398`, `ld.c:2142-2146`).

## Usage

```bash
bin/nd500-ld file1.o file2.o -o program           # ZMAGIC executable
bin/nd500-ld -i -e _start -x -o kernel kernel.o   # IMAGIC, for nd500-splitseg
bin/nd500-ld -r file1.o file2.o -o combined.o     # relocatable IMAGIC
bin/nd500-ld -m file1.o file2.o -o program        # also writes program.map
```

## Options

Options are parsed in two loops in `main()` (`ld.c:512-705`): the first handles the options that take an argument, the second the single-letter flags. Options that take
an argument take it as the NEXT command-line word.

### Output control

| Option | Effect | Source |
|---|---|---|
| `-o <file>` | Output file name (default `l.out`, renamed to `a.out`) | `ld.c:569-574` |
| `-i` | IMAGIC output (text right after the header) | `ld.c:651-653` |
| `-z` | ZMAGIC output; this is already the default when neither `-r` nor `-i` is given | `ld.c:679-682`, `ld.c:708-709` |
| `-r` | Keep relocation records, do not define common symbols; forces IMAGIC | `ld.c:637-640`, `ld.c:1215-1218` |
| `-d` | Define common symbols even with `-r` | `ld.c:664-666` |
| `-A <file>` | Incremental load: read `<file>` as the base symbol table; only one allowed | `ld.c:529-543` |

### Addresses

| Option | Effect | Source |
|---|---|---|
| `-T <hex>` | Text base address (default 0) | `ld.c:561-565` |
| `-D <hex>` | Data base address (default 0) | `ld.c:556-560` |
| `-C <hex>` | Pad the data segment to this size; error `-C: too small` if smaller than the data | `ld.c:544-555`, `ld.c:713-718` |
| `-H <n>` | Parsed (decimal) into `hsize`, but the only code that used `hsize` is commented out, so it has no effect | `ld.c:575-579`, `ld.c:1226-1232` |

The hex arguments are read by `htoi()` (`ld.c:738-756`), which accepts only hex
digits: write `-T 8000000`, not `-T 0x8000000` (the `x` gives
`badly formed hex number`).

### Symbols

| Option | Effect | Source |
|---|---|---|
| `-e <sym>` | Entry point symbol; must be an external text symbol or ld warns `entry point not in text` | `ld.c:520-528`, `ld.c:1383-1389` |
| `-u <sym>` | Enter `<sym>` as undefined, so it is pulled from a library | `ld.c:520-528` |
| `-s` | Discard all symbols (also sets `-x`) | `ld.c:641-644` |
| `-x` | Discard local symbols | `ld.c:276`, `ld.c:628-630` |
| `-X` | Discard local symbols whose name starts with `L` | `ld.c:277`, `ld.c:631-633`, `ld.c:1594-1595` |
| `-S` | Parsed and counted, but `Sflag` is used nowhere else: no effect | `ld.c:278`, `ld.c:634-636` |
| `-y<sym>` | Trace references to `<sym>` (name joined to the flag) | `ld.c:669-678`, `ld.c:1585-1592` |

### Libraries

| Option | Effect | Source |
|---|---|---|
| `-l<name>` | Link `lib<name>.a`, tried in this order: `/lib/lib<name>.a`, `/usr/lib/lib<name>.a`, `/usr/local/lib/lib<name>.a`. `-l` alone means `-la` | `ld.c:2322-2355` |

An archive is recognised by its `!<arch>` magic. If the first member is
`__.SYMDEF` it is used as the table of contents; otherwise ld warns
`archive has no table of contents; add one using ranlib(1)` and scans the
members in order (`ld.c:883-884`, `ld.c:2370-2379`). The repository does not
build an `ar` or `ranlib` for ND-500 archives.

### Maps, tracing and debugging

| Option | Effect | Source |
|---|---|---|
| `-m` | Write `<output>.map`: all assembler `.map` files merged, addresses relocated | `ld.c:620-627`, `ld.c:2148-2150` |
| `-md` | As `-m`, and also include DATA and BSS entries | `ld.c:620-627` |
| `-M` | Print each file name as it is loaded (a rudimentary load map) | `ld.c:867-868`, `ld.c:986-987` |
| `-t` | Print each command-line argument before it is loaded | `ld.c:580-582`, `ld.c:602-603` |
| `-Z` | Debug output about symbol and string tables | `ld.c:288`, `ld.c:583-585` |
| `-V` | Print the version line | `ld.c:586-588` |

Any other flag letter gives `bad flag` (`ld.c:699-703`).

### Environment variables

Read before the command line is parsed (`ld.c:496-505`):

| Variable | Effect when set to exactly `"1"` |
|---|---|
| `ND500_GENERATE_MAPS` | Same as `-m` (also read by `nd500-as`, where it acts like `-am`) |
| `ND500_LD_MAP` | Same as `-m` |
| `ND500_LD_MAP_DATA` | Include DATA/BSS entries in the map (the `d` of `-md`); it does not turn the map on by itself |

Only the exact value `"1"` is tested (`strcmp(env_val, "1") == 0`). Any other
value, including `"0"`, is ignored: `ND500_LD_MAP=0` does NOT switch the map off
when `ND500_GENERATE_MAPS=1` or `-m` is given.

## Map files

### Input: assembler maps

With `-m`, for every plain object file (not archive members) ld looks for a map
file next to it: the `.o` name with `.o` replaced by `.map`, or `.map` appended
if the name does not end in `.o`. A missing map file is skipped silently
(`ld.c:1167-1169`, `ld.c:1939-1955`).

Each non-comment line is parsed as one of (`ld.c:1972-2021`):

```
filename:line (SEG) -> address  # segment_name - label     (SEG = T, D or B)
filename:line -> address                                    (older form, taken as T)
```

Addresses are octal. The label is the text after the first `-` following `#`.
The assembler side of this format is described in
[src/nd500-as/README_MAP_FILES.md](../../../src/nd500-as/README_MAP_FILES.md).

### Output: `<output>.map`

The file name is the output file name with `.map` appended: `-o program` gives
`program.map`, the default output gives `a.out.map` (`ld.c:2056`).

```
; Final map file for program
; Format: filename:line (SEG) -> address (octal)  # segment_name
; Only TEXT segment entries (executable code) included
;
file2.s:10 (T) -> 000100  # TEXT - _main
file1.s:109 (T) -> 000000  # TEXT - _start
```

(`ld.c:2064-2107`). The addresses above are only an illustration.

- With `-md` the third line reads
  `; TEXT and DATA segment entries included (-md flag)`.
- A text entry's address is its object-file address plus the text origin that
  object got in pass 2; data and bss entries use the data and bss offsets
  (`ld.c:1654-1664`, `ld.c:2076-2088`). Addresses are printed as 6-digit octal.
- Entries are not sorted. Both the list of objects and each object's entries are
  built by adding at the front (`ld.c:1968-1969`, `ld.c:2034-2035`), so the map comes
  out in reverse order: last object first, and within an object the last line
  first.
- `cannot create map file` is a warning, not fatal (`ld.c:2058-2061`).

## Undefined symbols

If external symbols are still undefined after all input is loaded (and `-r` was
not given), ld prints `Undefined:` followed by one name per line, turns on
relocatable output (IMAGIC, relocation records kept) and exits with status 1
(`ld.c:1201-1218`, `ld.c:1273-1283`, `ld.c:2151`).

## Common error messages

| Message | Meaning |
|---|---|
| `cannot open` | Input file or library not found (`ld.c:2357-2358`) |
| `multiply defined` | Symbol defined in more than one object |
| `bad magic number` | Input is not an ND-500 object or archive |
| `symbol table overflow` | The symbol table is full: at most 40 segments of 1103 symbols (`ld.c:106-112`, `ld.c:2439`) |
| `badly formed hex number` | `-T`, `-D` or `-C` argument contains a non-hex character (`ld.c:752-753`) |
| `bad flag` | Unknown option letter |

## Example: kernel for nd500-splitseg

`nd500-splitseg` accepts only OMAGIC or IMAGIC input, so the kernel must be
linked with `-i`:

```bash
bin/nd500-ld -i -e _start -x -o kernel kernel.o drivers.o   # IMAGIC (0411)
bin/nd500-splitseg kernel                                   # kernel.pseg, kernel.dseg
```

## Inspecting the result

```bash
bin/nd500-dump -a program     # header, symbols, relocations
bin/nd500-dump -s program     # symbols
bin/nd500-dump -r program.o   # relocations
```

## See also

- [ND500-DUMP.md](ND500-DUMP.md) - binary inspector
- [ND500-SPLITSEG.md](ND500-SPLITSEG.md) - PSEG/DSEG splitter
- [ND500-SYMORDER.md](ND500-SYMORDER.md) - symbol table reordering
- [AOUT_FORMAT.md](../../reference/nd500/AOUT_FORMAT.md) - a.out file format
