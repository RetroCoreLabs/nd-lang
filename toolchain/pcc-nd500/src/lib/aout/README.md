# libaout - ND-500 a.out File Utility Library

A shared library providing robust parsing and analysis of ND-500 a.out format files. Used by `nd500-dump`, `nd500-dis`, and other toolchain utilities to ensure consistent file handling.

## Overview

The ND-500 uses the classic UNIX `a.out` (assembler output) format for object files and executables. This library abstracts the complexity of:

- **Correct file type detection** - Distinguishing object files from executables
- **Symbol table parsing** - Reading and analyzing symbol information
- **Relocation table access** - Handling relocation entries
- **Header validation** - Ensuring file integrity

## Why This Library?

Previously, `nd500-dump` and `nd500-dis` had different file type detection logic, leading to inconsistent results. The key issue: **both tools only checked for undefined symbols, ignoring the presence of relocations**.

### The Problem

Consider a file with **IMAGIC (0411)** magic:
- Could be an **object file** (needs linking) - has relocations
- Could be an **executable** (ready to run) - no relocations

Simply checking the magic number or even symbol types isn't enough. The **presence of relocations** is the most reliable indicator.

### The Solution

This library implements the **correct detection algorithm**:

1. **Check relocations FIRST** (most reliable)
   - If `a_trsize > 0` OR `a_drsize > 0` → **OBJECT FILE**

2. **Check for undefined externals** (secondary confirmation)
   - Any `UNDF|EXT` symbols (including common symbols) → **OBJECT FILE**

3. **Check symbol table presence**
   - If `a_syms == 0` → **STRIPPED EXECUTABLE**

4. **Otherwise** → **EXECUTABLE**

## File Type Detection

### Object Files vs Executables

**Object files** (.o):
- Produced by assembler (nd500-as)
- Contain **unresolved relocations** (`a_trsize > 0` or `a_drsize > 0`)
- May have **undefined external symbols** (`UNDF|EXT`)
- Need linking to become executable

**Executables**:
- Produced by linker (nd500-ld)
- **No relocations** (all addresses resolved)
- **No undefined externals** (all symbols resolved or allocated)
- Ready to run on ND-500 hardware

**Stripped executables**:
- Like executables but with `a_syms == 0` (no symbol table)
- Created with linker `-s` flag

### Symbol Types Explained

#### UNDF|EXT Symbols: Two Meanings

The a.out format uses `UNDF|EXT` (undefined external) for two distinct purposes:

1. **True undefined externals** - `n_value == 0`
   ```
   _console_out     UNDF|EXT     0x00000000
   ```
   Reference to external function/variable defined in another file.

2. **Common symbols** - `n_value != 0` (size)
   ```
   _proctab         UNDF|EXT     0x00000c80    ; 3200 bytes
   ```
   BSS space reservation. Value indicates size, not address.
   Linker allocates space and converts to `BSS|EXT`.

**Both types indicate the file needs linking**, which is why our detection treats them the same.

## API Reference

### File Type Detection

```c
aout_file_type_t aout_detect_file_type(int fd, const struct exec *hdr);
```
Determines file type using the proper algorithm (relocations → symbols → stripped).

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
Read symbol table and string table into memory structure.

**Returns:** Allocated symbol table structure, or NULL on error.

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
Read and validate a.out header from file descriptor.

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

## ND-500 a.out Format Overview

### File Layout

```
+------------------------+
| Header (32 bytes)      |  struct exec
+------------------------+
| Text Segment           |  Executable code (a_text bytes)
+------------------------+
| Data Segment           |  Initialized data (a_data bytes)
+------------------------+
| Text Relocations       |  (a_trsize bytes)
+------------------------+
| Data Relocations       |  (a_drsize bytes)
+------------------------+
| Symbol Table           |  struct nlist[] (a_syms bytes)
+------------------------+
| String Table           |  Null-terminated strings
|   [size as 4 bytes]    |
|   [strings...]         |
+------------------------+
```

### Magic Numbers

- **OMAGIC (0407)** - Old impure format (text+data writable)
- **NMAGIC (0410)** - Read-only text, writable data
- **ZMAGIC (0413)** - Demand-paged executable
- **IMAGIC (0411)** - ND-500 specific format (used by NDIX-C)

### Symbol Types (n_type field)

Base types (N_TYPE mask = 0x1e):
- **N_UNDF (0x00)** - Undefined
- **N_ABS (0x02)** - Absolute address
- **N_TEXT (0x04)** - Text segment
- **N_DATA (0x06)** - Data segment
- **N_BSS (0x08)** - BSS segment
- **N_COMM (0x12)** - Common symbol

Flags:
- **N_EXT (0x01)** - External symbol (visible across files)
- **N_STAB (0xe0)** - Debugging symbol (stabs format)

## Building

The library is built automatically when building the toolchain:

```bash
cd toolchain/pcc-nd500
make all
```

Or build just the library:

```bash
cd src/lib/aout
make
```

This produces `libaout.a` which is linked into nd500-dump and nd500-dis.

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

- **nd500-dump(1)** - Object file inspector using libaout
- **nd500-dis(1)** - Disassembler using libaout
- **docs/reference/nd500/AOUT_FORMAT.md** - Complete a.out format specification
- **src/include/nd500/a.out.h** - Header structure definitions

## Authors

- Original ND-500 toolchain: ACE (Associated Computer Experts), Amsterdam (1985-1988)
- libaout refactoring: 2025 (to fix file type detection inconsistencies)

## License

Part of the PCC-ND500 toolchain. See project README for licensing information.
