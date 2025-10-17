# nd500-splitseg - ND-500 PSEG/DSEG Segment Splitter

## Overview

`nd500-splitseg` is a tool that converts ND-500 a.out executables into separate **PSEG** (Program Segment) and **DSEG** (Data Segment) files. This split is necessary because the ND-500 architecture uses a Harvard-style architecture with separate instruction and data address spaces.

**Purpose:**
- Split compiled executables into instruction and data segments
- Prepare binaries for loading into ND-500 emulator or hardware
- Support NDIX-C kernel build process
- Enable separate loading of code and data to different memory regions

**Architecture Context:**

The ND-500 architecture features:
- **Separate address spaces**: Instruction memory and data memory are independent
- **Harvard architecture style**: Code and data are loaded to different physical memory regions
- **Memory layout**:
  - `0x08000000` (_Textbase) - Instruction memory loaded from PSEG
  - `0x10000000` (_Physbase) - Data memory loaded from DSEG

## Installation

The tool is built automatically as part of the PCC-ND500 toolchain:

```bash
# Build entire toolchain (includes nd500-splitseg)
make all

# Or build nd500-splitseg specifically
cd src/nd500-splitseg
make
```

The compiled binary is installed to: `bin/nd500-splitseg`

## Usage

### Basic Syntax

```bash
nd500-splitseg <a.out-file>
```

### Input Requirements

The input file must be:
- **ND-500 a.out format** (32-byte header)
- **OMAGIC (0407)** or **IMAGIC (0411)** format
- **Linked executable** (not a relocatable .o file)

For kernel builds, link with:
```bash
nd500-ld -i -e _start -x -o kernel kernel.o
```

The `-i` flag produces OMAGIC format, which is required for splitting.

### Output Files

The tool creates two files with `.pseg` and `.dseg` extensions:

```
input: kernel
output: kernel.pseg  (Program Segment - instructions)
        kernel.dseg  (Data Segment - data + bss)
```

Both output files are:
- Padded to **2KB (2048 byte) boundaries** (ND-500 page size)
- Created as **sparse files** (logical size may exceed physical disk usage)
- Permissioned as `0666` (read/write for all users)

## Examples

### Example 1: Kernel Build

Complete NDIX-C kernel build process:

```bash
# Step 1: Compile C to assembly
bin/cc -S kernel.c -o kernel.s

# Step 2: Assemble to object file
bin/nd500-as kernel.s -o kernel.o

# Step 3: Link with OMAGIC format
bin/nd500-ld -i -e _start -x -o kernel kernel.o

# Step 4: Split into PSEG and DSEG
bin/nd500-splitseg kernel
```

**Output:**
```
Input format: OMAGIC (0407 octal = 0x107)
Creating PSEG (text segment): kernel.pseg
  Text size: 736 bytes
  PSEG created successfully

Creating DSEG (data segment): kernel.dseg
  Data size: 72 bytes
  BSS size:  0 bytes
  Total:     72 bytes (0x48)
  DSEG created successfully

Split complete!
  PSEG: kernel.pseg (instruction segment)
  DSEG: kernel.dseg (data segment)
```

### Example 2: Verify Output Files

```bash
# Check file sizes
ls -lh kernel.pseg kernel.dseg

# Check actual disk usage (sparse files)
du -h kernel.pseg kernel.dseg

# Inspect with hexdump
hexdump -C kernel.pseg | head -20
hexdump -C kernel.dseg | head -20

# Disassemble PSEG
bin/nd500-dis -x kernel.pseg

# Inspect DSEG contents
bin/nd500-dump -x kernel.dseg
```

### Example 3: Makefile Integration

From `examples/05-c-kernel/Makefile`:

```makefile
SPLITSEG = ../../bin/nd500-splitseg
KERNEL = kernel
PSEG = kernel.pseg
DSEG = kernel.dseg

# Split kernel into segments
$(PSEG) $(DSEG): $(KERNEL)
	$(SPLITSEG) $(KERNEL)
```

## Algorithm Details

### Step 1: Read a.out Header

The tool reads the 32-byte a.out header:

```c
struct exec {
    unsigned short  a_magic;    /* Magic number (16-bit) */
    unsigned short  a_pad;      /* Padding */
    unsigned long   a_text;     /* Size of text segment */
    unsigned long   a_data;     /* Size of initialized data */
    unsigned long   a_bss;      /* Size of uninitialized data */
    unsigned long   a_syms;     /* Size of symbol table */
    unsigned long   a_entry;    /* Entry point */
    unsigned long   a_trsize;   /* Text relocation size */
    unsigned long   a_drsize;   /* Data relocation size */
};
```

### Step 2: Validate Magic Number

Accepts two formats:
- **OMAGIC (0407 octal = 0x0107 hex)**: Impure executable, text not write-protected
- **IMAGIC (0411 octal = 0x0109 hex)**: ND-500 specific format

If the magic number is incorrect, the tool exits with:
```
nd500-splitseg: bad magic number (0x...)
Expected OMAGIC (0407) or IMAGIC (0411)
Link with: ld -i -o output ...
```

### Step 3: Create PSEG (Program Segment)

**PSEG contains:**
- Text segment (executable instructions)
- Size: `hdr.a_text` bytes from a.out file
- Location: Starts at offset `sizeof(struct exec)` (32 bytes) in input file

**Process:**
1. Create `<filename>.pseg` with 0666 permissions
2. Seek to text offset in input file: `N_TXTOFF(hdr)` = 32 bytes
3. Copy `a_text` bytes from input to PSEG
4. Pad to 2KB boundary using sparse file technique

**Padding algorithm:**
```c
if (actual % PAGE) {
    long next_boundary = (((actual + PAGE - 1) / PAGE) * PAGE);
    lseek(fd, next_boundary - 1, SEEK_SET);
    write(fd, "", 1);  // Write single byte at end
}
```

### Step 4: Create DSEG (Data Segment)

**DSEG contains:**
- Initialized data segment (from a.out file)
- BSS (uninitialized data, zero-filled)
- Size: `hdr.a_data + hdr.a_bss` bytes total

**Process:**
1. Create `<filename>.dseg` with 0666 permissions
2. Seek to data offset in input file: `N_TXTOFF(hdr) + a_text`
3. Copy `a_data` bytes (initialized data)
4. Handle BSS:
   - If `a_bss > 0`: Use sparse file technique (seek + write 1 byte)
   - Pad to 2KB boundary
5. If no BSS: Just pad data section

**BSS sparse file technique:**
```c
if (hdr.a_bss) {
    lseek(fdd, hdr.a_bss - 1, SEEK_CUR);  // Skip BSS size
    write(fdd, "", 1);                     // Create logical size
    pad(fdd, hdr.a_data + hdr.a_bss, PAGE);
}
```

This creates a logical file size without allocating disk blocks for zeros.

## Sparse File Technique

The tool uses **sparse files** to minimize disk usage while maintaining correct file sizes:

**Concept:**
- Logical file size can exceed physical disk allocation
- Unwritten regions (holes) are read as zeros
- Only written data consumes disk blocks

**Implementation:**
```c
// Pad to 2KB boundary without writing zeros
lseek(fd, next_boundary - 1, SEEK_SET);  // Seek to last byte
write(fd, "", 1);                         // Write 1 byte
```

**Benefits:**
- BSS sections consume minimal disk space
- Padding to 2KB boundaries is efficient
- Compatible with emulator loaders

**Example:**
```bash
# Logical size vs actual disk usage
$ ls -lh kernel.dseg
-rw-r--r-- 1 user user 2.0K Jan 15 10:00 kernel.dseg  # Logical size

$ du -h kernel.dseg
4.0K    kernel.dseg  # Actual disk usage (one block)
```

## Error Messages

### "cannot open file"
```
nd500-splitseg: cannot open file 'filename'
```
**Cause:** Input file doesn't exist or no read permission
**Solution:** Check file path and permissions

### "cannot read a.out header"
```
nd500-splitseg: cannot read a.out header
```
**Cause:** File too small (less than 32 bytes) or read error
**Solution:** Verify file is a valid a.out binary

### "bad magic number"
```
nd500-splitseg: bad magic number (0x...)
Expected OMAGIC (0407) or IMAGIC (0411)
Link with: ld -i -o output ...
```
**Cause:** File is not OMAGIC/IMAGIC format
**Solution:** Link with `-i` flag: `nd500-ld -i -o kernel kernel.o`

### "cannot create" output file
```
nd500-splitseg: cannot create 'kernel.pseg'
```
**Cause:** No write permission in directory or disk full
**Solution:** Check directory permissions and disk space

## Integration with NDIX-C Build Process

The tool replicates the historical NDIX-C kernel build process from 1988:

**Original NDIX splitseg** (from NDIX-C baseline):
- Source: `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/splitseg.c`
- Purpose: Split linked kernel into loadable segments
- Format: OMAGIC (0407) input, PSEG/DSEG output
- Page size: 2048 bytes (2KB)

**Modern nd500-splitseg**:
- Based on original NDIX implementation
- Ported to ANSI C with modern Linux compatibility
- Preserves exact binary format and behavior
- Added verbose output and error messages

**NDIX-C Memory Layout:**
```
0x08000000  _Textbase   - PSEG loaded here (instructions)
0x10000000  _Physbase   - DSEG loaded here (data + BSS)
0x30000000  _sharebase  - Shared memory with ND-100
0xE8000000  _u          - Current process U-area
```

**Build sequence:**
1. Compile C → assembly (cc -S)
2. Assemble → object file (nd500-as)
3. Link with OMAGIC (nd500-ld -i)
4. Split → PSEG + DSEG (nd500-splitseg)
5. Load segments to emulator/hardware

## File Format Details

### Input: a.out File

**Header (32 bytes):**
```
Offset  Size  Field       Description
------  ----  ----------  ------------------------------------
0       2     a_magic     Magic number (0407 or 0411)
2       2     a_pad       Padding to 32-bit boundary
4       4     a_text      Size of text segment
8       4     a_data      Size of initialized data
12      4     a_bss       Size of uninitialized data
16      4     a_syms      Size of symbol table
20      4     a_entry     Entry point address
24      4     a_trsize    Size of text relocation info
28      4     a_drsize    Size of data relocation info
```

**Binary layout:**
```
[Header: 32 bytes]
[Text segment: a_text bytes]
[Data segment: a_data bytes]
[Symbol table: a_syms bytes]
[Text relocations: a_trsize bytes]
[Data relocations: a_drsize bytes]
[String table: variable]
```

### Output: PSEG File

**Contents:**
- Raw text segment bytes (executable instructions)
- Padded to next 2KB boundary
- No header, no relocations, no symbols

**Format:**
```
[Text segment: a_text bytes]
[Padding: to next 2KB boundary]
```

### Output: DSEG File

**Contents:**
- Initialized data segment bytes
- BSS section (logical zeros, sparse)
- Padded to next 2KB boundary
- No header, no relocations, no symbols

**Format:**
```
[Data segment: a_data bytes]
[BSS: a_bss bytes, sparse]
[Padding: to next 2KB boundary]
```

## Technical Details

### Magic Number Values

| Name    | Octal | Hex    | Description |
|---------|-------|--------|-------------|
| OMAGIC  | 0407  | 0x0107 | Impure format - text not write-protected |
| IMAGIC  | 0411  | 0x0109 | ND-500 specific format |
| NMAGIC  | 0410  | 0x0108 | Pure format - text write-protected (not supported) |
| ZMAGIC  | 0413  | 0x010b | Demand-paged format (not supported) |

Only OMAGIC and IMAGIC are accepted by nd500-splitseg.

### Page Size

ND-500 page size: **2048 bytes (2KB)**

Defined as:
```c
#define PAGE 2048
```

All output files are padded to multiples of 2KB.

### Buffer Size

Copy buffer: **512 bytes**

```c
#define BUFSIZE 512
```

Data is copied in 512-byte chunks from input to output files.

### N_TXTOFF Macro

Text segment offset in a.out file:
```c
#define N_TXTOFF(x) (sizeof(struct exec))
```

For ND-500 a.out format, text always starts at offset 32 (header size).

### N_BADMAG Macro

Magic number validation:
```c
#define N_BADMAG(x) ((x).a_magic != OMAGIC && (x).a_magic != IMAGIC)
```

Returns true if magic number is invalid.

## Troubleshooting

### Problem: "bad magic number (0x2e000000109)"

**Symptoms:**
```
nd500-splitseg: bad magic number (0x2e000000109)
Expected OMAGIC (0407) or IMAGIC (0411)
```

**Cause:** Linked without `-i` flag, resulting in different a.out format

**Solution:**
```bash
# Relink with -i flag
nd500-ld -i -e _start -x -o kernel kernel.o
```

### Problem: Output files are too large

**Symptoms:**
```
$ ls -lh kernel.dseg
-rw-r--r-- 1 user user 100M Jan 15 10:00 kernel.dseg
```

**Cause:** Large BSS section (uninitialized data)

**Explanation:** This is normal. The file is sparse and consumes minimal disk space.

**Verify:**
```bash
# Check actual disk usage
$ du -h kernel.dseg
4.0K    kernel.dseg  # Physical disk usage is small
```

### Problem: Cannot create PSEG or DSEG

**Symptoms:**
```
nd500-splitseg: cannot create 'kernel.pseg'
```

**Causes:**
1. No write permission in directory
2. Disk full
3. Filename too long (> 256 characters)

**Solutions:**
```bash
# Check permissions
ls -ld .

# Check disk space
df -h .

# Use shorter filename
mv very-long-kernel-name.out kernel.out
```

### Problem: PSEG contains zeros at end

**Symptoms:** Disassembly shows trailing zeros or invalid instructions

**Explanation:** This is normal padding to 2KB boundary

**Verify:**
```bash
# Check actual text size from header
bin/nd500-dump -h kernel

# Compare to PSEG file size
ls -l kernel.pseg
```

PSEG file size should be the next 2KB boundary after text size.

## Related Tools

- **nd500-as** - Assembler (creates .o files)
- **nd500-ld** - Linker (creates executables, use `-i` for OMAGIC format)
- **nd500-dump** - Binary inspector (view headers, symbols, relocations)
- **nd500-dis** - Disassembler (disassemble PSEG files)

## References

### Documentation
- **examples/05-c-kernel/README.md** - Complete kernel build tutorial with PSEG/DSEG details
- **docs/reference/nd500/AOUT_FORMAT.md** - Comprehensive a.out format reference
- **docs/architecture/ND500_COMPLETE_REFERENCE.md** - ND-500 architecture overview

### Source Code
- **src/nd500-splitseg/nd500-splitseg.c** - Tool source code
- **src/include/nd500/a.out.h** - Header structure definitions
- **Original NDIX splitseg:** `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/splitseg.c`

### Example Files
- **examples/05-c-kernel/** - Complete kernel build example
- **examples/05-c-kernel/Makefile** - Makefile integration example

## See Also

- **ND-500 Architecture:** Harvard-style separate instruction/data spaces
- **NDIX-C Operating System:** Historical UNIX port for ND-500 (1988)
- **OMAGIC Format:** Impure executable format required for splitting
- **Sparse Files:** Efficient disk usage for BSS and padding

## History

**Based on:** NDIX-C splitseg tool (Release 3, @(#) splitseg.c 3.1 87/12/15)
**Ported by:** PCC-ND500 toolchain project
**Modernizations:** ANSI C, verbose output, enhanced error messages
**Source location:** `src/nd500-splitseg/nd500-splitseg.c`
