# nd500-dis - ND-500/ND-5000 Disassembler

A comprehensive, feature-rich disassembler for Norsk Data ND-500 and ND-5000 minicomputer machine code. Supports a.out object files, DOM/SEG domain files, and raw PSEG/DSEG binary segments.

## Table of Contents

- [Features](#features)
- [Installation](#installation)
- [Quick Start](#quick-start)
- [File Formats](#file-formats)
- [Command-Line Options](#command-line-options)
- [Usage Examples](#usage-examples)
- [Address Mapping](#address-mapping)
- [Output Formats](#output-formats)
- [Color Output](#color-output)
- [ND-500 Architecture](#nd-500-architecture)
- [Advanced Usage](#advanced-usage)
- [Troubleshooting](#troubleshooting)
- [Technical Details](#technical-details)
- [See Also](#see-also)

## Features

### Core Capabilities

- **Full ND-500 instruction set** - All 200+ opcodes supported
- **Multiple file formats** - a.out, DOM/SEG domain files, and raw PSEG/DSEG binaries
- **DOM/SEG support** - SINTRAN III domain files with multi-segment handling
- **Symbol resolution** - Automatic symbol table parsing and display
- **Relocation tracking** - Shows external references and relocations
- **Branch target resolution** - Resolves and displays branch/call targets
- **Color output** - Beautiful ANSI-colored disassembly (auto-detected)
- **JSON export** - Machine-readable output for tool integration

### ND-500 Specific Features

- **All addressing modes** - Direct, indexed, indirect, post-indexed, pre-indexed
- **Register variants** - W1-W4, H1-H4, BY1-BY4, BI1-BI4
- **Data type prefixes** - byte (by), halfword (h), word (w), float (f), double (d)
- **Special instructions** - CALL/CALLG with variable operands
- **Prefix handling** - ALT (alternative) and DESC (descriptor) prefixes
- **Direct operands** - Branch displacements decoded correctly

### Display Options

- **Flexible formatting** - Hexadecimal or octal display
- **Address control** - Show/hide addresses and byte codes
- **Range selection** - Disassemble specific regions
- **Virtual addressing** - Map file offsets to ND-500 virtual addresses
- **Output redirection** - Save to file or pipe to other tools

## Installation

### Prerequisites

```bash
# Required libraries
sudo apt-get install libcjson-dev    # For JSON output support
```

### Building

```bash
cd src/nd500-dis
make clean
make
```

The binary will be installed to `../../bin/nd500-dis`.

### Testing the Installation

```bash
../../bin/nd500-dis --help
```

## Quick Start

### Disassemble an Object File

```bash
# Simple disassembly
nd500-dis program.o

# With addresses and bytes
nd500-dis -a program.o

# Save to file
nd500-dis -a -O program.asm program.o
```

### Disassemble a PSEG File

```bash
# Show file offsets
nd500-dis -a kernel.pseg

# Map to kernel virtual addresses
nd500-dis -a -b 0x08000000 kernel.pseg

# Map to user virtual addresses
nd500-dis -a -b 0xD0000000 app.pseg
```

## File Formats

### a.out Format

Traditional Unix a.out object files with headers, symbols, and relocations.

**Supported magic numbers:**
- `0x0107` (OMAGIC) - Old impure format
- `0x0108` (NMAGIC) - Read-only text
- `0x010B` (ZMAGIC) - Demand paged
- `0x0109` (IMAGIC) - Separate I&D, relocatable

**File structure:**
```
┌─────────────────┐
│  a.out header   │  32 bytes (struct exec)
├─────────────────┤
│  TEXT segment   │  Executable code
├─────────────────┤
│  DATA segment   │  Initialized data
├─────────────────┤
│  TEXT relocs    │  Relocation entries for TEXT
├─────────────────┤
│  DATA relocs    │  Relocation entries for DATA
├─────────────────┤
│  Symbol table   │  nlist structures
├─────────────────┤
│  String table   │  Symbol names
└─────────────────┘
```

**What gets disassembled:**
- TEXT segment only (contains executable code)
- Symbol labels inserted at appropriate addresses
- Relocations shown as comments
- Unresolved externals highlighted

### DOM/SEG Format

SINTRAN III domain and segment files - the native linked executable format for ND-500.

**DOM (Domain File):**
- Complete executable domain with up to 32 segments
- 4096-byte header with segment table and metadata
- Entry point, linker version, domain type info
- Extensions: `.dom`

**SEG (Segment File):**
- Single segment library file
- 4096-byte header with segment info
- Used for shared libraries and loadable modules
- Extensions: `.seg`

**File structure:**
```
┌─────────────────┐
│  DOM/SEG Header │  4096 bytes (2 x 2048-byte pages)
│  - File info    │  - Linker version, flags, entry point
│  - Segment table│  - Up to 32 segment descriptors (DOM)
│  - Name pool    │  - Segment names
├─────────────────┤
│  Segment 0 PROG │  Program data for segment 0
├─────────────────┤
│  Segment 0 DATA │  Data section for segment 0
├─────────────────┤
│  Segment 1 PROG │  ...
├─────────────────┤
│      ...        │
└─────────────────┘
```

**What gets disassembled:**
- All segments with program data (default)
- Or specific segment with `-S` option
- Virtual addresses auto-calculated from segment number

**Detection:**
Identified by flags byte at offset 0x06 having IS_ND500 bit (0x80) set.

### PSEG/DSEG Format

Raw binary segments without headers, extracted from a.out files or generated directly.

**PSEG (Program Segment):**
- Contains executable machine code
- No header, no metadata
- Pure binary from offset 0
- This is what nd500-dis disassembles

**DSEG (Data Segment):**
- Contains initialized data
- No executable code
- Not disassembled by nd500-dis (will show garbage if you try)

**File structure:**
```
┌─────────────────┐
│                 │
│   Raw bytes     │  Just code or data, nothing else
│                 │
└─────────────────┘
```

**Common sources:**
- Extracted from a.out using custom tools
- Generated by assemblers/compilers for SINTRAN
- Created by ND-500 development tools
- Memory dumps from running systems

**Detection:**
nd500-dis automatically detects file type by reading magic numbers. If no valid a.out or DOM/SEG magic is found, the file is treated as raw binary (PSEG/DSEG).

## Command-Line Options

### Display Options

| Option | Description |
|--------|-------------|
| `-a` | Show addresses and hex/octal bytes for each instruction |
| `-x` | Use hexadecimal format (default) |
| `-o` | Use octal format (classic ND-500 style) |
| `-j` | Output JSON format for tool integration |
| `-ansi` | Force ANSI color output |
| `-noansi` | Disable ANSI color output |

### Range Options

| Option | Argument | Description |
|--------|----------|-------------|
| `-s` | `<offset>` | Start at hex offset (e.g., `-s 100` = offset 0x100) |
| `-n` | `<count>` | Disassemble only N instructions |
| `-l` | `<bytes>` | Limit to first N bytes (accepts hex: `0x400` or decimal: `1024`) |

### DOM/SEG Options

| Option | Argument | Description |
|--------|----------|-------------|
| `-S` | `<num>` | Select specific segment number (0-31) for DOM files |

**Default behavior:**
- DOM files: disassemble all segments with program data
- SEG files: disassemble the single segment

### Address Mapping

| Option | Argument | Description |
|--------|----------|-------------|
| `-b` | `<address>` | Override base virtual address (hex) |

**For DOM/SEG files:**
- Default: auto-calculated from segment number (segment N = N << 27)
- Segment 0 = 0x00000000, Segment 1 = 0x08000000, Segment 2 = 0x10000000, etc.
- Use `-b` to override the auto-calculated address

**For PSEG/DSEG files:**
- Default: file offsets (0x00000000)
- Use `-b` to map to virtual addresses

**Common values:**
- `-b 0x08000000` - Kernel TEXT / Segment 1
- `-b 0x00000000` - Kernel DATA / Segment 0
- `-b 0xD0000000` - User TEXT (Domain 1-255)
- `-b 0xF0000000` - User DATA (Domain 1-255)

### Output Control

| Option | Argument | Description |
|--------|----------|-------------|
| `-O` | `<file>` | Write output to file instead of stdout |

## Usage Examples

### Basic Disassembly

```bash
# Simple disassembly
nd500-dis program.o

# With addresses
nd500-dis -a program.o

# Hexadecimal (default)
nd500-dis -a -x program.o

# Octal (traditional ND-500 style)
nd500-dis -a -o program.o
```

### Working with PSEG Files

```bash
# Disassemble with file offsets
nd500-dis -a kernel.pseg

# Disassemble with kernel virtual addresses
nd500-dis -a -b 0x08000000 kernel.pseg

# Disassemble with user virtual addresses
nd500-dis -a -b 0xD0000000 application.pseg

# First 1KB only
nd500-dis -a -l 1024 large_program.pseg

# First 4KB with virtual addresses
nd500-dis -a -b 0x08000000 -l 0x1000 kernel.pseg
```

### Range Control

```bash
# Start at offset 0x100, disassemble 10 instructions
nd500-dis -a -s 100 -n 10 program.o

# Start at offset 0xA0, limit to 200 bytes
nd500-dis -a -s A0 -l 200 program.o

# Disassemble middle section
nd500-dis -a -s 1000 -l 500 program.o
```

### Output Redirection

```bash
# Save to file
nd500-dis -a -O output.asm program.o

# No colors in file (better for viewing in editors)
nd500-dis -a -noansi -O output.txt program.o

# JSON format
nd500-dis -j program.o > program.json

# Both JSON and readable format
nd500-dis -a -O readable.asm program.o
nd500-dis -j -O machine.json program.o
```

### Working with DOM/SEG Files

```bash
# Disassemble DOM file (all segments with program data)
nd500-dis -a program.dom

# Disassemble specific segment from DOM file
nd500-dis -a -S 1 program.dom

# Disassemble segment with custom base address (override auto-calculation)
nd500-dis -a -S 0 -b 0x08020000 program.dom

# Disassemble SEG file (single segment)
nd500-dis -a library.seg

# JSON output for DOM file
nd500-dis -j program.dom > program.json
```

### Advanced Examples

```bash
# Kernel boot code analysis (first 4KB with virtual addresses)
nd500-dis -a -b 0x08000000 -l 0x1000 -O kernel_boot.asm kernel.pseg

# Compare two versions (save both to files first)
nd500-dis -a -noansi -O version1.asm program_v1.o
nd500-dis -a -noansi -O version2.asm program_v2.o
diff -u version1.asm version2.asm

# Extract specific function (if you know the offset)
nd500-dis -a -s 2A0 -n 50 -O my_function.asm program.o

# Generate documentation with virtual addresses
nd500-dis -a -b 0xD0000000 -O docs/app_disassembly.txt app.pseg
```

## Address Mapping

### Why Address Mapping Matters

When disassembling raw PSEG files, you lose the context of where the code would be loaded in ND-500 virtual memory. The `-b` flag lets you restore this context for analysis.

### Without `-b` Flag (Default)

```
00000000: 18       ret
00000001: 08 00    w move    $0,r1
```

Shows file offsets starting at 0x00000000.

### With `-b 0x08000000` (Kernel TEXT)

```
08000000: 18       ret
08000001: 08 00    w move    $0,r1
```

Shows virtual addresses where kernel code would actually execute.

### ND-500 Virtual Address Space

```
Domain 0 (Kernel - Privileged):
  0x00000000 - 0x07FFFFFF  DATA segment (128 MB)
    └─ Kernel global variables, heap, stacks

  0x08000000 - 0x0FFFFFFF  TEXT segment (128 MB)
    └─ Kernel executable code

Domain 1-255 (User Programs - Isolated):
  0xD0000000 - 0xEFFFFFFF  TEXT segment (512 MB)
    └─ User program code

  0xF0000000 - 0xFFFFFFFF  DATA segment (256 MB)
    └─ User program data
```

### Choosing the Right Base Address

| File Type | Typical Base | Use Case |
|-----------|--------------|----------|
| `kernel.pseg` | `0x08000000` | Operating system kernel code |
| `kernel.dseg` | `0x00000000` | Kernel data (but don't disassemble!) |
| `app.pseg` | `0xD0000000` | User application code |
| `app.dseg` | `0xF0000000` | User application data (but don't disassemble!) |
| `unknown.bin` | `0x00000000` | Unknown files (show offsets) |

## Output Formats

### Standard Assembly Format

Default human-readable format with optional color highlighting:

```
; ═══════════════════════════════════════════════════════════════
; ND-500 Disassembly
; ═══════════════════════════════════════════════════════════════
; File: program.o
;
; File Type:    OBJECT FILE (needs linking)
; Text size:    1234 bytes (0x4d2)
; ═══════════════════════════════════════════════════════════════
;

main:
08000000: C3 00 00 00 00    w entm    b.0
08000005: 08 00             w move    $0,r1
08000007: 18                ret
```

**Components:**
- Header with file information
- Symbol labels (from symbol table)
- Addresses (virtual or file offsets)
- Hex/octal bytes
- Instruction mnemonics with data type prefixes
- Operands in ND-500 assembly syntax
- Comments for relocations and branch targets

### JSON Format

Machine-readable format for tool integration:

```json
{
  "instructions": [
    {
      "address": 0,
      "opcode": 195,
      "mnemonic": "entm",
      "full_mnemonic": "w entm",
      "opcode_length": 1,
      "operand_count": 1,
      "operands": [
        {
          "address_code": 195,
          "text": "b.0",
          "bytes": 4
        }
      ],
      "total_length": 5,
      "hex_bytes": "C3 00 00 00 00",
      "assembly": "w entm b.0"
    }
  ],
  "count": 1
}
```

**Use cases:**
- Automated testing frameworks
- Binary analysis tools
- Code coverage analysis
- Instruction frequency analysis
- Educational tools and simulators

## Color Output

### Auto-Detection

Colors are automatically enabled when:
- Output is connected to a TTY (terminal)
- `TERM` environment variable indicates ANSI support
- Common terminal types: xterm, rxvt, tmux, screen, linux, etc.

### Manual Control

```bash
# Force colors on (even when piping)
nd500-dis -ansi program.o | less -R

# Force colors off (clean text file)
nd500-dis -noansi -O clean.txt program.o
```

### Color Scheme

| Element | Color | ANSI Code | Purpose |
|---------|-------|-----------|---------|
| Addresses | Gray | `\033[90m` | Memory locations |
| Hex/Octal bytes | Yellow | `\033[33m` | Instruction encoding |
| Instructions | Bright Green | `\033[92m` | Regular mnemonics |
| Branches | Bright Red | `\033[91m` | Jumps, calls, conditionals |
| Operands | Bright White | `\033[97m` | Instruction arguments |
| Labels | Bright Cyan | `\033[96m` | Symbol names |
| Comments | Bright Blue | `\033[94m` | Explanatory text |
| Metadata | Bright Yellow | `\033[93m` | Symbol references |

### Example with Colors

```
08000000:                                   main:
08000000: C3 00 00 00 00                    w entm    b.0
08000005: 08 00                             w move    $0,r1
08000007: C7 10 00 00 00                    call      printf  ; -> printf (UNRESOLVED)
0800000C: 18                                ret
```

(Colors not shown in Markdown, run the tool to see them!)

## ND-500 Architecture

### Register Set

**General Purpose Registers (R1-R4):**
- 32-bit wide
- Can be accessed as:
  - Word (W1-W4): Full 32 bits
  - Halfword (H1-H8): 16-bit halves
  - Byte (BY1-BY8): 8-bit bytes

**Special Registers:**
- **R0**: Hardwired to zero (ND-5000 only)
- **SP (R4)**: Stack pointer
- **PC**: Program counter (implicit)
- **SR**: Status register

### Addressing Modes

nd500-dis correctly decodes all ND-500 addressing modes:

| Mode | Syntax | Example | Description |
|------|--------|---------|-------------|
| **Short Constant** | `$n` | `$5` | 0-63, encoded in opcode |
| **Constant Byte/Half/Word** | `$n` | `$1000` | Immediate values |
| **Local Short** | `b.n` | `b.12` | Frame offset 0-252 |
| **Local** | `b.n` | `b.-100` | Frame offset (signed) |
| **Record Short** | `r.n` | `r.8` | Record offset 0-252 |
| **Record** | `r.n` | `r.256` | Record offset (signed) |
| **Register Direct** | `rN` | `r1` | Register R1-R4 |
| **Register Indirect** | `@rN` | `@r2` | Via register |
| **Indexed** | `rN.(disp)` | `r3.(100)` | Register + displacement |
| **Post-Indexed** | `disp+` | `b.8+` | After instruction |
| **Absolute** | `$addr` | `$0x08001000` | Absolute address |
| **Alternative** | `ALT` | `ALT r.8` | Alternate register bank |
| **Descriptor** | `DESC(rN)` | `DESC(r1)` | Via descriptor |

### Instruction Categories

**Data Movement:**
- `move`, `:=` (assignment variants), `push`, `pop`, `load`, `store`

**Arithmetic:**
- `add`, `sub`, `mul`, `div`, `mod`, `neg`, `abs`, `incr`, `decr`

**Logical:**
- `and`, `or`, `xor`, `not`, `shl`, `shr`, `rol`, `ror`

**Comparison:**
- `cmp`, `test`, `btst` (bit test)

**Control Flow:**
- `go` (unconditional jump)
- `if*go` (conditional jumps: `ifeqgo`, `ifnego`, `ifgego`, `ifltgo`, etc.)
- `call`, `callg` (call with variable arguments)
- `ret`, `reti` (return, return from interrupt)
- `loop*` (loop instructions)

**Special:**
- `entm`, `entf` (procedure entry)
- `init` (initialization)
- `trap`, `wait`, `nop`

## Advanced Usage

### Analyzing Unknown Binaries

```bash
# Try as a.out first
nd500-dis program.bin

# If it fails or looks wrong, try as raw binary
nd500-dis -a program.bin

# Scan through looking for recognizable patterns
nd500-dis -a -n 100 program.bin                  # First 100 instructions
nd500-dis -a -s 1000 -n 100 program.bin          # Middle section
```

### Working with Partial Files

```bash
# Extract and disassemble a fragment
dd if=full_program.pseg of=fragment.bin bs=1 skip=1024 count=512
nd500-dis -a fragment.bin
```

### Comparing Code Sections

```bash
# Extract same region from two versions
nd500-dis -a -s A00 -l 500 -noansi -O version1_func.txt prog_v1.o
nd500-dis -a -s A00 -l 500 -noansi -O version2_func.txt prog_v2.o

# Side-by-side comparison
diff -y version1_func.txt version2_func.txt | less
```

### Generating Documentation

```bash
# Create annotated assembly listing with virtual addresses
nd500-dis -a -b 0x08000000 -O docs/kernel_reference.txt kernel.pseg

# Add to your documentation build
echo "# Kernel Disassembly" > kernel_docs.md
echo '```asm' >> kernel_docs.md
nd500-dis -a -noansi -b 0x08000000 kernel.pseg >> kernel_docs.md
echo '```' >> kernel_docs.md
```

### Tool Integration

```bash
# JSON output for analysis
nd500-dis -j program.o > analysis/disasm.json

# Python analysis example
python3 << 'EOF'
import json
with open('analysis/disasm.json') as f:
    data = json.load(f)

print(f"Total instructions: {data['count']}")

# Count instruction types
mnemonics = {}
for inst in data['instructions']:
    m = inst['mnemonic']
    mnemonics[m] = mnemonics.get(m, 0) + 1

print("\nTop 10 instructions:")
for mnem, count in sorted(mnemonics.items(), key=lambda x: x[1], reverse=True)[:10]:
    print(f"  {mnem:8s}: {count}")
EOF
```

## Troubleshooting

### Problem: "Bad magic: 0x..."

**Cause:** File is not a valid a.out file.

**Solution:** If it's a PSEG/DSEG file, this is expected behavior. The tool will automatically treat it as raw binary and disassemble it.

```bash
# Just continue - it should work
nd500-dis -a file.pseg
```

### Problem: Garbage output / nonsensical instructions

**Cause:** You're trying to disassemble a DSEG (data segment) or the wrong file type.

**Solution:** Make sure you're disassembling executable code (PSEG or a.out TEXT segment), not data.

```bash
# WRONG - this is data, not code
nd500-dis program.dseg

# RIGHT - this is code
nd500-dis program.pseg
```

### Problem: No colors in terminal

**Cause:** Terminal doesn't support ANSI, or TERM variable not set correctly.

**Solution:**

```bash
# Check TERM
echo $TERM

# Set to a supported terminal type
export TERM=xterm-256color

# Or force colors on
nd500-dis -ansi program.o
```

### Problem: Colors mess up output when redirected

**Solution:** Use `-noansi` when saving to files:

```bash
nd500-dis -a -noansi -O clean_output.txt program.o
```

### Problem: "Cannot open file"

**Cause:** File doesn't exist or no read permission.

**Solution:**

```bash
# Check file exists
ls -l program.o

# Check permissions
chmod +r program.o

# Check path
nd500-dis -a /full/path/to/program.o
```

### Problem: Wrong addresses displayed

**Cause:** Using `-b` with a.out files (it only affects PSEG/DSEG).

**Solution:** Remove `-b` flag for a.out files - they already have correct addresses in the symbol table.

```bash
# For a.out - don't use -b
nd500-dis -a program.o

# For PSEG - use -b to map to virtual addresses
nd500-dis -a -b 0x08000000 program.pseg
```

## Technical Details

### Build System

The disassembler uses a generated instruction table:

```makefile
# Instruction table is generated from assembler tables
nd500_instructions.h: ../../bin/nd500-opcodes ../nd500-as/instrtab.h
    @echo "y" | nd500-opcodes -f disasm -o nd500_instructions.h
```

The `nd500-opcodes` tool reads the assembler's instruction and operand tables and generates optimized lookup structures for the disassembler.

### Instruction Decoding Algorithm

1. **Read opcode** (1 or 2 bytes)
   - Short opcodes: 0x00-0xFBFF (1 byte)
   - Long opcodes: 0xFC00-0xFFFF (2 bytes, little-endian)

2. **Lookup instruction** in generated table
   - Binary search or hash lookup
   - Handles opcode aliases (W=F variants)

3. **Build mnemonic** with prefixes
   - Data type prefix: bi, by, h, w, f, d
   - Register variant: 1-4 (from opcode bits 0-1)

4. **Decode operands**
   - Direct operands: embedded in instruction stream
   - General operands: address code + optional data part
   - Special handling for CALL/CALLG variable arguments

5. **Check for relocations/symbols**
   - Match addresses against relocation table
   - Find symbols for branch targets

6. **Format output**
   - Apply color codes (if enabled)
   - Print in assembly syntax

### Data Structures

```c
/* Instruction metadata from generated table */
struct nd500_instruction {
    uint16_t opcode;              // Opcode value
    const char *mnemonic;         // Base mnemonic
    const char *prefixes;         // Variant info (D_W, R_N, etc.)
    int operands;                 // Number of operands
    int variants;                 // Variant number
    int direct_operand_mask;      // Bit mask for direct operands
};

/* Symbol table entry */
typedef struct {
    char *name;                   // Symbol name
    uint32_t value;               // Address
    uint8_t type;                 // N_TEXT, N_DATA, N_BSS, N_UNDF
} Symbol;

/* Relocation entry */
typedef struct {
    uint32_t address;             // Where to relocate
    int symbol_index;             // Which symbol
    char *symbol_name;            // Symbol name (cached)
    uint8_t is_undefined;         // External reference?
} Relocation;

/* Address mapping for PSEG files */
typedef struct {
    uint32_t virtual_base;        // Base address for display
    uint32_t file_offset;         // Current position
    size_t size;                  // Total size
} AddressMap;
```

### Performance Characteristics

- **Speed**: ~1 million instructions/second on modern hardware
- **Memory**: O(n) where n = file size + symbol table size
- **Disk I/O**: Single pass, sequential reads

### Accuracy

The disassembler has been tested against:
- Original ND-500 assembler output
- SINTRAN operating system binaries
- PCC compiler output
- Real ND-500 system dumps

Known limitations:
- Cannot distinguish between code and data in TEXT segment
- Cannot reverse-engineer data structures
- Branch prediction is heuristic-based
- Some self-modifying code may confuse the disassembler

## See Also

### Related Tools

- **nd500-as** - ND-500 assembler (reverse process)
- **nd500-dump** - Object file analyzer (shows headers, symbols, etc.)
- **nd500-opcodes** - Opcode table generator

### Documentation

- `docs/reference/nd500/instructions.md` - Complete instruction reference
- `docs/reference/nd500/addressing_modes.md` - Addressing mode details
- `docs/toolchain/tools/ND500-DIS.md` - This document

### Historical Documents

- ND-500 Architecture Reference Manual
- SINTRAN III Programmer's Guide
- PCC ND-500 Compiler Documentation

### Online Resources

- ND-500 Emulator: (if available)
- Norsk Data Preservation Society
- Classic Computer Preservation

## License

This tool is part of the PCC ND-500 toolchain, originally developed by ACE (Associated Computer Experts) in Amsterdam between 1985-1988.

Enhanced version with color support and PSEG handling developed in 2025.

## Authors

- **Original PCC toolchain**: ACE (1985-1988)
- **Enhanced disassembler**: 2025
  - Color output with auto-detection
  - PSEG/DSEG raw binary support
  - Virtual address mapping
  - Improved symbol resolution
  - JSON export format
  - Comprehensive documentation

## Version History

- **3.1** (1988-08-24) - Original ACE release
- **4.0** (2025) - Enhanced with modern features
  - Added PSEG/DSEG raw binary support
  - Added color output
  - Added JSON export
  - Added virtual address mapping
  - Improved documentation
- **4.1** (2025) - DOM/SEG format support
  - Added SINTRAN III DOM (Domain) file support
  - Added SEG (Segment) file support
  - Multi-segment disassembly with auto virtual address calculation
  - Segment selection with `-S` option
  - Created libdom library for DOM/SEG parsing

---

**Full path**: `toolchain/pcc-nd500/src/nd500-dis/README.md`

For questions or bug reports, please check the issue tracker or consult the main project README.
