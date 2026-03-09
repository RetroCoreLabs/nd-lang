# nd100-dump

A standalone inspector for ND-100 a.out16 object files and executables.
Displays headers, symbols, relocation entries, string tables, and section
contents in human-readable form.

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
| `-x` | Show octal/hex dump of text and data sections with symbol labels |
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

## a.out16 File Format

The ND-100 a.out16 format uses a 16-byte header with all sizes in 16-bit words.
Fields are stored little-endian on disk. The file layout is:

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
