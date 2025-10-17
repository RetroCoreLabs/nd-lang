# ND-500 a.out File Format Specification

## Overview

The ND-500 a.out format is the executable and object file format used by the NDIX-C operating system for the ND-500/ND-5000 computer systems. This format is based on the traditional UNIX a.out format but adapted for the ND-500 32-bit architecture.

**Purpose:**
- Object files (`.o`) produced by the assembler
- Executable files produced by the linker
- Library archives (`.a`) containing multiple object files

**Key Characteristics:**
- Little-endian byte order
- 32-bit address space
- Variable-length sections
- Separate text, data, and BSS segments
- Full relocation information
- Symbol and string tables for linking and debugging

## File Structure Layout

An a.out file consists of the following sections in order:

```
┌─────────────────────────────────────┐
│  Header (32 bytes)                  │  struct exec
├─────────────────────────────────────┤
│  Text Segment                       │  a_text bytes (code)
├─────────────────────────────────────┤
│  Data Segment                       │  a_data bytes (initialized data)
├─────────────────────────────────────┤
│  Text Relocation                    │  a_trsize bytes
├─────────────────────────────────────┤
│  Data Relocation                    │  a_drsize bytes
├─────────────────────────────────────┤
│  Symbol Table                       │  a_syms bytes
├─────────────────────────────────────┤
│  String Table                       │  variable size
└─────────────────────────────────────┘
```

**Note:** The BSS segment (uninitialized data) is not stored in the file; only its size is recorded in the header.

## File Offsets

The following macros define where each section begins in the file:

| Section | Offset Formula | Description |
|---------|---------------|-------------|
| Header | 0 | Always at start of file |
| Text | `sizeof(struct exec)` | Immediately after header (32 bytes) |
| Data | `N_TXTOFF(x) + a_text` | After text segment |
| Text Reloc | `N_TXTOFF(x) + a_text + a_data` | After data segment |
| Data Reloc | `N_TXTOFF(x) + a_text + a_data + a_trsize` | After text relocation |
| Symbols | `N_SYMOFF(x)` | After all relocations |
| Strings | `N_STROFF(x)` | After symbol table |

Where:
- `N_TXTOFF(x) = sizeof(struct exec) = 32`
- `N_SYMOFF(x) = N_TXTOFF(x) + a_text + a_data + a_trsize + a_drsize`
- `N_STROFF(x) = N_SYMOFF(x) + a_syms`

## Header Format (struct exec)

The header is exactly 32 bytes and contains 8 fields, each 4 bytes (32 bits):

```c
struct exec {
    uint32_t   a_magic;    /* Magic number */
    uint32_t   a_text;     /* Size of text segment in bytes */
    uint32_t   a_data;     /* Size of initialized data in bytes */
    uint32_t   a_bss;      /* Size of uninitialized data in bytes */
    uint32_t   a_syms;     /* Size of symbol table in bytes */
    uint32_t   a_entry;    /* Entry point address */
    uint32_t   a_trsize;   /* Size of text relocation in bytes */
    uint32_t   a_drsize;   /* Size of data relocation in bytes */
};
```

### Field Descriptions

#### a_magic (offset 0x00, 4 bytes)

Identifies the file type and loading requirements.

**Valid Magic Numbers:**

| Value (Octal) | Value (Hex) | Name | Description |
|---------------|-------------|------|-------------|
| 0407 | 0x0107 | OMAGIC | Old impure format (text and data not separated) |
| 0410 | 0x0108 | NMAGIC | Read-only text (text segment is read-only) |
| 0411 | 0x0109 | IMAGIC | ND-500 specific format (used by NDIX-C) |
| 0413 | 0x010B | ZMAGIC | Demand-paged executable (not commonly used on ND-500) |

**Most Common:** IMAGIC (0411/0x0109) is the standard format for ND-500 object files and executables.

**Usage:**
- Assembler produces IMAGIC files
- Linker produces IMAGIC or NMAGIC executables
- Magic number validation: `N_BADMAG(hdr)` returns true if invalid

#### a_text (offset 0x04, 4 bytes)

Size of the **text segment** (executable code) in bytes.

**Details:**
- Contains machine instructions
- Read-only in memory (for NMAGIC/IMAGIC)
- Loaded at address 0 in the text address space
- Must be relocatable (references resolved by text relocations)

**Range:** 0 to 2^32-1 bytes (practically much smaller)

**Example:**
```
a_text = 0x0016  (22 bytes of code)
```

#### a_data (offset 0x08, 4 bytes)

Size of the **data segment** (initialized data) in bytes.

**Details:**
- Contains initialized global and static variables
- Contains string literals and constant data
- Read-write in memory
- Loaded immediately after text segment in file
- Must be relocatable (references resolved by data relocations)

**Range:** 0 to 2^32-1 bytes

**Example:**
```
a_data = 0x0008  (8 bytes of initialized data)
```

#### a_bss (offset 0x0C, 4 bytes)

Size of the **BSS segment** (Block Started by Symbol - uninitialized data) in bytes.

**Details:**
- Contains uninitialized global and static variables
- **NOT stored in the file** (saves space)
- Allocated and zeroed by the loader at runtime
- Placed immediately after data segment in memory
- No relocation needed (automatically allocated)

**Range:** 0 to 2^32-1 bytes

**Example:**
```
a_bss = 0x0400  (1024 bytes of uninitialized data)
```

**Important:** Total memory required = `a_text + a_data + a_bss`

#### a_syms (offset 0x10, 4 bytes)

Size of the **symbol table** in bytes.

**Details:**
- Symbol table contains one `struct nlist` entry per symbol
- Each entry is 16 bytes (on ND-500)
- Number of symbols = `a_syms / sizeof(struct nlist)`
- Symbols include: global variables, functions, external references
- Used by linker for resolving references
- Used by debugger for symbolic debugging

**Range:** 0 to 2^32-1 bytes (typically multiple of 16)

**Example:**
```
a_syms = 0x0080  (128 bytes = 8 symbols)
```

**Object Files:** Usually have many symbols for linking
**Executables:** May be stripped (a_syms = 0) to save space

#### a_entry (offset 0x14, 4 bytes)

The **entry point** address where execution begins.

**Details:**
- Virtual address of the first instruction to execute
- For object files: typically 0 (not executable)
- For executables: address of `_start` or `main`
- Must point into the text segment
- Used by the loader/OS to begin program execution

**Range:** 0 to 2^32-1 (must be valid text address)

**Example:**
```
a_entry = 0x00000000  (start at beginning of text)
a_entry = 0x00000100  (start at offset 256 in text)
```

#### a_trsize (offset 0x18, 4 bytes)

Size of the **text relocation table** in bytes.

**Details:**
- Contains relocation entries for the text segment
- Each entry is `sizeof(struct relocation_info)` bytes
- Number of text relocations = `a_trsize / sizeof(struct relocation_info)`
- Indicates which addresses in text need fixing up
- Used by linker to resolve references

**Range:** 0 to 2^32-1 bytes

**Example:**
```
a_trsize = 0x0018  (24 bytes = 3 relocation entries at 8 bytes each)
```

**Note:** Fully linked executables may have a_trsize = 0 (no relocations needed)

#### a_drsize (offset 0x1C, 4 bytes)

Size of the **data relocation table** in bytes.

**Details:**
- Contains relocation entries for the data segment
- Each entry is `sizeof(struct relocation_info)` bytes
- Number of data relocations = `a_drsize / sizeof(struct relocation_info)`
- Indicates which addresses in data need fixing up
- Used by linker to resolve references

**Range:** 0 to 2^32-1 bytes

**Example:**
```
a_drsize = 0x0010  (16 bytes = 2 relocation entries at 8 bytes each)
```

## Text Segment

The text segment contains executable machine code.

**Location in File:** Offset 32 (0x20), immediately after header

**Size:** `a_text` bytes

**Contents:**
- ND-500 machine instructions (variable length: 1-10+ bytes per instruction)
- May contain embedded constants
- May contain padding for alignment

**Format:**
- Raw binary machine code
- Little-endian byte order
- Instructions start at offset 0 within segment

**Memory Layout:**
- Loaded at base address of text segment (typically 0)
- Read-only (in NMAGIC/IMAGIC formats)
- Execute permission required

**Example:**
```
Offset  Hex bytes          Disassembly
------  ---------          -----------
0x0000  1a 08 c1 10        W1 := B.16
0x0004  fc 0a c1 18        B := B.24
0x0008  1a 0c c1 14        W1 := B.20
```

## Data Segment

The data segment contains initialized global and static variables.

**Location in File:** Offset `32 + a_text`

**Size:** `a_data` bytes

**Contents:**
- Initialized global variables
- Static variables with initializers
- String literals
- Constant data

**Format:**
- Raw binary data
- Little-endian byte order for multi-byte values
- Layout determined by compiler/assembler

**Memory Layout:**
- Loaded immediately after text segment in memory
- Read-write permission
- Virtual address = text_base + a_text

**Example:**
```
Offset  Hex bytes          Description
------  ---------          -----------
0x0000  48 65 6c 6c        "Hello" string literal (part 1)
0x0004  6f 00 00 00        "o\0" + padding
```

## BSS Segment

The BSS segment is **not stored in the file** but is described by `a_bss`.

**Location in File:** NOT PRESENT

**Location in Memory:** Immediately after data segment

**Size:** `a_bss` bytes

**Contents (in Memory):**
- Uninitialized global variables
- Static variables without initializers
- **All bytes initialized to zero by loader**

**Memory Layout:**
- Virtual address = text_base + a_text + a_data
- Read-write permission
- Must be allocated and zeroed before program starts

**Example:**
```c
// Source code:
int uninitialized_array[256];  // 1024 bytes in BSS

// In a.out header:
a_bss = 0x0400  // 1024 bytes
```

## Relocation Information

Relocation entries describe how to fix up addresses during linking or loading.

### Relocation Entry Structure

```c
struct relocation_info {
    int      r_address;     /* Offset in segment to relocate */
    unsigned r_symbolnum:24,/* Symbol table index or segment number */
             r_pcrel:1,     /* 1 = PC-relative, 0 = absolute */
             r_length:2,    /* 0=byte, 1=word(16-bit), 2=long(32-bit) */
             r_extern:1,    /* 1 = external symbol, 0 = local segment */
             r_pad:4;       /* Padding (unused) */
};
```

**Size:** 8 bytes per entry

### Text Relocation Table

**Location in File:** Offset `32 + a_text + a_data`

**Size:** `a_trsize` bytes

**Purpose:** Fix up addresses in text segment

**Process:**
1. For each entry, read `r_address` in text segment
2. If `r_extern = 1`: Add symbol value from symbol table entry `r_symbolnum`
3. If `r_extern = 0`: Add base address of segment `r_symbolnum` (0=text, 1=data, 2=bss)
4. If `r_pcrel = 1`: Make result relative to PC
5. Write back based on `r_length`

### Data Relocation Table

**Location in File:** Offset `32 + a_text + a_data + a_trsize`

**Size:** `a_drsize` bytes

**Purpose:** Fix up addresses in data segment

**Process:** Same as text relocation, but operates on data segment

**Example Relocation:**
```
r_address = 0x0004        // Fix up 4 bytes into text
r_symbolnum = 5           // Symbol table entry 5
r_pcrel = 0               // Absolute address
r_length = 2              // 32-bit (4 byte) value
r_extern = 1              // External symbol

Action: Read 32-bit value at text+0x0004,
        add symbol[5].n_value,
        write back 32-bit result
```

## Symbol Table

The symbol table contains information about symbols (functions, variables, labels).

### Symbol Table Entry Structure

```c
struct nlist {
    union {
        char    *n_name;    /* Symbol name pointer (in-memory only) */
        long    n_strx;     /* String table offset (in file) */
    } n_un;
    unsigned char n_type;   /* Type and binding */
    char          n_other;  /* Auxiliary info (unused on ND-500) */
    short         n_desc;   /* Description field (used by debugger) */
    unsigned      n_value;  /* Symbol value/address */
    short         n_hash;   /* Hash table index (linker internal) */
};
```

**Size:** 16 bytes per entry

**Location in File:** Offset `N_SYMOFF(hdr)`

**Count:** `a_syms / 16` entries

### n_un.n_strx (bytes 0-3)

Offset into string table where symbol name is stored.

**Value:**
- 0 = no name (rare)
- 4+ = offset from start of string table

**Note:** In file, this is an offset. In memory, loader may replace with pointer.

### n_type (byte 4)

Symbol type and binding attributes (bitfield).

**Type Bits (n_type & N_TYPE):**

| Value | Name | Description |
|-------|------|-------------|
| 0x00 | N_UNDF | Undefined (external reference) |
| 0x02 | N_ABS | Absolute (doesn't relocate) |
| 0x04 | N_TEXT | Defined in text segment |
| 0x06 | N_DATA | Defined in data segment |
| 0x08 | N_BSS | Defined in BSS segment |
| 0x12 | N_COMM | Common symbol (unallocated) |

**Binding Bit:**
- `N_EXT` (0x01): External symbol (visible outside module)

**Debugging Bit:**
- `N_STAB` (0xE0): Debugging symbol (stabs format)

**Examples:**
```
0x04 = N_TEXT                    // Local text symbol
0x05 = N_TEXT | N_EXT            // Global function
0x06 = N_DATA                    // Local data symbol
0x07 = N_DATA | N_EXT            // Global variable
0x00 = N_UNDF                    // Undefined reference
0x01 = N_UNDF | N_EXT            // External undefined
```

### n_other (byte 5)

Auxiliary type information. **Unused on ND-500**, typically 0.

### n_desc (bytes 6-7)

Description field, 16-bit signed integer.

**Usage:**
- For stabs debugging symbols: stab type code
- For normal symbols: usually 0
- Reserved for future use

### n_value (bytes 8-11)

Symbol value, meaning depends on symbol type.

**For Defined Symbols (TEXT/DATA/BSS):**
- Offset within segment
- Example: `n_value = 0x0100` means 256 bytes into text segment

**For Undefined Symbols (UNDF):**
- Size requirement for common symbols
- 0 for normal undefined references

**For Absolute Symbols (ABS):**
- Absolute value (doesn't change with relocation)

### n_hash (bytes 12-13)

Hash table index, used internally by linker. **Not meaningful in file.**

**Example Symbol Table Entry:**
```
Symbol: "main"
  n_strx  = 0x00000004    // String at offset 4
  n_type  = 0x05          // N_TEXT | N_EXT (global function)
  n_other = 0x00          // Unused
  n_desc  = 0x0000        // Not a stab
  n_value = 0x00000000    // At start of text
  n_hash  = 0x0000        // (Internal)
```

## String Table

The string table stores symbol names and other strings.

**Location in File:** Offset `N_STROFF(hdr)`

**Format:**
```
┌──────────────────┐
│  Size (4 bytes)  │  Total size of string table (including this field)
├──────────────────┤
│  (4 empty bytes) │  Offset 4-7: typically unused or null
├──────────────────┤
│  "string1\0"     │  Offset 8+: null-terminated strings
│  "string2\0"     │
│  "string3\0"     │
│  ...             │
└──────────────────┘
```

**Size Field:**
- First 4 bytes = total length of string table (including size field)
- Minimum value: 4 (empty string table)

**String Storage:**
- Null-terminated C strings
- Packed sequentially (no padding)
- Referenced by offset from start of string table
- Offset 0-3 is the size field, not a valid string offset

**Reading Strings:**
```c
// Read string table size
uint32_t strsize;
lseek(fd, N_STROFF(hdr), SEEK_SET);
read(fd, &strsize, 4);

// Allocate and read entire string table
char *strings = malloc(strsize);
lseek(fd, N_STROFF(hdr), SEEK_SET);
read(fd, strings, strsize);

// Access a symbol's name
char *name = strings + symbol.n_un.n_strx;
```

**Example String Table:**
```
Offset  Bytes              Description
------  -----              -----------
0x0000  10 00 00 00        Size = 16 bytes total
0x0004  00 00 00 00        (unused padding)
0x0008  6d 61 69 6e 00    "main\0"
0x000D  66 6f 6f 00       "foo\0"
```

## Loading into Memory

Before a program can execute, the loader must:

### 1. Validate the File

```c
struct exec hdr;
read(fd, &hdr, sizeof(hdr));

// Check magic number
if (N_BADMAG(hdr)) {
    error("Not a valid a.out file");
}
```

### 2. Calculate Memory Requirements

```c
// Total memory needed
size_t text_size = hdr.a_text;
size_t data_size = hdr.a_data;
size_t bss_size = hdr.a_bss;
size_t total = text_size + data_size + bss_size;

// Allocate memory (example addresses)
void *text_base = 0x00000000;  // Text at address 0
void *data_base = text_base + text_size;
void *bss_base = data_base + data_size;
```

### 3. Load Text Segment

```c
// Read text from file into memory
lseek(fd, N_TXTOFF(hdr), SEEK_SET);
read(fd, text_base, hdr.a_text);

// Set permissions: read + execute (no write)
mprotect(text_base, text_size, PROT_READ | PROT_EXEC);
```

### 4. Load Data Segment

```c
// Read data from file into memory
lseek(fd, N_TXTOFF(hdr) + hdr.a_text, SEEK_SET);
read(fd, data_base, hdr.a_data);

// Set permissions: read + write (no execute)
mprotect(data_base, data_size, PROT_READ | PROT_WRITE);
```

### 5. Initialize BSS Segment

```c
// Zero out BSS (uninitialized data)
memset(bss_base, 0, bss_size);

// Set permissions: read + write
mprotect(bss_base, bss_size, PROT_READ | PROT_WRITE);
```

### 6. Process Relocations (if needed)

For dynamically linked or position-independent code:

```c
// Read text relocations
struct relocation_info *text_relocs = malloc(hdr.a_trsize);
lseek(fd, N_TXTOFF(hdr) + hdr.a_text + hdr.a_data, SEEK_SET);
read(fd, text_relocs, hdr.a_trsize);

// Apply each text relocation
int nreloc = hdr.a_trsize / sizeof(struct relocation_info);
for (int i = 0; i < nreloc; i++) {
    apply_relocation(&text_relocs[i], text_base, symbols, text_base, data_base, bss_base);
}

// Same for data relocations...
```

### 7. Set Up Stack and Registers

```c
// Allocate stack (example: 1MB)
void *stack_base = allocate_stack(1024*1024);
void *stack_pointer = stack_base + (1024*1024);  // Grows down

// Initialize CPU registers
set_register(PC, hdr.a_entry);      // Program counter to entry point
set_register(SP, stack_pointer);     // Stack pointer to top of stack
set_register(B, data_base);          // Base register for local variables
```

### 8. Transfer Control

```c
// Jump to entry point
jump_to(hdr.a_entry);
```

### Memory Map After Loading

```
Address Range            Segment    Permissions  Size
─────────────────────────────────────────────────────────
0x00000000 - 0x000XXXXX  Text       R-X          a_text
0x000XXXXX - 0x000YYYYY  Data       RW-          a_data
0x000YYYYY - 0x000ZZZZZ  BSS        RW-          a_bss
0x7FFF0000 - 0x80000000  Stack      RW-          1MB (grows down)
```

## Emulator Implementation Guide

This section provides detailed guidance for implementing an ND-500 emulator that can load and execute a.out files.

### Detecting File Type: Object File vs Executable

**Before loading**, the emulator MUST determine if the file is an object file or executable.

#### Quick Detection Method

```c
enum FileType {
    FILE_TYPE_OBJECT,
    FILE_TYPE_EXECUTABLE,
    FILE_TYPE_UNKNOWN
};

enum FileType detect_file_type(struct exec *hdr) {
    // PRIMARY: Check magic number
    if (hdr->a_magic == 0x0109) {  // IMAGIC
        return FILE_TYPE_OBJECT;
    }
    
    if (hdr->a_magic == 0x010b || hdr->a_magic == 0x0108) {  // ZMAGIC or NMAGIC
        return FILE_TYPE_EXECUTABLE;
    }
    
    // SECONDARY: Check for relocations (object files have them)
    if (hdr->a_trsize > 0 || hdr->a_drsize > 0) {
        return FILE_TYPE_OBJECT;
    }
    
    return FILE_TYPE_UNKNOWN;
}
```

#### Why This Matters for Emulators

| Property | Object File (.o) | Executable | Emulator Action |
|----------|------------------|------------|-----------------|
| **Can Execute** | ❌ No | ✅ Yes | Reject object files |
| **Has Relocations** | ✅ Yes | ❌ No | Must process relocations |
| **Entry Point** | Placeholder (0x4) | Real address | Use for PC initialization |
| **Undefined Symbols** | ✅ Present | ❌ Absent | Cannot run if present |

**CRITICAL:** If emulator detects an object file, it MUST either:
1. Reject it with error: "Cannot execute object file - link first"
2. Perform linking internally (complex, not recommended)

### Emulator Memory Layout

The emulator must set up a virtual address space for the ND-500 program.

#### Recommended Memory Map

```
Address Range           Segment      Access    Purpose
──────────────────────────────────────────────────────────────
0x00000000 - 0x00000FFF Reserved     ---       Null pointer trap
0x00001000 - text_end   Text         R-X       Code (.text)
text_end   - data_end   Data         RW-       Initialized data (.data)
data_end   - bss_end    BSS          RW-       Uninitialized data (.bss)
bss_end    - heap_end   Heap         RW-       Dynamic allocation
...
0x7FFF0000 - 0x7FFFFFFF Stack        RW-       Call stack (grows down)
0x80000000 - 0xFFFFFFFF Reserved     ---       Memory-mapped I/O (future)
```

**Key Decisions:**

1. **Text Base Address:** Typically `0x1000` (4KB) to trap null pointers
2. **Stack Location:** High memory (`0x7FFF0000+`) growing downward
3. **Heap:** Between BSS and stack, managed by `malloc()`

#### Calculating Segment Boundaries

```c
typedef struct {
    uint32_t text_base;
    uint32_t text_size;
    uint32_t text_end;
    
    uint32_t data_base;
    uint32_t data_size;
    uint32_t data_end;
    
    uint32_t bss_base;
    uint32_t bss_size;
    uint32_t bss_end;
    
    uint32_t heap_base;
    uint32_t heap_current;
    
    uint32_t stack_base;
    uint32_t stack_top;
    
    uint32_t entry_point;
} MemoryLayout;

MemoryLayout calculate_memory_layout(struct exec *hdr) {
    MemoryLayout layout = {0};
    
    // Text segment: starts at 4KB
    layout.text_base = 0x00001000;
    layout.text_size = hdr->a_text;
    layout.text_end = layout.text_base + layout.text_size;
    
    // Data segment: immediately after text
    layout.data_base = layout.text_end;
    layout.data_size = hdr->a_data;
    layout.data_end = layout.data_base + layout.data_size;
    
    // BSS segment: immediately after data
    layout.bss_base = layout.data_end;
    layout.bss_size = hdr->a_bss;
    layout.bss_end = layout.bss_base + layout.bss_size;
    
    // Heap: starts after BSS (initially empty)
    layout.heap_base = layout.bss_end;
    layout.heap_current = layout.heap_base;
    
    // Stack: 1MB at high memory, grows down
    layout.stack_base = 0x7FFF0000;
    layout.stack_top = layout.stack_base + (1024 * 1024);  // 1MB
    
    // Entry point: base + offset from header
    layout.entry_point = layout.text_base + hdr->a_entry;
    
    return layout;
}
```

### Step-by-Step Loading Process

#### Step 1: Validate File

```c
bool validate_aout_file(int fd, struct exec *hdr) {
    // Read header
    if (read(fd, hdr, sizeof(*hdr)) != sizeof(*hdr)) {
        fprintf(stderr, "Error: Cannot read a.out header\n");
        return false;
    }
    
    // Check magic number
    if (N_BADMAG(*hdr)) {
        fprintf(stderr, "Error: Invalid magic number 0x%04x\n", hdr->a_magic);
        return false;
    }
    
    // Detect file type
    enum FileType type = detect_file_type(hdr);
    
    if (type == FILE_TYPE_OBJECT) {
        fprintf(stderr, "Error: Cannot execute object file\n");
        fprintf(stderr, "       This file has unresolved relocations\n");
        fprintf(stderr, "       Link it first: nd500-ld file.o -o executable\n");
        return false;
    }
    
    if (type == FILE_TYPE_UNKNOWN) {
        fprintf(stderr, "Error: Unknown file type\n");
        return false;
    }
    
    // Sanity check sizes
    if (hdr->a_text == 0) {
        fprintf(stderr, "Error: Empty text segment\n");
        return false;
    }
    
    if (hdr->a_text > 16*1024*1024) {  // 16MB limit
        fprintf(stderr, "Error: Text segment too large (%u bytes)\n", hdr->a_text);
        return false;
    }
    
    // Check entry point is within text segment
    if (hdr->a_entry >= hdr->a_text) {
        fprintf(stderr, "Warning: Entry point 0x%x outside text segment (size 0x%x)\n",
                hdr->a_entry, hdr->a_text);
        // Don't fail - some files use 0 entry point
    }
    
    printf("✓ Valid executable file (magic 0x%04x)\n", hdr->a_magic);
    printf("  Text: %u bytes, Data: %u bytes, BSS: %u bytes\n",
           hdr->a_text, hdr->a_data, hdr->a_bss);
    
    return true;
}
```

#### Step 2: Allocate Memory

```c
typedef struct {
    uint8_t *memory;        // Base of all memory
    size_t memory_size;     // Total allocated
    MemoryLayout layout;    // Segment boundaries
} EmulatorMemory;

EmulatorMemory *allocate_memory(struct exec *hdr) {
    EmulatorMemory *mem = calloc(1, sizeof(EmulatorMemory));
    if (!mem) return NULL;
    
    // Calculate layout
    mem->layout = calculate_memory_layout(hdr);
    
    // Allocate memory: 128MB virtual address space
    mem->memory_size = 128 * 1024 * 1024;
    mem->memory = calloc(mem->memory_size, 1);
    
    if (!mem->memory) {
        free(mem);
        return NULL;
    }
    
    printf("✓ Allocated %zu MB virtual memory\n", mem->memory_size / (1024*1024));
    
    return mem;
}
```

#### Step 3: Load Text Segment

```c
bool load_text_segment(int fd, struct exec *hdr, EmulatorMemory *mem) {
    uint32_t text_addr = mem->layout.text_base;
    uint32_t text_size = hdr->a_text;
    
    // Seek to text in file
    lseek(fd, N_TXTOFF(*hdr), SEEK_SET);
    
    // Read directly into emulator memory
    ssize_t bytes_read = read(fd, &mem->memory[text_addr], text_size);
    
    if (bytes_read != text_size) {
        fprintf(stderr, "Error: Failed to read text segment\n");
        fprintf(stderr, "       Expected %u bytes, got %zd\n", text_size, bytes_read);
        return false;
    }
    
    printf("✓ Loaded text segment: 0x%08x - 0x%08x (%u bytes)\n",
           text_addr, text_addr + text_size, text_size);
    
    // Mark as executable (for debugging/protection)
    // In a real emulator, you'd track page permissions
    
    return true;
}
```

#### Step 4: Load Data Segment

```c
bool load_data_segment(int fd, struct exec *hdr, EmulatorMemory *mem) {
    uint32_t data_addr = mem->layout.data_base;
    uint32_t data_size = hdr->a_data;
    
    if (data_size == 0) {
        printf("  (no data segment)\n");
        return true;
    }
    
    // Seek to data in file (immediately after text)
    lseek(fd, N_TXTOFF(*hdr) + hdr->a_text, SEEK_SET);
    
    // Read directly into emulator memory
    ssize_t bytes_read = read(fd, &mem->memory[data_addr], data_size);
    
    if (bytes_read != data_size) {
        fprintf(stderr, "Error: Failed to read data segment\n");
        return false;
    }
    
    printf("✓ Loaded data segment: 0x%08x - 0x%08x (%u bytes)\n",
           data_addr, data_addr + data_size, data_size);
    
    return true;
}
```

#### Step 5: Initialize BSS Segment

**CRITICAL:** BSS is NOT stored in the file. The emulator MUST zero it.

```c
void initialize_bss_segment(EmulatorMemory *mem) {
    uint32_t bss_addr = mem->layout.bss_base;
    uint32_t bss_size = mem->layout.bss_size;
    
    if (bss_size == 0) {
        printf("  (no BSS segment)\n");
        return;
    }
    
    // Zero out BSS region
    // (calloc already did this, but be explicit for clarity)
    memset(&mem->memory[bss_addr], 0, bss_size);
    
    printf("✓ Initialized BSS segment: 0x%08x - 0x%08x (%u bytes, zeroed)\n",
           bss_addr, bss_addr + bss_size, bss_size);
}
```

#### Step 6: Initialize Stack

```c
void initialize_stack(EmulatorMemory *mem) {
    uint32_t stack_base = mem->layout.stack_base;
    uint32_t stack_size = 1024 * 1024;  // 1MB
    
    // Zero out stack region
    memset(&mem->memory[stack_base], 0, stack_size);
    
    printf("✓ Initialized stack: 0x%08x - 0x%08x (%u KB, grows down)\n",
           stack_base, stack_base + stack_size, stack_size / 1024);
}
```

#### Step 7: Initialize CPU Registers

```c
typedef struct {
    // Program Counter
    uint32_t P;
    
    // Stack Pointer (grows downward)
    uint32_t SP;
    
    // Base register (for local variables)
    uint32_t B;
    
    // Record register (for data structures)
    uint32_t R;
    
    // Level register (for nested procedures)
    uint32_t L;
    
    // Integer registers (I1-I4)
    uint32_t I[4];
    
    // Float registers (A1-A4, single precision)
    float A[4];
    
    // Double registers (E1-E4, double precision)
    double E[4];
    
    // Status register
    uint64_t ST;
    
    // ... other registers ...
} ND500_CPU;

void initialize_cpu_registers(ND500_CPU *cpu, EmulatorMemory *mem) {
    // Zero all registers
    memset(cpu, 0, sizeof(*cpu));
    
    // Set Program Counter to entry point
    cpu->P = mem->layout.entry_point;
    
    // Set Stack Pointer to top of stack (grows downward)
    cpu->SP = mem->layout.stack_top;
    
    // Set Base register to stack top (for local variables)
    cpu->B = cpu->SP;
    
    // Set Level to 0 (no nested procedures yet)
    cpu->L = 0;
    
    // Set Record register to 0
    cpu->R = 0;
    
    printf("✓ Initialized CPU registers:\n");
    printf("  P  (PC)    = 0x%08x (entry point)\n", cpu->P);
    printf("  SP         = 0x%08x (stack top)\n", cpu->SP);
    printf("  B          = 0x%08x (base)\n", cpu->B);
    printf("  L          = 0x%08x (level)\n", cpu->L);
}
```

### Complete Loading Function

```c
typedef struct {
    EmulatorMemory *memory;
    ND500_CPU cpu;
    struct exec header;
} ND500_Emulator;

ND500_Emulator *load_executable(const char *filename) {
    int fd;
    struct exec hdr;
    ND500_Emulator *emu = NULL;
    
    printf("═══════════════════════════════════════════════════════\n");
    printf("Loading ND-500 Executable: %s\n", filename);
    printf("═══════════════════════════════════════════════════════\n\n");
    
    // Open file
    fd = open(filename, O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "Error: Cannot open '%s': %s\n", filename, strerror(errno));
        return NULL;
    }
    
    // Step 1: Validate file
    if (!validate_aout_file(fd, &hdr)) {
        close(fd);
        return NULL;
    }
    printf("\n");
    
    // Allocate emulator structure
    emu = calloc(1, sizeof(ND500_Emulator));
    if (!emu) {
        close(fd);
        return NULL;
    }
    
    memcpy(&emu->header, &hdr, sizeof(hdr));
    
    // Step 2: Allocate memory
    emu->memory = allocate_memory(&hdr);
    if (!emu->memory) {
        free(emu);
        close(fd);
        return NULL;
    }
    printf("\n");
    
    // Step 3: Load text segment
    if (!load_text_segment(fd, &hdr, emu->memory)) {
        free(emu->memory->memory);
        free(emu->memory);
        free(emu);
        close(fd);
        return NULL;
    }
    
    // Step 4: Load data segment
    if (!load_data_segment(fd, &hdr, emu->memory)) {
        free(emu->memory->memory);
        free(emu->memory);
        free(emu);
        close(fd);
        return NULL;
    }
    
    // Step 5: Initialize BSS segment
    initialize_bss_segment(emu->memory);
    
    // Step 6: Initialize stack
    initialize_stack(emu->memory);
    printf("\n");
    
    // Step 7: Initialize CPU registers
    initialize_cpu_registers(&emu->cpu, emu->memory);
    printf("\n");
    
    close(fd);
    
    printf("═══════════════════════════════════════════════════════\n");
    printf("✓ Executable loaded successfully!\n");
    printf("═══════════════════════════════════════════════════════\n\n");
    printf("Ready to execute at 0x%08x\n\n", emu->cpu.P);
    
    return emu;
}
```

### Memory Access Functions

The emulator needs safe memory access with bounds checking:

```c
// Read 8-bit value from memory
uint8_t mem_read_byte(EmulatorMemory *mem, uint32_t addr) {
    if (addr >= mem->memory_size) {
        fprintf(stderr, "TRAP: Memory read out of bounds: 0x%08x\n", addr);
        exit(1);
    }
    return mem->memory[addr];
}

// Write 8-bit value to memory
void mem_write_byte(EmulatorMemory *mem, uint32_t addr, uint8_t value) {
    if (addr >= mem->memory_size) {
        fprintf(stderr, "TRAP: Memory write out of bounds: 0x%08x\n", addr);
        exit(1);
    }
    
    // Check if writing to text segment (should be read-only)
    if (addr >= mem->layout.text_base && addr < mem->layout.text_end) {
        fprintf(stderr, "TRAP: Write to read-only text segment: 0x%08x\n", addr);
        exit(1);
    }
    
    mem->memory[addr] = value;
}

// Read 32-bit word (little-endian)
uint32_t mem_read_word(EmulatorMemory *mem, uint32_t addr) {
    uint32_t value = 0;
    value |= mem_read_byte(mem, addr + 0);
    value |= mem_read_byte(mem, addr + 1) << 8;
    value |= mem_read_byte(mem, addr + 2) << 16;
    value |= mem_read_byte(mem, addr + 3) << 24;
    return value;
}

// Write 32-bit word (little-endian)
void mem_write_word(EmulatorMemory *mem, uint32_t addr, uint32_t value) {
    mem_write_byte(mem, addr + 0, (value >> 0) & 0xFF);
    mem_write_byte(mem, addr + 1, (value >> 8) & 0xFF);
    mem_write_byte(mem, addr + 2, (value >> 16) & 0xFF);
    mem_write_byte(mem, addr + 3, (value >> 24) & 0xFF);
}
```

### Execution Loop

```c
void run_emulator(ND500_Emulator *emu) {
    uint64_t instruction_count = 0;
    bool running = true;
    
    printf("Starting execution...\n\n");
    
    while (running) {
        // Fetch instruction at PC
        uint32_t pc = emu->cpu.P;
        
        // Check if PC is in valid text segment
        if (pc < emu->memory->layout.text_base || 
            pc >= emu->memory->layout.text_end) {
            fprintf(stderr, "\nTRAP: PC out of bounds: 0x%08x\n", pc);
            fprintf(stderr, "      Valid range: 0x%08x - 0x%08x\n",
                    emu->memory->layout.text_base, 
                    emu->memory->layout.text_end);
            break;
        }
        
        // Fetch and decode instruction
        // (Your instruction decoder here)
        FetchedInstruction instr = fetch_and_decode(emu);
        
        // Execute instruction
        running = execute_instruction(emu, &instr);
        
        instruction_count++;
        
        // Optional: Print every N instructions for debugging
        if ((instruction_count % 10000) == 0) {
            printf("Executed %lu instructions, PC=0x%08x\n", 
                   instruction_count, emu->cpu.P);
        }
    }
    
    printf("\nExecution stopped after %lu instructions\n", instruction_count);
    printf("Final PC: 0x%08x\n", emu->cpu.P);
}
```

### What the Operating System Normally Does

When NDIX-C loads an executable, it performs these steps:

1. **File Validation**
   - Check magic number
   - Verify file permissions (executable bit)
   - Check if user has permission to execute

2. **Process Creation**
   - Allocate process control block (PCB)
   - Assign process ID (PID)
   - Set up process state (RUNNING/READY)

3. **Memory Allocation**
   - Reserve virtual address space
   - Allocate physical pages for text/data/BSS
   - Set up page tables (if MMU enabled)
   - Configure memory protection:
     - Text: Read + Execute
     - Data: Read + Write
     - BSS: Read + Write
     - Stack: Read + Write

4. **Segment Loading**
   - Load text from file to memory
   - Load data from file to memory
   - Zero BSS in memory
   - Allocate and initialize stack

5. **CPU State Initialization**
   - Set PC to entry point (a_entry)
   - Set SP to top of stack
   - Set up base pointer (B register)
   - Clear all other registers
   - Initialize status register

6. **Process Environment**
   - Set up argc/argv (command-line arguments)
   - Set up environment variables
   - Set up standard file descriptors (stdin, stdout, stderr)
   - Initialize signal handlers

7. **Transfer Control**
   - Switch CPU to user mode
   - Jump to entry point
   - Process now runs independently

**For an emulator, you must replicate steps 3, 4, and 5.** Steps 1-2 and 6-7 are OS-specific and not needed for basic execution.

### Handling Special Cases

#### Case 1: No Entry Point (a_entry = 0)

```c
if (hdr.a_entry == 0) {
    // Start at beginning of text segment
    emu->cpu.P = emu->memory->layout.text_base;
    printf("Note: Entry point is 0, starting at text base\n");
}
```

#### Case 2: Large BSS Segment

```c
if (hdr.a_bss > 100*1024*1024) {  // > 100MB
    fprintf(stderr, "Warning: Very large BSS segment (%u MB)\n",
            hdr.a_bss / (1024*1024));
    fprintf(stderr, "         This may indicate file corruption\n");
    // Optionally refuse to load
}
```

#### Case 3: Symbols Present

```c
if (hdr.a_syms > 0) {
    printf("File has symbol table (%u bytes)\n", hdr.a_syms);
    // Optionally load symbols for debugging
    load_symbols(fd, &hdr, emu);
}
```

### Summary: Emulator Loading Checklist

✅ **Before Loading:**
1. Validate file header
2. Check magic number (reject object files!)
3. Verify segment sizes are reasonable

✅ **During Loading:**
1. Allocate virtual memory (128MB recommended)
2. Calculate segment boundaries
3. Load text segment to memory[text_base]
4. Load data segment to memory[data_base]
5. **ZERO BSS segment** (critical!)
6. Initialize stack region
7. Set PC = text_base + a_entry
8. Set SP = stack_top
9. Set B = SP
10. Clear all other registers

✅ **Ready to Execute:**
1. PC points to first instruction
2. Stack is allocated and SP is set
3. Memory is properly initialized
4. All registers are in known state

**IMPORTANT:** Never execute object files. Always check `a_magic` first!

## Complete Loading Example

Here's a complete example of loading and executing an a.out file:

```c
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "nd500/a.out.h"

void *load_aout(const char *filename) {
    int fd;
    struct exec hdr;
    void *text, *data, *bss;
    
    // Open file
    fd = open(filename, O_RDONLY);
    if (fd < 0) return NULL;
    
    // Read header
    if (read(fd, &hdr, sizeof(hdr)) != sizeof(hdr)) {
        close(fd);
        return NULL;
    }
    
    // Validate magic
    if (N_BADMAG(hdr)) {
        close(fd);
        return NULL;
    }
    
    // Allocate memory for all segments
    size_t total = hdr.a_text + hdr.a_data + hdr.a_bss;
    void *base = mmap(NULL, total, PROT_READ | PROT_WRITE | PROT_EXEC,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (base == MAP_FAILED) {
        close(fd);
        return NULL;
    }
    
    text = base;
    data = (char *)base + hdr.a_text;
    bss = (char *)data + hdr.a_data;
    
    // Load text
    lseek(fd, N_TXTOFF(hdr), SEEK_SET);
    read(fd, text, hdr.a_text);
    
    // Load data
    read(fd, data, hdr.a_data);
    
    // Zero BSS
    memset(bss, 0, hdr.a_bss);
    
    close(fd);
    
    // Return entry point
    return (char *)text + hdr.a_entry;
}
```

## Examining a.out Files with nd500-dump

The `nd500-dump` tool can display all parts of an a.out file:

### View Header
```bash
nd500-dump -h file.o
```

Output shows:
- Magic number and format
- Segment sizes (text, data, BSS)
- Entry point
- Relocation table sizes
- File layout with offsets

### View Symbol Table
```bash
nd500-dump -s file.o
```

Output shows:
- Symbol name
- Type (TEXT, DATA, BSS, UNDF, etc.)
- Value (address or size)
- Binding (local vs. external)

### View Relocations
```bash
nd500-dump -r file.o
```

Output shows:
- Address to relocate
- Symbol or segment reference
- Relocation type (absolute/PC-relative)
- Size (byte/word/long)

### View String Table
```bash
nd500-dump -t file.o
```

Output shows:
- String table size
- All strings with offsets

### View Hex Dump of Code/Data
```bash
nd500-dump -x file.o
```

Output shows:
- Text section in hexadecimal with ASCII
- Data section in hexadecimal with ASCII
- Addresses for each line

### View Everything
```bash
nd500-dump -a file.o    # All metadata (header, symbols, relocs, strings)
nd500-dump -ax file.o   # All metadata plus hex dumps
```

## Differences from Standard UNIX a.out

The ND-500 a.out format has these differences from standard UNIX:

1. **Byte Order:** Little-endian (ND-500) vs. typically big-endian (early UNIX)

2. **Magic Numbers:** Uses IMAGIC (0411) as the standard, not OMAGIC

3. **Symbol Structure:** Includes `n_hash` field for linker optimization

4. **Relocation Format:** Packed bitfield structure (8 bytes per entry)

5. **Text Offset:** Always `sizeof(struct exec)`, not page-aligned

6. **No Shared Libraries:** NDIX-C doesn't support shared libraries

7. **No Demand Paging:** ZMAGIC rarely used; entire program loaded at once

## Tools Using a.out Format

| Tool | Purpose | Creates | Reads |
|------|---------|---------|-------|
| `nd500-as` | Assembler | Object files (.o) | - |
| `nd500-ld` | Linker | Executables | Object files, libraries |
| `nd500-dump` | Inspector | - | Object files, executables |
| `nd500-dis` | Disassembler | - | Object files, executables |
| `ar` | Archiver | Libraries (.a) | Object files |
| Loader | OS loader | - | Executables |

## Summary

The ND-500 a.out format is a well-structured, traditional executable format that:

- Uses a fixed 32-byte header with 8 fields
- Stores code (text), initialized data, and describes uninitialized data (BSS)
- Includes complete relocation information for linking
- Maintains symbol and string tables for debugging and linking
- Is little-endian, 32-bit architecture
- Loads sequentially: header → text → data → (BSS zeroed in memory)

The format is simple, efficient, and provides all information needed for:
- Assembling source code to object files
- Linking multiple object files into executables
- Loading executables into memory
- Debugging with symbolic information
- Disassembling machine code back to assembly

## Symbol Table Usage in Disassembly and Debugging

This section explains how to use the symbol table for enhanced disassembly output, showing function names, variable references, and unresolved externals.

### Why Use Symbols in Disassembly?

**Without symbols:**
```
00000000: B8 CF 60 00 00 00             ents         $96
00000006: 4A 44                         w stz        b.16
...
000000101: C3 00 00 00 00 00 80          call         $0,$0,r.0
```

**With symbols:**
```
_main:
00000000: B8 CF 60 00 00 00             ents         $96
00000006: 4A 44                         w stz        b.16
...
000000101: C3 00 00 00 00 00 80          call         $0,$0,r.0  ; _write (UNRESOLVED)
```

**Benefits:**
- ✅ Shows function entry points (easier to navigate)
- ✅ Identifies branch targets by name
- ✅ Shows variable references
- ✅ Highlights unresolved externals
- ✅ Makes code structure clear

---

### Reading the Symbol Table for Disassembly

#### Step 1: Load All Symbols (Preserving File Order)

```c
typedef struct {
    char *name;
    uint32_t value;
    uint8_t type;
} Symbol;

Symbol *all_symbols = NULL;
int all_symbol_count = 0;

int read_all_symbols(int fd, struct exec *hdr) {
    if (hdr->a_syms == 0) return 0;
    
    int nsyms = hdr->a_syms / sizeof(struct nlist);
    struct nlist *nlist_table = malloc(hdr->a_syms);
    
    /* Read symbol table */
    lseek(fd, N_SYMOFF(*hdr), SEEK_SET);
    read(fd, nlist_table, hdr->a_syms);
    
    /* Read string table */
    uint32_t str_size;
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    read(fd, &str_size, sizeof(str_size));
    
    char *string_table = malloc(str_size);
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    read(fd, string_table, str_size);
    
    /* Build symbol array (IN FILE ORDER - important for relocations!) */
    all_symbols = malloc(nsyms * sizeof(Symbol));
    all_symbol_count = nsyms;
    
    for (int i = 0; i < nsyms; i++) {
        /* Get symbol name from string table */
        char *name = NULL;
        if (nlist_table[i].n_un.n_strx > 0 && 
            nlist_table[i].n_un.n_strx < str_size) {
            name = strdup(string_table + nlist_table[i].n_un.n_strx);
        }
        
        all_symbols[i].name = name;
        all_symbols[i].value = nlist_table[i].n_value;
        all_symbols[i].type = nlist_table[i].n_type;
    }
    
    free(nlist_table);
    free(string_table);
    
    return all_symbol_count;
}
```

**Key Points:**
- Read symbols in FILE ORDER (not sorted by address)
- File order matters for relocation table lookups
- Symbol index in relocations matches file position

---

### Finding Symbols by Address

For showing labels at code addresses:

```c
Symbol *find_symbol_by_address(uint32_t address) {
    for (int i = 0; i < all_symbol_count; i++) {
        /* Only match defined symbols (not UNDF) */
        if ((all_symbols[i].type & N_TYPE) != N_UNDF && 
            all_symbols[i].value == address) {
            return &all_symbols[i];
        }
    }
    return NULL;
}
```

**Usage in disassembly loop:**
```c
for (uint32_t offset = 0; offset < text_size; offset += instr_len) {
    /* Check for symbol at this address */
    Symbol *sym = find_symbol_by_address(offset);
    if (sym && sym->name) {
        printf("%s:\n", sym->name);  /* Print label */
    }
    
    /* Disassemble instruction */
    disassemble_instruction(code, offset);
}
```

**Example Output:**
```
_main:
    ents         $96
    w stz        b.16

_add:
    w1 :=        b.20
    w1 +         b.24
```

---

### Reading Relocations for Symbol References

Relocations tell us which instructions reference which symbols:

```c
typedef struct {
    uint32_t address;      /* Address in text being relocated */
    int symbol_index;      /* Index into symbol table */
    char *symbol_name;     /* Symbol name */
    uint8_t is_undefined;  /* 1 if UNDF external */
} Relocation;

Relocation *relocations = NULL;
int reloc_count = 0;

int read_relocations(int fd, struct exec *hdr) {
    if (hdr->a_trsize == 0) return 0;
    
    int nrelocs = hdr->a_trsize / sizeof(struct relocation_info);
    struct relocation_info *reloc_table = malloc(hdr->a_trsize);
    
    /* Read text relocations */
    lseek(fd, N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data, SEEK_SET);
    read(fd, reloc_table, hdr->a_trsize);
    
    /* Build relocation array */
    relocations = malloc(nrelocs * sizeof(Relocation));
    
    for (int i = 0; i < nrelocs; i++) {
        relocations[i].address = reloc_table[i].r_address;
        
        /* If external symbol, get name */
        if (reloc_table[i].r_extern) {
            int sym_idx = reloc_table[i].r_symbolnum;
            
            if (sym_idx >= 0 && sym_idx < all_symbol_count) {
                relocations[i].symbol_name = all_symbols[sym_idx].name;
                
                /* Check if undefined */
                int type = all_symbols[sym_idx].type & N_TYPE;
                relocations[i].is_undefined = (type == N_UNDF);
            }
        }
    }
    
    reloc_count = nrelocs;
    free(reloc_table);
    
    return reloc_count;
}
```

---

### Showing Unresolved Externals in Disassembly

#### Header Display

Show undefined externals in the file header:

```c
/* After reading symbols, count undefined externals */
int undefined_count = 0;
for (int i = 0; i < all_symbol_count; i++) {
    if ((all_symbols[i].type & N_TYPE) == N_UNDF && 
        (all_symbols[i].type & N_EXT)) {
        undefined_count++;
    }
}

/* Display in header */
if (undefined_count > 0) {
    printf(";\n");
    printf("; Unresolved Externals: %d\n", undefined_count);
    
    for (int i = 0; i < all_symbol_count; i++) {
        if ((all_symbols[i].type & N_TYPE) == N_UNDF && 
            (all_symbols[i].type & N_EXT)) {
            printf(";   - %s\n", all_symbols[i].name);
        }
    }
}
```

**Example Output:**
```
; ═══════════════════════════════════════════════════════════════
; File: math.o
; File Type:    OBJECT FILE (needs linking)
;
; Unresolved Externals: 1
;   - _write
;
; Text size:    264 bytes
; ═══════════════════════════════════════════════════════════════
```

#### Inline Comments for Unresolved References

Show which instructions reference unresolved symbols:

```c
/* Find relocation at address */
Relocation *find_relocation_at_address(uint32_t address) {
    for (int i = 0; i < reloc_count; i++) {
        if (relocations[i].address == address) {
            return &relocations[i];
        }
    }
    return NULL;
}

/* In disassemble_instruction(), after printing operands: */
char reloc_comment[128] = "";

/* Check for relocations in this instruction's range */
for (uint32_t addr = instr_start; addr < instr_end; addr++) {
    Relocation *reloc = find_relocation_at_address(addr);
    
    if (reloc && reloc->symbol_name) {
        if (reloc->is_undefined) {
            sprintf(reloc_comment, "  ; %s (UNRESOLVED)", reloc->symbol_name);
        } else {
            sprintf(reloc_comment, "  ; -> %s", reloc->symbol_name);
        }
        break;
    }
}

/* Print instruction with comment */
printf("%-12s %s%s\n", mnemonic, operands, reloc_comment);
```

**Example Output:**
```
000000101: C3 00 00 00 00 00 80          call         $0,$0,r.0  ; _write (UNRESOLVED)
00000027:  1A 0C 45                      w move       data,b.20  ; -> message
```

---

### Resolving Branch Targets to Symbols

For branch/jump instructions, show target symbol names:

```c
/* For CALL, GO, IF*GO, JUMP, LOOP instructions */
if (is_branch_instruction(mnemonic)) {
    /* Calculate target address */
    uint32_t target = current_address + displacement;
    
    /* Look up symbol at target */
    Symbol *target_sym = find_symbol_by_address(target);
    
    if (target_sym && target_sym->name) {
        /* Show symbol name with displacement */
        sprintf(operand, "%s  ; $%d", target_sym->name, displacement);
    } else {
        /* Just show displacement */
        sprintf(operand, "$%d", displacement);
    }
}
```

**Example Output:**
```
; Branch to local label
00000024: C7 14 00                      if><go       L1  ; $20

; Branch to function
00000033: C2 5B 00 00 00                go           _error_handler  ; $91

; Call to function
000000CD: C3 7C 00 00 00 1A 02          call         _printf,$26,$2  ; -> _printf
```

---

### Symbol Types and Their Uses

| Symbol Type | n_type | Use in Disassembly | Example |
|-------------|--------|-------------------|---------|
| **TEXT** | 0x04 or 0x05 | Function labels | `_main:`, `_add:` |
| **DATA** | 0x06 or 0x07 | Variable references | `; -> message` |
| **BSS** | 0x08 or 0x09 | Variable references | `; -> buffer` |
| **UNDF\|EXT** | 0x01 | Unresolved externals | `; _write (UNRESOLVED)` |

#### TEXT Symbols (Functions/Code Labels)

```c
/* Display as labels at their addresses */
if ((sym->type & N_TYPE) == N_TEXT) {
    printf("%s:\n", sym->name);
}
```

**Example:**
```asm
_main:
    ents         $96
    ...

_add:
    w1 :=        b.20
    ...
```

#### DATA Symbols (Global Variables)

```c
/* Show in comments when referenced */
if ((sym->type & N_TYPE) == N_DATA) {
    printf("...  ; -> %s (data)\n", sym->name);
}
```

**Example:**
```asm
w1 :=        $0x2000  ; -> global_counter (data)
```

#### UNDF Symbols (Unresolved Externals)

```c
/* Show as unresolved in comments */
if ((sym->type & N_TYPE) == N_UNDF && (sym->type & N_EXT)) {
    printf("...  ; %s (UNRESOLVED)\n", sym->name);
}
```

**Example:**
```asm
call         $0,$0,r.0  ; _write (UNRESOLVED)
call         $0,$0,r.0  ; _printf (UNRESOLVED)
```

---

### Complete Disassembler Implementation

Here's how `nd500-dis` implements full symbol support:

```c
void disassemble_with_symbols(int fd, struct exec *hdr, uint8_t *code, size_t code_size) {
    /* 1. Read symbol table (in file order) */
    read_all_symbols(fd, hdr);
    
    /* 2. Read relocation table */
    read_relocations(fd, hdr);
    
    /* 3. Display header with unresolved externals */
    print_header_with_symbols(hdr);
    
    /* 4. Disassemble with symbol annotations */
    for (size_t offset = 0; offset < code_size; ) {
        /* Check for symbol label at this address */
        Symbol *sym = find_symbol_by_address(offset);
        if (sym && (sym->type & N_TYPE) == N_TEXT) {
            printf("%s:\n", sym->name);
        }
        
        /* Disassemble instruction */
        size_t start = offset;
        FetchedInstruction instr = decode_instruction(code, &offset);
        
        /* Check for relocations in this instruction */
        for (size_t addr = start; addr < offset; addr++) {
            Relocation *reloc = find_relocation_at_address(addr);
            if (reloc && reloc->symbol_name) {
                if (reloc->is_undefined) {
                    add_comment("  ; %s (UNRESOLVED)", reloc->symbol_name);
                } else {
                    add_comment("  ; -> %s", reloc->symbol_name);
                }
                break;
            }
        }
        
        /* Print instruction with comments */
        print_instruction(&instr);
    }
}
```

---

### Handling Different Symbol Reference Types

#### 1. Function Calls (CALL instruction)

**Relocation Type:** External symbol reference

**Detection:**
```c
if (mnemonic == "call") {
    Relocation *reloc = find_relocation_at_address(instr_address);
    if (reloc && reloc->is_undefined) {
        add_comment("; %s (UNRESOLVED)", reloc->symbol_name);
    }
}
```

**Example:**
```asm
000000101: C3 00 00 00 00 00 80          call         $0,$0,r.0  ; _write (UNRESOLVED)
000000CD:  C3 7C 00 00 00 1A 02          call         $124,$26,$2  ; _printf (UNRESOLVED)
```

---

#### 2. Branch/Jump Instructions (GO, IF*GO)

**Relocation Type:** Usually none (PC-relative, calculated at assembly time)

**Detection:**
```c
if (is_branch_instruction(mnemonic)) {
    /* Calculate absolute target */
    uint32_t target = current_pc + displacement;
    
    /* Look up symbol at target */
    Symbol *sym = find_symbol_by_address(target);
    if (sym) {
        add_comment("; -> %s", sym->name);
    }
}
```

**Example:**
```asm
00000024: C7 14 00                      if><go       $20  ; -> L1
00000033: C2 5B 00 00 00                go           $91  ; -> _error_handler
```

---

#### 3. Data References (Variable Access)

**Relocation Type:** Usually none for local data, external for globals

**Detection:**
```c
/* Check if operand references data segment */
if (operand_is_memory_reference(operand)) {
    Relocation *reloc = find_relocation_at_address(operand_addr);
    if (reloc && reloc->symbol_name) {
        add_comment("; %s", reloc->symbol_name);
    }
}
```

**Example:**
```asm
0C 45                         w1 :=        b.20  ; -> local_var
1A 0C 00 20 00 00             w move       $0x2000,b.20  ; -> global_data
```

---

#### 4. Absolute Address References

**Relocation Type:** External or absolute

**Example:**
```asm
3C FD 49                      w1 laddr     b.36  ; -> string_buffer
```

---

### Identifying Unresolved Externals

Unresolved externals have specific characteristics:

| Property | Value | Meaning |
|----------|-------|---------|
| **n_type** | 0x01 (N_UNDF\|N_EXT) | Undefined external symbol |
| **n_value** | 0 | No address (not yet defined) |
| **r_extern** | 1 | Relocation uses external symbol |

**Detection Code:**
```c
bool is_unresolved_external(Symbol *sym) {
    return ((sym->type & N_TYPE) == N_UNDF) && (sym->type & N_EXT);
}

/* In relocation processing: */
for (each relocation) {
    if (reloc.r_extern) {
        Symbol *sym = all_symbols[reloc.r_symbolnum];
        
        if (is_unresolved_external(sym)) {
            mark_as_unresolved(reloc, sym->name);
        }
    }
}
```

---

### Disassembler Output Format with Symbols

#### Format with All Features:

```
; ═══════════════════════════════════════════════════════════════
; ND-500 Disassembly
; ═══════════════════════════════════════════════════════════════
; File: math.o
;
; File Type:    OBJECT FILE (needs linking)
; Relocations:  text=24 data=0 bytes (not yet resolved)
;
; Unresolved Externals: 1
;   - _write
;
; Text size:    264 bytes (0x108)
; ═══════════════════════════════════════════════════════════════
;
_add:                                                ← Function label
00000000: B8 CF 1C 00 00 00             ents         $28
00000006: 1A 08 44                      w move       $8,b.16
00000009: 0C 45                         w1 :=        b.20
0000000B: 54 46                         w1 +         b.24
0000000D: C2 05 00 00 00                go           $5
00000012: 20 44                         w1 =:        b.16
00000014: C6 00                         ret

_multiply:                                           ← Function label
00000015: B8 CF 1C 00 00 00             ents         $28
...
00000101: C3 00 00 00 00 00 80          call         $0,$0,r.0  ; _write (UNRESOLVED)
                                                                 ↑ Unresolved comment
```

---

### Practical Examples

#### Example 1: Simple Program with Symbols

**Source (hello.s):**
```asm
        .globl _main
_main:
        ents    $32
        call    _print
        ret

_print:
        w1 :=   message
        call    _write
        ret

        .data
message:
        .ascii "Hello\0"
```

**After Assembly:**
```bash
$ nd500-as hello.s -o hello.o
$ nd500-dump -s hello.o

Symbols:
  _main       TEXT|EXT     0x00000000
  _print      TEXT|EXT     0x00000010
  _write      UNDF|EXT     0x00000000  ← Unresolved!
  message     DATA|EXT     0x00000000
```

**Disassembly with Symbols:**
```bash
$ nd500-dis hello.o

; Unresolved Externals: 1
;   - _write

_main:
    ents         $32
    call         _print  ; -> _print
    ret

_print:
    w1 :=        $0x0000  ; -> message (data)
    call         $0,$0,r.0  ; _write (UNRESOLVED)
    ret
```

---

#### Example 2: Multiple Unresolved Externals

**Source:**
```c
// Compiled C code
int add(int a, int b);      // External
void print(const char *s);  // External

int main() {
    int result = add(5, 10);
    print("Done");
    return result;
}
```

**Disassembly:**
```
; Unresolved Externals: 2
;   - _add
;   - _print

_main:
00000000: B8 CF 60 00 00 00             ents         $96
00000006: 1A 05 44                      w move       $5,b.16
00000009: 1A 0A 45                      w move       $10,b.20
0000000C: C3 00 00 00 00 44 45          call         $0,b.16,b.20  ; _add (UNRESOLVED)
00000013: 20 46                         w1 =:        b.24
00000015: 3C FD 47                      w1 laddr     b.28  ; -> "Done" (data)
00000018: C3 00 00 00 00 00 80          call         $0,$0,r.0  ; _print (UNRESOLVED)
0000001F: 0C 46                         w1 :=        b.24
00000021: C6 00                         ret
```

---

### Symbol Resolution Priority

When multiple symbols match an address, use this priority:

1. **Exact address match** (highest priority)
2. **External symbols** (`N_EXT` set)
3. **TEXT symbols** (code labels)
4. **Local symbols** (lowest priority)

```c
Symbol *find_best_symbol_at_address(uint32_t address) {
    Symbol *best = NULL;
    
    for (int i = 0; i < all_symbol_count; i++) {
        if (all_symbols[i].value != address) continue;
        if ((all_symbols[i].type & N_TYPE) == N_UNDF) continue;
        
        /* Prefer external symbols */
        if (all_symbols[i].type & N_EXT) {
            return &all_symbols[i];
        }
        
        /* Otherwise take first match */
        if (!best) best = &all_symbols[i];
    }
    
    return best;
}
```

---

### Bounds Checking: When to Stop Disassembling

The disassembler must know when to stop:

#### Method 1: Use Text Segment Size (CORRECT)

```c
void disassemble_text(uint8_t *code, size_t code_size) {
    size_t offset = 0;
    
    while (offset < code_size) {
        /* Disassemble one instruction */
        size_t instr_len = disassemble_instruction(code, code_size, offset);
        
        if (instr_len == 0) {
            /* Unknown opcode or error */
            fprintf(stderr, "Error at offset 0x%zx\n", offset);
            break;
        }
        
        offset += instr_len;
    }
    
    if (offset > code_size) {
        fprintf(stderr, "Warning: Disassembly exceeded text segment!\n");
        fprintf(stderr, "         Last instruction crossed boundary\n");
    }
}
```

#### Method 2: Watch for Segment Boundary Crossing

```c
size_t disassemble_instruction(uint8_t *code, size_t code_size, size_t offset) {
    size_t start = offset;
    
    /* Check bounds before each read */
    if (offset >= code_size) {
        return 0;  /* At or past end */
    }
    
    /* Read opcode */
    uint8_t byte1 = code[offset++];
    
    if (offset >= code_size) {
        fprintf(stderr, "Warning: Incomplete instruction at end of segment\n");
        return 0;
    }
    
    uint8_t byte2 = code[offset];
    
    /* ... continue decoding ... */
    
    /* Ensure we didn't read past end */
    if (offset > code_size) {
        fprintf(stderr, "Error: Instruction at 0x%zx crosses segment boundary\n", start);
        return 0;
    }
    
    return offset - start;
}
```

#### Method 3: Use File Size (Fallback)

```c
/* Get actual file size */
struct stat st;
fstat(fd, &st);
off_t file_size = st.st_size;

/* Ensure we don't read past file */
size_t max_offset = N_TXTOFF(hdr) + hdr.a_text;

if (max_offset > file_size) {
    fprintf(stderr, "Error: Text segment exceeds file size\n");
    fprintf(stderr, "       Header says %u bytes, file is %ld bytes\n",
            hdr.a_text, file_size);
    return;
}
```

---

### Complete Example Output

**Command:**
```bash
$ nd500-dis -x math.o
```

**Output:**
```
; ═══════════════════════════════════════════════════════════════
; ND-500 Disassembly
; ═══════════════════════════════════════════════════════════════
; File: math.o
;
; File Type:    OBJECT FILE (needs linking)
; Relocations:  text=24 data=0 bytes (not yet resolved)
;
; Unresolved Externals: 1
;   - _write
;
; Text size:    264 bytes (0x108)
; ═══════════════════════════════════════════════════════════════
;
_add:
00000000: B8 CF 1C 00 00 00             ents         $28
00000006: 1A 08 44                      w move       $8,b.16
00000009: 0C 45                         w1 :=        b.20
0000000B: 54 46                         w1 +         b.24
0000000D: C2 05 00 00 00                go           $5
00000012: 20 44                         w1 =:        b.16
00000014: C6 00                         ret

_multiply:
00000015: B8 CF 1C 00 00 00             ents         $28
0000001B: 1A 08 44                      w move       $8,b.16
...

_main:
00000084: B8 CF 60 00 00 00             ents         $96
0000008A: 4A 44                         w stz        b.16
...
000000CD: C3 00 00 00 00 00 20          call         $0,$0,$32
000000D7: C3 7C 00 00 00 1A 02          call         $124,$26,$2
000000DE: C3 80 00 00 00 C3 13 00 00 00 00 call      $128,b.19,$0
000000101: C3 00 00 00 00 00 80          call         $0,$0,r.0  ; _write (UNRESOLVED)
00000107: C6 00                         ret
```

**Key Features Shown:**
- ✅ Function labels (_add:, _multiply:, _main:)
- ✅ Unresolved externals in header
- ✅ Inline comments for unresolved calls
- ✅ Hex addresses and bytes
- ✅ Proper boundaries (stops at text_size)

---

### Symbol Table Usage Summary

| Use Case | How to Implement | Example Output |
|----------|------------------|----------------|
| **Function Labels** | `find_symbol_by_address()` | `_main:` |
| **Branch Targets** | Calculate target, lookup symbol | `go L1  ; $20` |
| **Call Targets** | Check relocations | `call _printf` |
| **Unresolved Calls** | Check `is_undefined` flag | `; _write (UNRESOLVED)` |
| **Data References** | Check relocations in DATA | `; -> message` |
| **Header Summary** | Count UNDF\|EXT symbols | `Unresolved Externals: 3` |

---

### Implementation Checklist

For a complete symbol-aware disassembler:

✅ **Symbol Table:**
1. Read symbol table in FILE ORDER (for relocation lookups)
2. Read string table for symbol names
3. Build lookup structures (by address, by index)
4. Separate defined vs undefined symbols

✅ **Relocation Table:**
1. Read text relocations
2. Match each relocation to its symbol (by index)
3. Mark undefined externals (N_UNDF|N_EXT)
4. Build address-to-symbol lookup

✅ **Disassembly Display:**
1. Show undefined externals in header
2. Print symbol labels at their addresses
3. Resolve branch targets to symbols
4. Show relocations as inline comments
5. Annotate with (UNRESOLVED) for externals

✅ **Bounds Checking:**
1. Stop at text_size boundary
2. Check offset before each read
3. Warn if instruction crosses boundary
4. Handle incomplete instructions gracefully

---

## References

- `src/include/nd500/a.out.h` - C header definitions
- `src/nd500-as/pass2.c` - Assembler output format
- `src/nd500-ld/ld.c` - Linker processing
- `src/nd500-dump/nd500-dump.c` - File inspection tool
- `src/nd500-dis/nd500-dis.c` - Disassembler with full symbol support
- BSD a.out format documentation (original basis)
- NDIX-C Operating System documentation

