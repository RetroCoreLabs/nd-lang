# nd500-ld - ND-500 Linker

**Location:** `src/nd500-ld/`
**Binary:** `bin/nd500-ld`
**Version:** NDIX-C Release 3 (1988)
**Format:** IMAGIC (0411) a.out files

## Overview

`nd500-ld` is the linker for the ND-500 architecture, part of the NDIX-C toolchain. It combines multiple object files (`.o`) into a single executable, resolving symbols and performing address relocation.

## Features

- **Two-pass linking** - Symbol discovery, then relocation
- **Library support** - Static libraries with table of contents (ranlib)
- **Symbol resolution** - External symbols, common symbols, undefined symbols
- **Address relocation** - Text, data, and BSS segments
- **Map file generation** - Source-level debugging support (`-m` flag)
- **Multiple output formats** - IMAGIC (0411), ZMAGIC (0413), OMAGIC (0407)
- **Incremental loading** - Add to existing executable (`-A` flag)

## Usage

### Basic Linking

```bash
# Link single object file
bin/nd500-ld program.o -o program

# Link multiple object files
bin/nd500-ld file1.o file2.o file3.o -o program

# Link with libraries
bin/nd500-ld main.o -lm -lc -o program
```

### Map File Generation

```bash
# Generate final map file with relocated addresses
bin/nd500-ld -m file1.o file2.o -o program
# Creates: program.map

# Complete workflow with C source debugging
bin/nd500-cc1 -Xg input.c > output.ic
bin/nd500-cc2 < output.ic > output.s
bin/nd500-as -am output.s -o output.o
bin/nd500-ld -m output.o -o program
# Result: program.map contains C and assembly line mappings
```

### Advanced Options

```bash
# Pure procedure (split I&D)
bin/nd500-ld -i program.o -o program

# Set text/data base addresses
bin/nd500-ld -T 0x8000000 -D 0x10000000 program.o -o program

# Preserve relocation information
bin/nd500-ld -r file1.o file2.o -o combined.o

# Print load map
bin/nd500-ld -M program.o -o program

# Discard symbols
bin/nd500-ld -s program.o -o program         # All symbols
bin/nd500-ld -x program.o -o program         # Local symbols only
bin/nd500-ld -X program.o -o program         # Locals starting with 'L'

# Set entry point
bin/nd500-ld -e _start program.o -o program
```

## Command Line Options

### Output Control
- `-o <file>` - Output file name (default: `l.out`, renamed to `a.out`)
- `-i` - Pure procedure (IMAGIC format, split I&D)
- `-z` - Demand paged (ZMAGIC format)
- `-r` - Preserve relocation bits (produce relocatable output)

### Address Control
- `-T <addr>` - Text segment base address (hex)
- `-D <addr>` - Data segment base address (hex)
- `-C <size>` - Pad data segment to specified size

### Symbol Control
- `-e <symbol>` - Entry point symbol
- `-u <symbol>` - Force undefined symbol (pull from library)
- `-s` - Strip all symbols
- `-x` - Strip local symbols
- `-X` - Strip locals starting with 'L'
- `-S` - Strip all except locals and globals

### Map and Debug
- `-m` - Generate final map file with relocated addresses
- `-M` - Print rudimentary load map to stdout
- `-y <symbol>` - Trace symbol resolution

### Library Control
- `-l<name>` - Link with library (searches `/lib/lib<name>.a`, `/usr/lib/lib<name>.a`)
- `-A <file>` - Incremental load (add to existing executable)

### Other
- `-t` - Trace file loading (verbose)
- `-d` - Define common symbols even with `-r`
- `-V` - Print version information

## Map File Format

When using the `-m` flag, the linker generates a map file showing source line to address mappings:

### Input Map Files (from assembler)

```
; Map file for file1.o
; Format: filename:line -> address (octal)
;
/path/to/file1.s:1 -> 000000
/path/to/file1.c:5 -> 000006
/path/to/file1.s:10 -> 000015
```

### Output Map File (from linker)

```
; Final map file for program
; Format: filename:line -> address (octal)
;
/path/to/file1.s:1 -> 000000
/path/to/file1.c:5 -> 000006
/path/to/file2.s:1 -> 000100  ← relocated from 000000
/path/to/file2.c:3 -> 000105  ← relocated from 000005
```

**Key features:**
- Addresses are in **octal** (base-8)
- Both assembly (`.s`) and C source (`.c`) files are tracked
- Addresses are **relocated** to match final executable
- Multiple object files are **merged** into single map

## Two-Pass Linking Strategy

### Pass 1: Symbol Discovery
1. Scan all input files and libraries
2. Discover defined and undefined symbols
3. Select required library members
4. Calculate final segment sizes
5. Compute final symbol addresses
6. **Load map files** (if `-m` flag set)

### Pass 2: Relocation and Output
1. Reprocess each file and library member
2. Relocate text, data, and BSS segments
3. Resolve external symbol references
4. Write relocated code to output file
5. Write symbol table
6. **Record relocation offsets** (if `-m` flag set)
7. **Write final map file** (if `-m` flag set)

## Address Relocation

The linker maintains relocation offsets for each segment:

- **ctrel** - Text relocation (cumulative text size)
- **cdrel** - Data relocation (cumulative data size)
- **cbrel** - BSS relocation (cumulative BSS size)

When loading object file N:
```
ctrel = sum(text sizes of files 0..N-1) + kludge
cdrel = sum(data sizes of files 0..N-1)
cbrel = sum(BSS sizes of files 0..N-1)
```

**Kludge:** The linker adds 10 words (40 bytes) to text size for "extra data" field in syscalls (ND-500 specific).

Map file entries are relocated by adding the appropriate offset:
```c
final_address = object_file_address + text_reloc
```

## a.out Format

### IMAGIC (0411) - ND-500 Native Format

```
Offset  Content
------  -------
0       Magic number (0411 octal)
4       Text size
8       Data size
12      BSS size
16      Symbol table size
20      Entry point
24      Text relocation size
28      Data relocation size
32      Text segment
...     Data segment
...     Text relocations
...     Data relocations
...     Symbol table
...     String table
```

### Segment Layout

**Split I&D (IMAGIC):**
- Text and data in separate address spaces
- Text starts at `textbase` (default 0)
- Data starts at `database` (default 0)

**Shared I&D (OMAGIC):**
- Text and data in same address space
- Data follows text

## Library Support

Libraries must have a table of contents (created with `ranlib`):

```bash
# Create library
ar cr libfoo.a file1.o file2.o file3.o

# Add table of contents
ranlib libfoo.a

# Use library
bin/nd500-ld main.o -lfoo -o program
```

Library search order:
1. `/lib/lib<name>.a`
2. `/usr/lib/lib<name>.a`
3. `/usr/local/lib/lib<name>.a`

## Symbol Types

- **N_UNDF** (0x00) - Undefined
- **N_ABS** (0x02) - Absolute
- **N_TEXT** (0x04) - Text segment
- **N_DATA** (0x06) - Data segment
- **N_BSS** (0x08) - BSS segment
- **N_COMM** (0x12) - Common symbol
- **N_EXT** (0x01) - External symbol bit

## Error Messages

### Common Errors

**"Undefined: symbol_name"**
- Symbol referenced but not defined
- Solution: Add missing object file or library

**"multiply defined"**
- Symbol defined in multiple object files
- Solution: Remove duplicate definition

**"cannot open"**
- Object file or library not found
- Solution: Check file path

**"bad magic number"**
- Not a valid ND-500 object file
- Solution: Recompile with nd500-as

**"symbol table overflow"**
- Too many symbols (>44,000)
- Solution: Split program into smaller modules

**"ran out of memory"**
- Insufficient memory for symbol table
- Solution: Reduce number of symbols or link in stages

### Map File Errors

**"cannot create map file"**
- Unable to write output map file
- Solution: Check write permissions

## Examples

### Example 1: Basic Multi-File Program

```bash
# Compile
bin/nd500-cc -c main.c -o main.o
bin/nd500-cc -c util.c -o util.o

# Link
bin/nd500-ld main.o util.o -o program
```

### Example 2: With Map File and Debug Info

```bash
# Compile with debug info
bin/nd500-cc1 -Xg main.c > main.ic
bin/nd500-cc2 < main.ic > main.s

# Assemble with map generation
bin/nd500-as -am main.s -o main.o

# Link with map generation
bin/nd500-ld -m main.o util.o -o program

# Result: program.map contains source line mappings
```

### Example 3: Kernel Build (Split Segments)

```bash
# Link as OMAGIC
bin/nd500-ld -i -e _start -x -o kernel kernel.o drivers.o

# Split into PSEG/DSEG
bin/nd500-splitseg kernel

# Result: kernel.pseg (instructions), kernel.dseg (data)
```

### Example 4: Library Creation and Use

```bash
# Create library
ar cr libmath.a add.o sub.o mul.o div.o
ranlib libmath.a

# Use library
bin/nd500-ld main.o -lmath -o calculator
```

## Debugging Tips

### View Symbol Table

```bash
bin/nd500-dump -s program
```

### View Relocations

```bash
bin/nd500-dump -r program.o
```

### Trace Linking

```bash
bin/nd500-ld -t -M file1.o file2.o -o program
```

### Check Map File

```bash
# Compare object file address
grep "filename:100 ->" file.map

# Compare final executable address
grep "filename:100 ->" program.map

# Verify relocation
# final_address - object_address = relocation_offset
```

## Implementation Notes

### K&R C Compatibility

The linker is written in K&R C (pre-ANSI) for historical compatibility. Modern compilers require warning suppression:

```makefile
CFLAGS = -g -w  # Suppress warnings for K&R code
```

### Memory Management

- Symbol table: Segmented allocation (NSEG * NSYM entries)
- String table: Dynamic allocation with savestr()
- Map data: Linked lists, freed on exit

### File I/O

- Buffered I/O via biobuf structures
- Multiple concurrent writes to output file
- Page-aligned reads (2KB blocks)

## Source Code

**Main file:** `src/nd500-ld/ld.c` (~2800 lines)

**Key functions:**
- `main()` - Command line parsing, orchestration
- `load1()` - Pass 1: symbol discovery
- `load2()` - Pass 2: relocation and output
- `middle()` - Compute final symbol addresses
- `lookup()` - Symbol table lookup
- `load_map_file()` - Load assembler map file
- `write_final_map()` - Generate final relocated map

## See Also

- `nd500-as(1)` - ND-500 assembler
- `nd500-dump(1)` - Binary inspector
- `nd500-splitseg(1)` - PSEG/DSEG splitter
- `ar(1)` - Archive utility
- `ranlib(1)` - Library indexer

## References

- NDIX-C Operating System Documentation (1988)
- BSD Unix Linker Documentation
- ND-500 Architecture Reference Manual
