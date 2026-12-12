# ND-100 ABI and Execution Model Specification

## 1. Overview

This document defines the Application Binary Interface (ABI) and execution
model for C programs compiled for the Norsk Data ND-100 minicomputer. It
covers data representation, stack frame layout, calling conventions, register
usage, addressing modes, trap mechanisms, arithmetic helpers, and byte
semantics.

The ND-100 is a 16-bit word-addressed big-endian minicomputer originally
manufactured by Norsk Data in the 1970s and 1980s. The C compiler used is a
port of PCC (Portable C Compiler) targeting this architecture. The runtime
does not assume any operating system -- all code runs bare-metal in
privileged mode.

All values in this document use decimal unless prefixed with 0 (octal) or
0x (hex). Register names are uppercase. Assembly syntax follows the ND-100
assembler conventions.

---

## 2. Specification

### 2.1 Data Model and C Type Mapping

#### Native Data Widths

| C Type                  | Size (bits) | Size (words) | Alignment (bits) | Register                                    |
|-------------------------|-------------|--------------|-------------------|---------------------------------------------|
| char                    | 8           | 1 (padded)   | 16                | A                                           |
| unsigned char           | 8           | 1 (padded)   | 16                | A                                           |
| short                   | 16          | 1            | 16                | A                                           |
| int                     | 16          | 1            | 16                | A                                           |
| unsigned int            | 16          | 1            | 16                | A                                           |
| long                    | 32          | 2            | 16                | AD (A=MSW, D=LSW)                           |
| unsigned long           | 32          | 2            | 16                | AD                                          |
| long long               | 64          | 4            | 16                | (stack only)                                |
| float                   | 48          | 3            | 16                | ADT (T=exp, A=MSW mant, D=LSW mant)        |
| double                  | 48          | 3            | 16                | ADT                                         |
| pointer (word)          | 16          | 1            | 16                | A                                           |
| pointer to char         | 32          | 2            | 16                | TX (T=word addr, X=byte index)              |
| pointer to unsigned char| 32          | 2            | 16                | TX (T=word addr, X=byte index)              |

Recommended typedefs: size_t = unsigned int (16-bit), ptrdiff_t = int
(16-bit).

#### 8-bit Values in 16-bit Memory

A char on the stack occupies a full 16-bit word. The low 8 bits hold the
value; the high 8 bits are zero (CHAR_UNSIGNED is defined). In arrays and
strings, chars are packed two per word in big-endian order: byte 0 occupies
bits 15-8 (high byte), byte 1 occupies bits 7-0 (low byte).

#### Endianness

Big-endian within a single word. For multi-word values, the word at
address N holds the most significant word (stored in A), and address N+1
holds the least significant word (stored in D). For 48-bit floats:
address N+0 = T (exponent), address N+1 = A (MSW mantissa), address N+2
= D (LSW mantissa).

#### Alignment

All alignment is 16 bits. The compiler defines:

    ALCHAR = ALINT = ALLONG = ALSTRUCT = ALSTACK = 16

There is no sub-word alignment on a word-addressed machine. Every object
starts at a word boundary.

#### Struct Layout

Structs use sequential layout. Each field begins at the next word boundary.
A char field inside a struct occupies a full 16-bit word, just like on
the stack.

#### Bitfields

Bitfields are NOT available. The compiler has FIELDOPS undefined
(#undef FIELDOPS). All bitfield code in the compiler backend is disabled
(#if 0). Any bit manipulation must use explicit shift-and-mask operations
in C source.

---

### 2.2 Stack and Call Mechanics

#### Stack Direction and Frame Pointer

The stack grows downward (toward lower addresses). The B register serves
as the frame pointer (FPREG in the compiler). There is no dedicated
hardware stack pointer. Stack management is performed entirely in software
by the csav and cret routines.

The ND-100 has hardware ENTR/LEAVE instructions, but they are NOT used.
ENTR has a fixed 128-word overhead per call, which is unacceptable for
general-purpose C function calls. Instead, the software csav/cret pair
provides an efficient equivalent.

#### Frame Overhead

Each stack frame has 2 words of overhead: one for the saved return address,
one for the saved caller's B register.

#### Stack Frame Layout

After csav completes, the frame looks like this:

```
Higher addresses (caller's frame)
  B + N+2     argN (last argument, placed by caller)
  ...
  B + 3       arg1
  B + 2       arg0                     <-- ARGINIT = 32 bits = 2 words
  B + 1       saved return address
  B + 0       saved old B
  B - 1       NNN (frame size)         <-- reserved for dynamic frame size
  B - 2       local variable 0         <-- AUTOINIT = 16 (1 word)
  B - 3       local variable 1
  ...
  B - NNN     last local / outgoing arg area
  B - (NNN+1) first outgoing argument  <-- stkcallpos = -(NNN + 1)
Lower addresses
```

ARGINIT = 32 (bits) = 2 words offset from B. The first argument is always
at B+2. AUTOINIT = 16 (bits) = 1 word, reserving B-1 for the frame size
slot. The first local variable is at B-2.

The frame size NNN is variable per function. The compiler computes it as:

    NNN = max(p2maxautooff + maxargsz, 62)

where p2maxautooff is the highest local variable offset and maxargsz is
the largest outgoing argument area. The minimum NNN is 62 (runtime helpers
use scratch slots from B-43 to B-62). The maximum is 127 due to the 8-bit
signed displacement limit in B-relative addressing.

The prologue stores the actual NNN at B-1 after csav completes. This
allows callee functions (and leaf functions) to read the caller's NNN
to locate outgoing arguments dynamically.

#### Function Prologue

Every C function begins with exactly 3 instruction words:

```asm
_funcname:
    copy sl da                  /* Save L (return addr) into A         */
    jpl i [.word csav ]         /* Call csav; L = addr of inline data  */
    .word NNN                   /* Frame size (62-127, function-specific) */
```

The `copy sl da` instruction copies the L register (which holds the return
address placed by the caller's jpl) into the A register. Then `jpl i`
calls csav through an indirect jump, setting L to the address of the
inline .word that follows. csav reads the frame size from [L].

After csav returns, the prologue stores NNN at B-1:

```asm
    lda [.word NNN]             /* A = this function's frame size      */
    sta ,b -1                   /* Store at B-1 for callees to read    */
```

#### csav Operation

csav performs the following steps:

1. The caller placed the return address in A via `copy sl da`.
2. Read the CALLER's NNN from [B-1] (the caller's frame size).
3. Compute new_B = old_B - caller_NNN - 3.
4. Store the old B value at [new_B + 0].
5. Store the return address at [new_B + 1].
6. Set B = new_B.
7. Resume execution at L + 1 (the instruction after the .word).

The formula `old_B - caller_NNN - 3` ensures the new frame starts
immediately below the caller's outgoing argument area. The -3 accounts
for the 2-word save area (B+0, B+1) plus the B-1 NNN slot.

For the initial call from crt0 (which has no caller), B-1 is initialized
to 0, so csav computes `new_B = old_B - 0 - 3 = old_B - 3`.

#### Function Epilogue

Every C function ends with:

```asm
    jmp i [.word cret ]         /* Jump to cret through indirect       */
```

#### cret Operation

cret performs the following steps:

1. Save A into T (to preserve the return value).
2. Load the return address from [B + 1].
3. Restore the old B from [B + 0].
4. Restore A from T (return value).
5. Exit via L (jump to the saved return address).

#### Leaf Functions

Some library functions are "leaf" functions -- called via `jpl` (jump
and link) and returning via `exit` (jump to L). They do not call csav
or cret, and do not allocate their own frame. Instead, they operate
within the caller's frame.

Leaf functions access their arguments by reading the caller's NNN from
B-1 to compute the argument base address:

```asm
    lda ,b -1       # A = caller's NNN (frame size)
    rinc da          # A = NNN + 1
    copy sa dt       # T = NNN + 1
    copy sb da       # A = B (caller's frame pointer)
    rsub st da       # A = B - (NNN + 1) = arg base
    copy sa dx       # X = arg base
    lda ,x 0         # arg0
    lda ,x 1         # arg1
```

The caller places outgoing arguments starting at `B - (NNN + 1)`, so
the leaf function computes this same address to find its arguments.

Leaf functions that need working storage use `.data` section scratch
words accessed via indirect addressing (`lda i [.word scratch]` /
`sta i [.word scratch]`), since they cannot use B-relative offsets
for scratch without risking collision with the caller's locals.

#### Argument Passing

ALL arguments are passed on the stack. There are no register arguments.
Arguments start at B+2 and are laid out left-to-right in ascending
addresses:

- int, unsigned int, char (promoted to int), word pointer: 1 word
- long, unsigned long: 2 words (MSW at lower addr, LSW at higher addr)
- char*, unsigned char*: 2 words (T=word addr, X=byte index)
- float, double: 3 words (T=exponent, A=MSW mantissa, D=LSW mantissa)
- struct: ceil(sizeof_in_bytes / 2) words, copied onto stack

Example argument layout for `void foo(int a, long b, char *c)`:

```
B + 2     a       (1 word)
B + 3     b MSW   (long, word 1 of 2)
B + 4     b LSW   (long, word 2 of 2)
B + 5     c T     (char ptr, word addr)
B + 6     c X     (char ptr, byte index)
```

#### Return Values

- int, short, unsigned int, word pointer: returned in A
- long, unsigned long: returned in AD (A=MSW, D=LSW)
- char*, unsigned char*: returned in TX (T=word addr, X=byte index)
- float, double: returned in ADT (T=exp, A=MSW mant, D=LSW mant)

#### Variadic Functions

The compiler does not yet have built-in variadic function support. However,
variadic functions can be implemented manually. Since all arguments are on
the stack starting at B+2, a va_list can be implemented as an int* that
walks upward from the address of the first variadic argument:

```c
/* Conceptual implementation */
typedef int *va_list;
#define va_start(ap, last) ((ap) = (int *)&(last) + sizeof(last)/2)
#define va_arg(ap, type)   (*(type *)((ap) += sizeof(type)/2, (ap) - sizeof(type)/2))
#define va_end(ap)         ((void)0)
```

---

### 2.3 Register Classification

| Register | Index | Purpose              | Allocatable      | Class  |
|----------|-------|----------------------|------------------|--------|
| A        | 0     | Accumulator          | Yes (TEMPREG)    | CLASSA |
| D        | 1     | Data                 | Yes (TEMPREG)    | CLASSA |
| T        | 2     | Temp/byte-ptr high   | Yes (TEMPREG)    | CLASSA |
| X        | 3     | Index/byte-ptr low   | Yes (TEMPREG)    | CLASSA |
| L        | 4     | Link (return addr)   | No               | --     |
| B        | 5     | Frame pointer        | No               | --     |
| P        | 6     | Program counter      | No               | --     |
| AD       | 7     | 32-bit pair          | Yes (TEMPREG)    | CLASSB |
| ADT      | 8     | 48-bit triple        | Yes (TEMPREG)    | CLASSC |
| TX       | 9     | Char pointer pair    | Yes (TEMPREG)    | CLASSB |

#### Caller-Saved Convention

ALL allocatable registers are caller-saved (marked TEMPREG in the compiler).
There are no callee-saved registers. If a caller needs a value preserved
across a function call, it must save that value to the stack before the
call and restore it afterward.

csav clobbers: D, T, X.
cret clobbers: T.

#### Register Overlaps

The register allocator tracks overlaps between single registers and
multi-register groups:

- A overlaps: AD, ADT
- D overlaps: AD, ADT
- T overlaps: TX, ADT
- X overlaps: TX
- AD overlaps: A, D, ADT
- TX overlaps: T, X, ADT
- ADT overlaps: A, D, T, AD, TX

Critical consequence: you cannot simultaneously hold a long value (in AD)
and a char pointer (in TX), because both use the shared registers A/D/T.
The compiler register allocator handles this automatically, but assembly
writers must be aware of it.

#### Register Classes

- CLASSA: 16-bit values (int, short, char, word pointers). Uses A, D, T,
  or X individually.
- CLASSB: 32-bit values (long, char pointers). Uses AD pair or TX pair.
- CLASSC: 48-bit values (float, double). Uses ADT triple.

#### Hardware Scratch Registers

The ND-100 CPU provides user scratch registers U0 through U7 (hardware
register file indices 8-15). These are NOT used by the C compiler and
are available for hand-written assembly routines.

---

### 2.4 Addressing Modes

The ND-100 instruction set encodes addressing modes using 3 mode bits
(X, I, B) combined with an 8-bit signed displacement (-128 to +127 words):

| Mode | Bits (X,I,B) | Syntax          | Effective Address              |
|------|--------------|-----------------|--------------------------------|
| 0    | 0,0,0        | disp            | (P) + disp                     |
| 1    | 0,0,1        | disp,B          | (B) + disp                     |
| 2    | 0,1,0        | I disp          | mem[(P) + disp]                |
| 3    | 0,1,1        | I disp,B        | mem[(B) + disp]                |
| 4    | 1,0,0        | disp,X          | (X) + disp                     |
| 5    | 1,0,1        | disp,B,X        | (B) + disp + (X)              |
| 6    | 1,1,0        | ,X I disp       | mem[(P) + disp] + (X)          |
| 7    | 1,1,1        | ,X I disp,B     | mem[(B) + disp] + (X)          |

#### Primary Stack Access

Mode 1 (disp,B) is the primary addressing mode for stack variable access.
Local variables and function arguments are all accessed as B-relative
offsets. For example, the first argument at B+2 is accessed as `2,B` and
the first local at B-1 is accessed as `-1,B`.

#### Address Space

Logical addresses are 16 bits, giving a 64K-word address space. With the
SEX (Segment Extension) mechanism and memory management enabled, physical
addresses can be up to 24 bits. For bare-metal libc operation, the MMU is
typically disabled and the full 16-bit logical space maps directly to
physical memory.

---

### 2.5 Trap and Supervisor

#### Privilege Levels

When the MMU is enabled, the PCR (Program Control Register) bits 0-1
define the current privilege level:

- Levels 0-1: User mode (restricted instruction access)
- Levels 2-3: System mode (full hardware access)

When the MMU is disabled (bare-metal operation), all code runs in
privileged mode with full hardware access.

#### MON Instruction

The MON (Monitor Call) instruction is the ND-100's system call mechanism:

1. The 9-bit call number is placed in the T register.
2. MON triggers a level 14 interrupt.
3. The handler executes at interrupt level 14 with its own register set.

There is no automatic register push on MON. The ND-100 uses a pure
runlevel switch -- the CPU has 16 independent runlevels (0-15), each with
its own complete set of registers. Switching runlevels simply activates a
different register file; no save/restore is needed.

#### Bare-Metal libc

For this libc implementation:

- No operating system is present
- The MMU is disabled
- All code runs in privileged mode
- I/O is performed directly via IOX instructions
- MON is not used (no OS to call into)

Console I/O addresses:

- IOX 0305: Write character (A register -> terminal output)
- IOX 0306: Read output status (bit 3 = device ready for next char)
- IOX 0300: Read character (terminal input -> A register)
- IOX 0302: Read input status (bit 3 = data available to read)

---

### 2.6 32-bit Arithmetic

#### Hardware Support

The ND-100 provides limited 32-bit hardware support:

- LDD / STD: Load and store 32-bit (double-word) values via the AD
  register pair.
- RADD / ADC: Add-with-carry for multi-word addition.

There is NO hardware 32-bit multiply or divide.

#### Software Helpers

The C runtime provides these assembly helper routines for operations the
hardware cannot perform directly:

- `__lsh`: 32-bit left shift (iterative, one bit per loop iteration)
- `__rsh`: 32-bit arithmetic right shift (sign-extending, iterative)
- `__ursh`: 32-bit logical right shift (zero-filling, iterative)
- `cptr_add`: Char pointer addition (byte-level address arithmetic)
- `cptr_sub`: Char pointer subtraction

Planned future helpers:

- `uldiv`: Unsigned long division
- `ulrem`: Unsigned long remainder
- `__stcpy`: Structure copy
- `__pcc_lle`: Long less-than-or-equal comparison

#### Calling Convention for Helpers

All helper routines use the `jpl i [.word helper]` convention, where the
caller jumps and links through an indirect word containing the helper's
address. The helper returns via `exit` (which sets PC = L, jumping to the
return address stored in the L register by jpl).

#### Performance Note

Because shift operations are iterative single-bit loops, shifting by N
bits costs N iterations. Code that requires large shifts on 32-bit values
should consider lookup tables or restructuring to minimize shift counts.

---

### 2.7 Byte Semantics

#### Big-Endian Byte Packing

Within a 16-bit word, bytes are packed in big-endian order:

```
Bit:    15  14  13  12  11  10   9   8   7   6   5   4   3   2   1   0
       |<-------- byte 0 ---------->| |<-------- byte 1 ----------->|
       |     (even, X=0)            | |     (odd, X=1)              |
```

Byte 0 (even address, X=0) is in bits 15-8 (high byte).
Byte 1 (odd address, X=1) is in bits 7-0 (low byte).

#### Char Pointer Representation

A char pointer is a 32-bit value stored in the TX register pair:

- T register: word base address (16-bit word address in memory)
- X register: byte index within the word (0 or 1)

The relationship between byte address and TX representation:

```
byte_addr = T * 2 + X
T = byte_addr >> 1       /* word address = byte address / 2     */
X = byte_addr & 1        /* byte index = byte address mod 2     */
```

#### Byte Access Instructions

- LBYT: Load the byte at position TX into the low 8 bits of A. The high
  8 bits of A are cleared (zero-extended, since CHAR_UNSIGNED).
- SBYT: Store the low 8 bits of A into the byte position specified by TX.
  The other byte in the word is not affected.

#### String Functions and Performance

String functions should be written in C. The compiler automatically
generates the correct LBYT/SBYT instructions for char pointer
dereferences, and calls cptr_add/cptr_sub for pointer increment/decrement.

Typical performance for a character-processing loop is approximately 17
instructions per character iteration. This includes the LBYT/SBYT, pointer
arithmetic via cptr_add, loop control, and comparison.

When performance is critical and byte-level access is not required, prefer
int arrays over char arrays. Word-sized operations avoid the TX pointer
overhead and byte extraction instructions entirely.

---

## 3. Summary of Key Constants

```
ARGINIT       = 32     /* bits; first arg at B + 2 words                */
AUTOINIT      = 16     /* bits; B-1 reserved for NNN, locals at B-2     */
MIN_NNN       = 62     /* minimum frame size in words                   */
MAX_NNN       = 127    /* maximum frame size (8-bit signed disp limit)  */
ALCHAR        = 16     /* alignment for all types = 16 bits             */
ALINT         = 16
ALLONG        = 16
ALSTRUCT      = 16
ALSTACK       = 16
CHAR_UNSIGNED = 1      /* char is unsigned by default                   */
FIELDOPS      = undef  /* no bitfield support                           */
FPREG         = B      /* frame pointer register                        */
```

---

## 4. References

- ND-100 Reference Manual (Norsk Data documentation)
- PCC (Portable C Compiler) source -- ND-100 machine-dependent files
- nd100x emulator CPU documentation
- ND-100 assembler (as) source and documentation
