# nd100-dump

A standalone inspector for ND-100 a.out16 object files and executables.
Supports all three a.out16 magic numbers: 0407 (OMAGIC), 0411 (split I/D),
and 0431 (xexec auto-overlay). Displays headers, symbols, relocation entries,
string tables, overlay headers, and section contents in human-readable form.

## Building

```bash
make
```

No dependencies beyond a standard C compiler. The tool is fully standalone
and does not link against any linker libraries.

## Usage

```
nd100-dump [-hsrtxua] file.o [file2.o ...]
```

### Options

| Flag | Description |
|------|-------------|
| `-h` | Show header and file layout (default if no flags given) |
| `-s` | Show symbol table with types and values |
| `-u` | Show unresolved (undefined external) symbols only |
| `-r` | Show relocation information for text and data sections |
| `-t` | Show string table contents |
| `-x` | Show octal/hex dump of text, overlay, and data sections with symbol labels |
| `-a` | Show all (equivalent to `-hsrtx`) |

Multiple files can be specified on the command line.

### Examples

**Inspect an object file header:**
```
$ nd100-dump build/test_hello.o

=== HEADER ===
  magic   = 0000407 (0x0107)
  type    = object (has unresolved externals)
  a_text  =    17 words  (34 bytes)
  a_data  =     6 words  (12 bytes)
  a_syms  =    56 words  (112 bytes, 14 symbols)

=== MEMORY LAYOUT ===
  TEXT:  0000000 - 0000020  (17 words)
  DATA:  0000021 - 0000026  (6 words)
```

**Check what symbols a linked executable exports:**
```
$ nd100-dump -s build/test_hello.out

=== SYMBOL TABLE (11 symbols) ===
  Idx   Value     Type      TypeName    Name
  0     0000000   0x0022   TEXT|EXT    start
  1     0000012   0x0022   TEXT|EXT    csav
  8     0000134   0x0022   TEXT|EXT    _main
  9     0000155   0x0022   TEXT|EXT    _puts
  10    0000221   0x0022   TEXT|EXT    _putchar
```

**Find unresolved symbols in an object (what needs to be linked):**
```
$ nd100-dump -u build/test_hello.o

=== UNRESOLVED SYMBOLS ===
  Idx   Value     Name
  3     0000000   csav
  10    0000000   _puts
  13    0000000   cret
  Total: 3 unresolved
```

**Inspect relocation entries to debug linking issues:**
```
$ nd100-dump -r build/test_hello.o

=== RELOCATION INFORMATION ===
  Text relocations (17 words):
    [0004] rel=0000074  type=UNDEXT  sym=3 (csav)
    [0014] rel=0000254  type=UNDEXT  sym=10 (_puts)
    [0015] rel=0000266  type=DATA
    [0020] rel=0000334  type=UNDEXT  sym=13 (cret)
    Total: 11 relocated words
```

**Hex dump data section to verify string literals:**
```
$ nd100-dump -x build/test_hello.out

  DATA section: 6 words
    000250  044145  4865  |He|
    000251  066154  6C6C  |ll|
    000252  067440  6F20  |o |
    000253  053557  576F  |Wo|
    000254  071154  726C  |rl|
    000255  062000  6400  |d.|
```

**Inspect an xexec overlay executable:**
```
$ nd100-dump -h kernel.out

=== HEADER ===
  magic   = 0000431 (0x0119)
  type    = executable, xexec overlay
  a_text  =  1024 words  (2048 bytes)
  ...

=== OVERLAY HEADER ===
  max_ovl  =     6 words  (12 bytes)
  groups   =     1 non-empty
  ov[ 1]   =     6 words  (   12 bytes)  VA 0130000 - 0130005
  total    =     6 words  (   12 bytes)

=== MEMORY LAYOUT ===
  TEXT:  0000000 - 0001777  ( 1024 words) [I-space, BASE]
  OV1:   0130000 - 0130005  (    6 words) [I-space, overlay]
  DATA:  0000000 - 0000000  (    0 words) [D-space]
```

## a.out16 File Format

The ND-100 a.out16 format uses a 16-byte header with all sizes in 16-bit words.
Fields are stored little-endian on disk.

### Magic Numbers

| Magic | Name | Description |
|-------|------|-------------|
| 0407 | OMAGIC | Combined text+data |
| 0411 | Split I/D | Separate text and data address spaces |
| 0431 | xexec | Auto-overlay with overlay header and per-group text sections |

### File Layout (0407/0411)

The standard file layout is:

| Section | Offset | Size |
|---------|--------|------|
| Header | 0 | 16 bytes (8 words) |
| Zero page | 16 | a_zp * 2 bytes |
| Text segment | 16 + zp*2 | a_text * 2 bytes |
| Data segment | ... | a_data * 2 bytes |
| ZP relocation | ... | a_zp * 2 bytes |
| Text relocation | ... | a_text * 2 bytes |
| Data relocation | ... | a_data * 2 bytes |
| Symbol table | ... | a_syms * 2 bytes |
| String table | ... | variable |

### File Layout (0431 xexec)

Xexec files add a 16-word overlay header after the exec header, and overlay
text sections between BASE text and data:

| Section | Offset | Size |
|---------|--------|------|
| Header | 0 | 16 bytes (8 words) |
| Overlay header | 16 | 32 bytes (16 words) |
| BASE text segment | 48 | a_text * 2 bytes |
| Overlay 1 text | ... | ov_siz[0] * 2 bytes |
| Overlay 2 text | ... | ov_siz[1] * 2 bytes |
| ... | ... | ... |
| Data segment | ... | a_data * 2 bytes |
| Text relocation | ... | a_text * 2 bytes |
| Data relocation | ... | a_data * 2 bytes |
| Symbol table | ... | a_syms * 2 bytes |
| String table | ... | variable |

The overlay header contains `max_ovl` (size of the largest overlay) followed
by `ov_siz[0..14]` (per-group text sizes, 0 = absent). All overlay groups
share the same VA window starting at OVBASE (0130000).

### Relocation Types

| Code | Name | Description |
|------|------|-------------|
| 000 | NONE | No relocation |
| 002 | ZP | Zero page (unused on ND-100) |
| 004 | TEXT | Add text segment base |
| 006 | DATA | Add data segment base |
| 010 | BSS | Add BSS segment base |
| 012 | ABS | Absolute (no adjustment) |
| 014 | UNDEXT | Undefined external (resolve via symbol table) |
| 016 | BPTR | Byte pointer (word address doubled) |

Bit 0 (REL_8) indicates an 8-bit displacement field in the instruction.

### Symbol Types

| Value | Name | Description |
|-------|------|-------------|
| 0x00 | N_UNDF | Undefined |
| 0x01 | N_ABS | Absolute |
| 0x02 | N_TEXT | Text segment |
| 0x03 | N_DATA | Data segment |
| 0x04 | N_BSS | BSS segment |
| 0x20 | N_EXT | External (global) flag, OR'd with base type |

## Related Tools

- [nd100-ld](../nd100-ld/) - Linker for a.out16 object files
- [nd100-dis](../nd100-dis/) - ND-100/ND-110 disassembler
- [nd100-libc](../nd100-libc/) - Minimal C standard library for bare-metal ND-100

## License

BSD 3-Clause. See [LICENSE](../LICENSE).
