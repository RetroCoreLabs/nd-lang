# nd500-dump - ND-500 Binary Inspector

**Source:** `src/nd500-dump/nd500-dump.c` (links `src/lib/aout`, `src/lib/nrf`, `src/lib/desc`)
**Binary:** `bin/nd500-dump`

`nd500-dump` prints the contents of ND-500 a.out files (object files and
executables): header, file layout, symbols, unresolved symbols, relocations,
string table and hex dumps. It also lists two SINTRAN file formats: NRF
(ND Relocatable Format) and `DESCRIPTION-FILE:DESC` domain files.

## Command line

```bash
nd500-dump [-hsrtdaxuN] file
```

Options (getopt string `"hsrtdaxuN"`, `nd500-dump.c:1175-1193`):

| Option | Effect |
|---|---|
| `-h` | Header and file layout |
| `-s` | Symbol table |
| `-u` | Unresolved symbols only: undefined externals and common symbols |
| `-r` | Text and data relocation records |
| `-t` | String table |
| `-x` | Hex dump of the text and data segments |
| `-a` | Same as `-hsrt` (does not include `-u` or `-x`) |
| `-N` | Treat the file as NRF |
| `-d` | Accepted, but `show_debug` is not used anywhere: no effect |

- With none of `-h -s -r -t -u`, the header is shown (`nd500-dump.c:1202-1205`).
  So `-x` alone prints the header and the hex dump.
- A missing file name, or an unknown option, prints the usage text and exits 1
  (`nd500-dump.c:1148-1166`, `1196-1199`).

## File formats

The format is chosen in this order (`nd500-dump.c:1207-1219`):

1. `DESCRIPTION-FILE:DESC`: file name ends in `.desc`, or contains
   `DESCRIPTION-FILE` (both case-insensitive). Prints the domain entries and the
   segment entries reached through each domain's chain, then a count. None of
   the other options apply (`dump_desc_file`, `nd500-dump.c:987-1146`).
2. NRF: `-N` given, or the name ends in `.nrf` (case-insensitive). Prints the
   NRF groups, the modules and a reconstruction summary (`dump_nrf_file`,
   `nd500-dump.c:806-827`).
3. Otherwise an a.out file. The 32-byte header is read big-endian
   (`aout_unpack_exec`); a magic other than OMAGIC (0407), NMAGIC (0410),
   IMAGIC (0411) or ZMAGIC (0413) gives
   `Error: '<file>' is not a valid a.out file (bad magic: 0x....)` and exit 1
   (`nd500-dump.c:1221-1245`).

## a.out output

### Header (`-h`)

`dump_header()` (`nd500-dump.c:51-110`) prints the magic with its name, the
file type, all header fields, and the file offset of every part.

File type comes from `aout_detect_file_type()` (`src/lib/aout/aout_utils.c:18-45`),
not from the magic:

1. relocation records present: `OBJECT FILE`
2. an undefined external (`N_UNDF|N_EXT`, including common symbols): `OBJECT FILE`
3. no symbol table: `STRIPPED EXECUTABLE`
4. otherwise: `EXECUTABLE`

The file layout uses `N_TXTOFF`, `N_SYMOFF` and `N_STROFF` from
`src/include/nd500/a.out.h`. `N_TXTOFF` is 2048 for ZMAGIC (the default
`nd500-ld` output) and 32 (the header size) for the other magics. After the
text come the data, text relocations, data relocations, symbol table and string
table.

### Header bytes

Every header field is a 32-bit big-endian word (`aout_pack_exec`,
`a.out.h`). For an IMAGIC object with 0x140 bytes of text and nothing else,
the first 32 bytes are therefore:

```
offset  00          04          08          0c
        00 00 01 09 00 00 01 40 00 00 00 00 00 00 00 00
        a_magic     a_text      a_data      a_bss
offset  10          14          18          1c
        00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
        a_syms      a_entry     a_trsize    a_drsize
```

(Derived from the header layout, not copied from a real file. `nd500-as`
writes `a_entry = 4` in object files, `src/nd500-as/pass2.c:327`.)

### Symbols (`-s`) and unresolved symbols (`-u`)

Symbol entries are the 12-byte big-endian `struct nlist_ondisk` records
(`n_strx`, `n_type`, `n_other`, `n_desc`, `n_value`), unpacked with
`aout_unpack_nlist`; the 4-byte string table size is big-endian too
(`nd500-dump.c:113-216`).

`-u` (`nd500-dump.c:218-376`) lists:

- **Undefined externals:** `N_UNDF|N_EXT` with `n_value == 0`.
- **Common symbols:** `N_UNDF|N_EXT` with `n_value != 0`; the value is shown as
  the size.

followed by `Summary:` and `Total unresolved:` lines. Useful for finding what an
object still needs from other objects or libraries.

### Relocations (`-r`) and strings (`-t`)

Relocation records (8 bytes each on disk) are unpacked big-endian with
`aout_unpack_reloc` (`nd500-dump.c:378-468`). `-t` lists the string table
entries with their offsets (`nd500-dump.c:508-559`).

### Hex dump (`-x`)

`dump_hex()` (`nd500-dump.c:470-506`): 16 bytes per line, an extra space after
the 8th byte, then the printable ASCII characters between `|` bars:

```
=== TEXT SECTION HEX DUMP ===
Size: 22 bytes (0x16)

00000000  1a 08 c1 10 fc 0a c1 18  1a 0c c1 14 1a 10 c1 1c  |................|
00000010  30 00 f0 8b 18 00                                 |0.....|
```

(bytes only as an illustration). The text dump is read from `N_TXTOFF` and
numbered from 0; the data dump is read from `N_TXTOFF + a_text` and numbered
from `a_text` (`nd500-dump.c:1257-1291`).

## Use cases

```bash
bin/nd500-dump -s prog.o     # check the symbols the assembler produced
bin/nd500-dump -u prog.o     # what still has to come from other objects
bin/nd500-dump -r prog.o     # relocation records
bin/nd500-dump -t prog.o     # string table
bin/nd500-dump -a prog       # everything for a linked program
bin/nd500-dump -hx prog.o    # header plus hex dump of text and data
bin/nd500-dump -N FILE.NRF   # SINTRAN NRF object
bin/nd500-dump DESCRIPTION-FILE.DESC
```

## See also

- [ND500-LD.md](ND500-LD.md) - linker and its output formats
- [ND500-SYMORDER.md](ND500-SYMORDER.md) - symbol table reordering
- [AOUT_FORMAT.md](../../reference/nd500/AOUT_FORMAT.md) - a.out file format
- [src/lib/aout/README.md](../../../src/lib/aout/README.md) - shared a.out helper library
