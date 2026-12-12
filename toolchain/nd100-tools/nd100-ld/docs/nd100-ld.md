# nd100-ld(1) - Linker for the Norsk Data ND-100

## NAME

nd100-ld - link a.out16 object files for the ND-100 minicomputer

## SYNOPSIS

```
nd100-ld [options] file.o ... [-lname ...]
```

## DESCRIPTION

**nd100-ld** combines one or more a.out16 relocatable object files and
library archives into a single executable or relocatable output file.
It resolves symbolic cross-references between object files, applies
relocations to produce absolute addresses, and writes the result in the
a.out16 executable format understood by the nd100x emulator.

The linker implements a classic two-pass algorithm:

- **Pass 1** reads every input file, collects symbols into a global
  symbol table, loads needed library members, computes the memory
  layout, and assigns absolute base addresses to each object file's
  segments.

- **Pass 2** walks each word that carries relocation metadata, patches
  it with the correct absolute address, and writes the merged output.

All addresses and sizes are in **16-bit words**, the minimum addressable
unit on the ND-100.  The ND-100 has no byte-addressable memory; a "word
address" is the fundamental unit.

---

## OPTIONS

Options may appear anywhere on the command line.  Object files and `-l`
libraries are processed **in the order given**, which affects symbol
resolution.

### Output Control

**-o** *outfile*
:   Write the output to *outfile*.  Default: `a.out`.

**-r**
:   Produce a relocatable object file instead of a final executable.
    Relocation information and all symbols (defined, undefined, local)
    are preserved.  No relocations are applied; the output can be fed
    back into **nd100-ld** as input.  Segment origins are forced to
    zero and `-D` is ignored.

**-s**
:   Strip all symbols from the output.  The symbol table and string
    table are omitted entirely.  Produces a smaller executable.

**-x**
:   Discard local (non-external) symbols.  Global symbols are retained.

### Memory Layout

**-T** *addr*
:   Set the text segment origin to *addr* (parsed as **octal**).
    Default: `0`.

    The text segment of the first object file is placed at this
    address.  Subsequent files' text segments follow contiguously.

**-D** *addr*
:   Set the data segment origin to *addr* (parsed as **octal**).
    By default, data immediately follows text.

    When `-D` is specified, the data segment is placed at the given
    address regardless of where the text segment ends.  This is used
    when the hardware memory map requires text and data in separate
    address ranges.

    Ignored in `-r` (relocatable) mode.

**-i**
:   Split instruction/data (I/D).  Produces a `0411` magic executable in
    which text and data occupy **separate address spaces** rather than a
    single combined one.  Used when the hardware maps text and data
    through different MMU windows.

**-e** *symbol*
:   Set the entry point to the address of *symbol*.  Default: `start`.

    The entry point is stored in the output header's `a_entry` field.
    If the symbol is undefined and `-r` is not set, a warning is issued
    and the entry defaults to the text origin.

### Libraries

**-l***name*
:   Search for a library file named `lib`*name*`.a` and load any
    members that define currently-undefined symbols.  The library is
    searched in the directories given by `-L` options (in order), then
    in the current directory.

    The `-l` flag can be written as `-lname` or `-l name` (with a
    space).  Multiple `-l` flags may appear.

    **Input order matters.**  A library is only searched for symbols
    that are undefined at the point where the `-l` appears on the
    command line.  Place object files that reference library symbols
    *before* the `-l` flag.

**-L** *dir*
:   Add *dir* to the library search path.  Multiple `-L` flags may
    appear.  Directories are searched in the order given, before the
    current directory.  Maximum 32 search directories.

**-u** *symbol*
:   Force *symbol* to be entered as undefined in the global symbol
    table before any input files are read.  This is useful to pull a
    specific archive member from a library even when no object file
    references it.  Maximum 64 forced symbols.

### Auto-Overlay (xexec)

**--xexec**
:   Produce an xexec (magic 0431) overlay executable.  Implied
    automatically by `--overlay-group`.  The output contains a 16-word
    overlay header after the exec header, and per-group overlay text
    sections between BASE text and data.

**--overlay-group** *N*
:   Begin an overlay group numbered *N* (1..15).  All object files
    and libraries following this flag are assigned to overlay group *N*.
    Their text segments are placed at OVBASE (0130000) in the overlay
    window rather than in BASE text.

    For each TEXT|EXT symbol defined in an overlay group, the linker
    auto-generates a 5-word thunk stub in BASE text.  All references
    to the overlay function resolve to the thunk, not the overlay VA.
    The thunk loads the function's overlay VA and group number, then
    jumps to `_ovhndlr` which is responsible for mapping the correct
    overlay group before transferring control.

    Requires `_ovhndlr` to be defined in a BASE object file.

    Thunk format (5 words):
    ```
    LDA *3          ; A = overlay function VA (from inline literal)
    SAT N           ; T = overlay group number
    JMP I *2        ; jump to _ovhndlr (indirect through next word)
    .word <ov_va>   ; target function VA in overlay window
    .word <_ovhndlr>; overlay handler address
    ```

**--end-overlay**
:   End the current overlay group.  Object files following this flag
    are assigned to BASE (overlay group 0).  May appear multiple times
    to interleave BASE and overlay files.  PDP-11 `ld` equivalent: `-Y`.

    Example:
    ```
    nd100-ld --xexec -i -T 010000 -o kernel.out \
        base.o startup.o \
        --overlay-group 1 ov1_a.o ov1_b.o \
        --overlay-group 2 ov2_a.o \
        --end-overlay \
        post_overlay.o -L lib -lc
    ```

**--overlay** *N* *file.out*
:   Register a **pre-linked** overlay bank numbered *N* (1..15).  The
    overlay's text is buffered for inclusion in the xexec output, but its
    symbols are **not** imported.  When linking overlays this way, thunks
    must be generated externally (see `tools/gen_overlay_thunks.py`).

    This differs from `--overlay-group`, which links the group from raw
    `.o` files and auto-generates thunks.  May be repeated for multiple
    banks.

**--thunk-base** *addr*
:   Place the auto-generated overlay thunks at a fixed VA *addr* (parsed
    as **octal**), independent of the BASE text size.  This prevents thunk
    addresses from shifting when BASE text grows or shrinks.  The gap
    between the end of BASE text and the thunk start is zero-filled.

    Must satisfy `text_origin + base_text <= addr` and
    `addr + nthunks*5 <= OVBASE`.

**--overlay-base** *addr*
:   Set the VA *addr* (parsed as **octal**) where overlay text is placed
    and where the overlay window maps.  This **must** match the kernel's
    `OVBASE_VPN` (`ovparam.inc` / `machparam.h`).  Default: `0130000`
    (VPN 44).

### Shared Text Banks

**--shared-bank** *file.out*
:   Import symbols from a previously-linked a.out (*file.out*) as
    **absolute externs**.  Each `TEXT`/`DATA`/`BSS` external symbol in the
    bank is installed as `ABS|EXT` at its final address, so references
    from the input `.o` files resolve without linking in the bank's bytes.

    This is used to share text between multiple images through MMU page
    mapping.  May be repeated to import from several banks.

### Byte Order

**--big-endian**
:   Write all output words in big-endian (ND-100 native) byte order.
    The default is little-endian (PDP-11 a.out) byte order.

### Diagnostics

**-m**
:   Generate a linker map file.  Two files are produced:

    - *basename*`.map` -- human-readable segment layout, per-file
      breakdown, and full symbol table sorted by address.
    - *basename*`.srcmap` -- source-level mapping for the nd100x
      emulator's DAP debugger.  Contains line-to-address mappings
      and, when STABS debug info is present, C function definitions,
      parameter offsets, and local variable offsets (see
      **SOURCE MAP FORMAT** below).

    The base name is derived from the output file name by stripping
    its extension.

**-v**
:   Verbose output.  Prints progress information to standard error:
    files being read, segment layout, relocation activity, and output
    file generation.

**-t**
:   Trace symbol resolution.  Prints every symbol definition,
    undefined reference, and resolution event to standard error.

---

## INPUT FILE ORDER AND SYMBOL RESOLUTION

The linker processes input files **strictly left to right**.  The order
on the command line determines:

1. **Segment layout** -- text segments are concatenated in file order,
   then data segments, then BSS.

2. **Symbol visibility** -- a library (`-l`) is only searched for
   symbols that are undefined at the point the library is encountered.
   Object files listed *after* a library cannot cause members of that
   library to be loaded.

### Recommended command-line pattern

```
nd100-ld -o output.out crt0.o main.o util.o -L lib -lhelpers
```

The startup code (`crt0.o`) comes first, followed by application
objects, then libraries last.  This ensures that all undefined
references from object files are visible when libraries are searched.

### Symbol resolution rules

When a symbol is entered into the global table:

- **New symbol**: added as defined or undefined accordingly.
- **Defined + previously undefined**: the symbol is resolved.
- **Undefined + previously defined**: no action (already resolved).
- **Defined + previously defined**: **error** (multiply defined).
- **Undefined + previously undefined (both with nonzero value)**:
  treated as a common symbol; the larger size is kept.

---

## MEMORY LAYOUT

The output file's memory layout is:

```
text_origin                                    TEXT segment
text_origin + total_text                       DATA segment (or at -D addr)
data_origin + total_data                       BSS segment
bss_origin + total_bss + common_size           End of memory
```

### Segments

**TEXT** -- executable code.  Read-only in principle, though the ND-100
has no hardware memory protection.  Assembled instructions and literal
pool entries go here.

**DATA** -- initialized read-write data.  Variables with initial values
(`.data` section in assembly) go here.

**BSS** -- uninitialized data.  Not stored in the output file; the
loader zeroes this region.  Common symbols are allocated at the end of
BSS.

### Per-file base addresses

Each object file's segments are assigned base addresses reflecting
their position in the concatenated output:

```
Object 0:  text_base = text_origin
           data_base = data_origin
           bss_base  = bss_origin

Object 1:  text_base = text_origin + obj0.a_text
           data_base = data_origin + obj0.a_data
           bss_base  = bss_origin  + obj0.a_bss

...and so on.
```

### Common symbols

A common symbol is an undefined external with a nonzero value,
representing a BSS allocation request.  The assembler directive
`.comm name, size` produces this.

If multiple object files declare the same common symbol with
different sizes, the linker keeps the largest.  Common symbols are
allocated at the end of BSS after all regular BSS segments.

---

## RELOCATION

Each word in the text and data segments has a corresponding relocation
word in a parallel array.  The relocation word tells the linker how to
adjust the value.

### Relocation word format

```
Bits 0:      REL_8      8-bit displacement flag
Bits 1-3:    type       Relocation type (masked by RELMSK = 016 octal)
Bits 4-15:   symnum     Symbol number (only for REL_UNDEXT)
```

### Relocation types

| Type | Octal | Action |
|------|-------|--------|
| (none) | 000 | No relocation |
| REL_ZP | 002 | Zero-page (not used on ND-100) |
| REL_TEXT | 004 | Add file's text_base |
| REL_DATA | 006 | Add file's data_base |
| REL_BSS | 010 | Add file's bss_base |
| REL_ABS | 012 | Absolute -- no adjustment |
| REL_UNDEXT | 014 | Resolve via global symbol table (symnum in bits 4-15) |
| REL_BPTR | 016 | Byte pointer (word address doubled to byte address) |

### 8-bit displacement (REL_8)

ND-100 memory reference instructions encode the **opcode in the high 8
bits** and an **address displacement in the low 8 bits**.  When REL_8 is
set, only the low 8 bits are relocated.  The high 8 bits (opcode) are
preserved.

If the relocated displacement exceeds 255 (octal 0377), the linker
issues an overflow warning.

### Byte pointer relocation (REL_BPTR)

Byte pointers store `word_address * 2` to address individual bytes in
a word-addressed machine.  The linker determines whether the pointer
refers to the text or data segment by converting back to a word address
and comparing against the file's text size.  The relocation delta is
the appropriate base address doubled.

### External symbol relocation (REL_UNDEXT)

The symbol number in bits 4-15 indexes into the object file's local
symbol table.  The linker looks up the symbol name and finds its
resolved value in the global table.  The resolved value is added to
the code word.

---

## RELOCATABLE OUTPUT (-r)

With `-r`, the linker produces a merged relocatable object file:

- Text segments are concatenated (unmodified).
- Data segments are concatenated (unmodified).
- Relocation arrays are merged.  REL_UNDEXT entries have their symbol
  numbers remapped to indices in the merged symbol table.
- All symbols (defined, undefined, local, external) are emitted with
  defined symbol values adjusted by per-file base offsets.
- String tables are merged.
- The header flag `a_flag` is set to 0 (relocation present).
- No relocations are applied to the code.
- Segment origins are forced to 0.

The output can be fed back into **nd100-ld** as a regular input file:

```
nd100-ld -r -o merged.o crt0.o main.o helpers.o
nd100-ld -o final.out merged.o
```

This is useful for incremental linking or for combining several objects
into a single relocatable file for distribution.

---

## LIBRARY FORMAT

Libraries are BSD-format archives created with **ar**(1).  Each member
is a complete a.out16 object file.

```bash
ar rcs libfoo.a bar.o baz.o
```

### Library search algorithm

When a `-l` library is encountered:

1. The archive is scanned sequentially.
2. For each member, the linker reads its symbol table and checks
   whether it defines any symbol currently undefined in the global
   table.
3. If so, the member is loaded as an object file.
4. Newly loaded members' symbols are entered into the global table.
5. Steps 1-4 repeat until a complete scan loads no new members.
   This handles mutual dependencies between library members.

Special members whose names start with `__` (e.g., `__.SYMDEF`) are
skipped.

---

## a.out16 FILE FORMAT

### Header (16 bytes)

All fields are 16-bit little-endian words:

| Offset | Field | Description |
|--------|-------|-------------|
| 0-1 | a_magic | Magic number: 0407 (octal) |
| 2-3 | a_text | Text segment size in words |
| 4-5 | a_data | Data segment size in words |
| 6-7 | a_bss | BSS segment size in words |
| 8-9 | a_syms | Symbol table size in words (= number_of_symbols * 4) |
| 10-11 | a_entry | Entry point word address |
| 12-13 | a_zp | Zero-page size in words (always 0 on ND-100) |
| 14-15 | a_flag | Flags: 0 = relocation present, nonzero = stripped |

### File layout

```
Offset (bytes)                              Content
0                                           Header (16 bytes)
16                                          Text segment (a_text * 2 bytes)
16 + text*2                                 Data segment (a_data * 2 bytes)
16 + (text+data)*2                          Text relocation (a_text * 2 bytes)
16 + (2*text+data)*2                        Data relocation (a_data * 2 bytes)
16 + (2*text+2*data)*2                      Symbol table (a_syms * 2 bytes)
16 + (2*text+2*data)*2 + a_syms*2           String table
```

The relocation arrays are always present in relocatable objects
(`a_flag` = 0) and in executables (zero-filled, required by the
nd100x emulator's loader).

### Symbol entry (8 bytes)

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0-3 | 4 bytes | n_strx | Byte offset into string table |
| 4-5 | 2 bytes | n_type | Type and flags |
| 6-7 | 2 bytes | n_value | Symbol value (word address) |

### Symbol types

The low byte of `n_type` encodes the symbol type.  Low 5 bits are the
base type; bit 5 is the external (global) flag.

| Constant | Value | Meaning |
|----------|-------|---------|
| N_UNDF | 0x00 | Undefined |
| N_ABS | 0x01 | Absolute (no relocation) |
| N_TEXT | 0x02 | Text segment |
| N_DATA | 0x03 | Data segment |
| N_BSS | 0x04 | BSS segment |
| N_EXT | 0x20 | External (global) flag -- OR'd with base type |

Examples: `0x22` = external text, `0x20` = external undefined,
`0x04` = local BSS.

**Note:** These are the assembler's encoding, not PDP-11/2.11BSD values.

### String table

The string table begins with a 4-byte little-endian size field
(inclusive of the 4 bytes themselves), followed by null-terminated
strings.  Symbol entries reference strings by byte offset from the
start of the string table.

---

## MAP FILE FORMAT

With `-m`, two files are generated.

### Linker map (.map)

```
ND-100 Linker Map File
======================

Segment Layout:
  Text segment: 000000 - 000041 (size: 000042 words)
  Data segment: 000042 - 000042 (size: 000001 words)
  BSS segment:  000043 - 000052 (size: 000010 words)

Object Files:
  [0] crt0.o          text=000000 data=000042 bss=000043 (t=28 d=0 b=0)
  [1] main.o          text=000034 data=000042 bss=000043 (t=6 d=1 b=8)

SYMBOL TABLE:
Address  Type   Ext   Source                         Name
--------------------------------------------------------------------------
000000   TEXT   EXT   crt0.o                         start
000010   TEXT   EXT   crt0.o                         csav
000027   TEXT   EXT   crt0.o                         cret
000034   TEXT   EXT   main.o                         _main
```

Addresses are **octal**.

### Source map (.srcmap)

The `.srcmap` file provides source-level debug information for the
nd100x emulator's DAP debugger.  It is generated from STABS debug
entries embedded in the object files' symbol tables.

#### Line-to-address mappings

```
# Source map for nd100x DAP debugger
# Format: filename:line -> address

main.c:5 -> 000034
main.c:6 -> 000036
main.c:7 -> 000040
putch.s:10 -> 000410
```

Generated from N_SLINE (0x44) stabs entries.  The source filename
is tracked via N_SO (0x64) and N_SOL (0x84) entries, so mixed
C + assembly programs correctly attribute lines to their respective
source files (`.c` or `.s`).

#### C debug info (extended format)

When object files contain STABS debug information from the PCC
compiler (`cc -g`) or the assembler (`nd100-as -ag`), the linker
emits additional entries for C-level debugging:

```
# Functions
FUNC:sum_to_n -> 000043

# Parameters (offset from B register)
PARAM:sum_to_n:n:int -> 2

# Local variables (offset from B register)
LOCAL:sum_to_n:sum:int -> -1
LOCAL:sum_to_n:i:int -> -2

# Function scope end
RBRAC:sum_to_n -> 000056
```

| Entry | STABS type | Format | Description |
|-------|-----------|--------|-------------|
| `FUNC:` | N_FUN (0x24) | `FUNC:name -> address` | Function entry point |
| `PARAM:` | N_PSYM (0xa0) | `PARAM:func:name:type -> offset` | Parameter B-register offset |
| `LOCAL:` | N_LSYM (0x80) | `LOCAL:func:name:type -> offset` | Local variable B-register offset |
| `RBRAC:` | N_RBRAC (0xe0) | `RBRAC:func -> address` | End of function scope |

Parameter offsets are sequential from B+2 (first parameter), B+3,
etc.  Local variable offsets are converted from PCC's byte offsets
to ND-100 word offsets (divided by 2), yielding B-1, B-2, etc.

STABS type definitions (N_LSYM entries with `:t` or `:T` in the
name string) are filtered out and not emitted to the srcmap.

#### STABS types handled

| Type | Value | Purpose |
|------|-------|---------|
| N_FUN | 0x24 | Function name and entry address |
| N_SLINE | 0x44 | Source line number to address mapping |
| N_SO | 0x64 | Source file name (compilation unit) |
| N_LSYM | 0x80 | Local variable (stack offset from B) |
| N_SOL | 0x84 | Included source file name (tracks `.c` vs `.s`) |
| N_PSYM | 0xa0 | Function parameter |
| N_LBRAC | 0xc0 | Start of lexical scope |
| N_RBRAC | 0xe0 | End of lexical scope |

---

## RUNTIME LIBRARY

The `lib/` directory contains the ND-100 C runtime:

### crt0.s -- C startup code

Provides:
- **start** -- program entry point.  Sets up the stack pointer (T
  register), calls `_main`, and halts on return.
- **csav** -- function prologue.  Saves registers and establishes
  the stack frame.  The word following the `jpl` instruction is the
  frame size.
- **cret** -- function epilogue.  Restores registers and returns.

All C functions compiled by the ND-100 C compiler use the
`csav`/`cret` calling convention.

### helpers.s -- runtime support

Provides stub implementations for:
- **uldiv** -- unsigned 16-bit division
- **ulrem** -- unsigned 16-bit remainder
- **cptr_norm** -- composite pointer normalization
- **cptr_sub** -- composite pointer subtraction

---

## DIAGNOSTIC TOOL

The `tools/dump_obj` utility inspects a.out16 files:

```bash
./tools/dump_obj file.o
```

Output includes:
- All header fields with sizes in both words and bytes
- File layout with byte offsets for each section
- Every text/data word with its relocation word decoded
- Full symbol table with type annotations
- Raw string table contents

Build standalone:
```bash
cc -o tools/dump_obj tools/dump_obj.c
```

---

## ASSEMBLER NOTES

The ND-100 assembler (`nd100-as`) produces the a.out16 object files
consumed by this linker.

### Key flags

- **-u** -- required for files with undefined externals.  Without
  it, the assembler errors on undefined symbols instead of generating
  REL_UNDEXT relocations.
- **-o** *file* -- set output file name.

### Assembly syntax relevant to linking

```asm
    .text                   # Switch to text segment
    .data                   # Switch to data segment
    .globl name             # Declare name as external (global)
    .comm name, size        # Declare common symbol (BSS request)
    .word value             # Emit a 16-bit data word
```

### Literal pool

The deferred literal syntax `[.word X]` creates a literal pool entry.
**Important:** the literal pool is only emitted after a `jmp`
instruction.  Code that uses `jpl i [.word sym]` must include a `jmp`
afterward to flush the pool.

### Comment syntax

- `#` and `//` begin line comments.
- `;` is a **statement delimiter**, not a comment character.

### Index registers

Only `,b` (base register) and `,x` (index register) are valid for
memory reference instructions.  The `,t` register is not supported.

---

## EXAMPLES

### Minimal program

```asm
# hello.s
    .text
    .globl start

start:
    halt
```

Assemble and link:
```bash
nd100-as -o hello.o hello.s
nd100-ld -o hello.out hello.o
```

### C-style program with runtime

```asm
# main.s
    .text
    .globl _main
    .globl csav
    .globl cret

_main:
    copy sl da
    jpl i [.word csav]
    .word 076                   # frame size: 62 words

    # ... function body ...

    jmp i [.word cret]
```

```bash
nd100-as -u -o main.o main.s
nd100-ld -o program.out lib/crt0.o main.o
```

### Multi-file program with library

```bash
# Assemble all source files
nd100-as -u -o main.o main.s
nd100-as -u -o io.o io.s
nd100-as -o mathlib.o mathlib.s

# Create a library from the math module
ar rcs libmath.a mathlib.o

# Link everything
nd100-ld -o program.out lib/crt0.o main.o io.o -L. -lmath
```

### Separate text and data segments

```bash
# Place text at address 01000 (octal) and data at 040000
nd100-ld -T 01000 -D 040000 -o program.out lib/crt0.o main.o
```

### Generating a map file

```bash
nd100-ld -m -o program.out lib/crt0.o main.o
# Produces: program.map and program.srcmap
```

### Incremental linking with -r

```bash
# First pass: merge runtime and application into one relocatable object
nd100-ld -r -o stage1.o lib/crt0.o lib/helpers.o main.o

# Second pass: final link
nd100-ld -o program.out stage1.o
```

### Stripped executable

```bash
nd100-ld -s -o program.out lib/crt0.o main.o
```

### Forcing a library symbol

```bash
# Pull _init from librt.a even though no object file references it
nd100-ld -u _init -o program.out lib/crt0.o main.o -L lib -lrt
```

### Verbose and trace output

```bash
nd100-ld -v -t -m -o program.out lib/crt0.o main.o 2>link.log
```

The `-v` flag shows file processing, segment layout, and relocation
progress.  The `-t` flag additionally shows every symbol definition,
resolution, and common allocation.  All diagnostic output goes to
standard error.

---

## ERRORS AND WARNINGS

### Fatal errors (link aborted)

- **cannot find library -l***name* -- no `lib`*name*`.a` found in
  search path.
- **bad magic number** -- input file is not a valid a.out16 object.
- **N unresolved symbol(s)** -- undefined symbols remain after all
  input files have been processed (not issued in `-r` mode).
- **errors reading input files** -- one or more object files could
  not be read.
- **relocation errors** -- one or more relocations failed.

### Warnings (link continues)

- **symbol '***name***' multiply defined** -- the same external
  symbol is defined in two object files.
- **entry symbol '***name***' undefined** -- the `-e` symbol was
  not found; entry defaults to text origin.
- **8-bit displacement overflow** -- a REL_8 relocation produced a
  displacement larger than 255.
- **unexpected REL_ZP relocation** -- a zero-page relocation was
  encountered (not used on ND-100).
- **invalid symbol number** -- a REL_UNDEXT relocation referenced
  a nonexistent symbol table entry.
- **unresolved symbol** -- a REL_UNDEXT relocation referenced a
  symbol that was never defined.

---

## LIMITS

| Resource | Maximum |
|----------|---------|
| Input files and libraries | 256 |
| Library search directories (-L) | 32 |
| Forced undefined symbols (-u) | 64 |
| Address space | 65536 words (16-bit) |
| Symbol table buckets | 251 (prime, hash table) |

---

## EXIT STATUS

**0** -- successful link.

**1** -- one or more errors occurred (unresolved symbols, multiply
defined symbols, I/O errors, bad input files).

---

## FILES

| Path | Description |
|------|-------------|
| `a.out` | Default output file name |
| `lib`*name*`.a` | Library archive naming convention |
| *output*`.map` | Linker map file (with `-m`) |
| *output*`.srcmap` | DAP source map file (with `-m`) |

---

## SEE ALSO

- **nd100-as** -- ND-100 assembler (produces a.out16 object files)
- **ar**(1) -- create and manage archive libraries
- **dump_obj** -- a.out16 object file inspector (in `tools/`)
- **nd100x** -- ND-100 emulator with DAP debugger
