# libaout - ND-500 a.out File Utility Library

Static library (`libaout.a`) for reading ND-500 a.out files. Used by `nd500-dump` and `nd500-dis`.

## Overview

The library reads ND-500 a.out object files and executables:

- file type detection (object file or executable)
- symbol table and string table reading
- text and data relocation table reading
- header reading and magic number check

The format itself is described in
[docs/reference/nd500/AOUT_FORMAT.md](../../../docs/reference/nd500/AOUT_FORMAT.md).

## Byte order

All a.out metadata on disk (header, symbol table, relocations, string table size word) is
big-endian. The library never reads the structs raw; it uses the helpers in
`src/include/nd500/a.out.h`:

- `aout_unpack_exec` - header (`aout_read_header`)
- `aout_unpack_nlist` - 12-byte symbol entries (`aout_read_symbol_table`,
  `aout_has_undefined_externals`)
- `aout_unpack_reloc` - 8-byte relocation entries (`aout_read_text_relocations`,
  `aout_read_data_relocations`)

The matching writers (`aout_pack_exec`, `aout_pack_nlist`, `aout_pack_reloc`) and the
`aout_be_get16/32`, `aout_be_put16/32` primitives are in the same header.

## File type detection

`aout_detect_file_type()` does not use the magic number. It checks relocations, then
undefined external symbols, then whether a symbol table exists. The exact rule is in
[AOUT_FORMAT.md, "Object file or executable?"](../../../docs/reference/nd500/AOUT_FORMAT.md#object-file-or-executable).

Note: the comment on `aout_has_undefined_externals()` in `src/include/aout_utils.h:67-70`
says "true externals, not common symbols", but the function returns 1 for any `UNDF|EXT`
symbol, common symbols (`n_value != 0`) included (`aout_utils.c:88-101`). Only
`aout_analyze_symbols()` separates the two (`undefined_externals` vs `common_symbols`).

## API Reference

### File Type Detection

```c
aout_file_type_t aout_detect_file_type(int fd, const struct exec *hdr);
```
Determines file type: relocations, then undefined externals, then symbol table presence.

**Returns:**
- `AOUT_TYPE_OBJECT` - Object file (needs linking)
- `AOUT_TYPE_EXECUTABLE` - Executable (ready to run)
- `AOUT_TYPE_STRIPPED` - Stripped executable

```c
int aout_has_relocations(const struct exec *hdr);
```
Quick check for relocation presence. Returns 1 if relocations exist.

```c
int aout_has_undefined_externals(int fd, const struct exec *hdr);
```
Check for `UNDF|EXT` symbols (both true undefined and common symbols). Returns 1 if any exist.

```c
const char *aout_magic_name(unsigned long magic);
```
Get magic number description string:
- `"OMAGIC (0407 - old impure)"`
- `"IMAGIC (0411 - ND-500 specific)"`
- etc.

```c
const char *aout_file_type_name(aout_file_type_t type);
```
Get file type name: `"OBJECT FILE"`, `"EXECUTABLE"`, or `"STRIPPED EXECUTABLE"`.

### Symbol Table Operations

```c
aout_symbol_table_t *aout_read_symbol_table(int fd, const struct exec *hdr);
```
Read symbol table and string table into memory. Each 12-byte big-endian entry is unpacked
into an in-memory `struct nlist`.

**Returns:** Allocated symbol table structure, or NULL on error or when `a_syms == 0`.

**Caller must free with:** `aout_free_symbol_table()`

```c
void aout_free_symbol_table(aout_symbol_table_t *symtab);
```
Free symbol table and all associated memory.

```c
const char *aout_symbol_name(const aout_symbol_table_t *symtab,
                             const struct nlist *sym);
```
Get symbol name string from symbol table.

```c
const char *aout_symbol_type_string(unsigned char n_type);
```
Convert symbol type byte to string: `"TEXT|EXT"`, `"UNDF|EXT"`, `"BSS"`, etc.

```c
void aout_analyze_symbols(const aout_symbol_table_t *symtab,
                         aout_symbol_stats_t *stats);
```
Analyze symbol table and return statistics:
- Total symbols, TEXT/DATA/BSS counts
- Undefined externals vs common symbols
- External symbol count

### Relocation Table Operations

```c
aout_reloc_table_t *aout_read_text_relocations(int fd, const struct exec *hdr);
aout_reloc_table_t *aout_read_data_relocations(int fd, const struct exec *hdr);
```
Read text or data relocation tables.

**Returns:** Allocated relocation table, or NULL if no relocations.

**Caller must free with:** `aout_free_reloc_table()`

```c
void aout_free_reloc_table(aout_reloc_table_t *reloctab);
```
Free relocation table memory.

### Header Validation

```c
int aout_valid_magic(const struct exec *hdr);
```
Validate magic number. Returns 1 if valid (OMAGIC, NMAGIC, ZMAGIC, or IMAGIC).

```c
int aout_read_header(int fd, struct exec *hdr);
```
Read the 32-byte big-endian header from the current file position, unpack it and check the magic.

**Returns:** 0 on success, -1 on error.

## Data Structures

### aout_file_type_t
```c
typedef enum {
    AOUT_TYPE_OBJECT,       /* Object file (needs linking) */
    AOUT_TYPE_EXECUTABLE,   /* Executable (ready to run) */
    AOUT_TYPE_STRIPPED      /* Stripped executable */
} aout_file_type_t;
```

### aout_symbol_table_t
```c
typedef struct {
    struct nlist *symbols;      /* Array of symbol entries */
    char *strings;              /* String table */
    int count;                  /* Number of symbols */
    int string_size;            /* Size of string table */
} aout_symbol_table_t;
```

### aout_symbol_stats_t
```c
typedef struct {
    int total_symbols;          /* Total symbols in file */
    int text_symbols;           /* TEXT segment symbols */
    int data_symbols;           /* DATA segment symbols */
    int bss_symbols;            /* BSS segment symbols */
    int undefined_externals;    /* UNDF|EXT with n_value == 0 */
    int common_symbols;         /* UNDF|EXT with n_value != 0 */
    int external_symbols;       /* Total external symbols */
} aout_symbol_stats_t;
```

### aout_reloc_table_t
```c
typedef struct {
    struct relocation_info *relocations;  /* Array of relocation entries */
    int count;                            /* Number of relocations */
} aout_reloc_table_t;
```

## Usage Example

### Basic File Type Detection

```c
#include "aout_utils.h"

int fd = open("kernel.o", O_RDONLY);
struct exec hdr;

if (aout_read_header(fd, &hdr) == 0) {
    aout_file_type_t type = aout_detect_file_type(fd, &hdr);

    printf("File type: %s\n", aout_file_type_name(type));
    printf("Magic: %s\n", aout_magic_name(hdr.a_magic));

    if (type == AOUT_TYPE_OBJECT) {
        printf("File needs linking\n");
        if (aout_has_relocations(&hdr)) {
            printf("  - Has %u bytes of relocations\n",
                   hdr.a_trsize + hdr.a_drsize);
        }
    }
}
close(fd);
```

### Symbol Table Analysis

```c
int fd = open("kernel", O_RDONLY);
struct exec hdr;

if (aout_read_header(fd, &hdr) == 0) {
    aout_symbol_table_t *symtab = aout_read_symbol_table(fd, &hdr);
    if (symtab) {
        aout_symbol_stats_t stats;
        aout_analyze_symbols(symtab, &stats);

        printf("Total symbols: %d\n", stats.total_symbols);
        printf("TEXT symbols: %d\n", stats.text_symbols);
        printf("Undefined externals: %d\n", stats.undefined_externals);
        printf("Common symbols: %d\n", stats.common_symbols);

        aout_free_symbol_table(symtab);
    }
}
close(fd);
```

### Comprehensive Analysis

```c
int fd = open("program.o", O_RDONLY);
struct exec hdr;

if (aout_read_header(fd, &hdr) == 0) {
    aout_file_type_t type = aout_detect_file_type(fd, &hdr);

    printf("=== FILE ANALYSIS ===\n");
    printf("Type: %s\n", aout_file_type_name(type));
    printf("Magic: %s\n", aout_magic_name(hdr.a_magic));
    printf("Text size: %u bytes\n", hdr.a_text);
    printf("Data size: %u bytes\n", hdr.a_data);
    printf("BSS size: %u bytes\n", hdr.a_bss);

    /* Check relocations */
    if (hdr.a_trsize > 0 || hdr.a_drsize > 0) {
        printf("\nRelocations:\n");
        printf("  Text: %u bytes (%d entries)\n",
               hdr.a_trsize, hdr.a_trsize / sizeof(struct relocation_info));
        printf("  Data: %u bytes (%d entries)\n",
               hdr.a_drsize, hdr.a_drsize / sizeof(struct relocation_info));
    }

    /* Analyze symbols */
    aout_symbol_table_t *symtab = aout_read_symbol_table(fd, &hdr);
    if (symtab) {
        printf("\nSymbol Table:\n");
        for (int i = 0; i < symtab->count; i++) {
            const char *name = aout_symbol_name(symtab, &symtab->symbols[i]);
            const char *type = aout_symbol_type_string(symtab->symbols[i].n_type);
            printf("  [%3d] %-20s %s  0x%08x\n",
                   i, name, type, symtab->symbols[i].n_value);
        }
        aout_free_symbol_table(symtab);
    }
}
close(fd);
```
## Building

`make all` in the repository root builds the library (target `libaout` in the top-level
`Makefile`). To build only the library:

```bash
make -C src/lib/aout
```

This produces `src/lib/aout/libaout.a`, which is linked into nd500-dump and nd500-dis.

## Integration

### Linking Against libaout.a

In your tool's Makefile:

```makefile
CFLAGS = -g -Wall -I../../include
LDFLAGS = -L../../lib/aout -laout

mytool: mytool.c
	$(CC) $(CFLAGS) mytool.c -o mytool $(LDFLAGS)
```

### Including Headers

```c
#include "aout_utils.h"  /* Library functions */
#include "nd500/a.out.h" /* a.out format definitions */
```

## See Also

- `src/nd500-dump/nd500-dump.c`, `src/nd500-dis/nd500-dis.c` - the two users of the library
- [docs/reference/nd500/AOUT_FORMAT.md](../../../docs/reference/nd500/AOUT_FORMAT.md) - a.out format reference
- `src/include/nd500/a.out.h` - structures and pack/unpack helpers
- `src/include/aout_utils.h` - this library's API
