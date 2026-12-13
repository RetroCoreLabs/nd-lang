# ND100 Byte Operation and Calling Convention Challenges

Technical reference for the fundamental mismatches between the C language
model and the ND100 minicomputer architecture, as implemented in the
Portable C Compiler (PCC) cross-compiler.

---

## Table of Contents

1. [Introduction](#1-introduction)
2. [ND100 Memory Architecture](#2-nd100-memory-architecture)
3. [Available Byte Instructions](#3-available-byte-instructions)
4. [Current Compiler Approach -- 32-Bit Char Pointers](#4-current-compiler-approach----32-bit-char-pointers)
5. [The `*s++` Problem -- Annotated Assembly](#5-the-s-problem----annotated-assembly)
6. [Architecture Comparison Table](#6-architecture-comparison-table)
7. [Optimization Strategies](#7-optimization-strategies)
8. [Impact on C Language Semantics](#8-impact-on-c-language-semantics)
9. [Stack and Calling Convention Challenges](#9-stack-and-calling-convention-challenges)
10. [Recommendations](#10-recommendations)
11. [Appendix](#11-appendix)

---

## 1. Introduction

The C programming language assumes byte-addressable memory: every `char`
occupies one addressable unit, and pointers can address individual bytes.
The ND100 is a 16-bit word-addressed minicomputer where the smallest
directly addressable unit is a 16-bit word. Each word holds two 8-bit
bytes, but the hardware cannot address individual bytes -- it can only
address words.

This fundamental mismatch affects:

- **Pointer sizes**: `char *` requires extra bits to encode byte position
  within a word, doubling pointer size from 16 to 32 bits.
- **Code generation**: Every byte access requires a multi-instruction
  sequence to select which half of a word to read or write.
- **Register allocation**: 32-bit char pointers consume register pairs
  (T+X), competing with long integers (A+D) for the same CLASSB
  register resources.
- **Runtime performance**: A simple `*s++` generates ~17 instructions
  where a byte-addressed machine like the PDP-11 needs only 1.
- **Calling conventions**: The ND100 has no hardware stack push/pop and
  uses JPL/EXIT for subroutine linkage, requiring software runtime
  routines (csav/cret) for frame management.

---

## 2. ND100 Memory Architecture

### Word and Byte Layout

The ND100 has 16-bit word memory. Each word holds two 8-bit bytes:

```
     Word at address W
    +--------+--------+
    | MSB    | LSB    |
    | bits   | bits   |
    | 15-8   | 7-0    |
    | (left) | (right)|
    +--------+--------+
      even      odd
      byte      byte
      X&1=0     X&1=1
```

### Byte Addressing via T and X Registers

The hardware provides byte-level access through a two-register scheme:

- **T register**: Points to the base word address of a character string
- **X register**: Byte index within the string

The addressing formula:

```
Effective word address = T + (X >> 1)
Byte selection         = X & 1
  0 = MSB (left byte, bits 15-8, "even")
  1 = LSB (right byte, bits 7-0, "odd")
```

This means X is a byte-granularity offset: incrementing X by 1 moves to
the next byte, incrementing by 2 moves to the next word.

**Reference**: `WORD_ADDRESSED` define at
`arch/nd100/macdefs.h:87`

### Endianness

The ND100 is big-endian (`TARGET_ENDIAN TARGET_BE` at
`arch/nd100/macdefs.h:93`). For register pairs used as 32-bit
values:

- **AD pair** (long): A = MSW (high 16 bits), D = LSW (low 16 bits)
- **TX pair** (char pointer): T = word address, X = byte offset
- **In memory**: MSW stored at lowest address, LSW at highest address

---

## 3. Available Byte Instructions

The ND100 provides hardware instructions for byte access, unlike some
word-addressed machines (e.g., Data General Nova) that must use software
subroutines.

### LBYT -- Load Byte (opcode 142200 octal)

Loads a single byte into the A register.

```
Algorithm:
  word_addr = T + (X >> 1)
  word = memory[word_addr]
  if (X & 1) == 1:     // odd = right/LSB byte
      A = word & 0xFF
  else:                 // even = left/MSB byte
      A = (word >> 8) & 0xFF
  A bits 8-15 are cleared.
```

**Registers used**: T (base), X (offset), A (result)
**Side effects**: A bits 8-15 always cleared (zero-extended)
**Code generation**: `arch/nd100/table.c:475-490`

```c
/* UMUL for unsigned char pointer dereference */
{ UMUL,   INAREG,
    SBREG, TPTRTO|TUCHAR,
    SOREG, TUCHAR,
        NEEDS(NREG(A, 1), NRES(RegA), NSL(A),
            NEVER(RegA), NLEFT(RegTX)), RESC1,
        "	lbyt\n", },
```

For signed char, additional sign-extension code follows the LBYT:

```c
/* UMUL for signed char pointer dereference */
{ UMUL,   INAREG,
    SBREG, TPTRTO|TCHAR,
    SOREG, TCHAR,
        NEEDS(NREG(A, 2), NRES(RegA),
            NSL(A), NEVER(RegA), NLEFT(RegTX)), RESC1,
        "	lbyt\n"
        "	saZa 0377\n"
        "	bskp zro 070 A1\n"
        "	  radd cm1 sZa dZA\n", },
```

### SBYT -- Store Byte (opcode 142600 octal)

Stores A register bits 0-7 into a byte position, leaving the other byte
in the word unchanged.

```
Algorithm:
  word_addr = T + (X >> 1)
  if (X & 1) == 1:     // odd = right/LSB byte
      memory[word_addr] = (memory[word_addr] & 0xFF00) | (A & 0xFF)
  else:                 // even = left/MSB byte
      memory[word_addr] = (memory[word_addr] & 0x00FF) | ((A & 0xFF) << 8)
  A register is unchanged.
```

**Registers used**: T (base), X (offset), A (source byte)
**Code generation**: `arch/nd100/table.c:232-236`

```c
/* Char assignment to memory via SBYT */
{ ASSIGN, FOREFF|INAREG,
    SNAME|SOREG, TCHAR|TUCHAR,
    SAREG,       TCHAR|TUCHAR,
        NEEDS(NLEFT(RegTX), NRIGHT(RegA)), RDEST,
        "	sbyt\n", },
```

### MOVB -- Block Byte Move (opcode 140131 octal)

Moves a block of bytes from source to destination.

```
Registers:
  Source:      A (word address), D (field descriptor)
  Destination: X (word address), T (field descriptor)

Field descriptor format (D and T registers):
  Bits 0-11:  byte count (length)
  Bit 14:     APT flag (alternative page table)
  Bit 15:     starting byte position (0=MSB, 1=LSB)

Direction: determined by comparing source and destination addresses.
  If X < A: high-to-low copy
  If X >= A: low-to-high copy

After execution:
  D bits 0-11 cleared (count = 0)
  T bits 0-11 cleared
  A and X point past end of copied data
```

### MOVBF -- Block Byte Move Forward (opcode 140132 octal)

Same as MOVB but with overlap checking. If the destination overlaps the
source in a way that would corrupt data (destination starts within the
source range), the instruction returns without skip (error condition).

### BFILL -- Byte Fill (opcode 140130 octal)

Fills a range of bytes with a single byte value.

```
Registers:
  X:   destination word address
  T:   field descriptor (bits 0-11 = count, bit 15 = start position)
  A:   fill byte (bits 0-7)

After execution:
  T bits 0-11 cleared (count = 0)
  T bit 15 and X updated to point past end of filled area
```

### Key Point: Minimum Cost of Byte Access

Every single-byte access requires at minimum:

```
ldt <source>     # Load base word address into T
ldx <source>     # Load byte offset into X
lbyt             # Load byte into A
```

That is 3 instructions just to read one byte. Writing requires the same
setup plus SBYT. Compare with the PDP-11 where `movb (r2),r0` loads a
byte in a single instruction.

**References**:
- CPU emulator: `~/repos/nd100x/src/cpu/cpu_instr.c` (LBYT at line
  1615, SBYT at line 1641, BFILL at line 475, MOVB/MOVBF at line 2760)
- CPU documentation: `~/repos/nd100x/docs/cpu_documentation.md`

---

## 4. Current Compiler Approach -- 32-Bit Char Pointers

The PCC ND100 backend represents `char *` and `unsigned char *` as
32-bit values using a register pair (T for word address, X for byte
offset), while all other pointers remain 16 bits.

### SZPOINT -- Conditional Pointer Size

`arch/nd100/macdefs.h:48`:

```c
#define SZPOINT(t) ((t) == (PTR|CHAR) || (t) == (PTR|UCHAR) ? 32 : 16)
```

This means:
- `char *`, `unsigned char *` = 32 bits (2 words)
- `int *`, `long *`, `struct foo *`, etc. = 16 bits (1 word)

### szty -- Stack Slot Count

`arch/nd100/macdefs.h:114-117`:

```c
#define szty(t) ((t) == DOUBLE ? 3 : \
    ((t) == LONGLONG || (t) == ULONGLONG) ? 4 : \
    ((t) == (PTR|CHAR) || (t) == (PTR|UCHAR)) ? 2 : \
    ((t) == LONG || (t) == ULONG) ? 2 : 1)
```

Char pointers occupy 2 words on the stack, same as `long`.

### Register Classes

`arch/nd100/macdefs.h:119-163`:

```
Class A (SAREG): Single 16-bit registers
  RegA(0), RegD(1), RegT(2), RegX(3) -- all TEMPREG

Class B (SBREG): 32-bit register pairs
  RegAD(7) -- A+D pair, used for long/ulong
  RegTX(9) -- T+X pair, used for char pointers

Class C (SCREG): 48-bit register triple
  RegADT(8) -- A+D+T triple, used for 48-bit floats
```

Char pointers share CLASSB with longs. The PCLASS macro
(`macdefs.h:154-157`) assigns char pointers to SBREG:

```c
#define PCLASS(p) \
    (p->n_type == LONG || p->n_type == ULONG) ? SBREG : \
    (p->n_type == FLOAT) ? SCREG : \
    (p->n_type == (PTR|CHAR) || p->n_type == (PTR|UCHAR)) ? SBREG : SAREG
```

The RETREG macro (`macdefs.h:169-170`) returns char pointers in RegTX:

```c
#define RETREG(t) (t==LONG || t==ULONG ? RegAD : t==DOUBLE ? RegADT : \
                   (t==(PTR|CHAR) || t==(PTR|UCHAR)) ? RegTX : RegA)
```

### Function Call Convention for Char Pointers

`arch/nd100/code.c:265-300` (mycallspec):

- Return value for `char *`, `unsigned char *`, `void *`: RegTX
- All arguments passed on stack (AV_STK flag)
- Char pointer arguments stored as 2 words via ZC escape code

`arch/nd100/local2.c:392-398` (zzzcode 'C'):

```c
case 'C': /* emit store in a FUNARG (char *) */
    if (regno(getlr(p, 'L')) == RegAD) {
        printf("\tstd ,b %d\n", stkcallpos+p->n_rval);
    } else
        printf("\tstt ,b %d\n\tstx ,b %d\n",
            stkcallpos+p->n_rval, stkcallpos+p->n_rval+1);
    break;
```

### Pointer Conversions

`arch/nd100/table.c:103-122`:

**Word pointer to char pointer** (zero-extend): Copy word address into
T, clear X (byte offset 0 = MSB of first word):

```c
{ PCONV, INBREG,
    SAREG, TPOINT|TWORD,
    SBREG, TPTRTO|TCHAR|TUCHAR,
        NEEDS(NREG(B, 1)), RESC1,
        "	rclr dU1\n	copy sAL dA1\n", },
```

**Char pointer to word pointer** (truncate): Just copy T register,
discarding X:

```c
{ PCONV, INAREG,
    SBREG, TPTRTO|TCHAR|TUCHAR,
    SAREG, TPOINT|TWORD,
        NEEDS(NREG(A, 1)), RESC1,
        "	copy sZI dA1 # cp2wp\n", },
```

### Char Parameter Promotion

`arch/nd100/code.c:175-180` (bfcode):

```c
for (i = 0; i < n; i++) {
    if (a[i]->stype == CHAR)
        a[i]->stype = INT;
    if (a[i]->stype == UCHAR)
        a[i]->stype = UNSIGNED;
}
```

Char and unsigned char parameters are promoted to int/unsigned at
function entry. This means the byte-narrowing overhead only applies to
`*charptr` dereference operations, not to char-typed local variables.

---

## 5. The `*s++` Problem -- Annotated Assembly

The following walkthrough uses the `putstr` function from
`tests/nd100/hello.c`:

```c
void
putstr(char *s)
{
    while (*s)
        putch(*s++);
}
```

### Generated Assembly

From `tests/nd100/hello.expected:22-49`:

```
    .globl _putstr
_putstr:
    copy sl da                  # Save return address (L -> A)
    jpl i [.word csav ]        # Call prologue routine
    .word 03                   # Frame size: 3 words for locals
```

**Stack frame after csav**:

```
B+2: char *s (T component, word address)    -- arg passed by caller
B+3: char *s (X component, byte offset)     -- arg passed by caller
B-1: temp word 1
B-2: temp word 2
B-3: temp word 3 (argument slot for putch call)
```

### Loop: Null Check (6 instructions)

```
L269:
    ldt ,b 2                   # Load T = word base from stack arg
    ldx ,b 3                   # Load X = byte offset from stack arg
    lbyt                       # Load byte at T[X>>1] sel by X&1 -> A
    copy sa dd                 # Copy A to D for testing
    skp dd ueq 0               # Skip next if D == 0 (null terminator)
    jmp L271                   # Jump to exit if null
```

This loads the current `char *s` from the stack, dereferences it via
LBYT, and tests for the null terminator. Six instructions just to check
`*s != 0`.

### Loop: Dereference + Increment + Call (11 instructions)

```
    ldd ,b 2                   # Load T,X pair as double-word from stack
    std ,b -2                  # Save pre-increment copy to temp
    copy sb dx                 # Copy B to X (for B-relative addressing)
    min ,b 3                   # Increment byte offset on stack (s++)
    ldt ,b -2                  # Load T from saved pre-increment copy
    ldx ,b -1                  # Load X from saved pre-increment copy
    lbyt                       # Load the byte (*s before increment)
    copy sa dt                 # Copy byte value to T for argument
    stt ,b -3                  # Store argument on stack for putch
    jpl i [.word _putch]       # Call putch(byte_value)
    jmp L269                   # Loop back to null check
```

This performs `*s++`: it saves the current pointer, increments the byte
offset, dereferences the saved pointer, and passes the result as an
argument.

### Loop Exit

```
L271:
    jmp i [.word cret ]        # Restore frame and return
```

### Instruction Count Summary

**Per loop iteration**: ~17 instructions

| Phase | Instructions | Purpose |
|-------|:---:|---------|
| Null check | 6 | Load T,X, LBYT, test, branch |
| Save pre-increment ptr | 2 | LDD, STD |
| Post-increment | 2 | COPY, MIN |
| Dereference (again) | 3 | LDT, LDX, LBYT |
| Pass argument | 2 | COPY, STT |
| Call and loop | 2 | JPL, JMP |

Note the LBYT is executed **twice** per iteration: once for the null
check and once for the dereference. This is because `*s` is evaluated
independently in the while condition and the function argument.

### Comparison: Word-Sized Chars (3 instructions in loop body)

If chars were stored as full 16-bit words (each char in its own word):

```
    lda ,b 2                   # Load word (the char value)
    min ,b 2                   # Increment pointer (word pointer, +1)
    sta ,b -1                  # Store argument for putch
```

Three instructions for dereference + increment + argument push. The null
check would add ~2 more (test + branch), for ~5 total. That is 3.4x
fewer instructions than the current approach.

### Comparison: PDP-11 (1 instruction)

```
    movb (r2)+,-(sp)           # Dereference, post-increment, push
```

One instruction does dereference, post-increment, and argument push.
The PDP-11's byte-addressed memory and auto-increment addressing modes
make this possible.

---

## 6. Architecture Comparison Table

| Aspect | ND100 (current) | PDP-11 | Nova |
|--------|:---:|:---:|:---:|
| Memory model | Word-addressed | Byte-addressed | Word-addressed |
| Word size | 16 bits | 16 bits | 16 bits |
| `char *` size | 32 bits | 16 bits | 16 bits |
| HW byte instr. | LBYT, SBYT, MOVB, BFILL | MOVB, CMPB, BISB, etc. | None |
| Byte access method | T+X register pair | Direct addressing | Software subroutines |
| `*s++` instr. | ~17 | ~1-2 | ~5-8 |
| SZPOINT macro | Conditional (32 for char) | 16 for all | 16 for all |
| Pointer register class | CLASSB (pair) | Single register | Single register |

### Nova Approach (16-bit byte pointers with software subroutines)

The Nova uses 16-bit pointers for ALL types including `char *`, with
SZPOINT always 16 (`arch/nova/macdefs.h:48`):

```c
#define SZPOINT(t) 16
```

Byte access is performed via software subroutines `lbyte` and `sbyte`
(`arch/nova/README:114-144`). The pointer value itself encodes the
byte address: bit 0 selects the byte within the word, bits 1-15 give
the word address. This means:

- Uniform pointer size: no special register class needed
- Simpler register allocation
- But: halves the addressable range (15-bit word address = 32K words)
- Each byte access has ~8 instruction overhead (subroutine call)
- No hardware acceleration (Nova has no LBYT equivalent)

### ND100 Advantage Over Nova

The ND100 has LBYT/SBYT hardware instructions that the Nova lacks. If
the ND100 used the Nova-style 16-bit encoded byte pointers, the decode
sequence would be:

```
; Decode 16-bit byte pointer in register A into T,X
copy sa dx              # Copy pointer to X
copy sa dt              # Copy pointer to T
sha dt zin 01           # T = ptr >> 1 (word address)
; X already has ptr, and X&1 selects byte
lbyt                    # Hardware byte load
```

Four instructions to decode and load, versus the Nova's ~8-instruction
software subroutine. The ND100's LBYT/SBYT hardware would make 16-bit
encoded byte pointers significantly faster than the Nova approach.

---

## 7. Optimization Strategies

### Option A: 16-Bit Encoded Byte Pointers (Nova Approach)

Encode the byte address as `word_addr * 2 + byte_sel` in a single
16-bit value. Decode at access time.

**Encoding**: `byte_ptr = word_addr << 1 | byte_offset`
**Decoding**: `T = ptr >> 1`, `X = ptr & 1`, then LBYT

**Pros**:
- Uniform 16-bit pointer size for ALL types
- Simpler register allocation (no CLASSB needed for char pointers)
- Eliminates 2-word stack slots for char pointer arguments
- `*s++` becomes ~7 instructions (decode + LBYT + increment + arg)
- ND100 LBYT/SBYT hardware makes decode cheaper than Nova subroutines

**Cons**:
- Halves addressable range from 64K words to 32K words (may be fine for
  many applications -- ND100 user space is often 64K words max anyway)
- Adds decode overhead per byte access (shift + mask)
- Arithmetic on byte pointers needs care (`ptr + n` adds bytes not words)
- ABI-incompatible with current approach

**Complexity**: Medium. Requires changes to SZPOINT, pointer arithmetic
templates, UMUL templates, and PCONV handling.

### Option B: Treat Chars as 16-Bit Words

Store each char in a full 16-bit word. Eliminates all byte overhead.

**Pros**:
- `*s++` drops to ~3 instructions (word load, increment, store arg)
- No special register class needed for char pointers
- Maximum code simplicity
- No runtime overhead

**Cons**:
- Doubles string memory usage
- Incompatible with packed external data (hardware I/O, file formats,
  network protocols)
- `sizeof(char)` semantics become problematic (C standard requires
  `sizeof(char) == 1`, but `SZCHAR` would need to equal `SZINT`)
- Existing string constants in .data would need format changes

**Complexity**: Low for compiler changes, but high semantic impact.

### Option C: Peephole Optimization of Current Approach

Keep 32-bit char pointers. Optimize common sequences.

**Specific optimizations**:
1. **Eliminate double LBYT**: When `*s` appears in both the while
   condition and the function argument, reuse the first LBYT result
   instead of loading T,X and executing LBYT again.
2. **Cache T,X across non-calling iterations**: If T,X are loaded for
   `*s` and no function call clobbers them, reuse across iterations.
3. **Combine increment and dereference**: For `*s++`, perform the
   increment on X directly rather than save/restore the full pair.

**Estimated savings**: ~3-4 instructions per iteration (from ~17 to ~13).

**Pros**:
- No ABI changes
- Low risk of breaking existing code
- Can be implemented incrementally

**Cons**:
- Limited gains -- still fundamentally 32-bit pointers
- Complex pattern matching in peephole optimizer
- Only helps specific code patterns

**Complexity**: Low risk, medium implementation effort.

### Option D: Compiler Flag to Select Strategy

`-mchar-mode=packed|word|byte16`

- `packed`: Current 32-bit T+X approach (default, full compatibility)
- `word`: Treat chars as 16-bit words (Option B)
- `byte16`: 16-bit encoded byte pointers (Option A)

**Pros**:
- Maximum flexibility
- Programmer chooses per compilation unit
- Can use `word` mode for performance-critical string code
- Can use `packed` mode for external-data-compatible code

**Cons**:
- ABI incompatibility between modes (cannot link objects compiled with
  different modes if they pass char pointers across boundaries)
- Increases testing burden
- Complexity in maintaining three code paths

**Complexity**: High. Each mode needs its own set of table.c templates.

### Option E: MOVB/BFILL for String Operations

Use ND100 block byte instructions for standard library string functions:
`memcpy`, `memset`, `strlen`, `strcpy`, `strncpy`, `memcmp`.

**Implementation**: Provide hand-written assembly versions of these
functions using MOVB (for memcpy/strcpy), BFILL (for memset), and
LBYT loops (for strlen/memcmp).

**Pros**:
- Significant speedup for bulk string operations
- No ABI changes required
- Benefits any pointer representation strategy
- MOVB handles arbitrary byte alignment automatically

**Cons**:
- Only helps library-level operations, not individual `*s++` patterns
- Requires writing assembly runtime library
- MOVB/BFILL have specific register setup requirements

**Complexity**: Low (isolated library routines). Always beneficial.

### Option F: Register Caching Across Loop Iterations

Keep T,X loaded across iterations where no function call clobbers them.

For loops that do NOT contain function calls (e.g., `strlen`):

```c
int strlen(char *s) {
    int n = 0;
    while (*s++) n++;
    return n;
}
```

The compiler could keep T,X loaded across the loop, only incrementing X
each iteration. This avoids reloading T,X from the stack every time.

**Pros**:
- Significant reduction for non-calling loops
- No ABI changes

**Cons**:
- Only helps loops without function calls (T,X are caller-saved and
  clobbered by any JPL)
- Requires dataflow analysis to prove T,X are not clobbered
- Limited applicability

**Complexity**: Medium. Requires register allocator changes.

---

## 8. Impact on C Language Semantics

### sizeof(char) Must Remain 1

The C standard requires `sizeof(char) == 1`. The current implementation
achieves this with `SZCHAR 8` (`macdefs.h:39`). Option B (word-sized
chars) would need `SZCHAR == SZINT == 16`, which makes `sizeof(char) ==
sizeof(int) == 1`. This is technically legal in C but unusual and breaks
assumptions in portable code (e.g., `CHAR_BIT` would be 16).

### Pointer Casting

Casting between `int *` and `char *` requires conversion code because
they have different sizes:

- `(char *)int_ptr`: Zero-extends the 16-bit word pointer into a 32-bit
  T,X pair (T = word address, X = 0 meaning MSB)
- `(int *)char_ptr`: Truncates the 32-bit pair to the T component only

These conversions are handled by PCONV entries in `table.c:103-122` and
in `local.c:93-110` (clocal PCONV case).

### void Pointer Handling

`void *` is treated as 32-bit (same as char pointer) in mycallspec
(`code.c:283`):

```c
} else if (t == (PTR|CHAR) || t == (PTR|UCHAR) || t == (PTR|VOID)) {
    cs->rv.reg[0] = RegTX;
```

This means `void *` has the same overhead as `char *`.

### Default Unsigned Char

`CHAR_UNSIGNED` is defined (`macdefs.h:86`), making `char` default to
`unsigned char`. This is significant because LBYT already clears A bits
8-15 (zero-extends), so no additional sign-extension is needed for the
common case of `TUCHAR`. Only `signed char` (TCHAR) requires extra
instructions after LBYT (see `table.c:475-483`).

---

## 9. Stack and Calling Convention Challenges

The ND100 lacks the hardware stack operations found on most architectures.
It has no PUSH, POP, CALL, or RET instructions. Instead, function calls
and stack management are implemented through software conventions using
the JPL instruction and runtime support routines.

### 9.1. The ND100 Subroutine Linkage Model

**JPL (Jump and Place Link)**: The only hardware subroutine call mechanism.
JPL saves the return address (the address of the instruction after JPL)
in the **L register** (Link register), then jumps to the target address.

```
jpl target     # L = PC+1, then PC = target
```

**Critical limitation**: JPL overwrites the L register. If function A
calls function B, and function B calls function C, then B's return
address in L is destroyed when B calls C. There is no hardware stack to
automatically save return addresses.

**EXIT**: Returns to the address stored in L. Used for leaf functions
that make no further calls. Non-leaf functions cannot use EXIT directly
because L has been overwritten by nested calls.

### 9.2. The csav/cret Runtime Routines

The compiler generates calls to two runtime assembly routines, `csav`
(C save) and `cret` (C return), which implement a software stack frame
protocol.

**Function prologue** (`arch/nd100/local2.c:47-62`):

```c
void
prologue(struct interpass_prolog *ipp)
{
    if (ipp->ipp_flags & IF_VISIBLE)
        printf("	.globl %s\n", ipp->ipp_name);
    printf("%s:\n", ipp->ipp_name);
    printf("	copy sl da\n");
    printf("	jpl i [.word csav ]\n");
    printf("	.word 0%o\n", p2maxautooff + maxargsz);
    stkcallpos = -(p2maxautooff + maxargsz);
}
```

**Function epilogue** (`arch/nd100/local2.c:64-71`):

```c
void
eoftn(struct interpass_prolog *ipp)
{
    if (ipp->ipp_ip.ip_lbl == 0)
        return;
    printf("	jmp i [.word cret ]\n");
    maxargsz = 0;
}
```

**Generated assembly sequence for every function**:

```
_funcname:
    copy sl da                 # Step 1: Save L register into A
    jpl i [.word csav ]        # Step 2: Call csav (L now = addr of .word)
    .word <frame_size>         # Step 3: Inline data: stack frame size
    ; ... function body ...
    jmp i [.word cret ]        # Step N: Call cret to return
```

**Step-by-step explanation**:

1. `copy sl da` -- The function was reached via JPL, so L contains the
   return address back to the caller. Copy L into A before it gets
   clobbered by the next JPL.

2. `jpl i [.word csav]` -- Jump to the csav runtime routine. This
   clobbers L with the address of the `.word` directive (the instruction
   after JPL). csav uses this to read the frame size.

3. `.word <frame_size>` -- Inline data word read by csav. Contains the
   number of words to allocate on the stack for local variables and
   outgoing call arguments. The frame size is calculated as
   `p2maxautooff + maxargsz` (auto variable space + maximum argument
   space needed by any call this function makes).

**What csav must do** (based on the Nova reference implementation in
`arch/nova/README:87-102` and the ND100 calling convention):

1. Read the frame size from the word after the JPL (`[L]`)
2. Calculate the return-to-function address as L+1 (skip past .word)
3. Save the caller's return address (currently in A) on the stack
4. Save the old frame pointer (B register) on the stack
5. Set B = new frame pointer (current stack position)
6. Allocate frame by adjusting the stack pointer downward by frame_size
7. Jump to L+1 (first real instruction of the function)

**What cret must do**:

1. Restore the caller's frame pointer (old B) from the stack
2. Deallocate the stack frame
3. Retrieve the saved return address
4. Jump to the saved return address

### 9.3. Stack Frame Layout

The ND100 stack grows **downward** (toward lower addresses).
`STACK_DOWN` is defined in `macdefs.h:88`.

```
Higher addresses
+------------------+
| Arg 1 (if multi) |  B + 3   (or B+4 for 2nd word of 32-bit arg)
+------------------+
| Arg 0            |  B + 2   (ARGINIT = 32 bits = 2 words above B)
+------------------+
| Saved ret addr   |  B + 1   (caller's return address, saved by csav)
+------------------+
| Saved old B      |  B + 0   (previous frame pointer, saved by csav)
+------------------+ <-- B (frame pointer) points here
| Local var 0      |  B - 1   (AUTOINIT = 0, first local 1 word below)
+------------------+
| Local var 1      |  B - 2
+------------------+
| ...              |
+------------------+
| Outgoing arg 0   |  B - (maxauto + 1)
+------------------+
| Outgoing arg 1   |  B - (maxauto + 2)
+------------------+
Lower addresses (stack grows this way)
```

**Key constants** (`macdefs.h:94-95`):
- `AUTOINIT 0` -- First local variable at offset 0 below B (i.e., B-1
  in the first slot)
- `ARGINIT 32` -- Arguments start 32 bits (2 words) above B. The two
  words at B+0 and B+1 hold the saved frame pointer and return address.

### 9.4. The B Register as Frame Pointer

The B register serves as the frame pointer (`FPREG RegB`,
`macdefs.h:172`). All local variables and arguments are accessed via
B-relative addressing:

```
lda ,b 2       # Load first argument (B+2)
lda ,b -1      # Load first local variable (B-1)
sta ,b -3      # Store to outgoing argument slot
```

The B register is NOT available for general computation. It is always
reserved for frame access (`RSTATUS` at `macdefs.h:141-143` shows RegB
has status 0, meaning not allocatable).

### 9.5. The SP Problem: Stack Pointer in Memory

The ND100 has no dedicated stack pointer register. The stack pointer
must be maintained in a memory location (similar to the Nova where SP
is in zero page). The `STKREG` define references `SP`
(`macdefs.h:173`), but the actual stack manipulation is handled entirely
by the csav/cret routines.

This means:
- **No hardware push/pop**: Every argument "push" is actually a store
  relative to B at a pre-calculated offset
- **No stack adjustment per call**: The compiler pre-allocates the
  maximum argument space needed by any call in the function (tracked by
  `maxargsz` in `local2.c:38`)
- **Arguments written to fixed offsets**: FUNARG stores go to
  `stkcallpos + p->n_rval` relative to B

### 9.6. Argument Passing Without Push/Pop

Since there is no hardware stack push, arguments are stored into
pre-allocated stack slots using B-relative addressing:

**Word argument** (`local2.c:387-390`, zzzcode 'B'):

```c
case 'B':
    printf("\tst%s ,b %d\n", rnames[regno(getlr(p, 'L'))],
        stkcallpos+p->n_rval);
    break;
```

Generates: `sta ,b -3` (store A register at B-relative offset)

**Char pointer argument** (`local2.c:392-398`, zzzcode 'C'):

```c
case 'C':
    if (regno(getlr(p, 'L')) == RegAD) {
        printf("\tstd ,b %d\n", stkcallpos+p->n_rval);
    } else
        printf("\tstt ,b %d\n\tstx ,b %d\n",
            stkcallpos+p->n_rval, stkcallpos+p->n_rval+1);
    break;
```

Generates: `stt ,b -2` + `stx ,b -1` (store T,X pair at B-relative offset)

**Long argument**: Uses STD to store the A,D pair as a double word.

### 9.7. Function Calls via JPL

All function calls use JPL with indirect addressing through inline word
constants (`table.c:515-621`):

**Direct call to named function**:

```c
{ CALL, FOREFF,
    SCON, TANY,
    SANY, TANY,
        0, 0,
        "	jpl i [.word CL]\n", },
```

Generates: `jpl i [.word _funcname]`

**Indirect call via register**:

```c
{ CALL, FOREFF,
    SAREG, TANY,
    SANY, TANY,
        0, 0,
        "	jpl 0,AL\n", },
```

Generates: `jpl 0,a` (call through A register)

### 9.8. Maximum Argument Pre-Allocation

The compiler scans all CALL nodes in a function to determine the largest
argument block needed, then pre-allocates that space in the stack frame:

`arch/nd100/local2.c:709-720`:

```c
static void
sumasz(NODE *p, void *v)
{
    struct attr *ap;

    if (p->n_op != CALL)
        return;
    if ((ap = attr_find(p->n_ap, ATTR_STKADJ)) == NULL)
        comperr("sumasz");
    if (maxargsz < ap->iarg(0))
        maxargsz = ap->iarg(0);
}
```

`myreader()` walks all IR nodes calling `sumasz` to find the maximum.
The prologue then allocates `p2maxautooff + maxargsz` words.

This means:
- A function calling both `f(int)` (1 word) and `g(long, long)` (4 words)
  pre-allocates 4 words for outgoing arguments
- The space is reused for each call
- No stack adjustment happens between calls

### 9.9. Example: Complete Call Sequence

From `tests/nd100/hello.expected`, `_main` calling `_putstr`:

```
_main:
    copy sl da                 # Save return address
    jpl i [.word csav ]        # Setup frame
    .word 02                   # 2 words for locals/args
L275:
L279:
    lda [.word L281]           # Load address of string constant
    rclr dd                    # Clear D (zero-extend to char ptr)
    std ,b -2                  # Store char ptr arg at B-2 (T,X pair)
    jpl i [.word _putstr]      # Call putstr
L277:
    jmp i [.word cret ]        # Return
```

The string literal address is loaded as a word pointer, zero-extended
into the AD pair (which overlaps with TX when storing), then stored as
a 2-word char pointer argument before the JPL call.

### 9.10. Costs and Challenges

**Per-function overhead**:
- Prologue: 3 words of code (`copy sl da`, `jpl i [.word csav]`,
  `.word <size>`) + csav routine execution (~10 instructions)
- Epilogue: 1 instruction (`jmp i [.word cret]`) + cret routine
  execution (~6 instructions)
- Total: ~16+ instructions of overhead per function call/return

**Register pressure from calls**:
- JPL clobbers L register
- After JPL, the called function's csav clobbers A, B, and potentially
  D, T, X
- All registers except B (restored by cret) are caller-saved
- This means any register values needed after a call must be saved to
  the stack before the call and reloaded after

**Comparison with hardware-stack architectures**:
- PDP-11: `jsr r5,_func` + `rts r5` -- 2 instructions, hardware saves/restores
- x86: `call _func` + `ret` -- 2 instructions, hardware push/pop
- ND100: 3+1 instruction prologue/epilogue + ~16 instructions in
  csav/cret runtime

**Implications for optimization**:
- Leaf functions (no nested calls) could skip csav/cret entirely,
  using EXIT directly from L
- Currently NOT implemented: every function goes through csav/cret
- Inlining small functions (especially single-use like `putch`) would
  eliminate the call overhead entirely

---

## 10. Recommendations

### Immediate (low risk, incremental improvement)

1. **Peephole optimization (Option C)**: Eliminate redundant LBYT
   sequences where the same char pointer is dereferenced twice. Estimated
   savings: ~3-4 instructions per loop iteration in common patterns.

2. **Leaf function optimization**: Detect functions that make no nested
   calls and skip csav/cret, using EXIT directly. Saves ~16 instructions
   per leaf function call.

### Medium-term (significant gains, moderate effort)

3. **Investigate 16-bit byte pointers (Option A)**: This offers the
   largest potential gain by unifying pointer sizes. The ND100's LBYT/SBYT
   hardware makes the decode overhead (~4 instructions) much smaller than
   the Nova's software subroutines (~8 instructions). Requires careful
   analysis of addressable range impact.

4. **Implement MOVB/BFILL string operations (Option E)**: Write assembly
   runtime routines for memcpy, memset, strlen, strcpy using the block
   byte instructions. Always beneficial regardless of pointer strategy.

### Long-term (maximum flexibility)

5. **Compiler flag (Option D)**: Allow `-mchar-mode=` selection for
   different pointer strategies per compilation unit. Useful for mixed
   workloads where some code needs packed byte compatibility and other
   code prioritizes performance.

6. **Function inlining for small helpers**: Inline trivial functions to
   eliminate csav/cret overhead. Particularly beneficial for I/O
   character-at-a-time functions.

---

## 11. Appendix

### A. Register Map

| Register | PCC Name | Purpose | Allocatable | Class |
|----------|----------|---------|:-----------:|-------|
| A | RegA (0) | Accumulator, general purpose | Yes | CLASSA |
| D | RegD (1) | Data, LSW of AD pair | Yes | CLASSA |
| T | RegT (2) | Temp, MSW of TX pair, byte base addr | Yes | CLASSA |
| X | RegX (3) | Index, LSW of TX pair, byte offset | Yes | CLASSA |
| L | RegL (4) | Link register (return address) | No | -- |
| B | RegB (5) | Frame pointer | No | -- |
| P | RegP (6) | Program counter | No | -- |
| AD | RegAD (7) | A+D pair for 32-bit long | Yes | CLASSB |
| ADT | RegADT (8) | A+D+T triple for 48-bit float | Yes | CLASSC |
| TX | RegTX (9) | T+X pair for char pointers | Yes | CLASSB |

**Register overlap constraints** (`macdefs.h:146-150`):
- RegA overlaps with RegAD, RegADT
- RegD overlaps with RegAD, RegADT
- RegT overlaps with RegTX, RegADT
- RegX overlaps with RegTX
- Using RegADT (float) consumes A, D, and T simultaneously

### B. SZPOINT Across Word-Addressed PCC Targets

| Target | SZPOINT definition | Char ptr size | Strategy |
|--------|-------------------|:---:|----------|
| ND100 | `(t)==(PTR\|CHAR)\|\|(t)==(PTR\|UCHAR) ? 32 : 16` | 32 bits | T+X register pair |
| Nova | `16` | 16 bits | Software lbyte/sbyte subroutines |
| PDP-10 | `36` (all pointers) | 36 bits | Native 36-bit word |

### C. Full hello.c Source and Annotated Assembly

**Source** (`tests/nd100/hello.c`):

```c
void
putch(int d)
{
    int tv;

    do {
        asm("iox 0306" : "=a"(tv));
    } while ((tv & 010) == 0);
    asm("iox 0305" : : "a"(d));
}

void
putstr(char *s)
{
    while (*s)
        putch(*s++);
}

main()
{
    putstr("Hello World\n");
}
```

**Full annotated assembly** (`tests/nd100/hello.expected`):

```
        .text

; === putch(int d) ===
        .globl _putch
_putch:
        copy sl da                     ; Save return addr
        jpl i [.word csav ]           ; Call prologue
        .word 01                       ; 1 word for locals
L249:                                  ; Function entry
L253:                                  ; do {
L259:
        iox 0306                       ;   tv = inport(0306) [inline asm]
        sta ,b -1                      ;   store tv to local
L257:
        lda ,b -1                      ;   load tv
        sat 010                        ;   A = 010 (mask)
        rand st da                     ;   A = tv & 010
        jaz L259                       ;   if (A==0) goto L259 (loop)
L255:                                  ; } while ((tv & 010) == 0);
        lda ,b 2                       ; load argument d
        iox 0305                       ; outport(0305, d) [inline asm]
L251:
        jmp i [.word cret ]           ; return

; === putstr(char *s) ===
        .globl _putstr
_putstr:
        copy sl da                     ; Save return addr
        jpl i [.word csav ]           ; Call prologue
        .word 03                       ; 3 words for locals/args
L263:                                  ; Function entry
L267:                                  ; while loop setup
L269:                                  ; Loop top: while (*s)
        ldt ,b 2                       ;   Load s.T (word base)
        ldx ,b 3                       ;   Load s.X (byte offset)
        lbyt                           ;   A = *s (byte load)
        copy sa dd                     ;   D = A (for testing)
        skp dd ueq 0                   ;   skip if D == 0
        jmp L271                       ;   exit loop if null
        ldd ,b 2                       ;   Load s as double (T,X)
        std ,b -2                      ;   Save pre-increment copy
        copy sb dx                     ;   X = B (frame ptr for MIN)
        min ,b 3                       ;   s.X++ (post-increment)
        ldt ,b -2                      ;   Reload saved T
        ldx ,b -1                      ;   Reload saved X
        lbyt                           ;   A = *s (pre-increment value)
        copy sa dt                     ;   T = A (byte value for arg)
        stt ,b -3                      ;   Store arg for putch
        jpl i [.word _putch]          ;   Call putch(*s)
        jmp L269                       ;   Loop back
L271:                                  ; End of while
L265:
        jmp i [.word cret ]           ; return

; === main() ===
        .globl _main
_main:
        copy sl da                     ; Save return addr
        jpl i [.word csav ]           ; Call prologue
        .word 02                       ; 2 words for locals/args
L275:                                  ; Function entry
L279:
        lda [.word L281]               ; A = address of string literal
        rclr dd                        ; D = 0 (zero-extend to char ptr)
        std ,b -2                      ; Store char ptr arg (T,X pair)
        jpl i [.word _putstr]         ; Call putstr("Hello World\n")
L277:
        jmp i [.word cret ]           ; return

; === Data section ===
        .data
L281:
        .ascii "Hello World\012\0"     ; String literal (packed bytes)
```

### D. Key Source File References

| File | Purpose |
|------|---------|
| `arch/nd100/macdefs.h` | SZPOINT, register classes, WORD_ADDRESSED, stack defines |
| `arch/nd100/table.c` | Code generation templates for LBYT/SBYT, PCONV, calls |
| `arch/nd100/code.c` | mycallspec, bfcode (char promotion), function ABI |
| `arch/nd100/local.c` | offcon, PCONV handling, clocal optimizations |
| `arch/nd100/local2.c` | Prologue/epilogue (csav/cret calls), FUNARG emission, register names |
| `arch/nova/macdefs.h` | Nova SZPOINT=16 for all pointers (comparison) |
| `arch/nova/README` | Nova lbyte/sbyte software subroutines, csav/cret reference |
| `tests/nd100/hello.c` | Test source demonstrating `*s++` pattern |
| `tests/nd100/hello.expected` | Generated assembly output for analysis |
| `~/repos/nd100x/src/cpu/cpu_instr.c` | LBYT/SBYT/MOVB/BFILL emulator implementations |
| `~/repos/nd100x/docs/cpu_documentation.md` | ND100 instruction set reference |
