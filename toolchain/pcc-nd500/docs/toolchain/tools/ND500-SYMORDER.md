# nd500-symorder - ND-500 Symbol Table Reordering Tool

## Overview

`nd500-symorder` is a tool that reorders the symbol table in ND-500 a.out executables according to a specified order list. This optimization improves debugger and profiler performance by arranging symbols in a predictable, optimized sequence.

**Purpose:**
- Reorder symbol tables in linked executables for optimization
- Improve debugger performance (faster symbol lookups)
- Optimize profiler and analysis tool performance
- Support UNIX/NDIX kernel build pipelines
- Enable functional grouping of related symbols

**Use Cases:**
- Kernel builds requiring predictable symbol ordering
- Performance-critical applications with frequent debugging
- Profiling and performance analysis optimization
- Symbol table organization for documentation purposes

## Installation

The tool is built automatically as part of the PCC-ND500 toolchain:

```bash
# Build entire toolchain (includes nd500-symorder)
make all

# Or build nd500-symorder specifically
cd src/nd500-symorder
make
```

The compiled binary is installed to: `bin/nd500-symorder`

## Usage

### Basic Syntax

```bash
nd500-symorder <orderlist> <file>
```

### Arguments

| Argument | Description |
|----------|-------------|
| `orderlist` | Text file containing symbol names (one per line) |
| `file` | Target ND-500 a.out executable (modified in-place) |

### Command-Line Options

```bash
nd500-symorder --help        # Show usage information
nd500-symorder -h            # Show usage information
```

### Input Requirements

**Order List File:**
- Plain text file
- One symbol name per line
- Leading underscores included (e.g., `_main`, not `main`)
- Empty lines and whitespace ignored
- Maximum 100 symbols supported

Example `symbols.sort`:
```
_start
_main
_init
_cleanup
_error_handler
```

**Target Executable:**
- **ND-500 a.out format** (32-byte header)
- **Must have symbol table** (not stripped)
- **Must have string table** (for symbol names)
- **Linked executable** (object files or executables both work)

**Supported Magic Numbers:**
- OMAGIC (0407) - Old impure format
- NMAGIC (0410) - Pure format
- IMAGIC (0411) - Separate I&D format
- ZMAGIC (0413) - Demand-paged format

### Output

The tool modifies the target file **in-place**:
- Symbol table is reordered to match the order list
- All other data (text, data, BSS, relocations) unchanged
- String table preserved exactly
- File size remains the same

**Important:** Make a backup before running if you need to preserve the original!

```bash
# Safe usage with backup
cp program program.bak
nd500-symorder symbols.sort program
```

## Examples

### Example 1: Simple Program

Reorder symbols in a simple C program:

```bash
# Create symbol order file
cat > symbols.sort << EOF
_start
_main
_helper
_cleanup
EOF

# Compile and link
bin/nd500-cc program.c -o program

# Reorder symbols
bin/nd500-symorder symbols.sort program

# Verify with nd500-dump
bin/nd500-dump -s program
```

**Output:**
```
Symbol table (8 entries):
Index  Value       Type    Name
0      00000000    TEXT    _start
1      00000010    TEXT    _main
2      00000050    TEXT    _helper
3      00000080    TEXT    _cleanup
4      00000100    DATA    _global_var
5      00000104    BSS     _buffer
6      00000000    UNDEF   _printf
7      00000000    UNDEF   _exit
```

### Example 2: Kernel Build

Complete kernel build with symbol reordering:

```bash
# Step 1: Compile kernel
bin/nd500-cc -S kernel.c -o kernel.s

# Step 2: Assemble
bin/nd500-as kernel.s -o kernel.o

# Step 3: Link
bin/nd500-ld -i -e _start -x -o kernel kernel.o

# Step 4: Reorder symbols (standard kernel build step)
bin/nd500-symorder ../machine/symbols.sort kernel

# Step 5: Split into PSEG/DSEG (if needed for Harvard architecture)
bin/nd500-splitseg kernel
```

**Note:** In NDIX kernel builds, `symorder` is invoked automatically by the build system via `/etc/conf/mkmakefile.c`.

### Example 3: Multi-Module Project

Reorder symbols in a project with multiple object files:

```bash
# Compile modules
bin/nd500-cc -c main.c -o main.o
bin/nd500-cc -c utils.c -o utils.o
bin/nd500-cc -c io.c -o io.o

# Link all together
bin/nd500-ld main.o utils.o io.o -o program

# Create order list prioritizing main module symbols
cat > symbols.sort << EOF
_main
_init
_process_data
_handle_error
_io_read
_io_write
EOF

# Reorder symbols
bin/nd500-symorder symbols.sort program

# Verify
bin/nd500-dump -s program | head -20
```

### Example 4: Handling Unfound Symbols

The tool reports symbols not found in the target file as warnings (non-fatal):

```bash
# Create order list with extra symbols
cat > symbols.sort << EOF
_start
_main
_missing_function
_also_missing
EOF

# Reorder (will warn but not fail)
bin/nd500-symorder symbols.sort program
```

**Output:**
```
nd500-symorder: 2 symbol(s) not found:
  _missing_function
  _also_missing
```

**Exit code:** 0 (success with warnings)

## How It Works

### Algorithm

1. **Load order list** - Reads symbol names from order list file into memory
2. **Read a.out header** - Validates magic number and checks for symbol table
3. **Calculate offsets** - Computes symbol table and string table file offsets
4. **Scan and match** - Sequentially scans symbol table looking for matches
5. **In-place swap** - When match found, swaps symbols using file I/O
6. **Repeat** - Continues until all ordered symbols found or table exhausted
7. **Report** - Lists any unfound symbols as warnings

### Symbol Matching

- Skips **STAB symbols** (debugging symbols with `N_STAB` flag set)
- Skips **undefined symbols** (external references with `n_strx == 0`)
- Compares symbol names from string table with order list
- String comparison includes null terminator check for exact match
- Each ordered symbol placed at most once (duplicates ignored)

### In-Place Swapping

Symbols are swapped using **file I/O** rather than in-memory operations:

1. Read symbol at desired position (target)
2. Read symbol at current position (source)
3. Write source symbol to target position
4. Write target symbol to source position
5. Close and reopen files to ensure consistency

**Why file-based?** Ensures symbol table is correctly written to disk with proper synchronization, critical for debugging and reliability.

### Performance

- **Time complexity:** O(n²) where n = number of symbols
- **Space complexity:** O(100) for order list (fixed maximum)
- **File operations:** Extensive file seeks and rewrites

**Note:** Not optimized for speed, but correctness and reliability. Suitable for build-time use where execution time is not critical.

## Exit Codes

| Code | Meaning |
|------|---------|
| `0` | Success (all ordered symbols found, or warnings only) |
| `1` | Error (bad format, stripped file, permission denied, memory error) |

## Error Messages

| Message | Cause | Solution |
|---------|-------|----------|
| `Usage: nd500-symorder orderlist file` | Wrong number of arguments | Provide both orderlist and target file |
| `<file>: Permission denied` | Cannot open file | Check file exists and permissions |
| `bad format` | Not a valid a.out file | Verify file is ND-500 a.out format |
| `is stripped` | No symbol table present | Relink without `-s` flag |
| `in old format or truncated` | Missing/corrupt string table | Relink or check file integrity |
| `short file` | Unexpected end of symbol table | File may be corrupted |
| `ran out of memory (savestr)` | Memory allocation failed | Reduce order list size |
| `N symbol(s) not found:` | Listed symbols not in file | Warning only, not fatal |

## Technical Details

### Symbol Table Structure

ND-500 symbol table entries (`struct nlist`, 16 bytes):

```c
struct nlist {
    union {
        char *n_name;       // In-memory pointer (unused in files)
        long n_strx;        // String table offset (file format)
    } n_un;
    unsigned char n_type;   // Symbol type (TEXT, DATA, BSS, UNDEF, etc.)
    char n_other;           // Reserved
    short n_desc;           // Description field (stabs)
    unsigned n_value;       // Symbol address/value
    short n_hash;           // Hash value (linker use)
};
```

### String Table Layout

Located immediately after symbol table at offset `N_STROFF(exec)`:

```
[4 bytes: total size]
[variable length strings, null-terminated]
```

Symbol names reference string table via `n_strx` offset.

### File Offsets

Calculated from a.out header:

```c
N_SYMOFF(exec) = sizeof(header) + a_text + a_data + a_trsize + a_drsize
N_STROFF(exec) = N_SYMOFF(exec) + a_syms
```

### Symbol Types Ignored

The tool skips:
- **N_STAB** symbols (debugging info) - have bit 0xE0 set
- **Undefined symbols** - external references (`n_strx == 0`)

### Limitations

- Maximum 100 symbols in order list (`#define SPACE 100`)
- No support for stripped binaries (symbol table required)
- Modifies file in-place (no backup created automatically)
- Not optimized for large symbol tables (O(n²) algorithm)

## Integration

### NDIX-C Kernel Build

In NDIX-C, `symorder` is invoked by `/etc/conf/mkmakefile.c`:

```c
@symorder ../machine/symbols.sort kernel
```

This runs after linking but before `splitseg` in the kernel build pipeline.

### Typical Build Pipeline

```bash
# Complete toolchain pipeline with symbol reordering
bin/nd500-cc program.c -o program.o      # Compile
bin/nd500-ld program.o -o program        # Link
bin/nd500-symorder symbols.sort program  # Reorder (optional)
bin/nd500-dump -s program                # Inspect
bin/nd500-dis -x program                 # Disassemble
```

### Makefile Integration

Example Makefile rule:

```makefile
kernel: kernel.o
	$(LD) -i -e _start -x -o $@ $<
	$(SYMORDER) symbols.sort $@
	$(SPLITSEG) $@

symbols.sort:
	echo "_start" > $@
	echo "_main" >> $@
	echo "_init" >> $@
```

## Historical Context

### Origin

- **Source:** NDIX-C Release 3, version 3.1 (December 15, 1987)
- **Original file:** `<drive-e>/Dev/Ronny/NDIX-C/baseline/ucb/symorder.c`
- **Author:** UCB (University of California, Berkeley) - BSD Unix
- **Pre-Newbury versions:** Logica 1.2, UCB 4.4
- **Patches:** Fixed 26-02-85 by jeb for correct sort algorithm

### Evolution

The tool was a standard part of BSD Unix kernel build systems, used to optimize symbol tables for debuggers like DBX and profilers like gprof. It was ported to NDIX (the ND-500 Unix port) as part of the complete Unix toolchain.

### Modernization

Ported to pcc-nd500 toolchain with:
- **K&R C → ANSI C** conversion (function prototypes, parameter declarations)
- **System headers** replaced with project-specific `nd500/a.out.h`
- **File operations** modernized (`O_RDWR` instead of numeric flags)
- **Help flag** added (`--help`)
- **Error handling** improved (consistent use of stderr)
- **Compiler warnings** fixed (modern GCC/Clang compatibility)

## See Also

- **nd500-dump** - Inspect symbol tables before/after reordering
- **nd500-ld** - Linker that creates symbol tables
- **nd500-splitseg** - Often used after symorder in kernel builds
- **AOUT_FORMAT.md** - Complete a.out file format specification

## Related Documentation

- [ND-500 Object File Format](../../reference/nd500/AOUT_FORMAT.md)
- [nd500-dump Documentation](ND500-DUMP.md)
- [nd500-ld Documentation](../../reference/nd500/LD_MANUAL.md)
- [NDIX-C Kernel Build Process](../../reference/ndix/KERNEL_BUILD.md) (if available)

## Source Code

**Location:** `src/nd500-symorder/nd500-symorder.c`

**Build:** `make` in `src/nd500-symorder/` or `make nd500-symorder` from project root

**Dependencies:**
- Standard C library (libc)
- `nd500/a.out.h` header (project-specific a.out definitions)

**Line count:** ~280 lines (including comments and help text)

---

**Version:** 3.1 (ported from NDIX-C)
**Last updated:** 2025
