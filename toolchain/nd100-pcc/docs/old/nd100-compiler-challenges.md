# ND100 PCC Compiler: Architectural Challenges, Analysis, and Solutions

Comprehensive analysis of the three fundamental challenges in compiling
C for the ND100 word-addressed minicomputer, with options and
recommendations for each.

---

## Table of Contents

1. [Challenge 1: Word Addressing vs Byte Pointers](#challenge-1-word-addressing-vs-byte-pointers)
   - [1.1 The Problem](#11-the-problem)
   - [1.2 Current Implementation](#12-current-implementation)
   - [1.3 Code Bloat Evidence](#13-code-bloat-evidence)
   - [1.4 Options and Suggestions](#14-options-and-suggestions)
2. [Challenge 2: Register Pressure and Pair Overlap](#challenge-2-register-pressure-and-pair-overlap)
   - [2.1 The Problem](#21-the-problem)
   - [2.2 Current Register Model](#22-current-register-model)
   - [2.3 Pressure Scenarios](#23-pressure-scenarios)
   - [2.4 Options and Suggestions](#24-options-and-suggestions)
3. [Challenge 3: T,X Register Conflicts](#challenge-3-tx-register-conflicts)
   - [3.1 The Problem](#31-the-problem)
   - [3.2 Competing Demands on T and X](#32-competing-demands-on-t-and-x)
   - [3.3 Constraint Evidence in table.c](#33-constraint-evidence-in-tablec)
   - [3.4 Options and Suggestions](#34-options-and-suggestions)
4. [Challenge Interactions](#challenge-interactions)
5. [Prioritized Recommendations](#prioritized-recommendations)
6. [Appendix: Incomplete Code Markers](#appendix-incomplete-code-markers)

---

## Challenge 1: Word Addressing vs Byte Pointers

### 1.1 The Problem

C requires byte-addressable memory. The ND100 is word-addressed -- the
smallest unit the hardware can directly address is a 16-bit word. Each
word contains two 8-bit bytes, but individual bytes cannot be addressed
with a single 16-bit pointer.

A `char *` on the ND100 needs 17 bits of information: 16 bits for the
word address plus 1 bit to select which byte within that word. This
does not fit in a single 16-bit register.

The current compiler solves this by using **32-bit char pointers** --
a pair of 16-bit registers (T for word address, X for byte offset).
This doubles the pointer size, consumes a register pair, and generates
significantly more instructions for every byte operation.

### 1.2 Current Implementation

#### SZPOINT -- Conditional Pointer Size

`arch/nd100/macdefs.h:48`:

```c
#define SZPOINT(t) ((t) == (PTR|CHAR) || (t) == (PTR|UCHAR) ? 32 : 16)
```

Only `char *` and `unsigned char *` are 32 bits. All other pointers
(`int *`, `long *`, `struct foo *`, etc.) are 16 bits. This creates a
**two-tier pointer system** where char pointers are fundamentally
different from all other pointers.

#### szty -- Stack Slot Consumption

`arch/nd100/macdefs.h:114-117`:

```c
#define szty(t) ((t) == DOUBLE ? 3 : \
    ((t) == LONGLONG || (t) == ULONGLONG) ? 4 : \
    ((t) == (PTR|CHAR) || (t) == (PTR|UCHAR)) ? 2 : \
    ((t) == LONG || (t) == ULONG) ? 2 : 1)
```

Char pointers occupy 2 words on the stack, same as `long`. A function
taking 3 char pointer arguments consumes 6 words of stack space for
arguments alone.

#### Register Class Placement

Char pointers use CLASSB (SBREG), the same class as `long` and `ulong`:

`arch/nd100/macdefs.h:154-157`:

```c
#define PCLASS(p) \
    (p->n_type == LONG || p->n_type == ULONG) ? SBREG : \
    (p->n_type == FLOAT) ? SCREG : \
    (p->n_type == (PTR|CHAR) || p->n_type == (PTR|UCHAR)) ? SBREG : SAREG
```

There are only 2 CLASSB register resources: RegAD (A+D pair) and RegTX
(T+X pair). Having char pointers and longs compete for these same 2
slots is a severe constraint.

#### Pointer Conversions (PCONV)

`arch/nd100/table.c:103-122`:

Word pointer to char pointer requires zero-extending into a pair:

```c
{ PCONV, INBREG,
    SAREG, TPOINT|TWORD,
    SBREG, TPTRTO|TCHAR|TUCHAR,
        NEEDS(NREG(B, 1)), RESC1,
        "	rclr dU1\n	copy sAL dA1\n", },
```

This generates 2 instructions just to convert a pointer type.

Char pointer to word pointer truncates by taking only the T component:

```c
{ PCONV, INAREG,
    SBREG, TPTRTO|TCHAR|TUCHAR,
    SAREG, TPOINT|TWORD,
        NEEDS(NREG(A, 1)), RESC1,
        "	copy sZI dA1 # cp2wp\n", },
```

#### void Pointer Treatment

`arch/nd100/code.c:283`:

```c
} else if (t == (PTR|CHAR) || t == (PTR|UCHAR) || t == (PTR|VOID)) {
    cs->rv.reg[0] = RegTX;
```

`void *` is treated as 32-bit, same as char pointer. This means any
function returning `void *` (malloc, memcpy, etc.) pays the full 32-bit
pointer overhead.

#### Byte Access Instructions

Every char dereference requires loading T and X before LBYT:

`arch/nd100/table.c:485-490`:

```c
{ UMUL, INAREG,
    SBREG, TPTRTO|TUCHAR,
    SOREG, TUCHAR,
        NEEDS(NREG(A, 1), NRES(RegA), NSL(A),
            NEVER(RegA), NLEFT(RegTX)), RESC1,
        "	lbyt\n", },
```

The `NLEFT(RegTX)` constraint requires T and X to be loaded with the
char pointer before LBYT can execute.

For signed char, additional sign-extension instructions follow LBYT
(`table.c:475-483`):

```
lbyt                    # Load byte (zero-extended)
saZa 0377               # Mask to 8 bits
bskp zro 070 A1         # Test bit 7 (sign bit)
  radd cm1 sZa dZA      # Sign-extend if negative
```

Four instructions to load a signed char, versus 1 for unsigned char.

#### Char Assignment (SBYT)

`arch/nd100/table.c:232-236`:

```c
{ ASSIGN, FOREFF|INAREG,
    SNAME|SOREG, TCHAR|TUCHAR,
    SAREG,       TCHAR|TUCHAR,
        NEEDS(NLEFT(RegTX), NRIGHT(RegA)), RDEST,
        "	sbyt\n", },
```

Requires BOTH RegTX loaded with the destination address AND RegA loaded
with the byte value. That is 3 of 4 CLASSA registers consumed (T, X,
and A), leaving only D free during a char store.

#### Char Pointer Arithmetic

Incrementing a char pointer on the stack (`table.c:364-368`):

```c
{ PLUS, FOREFF,
    SOREG, TPTRTO|TCHAR|TUCHAR,
    SONE,  TANY,
        NEEDS(NLEFT(RegX)), RLEFT,
        "	min UL \n", },
```

Uses MIN (memory increment) on the X component (byte offset) at the
stack location. This is efficient for in-memory increment but still
requires X for the addressing.

Char pointer subtraction with a variable (`table.c:392-396`):

```c
{ MINUS, INBREG,
    SBREG, TPTRTO|TCHAR|TUCHAR,
    SAREG, TWORD,
        NEEDS(NRIGHT(RegA), NLEFT(RegTX)), RLEFT,
        "	jpl [.word cptr_sub ]\n", },
```

Requires a **runtime subroutine call** (`cptr_sub`) for variable
subtraction from a char pointer. This is because borrow propagation
from X to T when X underflows is non-trivial.

Similarly, char pointer comparison (`table.c:186-190`):

```c
{ OPLOG, FOREFF,
    SBREG, TPTRTO|TCHAR|TUCHAR,
    SBREG, TPTRTO|TCHAR|TUCHAR,
        0, RNOP,
        "	jpl i [.word cptr_norm ]\nZJ", },
```

Comparing two char pointers requires a **normalization subroutine**
(`cptr_norm`) before the actual comparison, because the X component
may not be normalized (e.g., X could be > 1 from accumulated
increments, requiring propagation to T).

#### offcon -- Structure Member Offset

`arch/nd100/local.c:225-239`:

```c
P1ND *
offcon(OFFSZ off, struct tdef *td)
{
    register P1ND *p;
    TWORD t = td->type;

    p = bcon(off/SZINT);
    if (t == INCREF(CHAR) || t == INCREF(UCHAR) || t == INCREF(VOID))
        slval(p, off/SZCHAR);
    return(p);
}
```

For char/uchar/void pointers, structure offsets are calculated in byte
units (divided by SZCHAR=8). For all other types, offsets are in word
units (divided by SZINT=16). This dual-offset scheme is another
consequence of the two-tier pointer system.

### 1.3 Code Bloat Evidence

The `putstr` function (`tests/nd100/hello.c`) compiles `while (*s)
putch(*s++);` into ~17 instructions per loop iteration. See the full
annotated walkthrough in `docs/nd100-byte-challenges.md` Section 5.

Key costs per iteration:

| Operation | Instructions | Notes |
|-----------|:---:|-------|
| Load T,X from stack | 2 | LDT, LDX |
| LBYT (null check) | 1 | First byte load |
| Test and branch | 3 | COPY, SKP, JMP |
| Save pre-increment ptr | 2 | LDD, STD |
| Increment byte offset | 2 | COPY, MIN |
| Reload T,X (pre-inc) | 2 | LDT, LDX |
| LBYT (dereference) | 1 | Second byte load (redundant!) |
| Store argument | 2 | COPY, STT |
| Call and loop | 2 | JPL, JMP |
| **Total** | **~17** | |

The LBYT is executed **twice** per iteration because the null check
and the dereference are separate expressions. The redundant T,X
reload + LBYT accounts for 3 wasted instructions.

### 1.4 Options and Suggestions

#### Option A: 16-Bit Encoded Byte Pointers

Encode byte address as `word_addr * 2 + byte_sel` in a single 16-bit
value. All pointers become 16 bits.

**SZPOINT change**:

```c
#define SZPOINT(t) 16  /* uniform for all types */
```

**Decode sequence for byte access**:

```
copy sa dt              # T = ptr (will be shifted to word addr)
copy sa dx              # X = ptr (bit 0 selects byte)
sha dt zin 01           # T = ptr >> 1 (word address)
lbyt                    # A = byte at T[X>>1] sel by X&1
```

Four instructions to decode and load a byte. Compare with current
approach: 2 (load T,X from stack) + 1 (LBYT) = 3 instructions when
T,X are on stack, but the current approach requires 2 stack words per
pointer and CLASSB allocation.

**Pros**:
- Uniform 16-bit pointer size for ALL types
- Eliminates CLASSB requirement for char pointers
- Char pointers can live in any CLASSA register (A, D, T, or X)
- Stack arguments halved (1 word instead of 2)
- Function return via RegA instead of RegTX
- Eliminates need for cptr_norm and cptr_sub subroutines
- Pointer arithmetic becomes simple: `ptr + n` adds bytes, `ptr + 1`
  increments by one byte (RINC on the pointer register)
- char pointer comparison becomes normal word comparison (no
  normalization needed)
- PCONV between char* and int* still needed (multiply/divide by 2)
  but generates inline code, not subroutine calls
- Nova-compatible approach, proven to work

**Cons**:
- Halves addressable range from 64K words to 32K words (byte address
  space is 64K bytes = 32K words). For ND100 user programs with 64K
  word address space, this limits char pointers to the lower 32K words.
  If the program fits in 32K words, no problem.
- Adds 3-4 instruction decode overhead per byte access (vs. 2+1 for
  current stack-based load). But eliminates the 2-word stack storage,
  CLASSB allocation, and all the secondary costs.
- PCONV conversions change: `(char *)int_ptr` must left-shift by 1,
  `(int *)char_ptr` must right-shift by 1. Both are single-instruction
  shifts on ND100.
- ABI-incompatible with current approach

**Complexity**: Medium. Major changes to SZPOINT, szty, PCLASS,
RETREG, GCLASS, table.c pointer templates, code.c mycallspec. But
the changes are systematic and well-defined.

**Estimated `*s++` improvement**: ~10-12 instructions (from ~17),
depending on loop structure.

#### Option B: Word-Sized Chars

Store each char in a full 16-bit word. `SZCHAR` becomes 16.

**Changes**:

```c
#define SZCHAR   16   /* was 8 */
#define SZBOOL   16   /* was 8 */
```

**Pros**:
- Eliminates ALL byte overhead -- no LBYT, SBYT, T+X pairs
- `char *` becomes a normal 16-bit pointer
- `*s++` drops to ~3 instructions (LDA, MIN, STA)
- Maximum code simplicity and speed
- No register class complications

**Cons**:
- Doubles string memory usage (each char wastes 8 bits)
- Incompatible with packed external data (I/O ports, file formats,
  network packets, binary file headers)
- `sizeof(char) == sizeof(int) == 1` -- legal per C standard but
  unusual and breaks portable code that assumes `sizeof(char) <
  sizeof(int)`
- `CHAR_BIT` becomes 16 -- many portable programs assume `CHAR_BIT ==
  8`
- String literals in .data need to be unpacked (one word per char)
- Existing Norsk Data software uses packed byte strings -- incompatible
- Cannot read/write files with byte-granularity data

**Complexity**: Low for compiler changes (simpler than current
approach), but extremely high compatibility impact. Only viable for
self-contained programs that never interact with external byte data.

**Estimated `*s++` improvement**: ~5 instructions total (from ~17).
Best possible performance.

#### Option C: Peephole Optimization of Current Approach

Keep 32-bit char pointers. Add peephole optimizations for common
patterns.

**Optimization 1: Eliminate redundant LBYT**

In `while (*s) putch(*s++);`, the byte at `*s` is loaded twice: once
for the null check, once for the function argument. The compiler could
cache the result:

```
; Current: 2x LBYT
ldt ,b 2 / ldx ,b 3 / lbyt       # null check
... save/restore ...
ldt ,b -2 / ldx ,b -1 / lbyt     # dereference (redundant!)

; Optimized: 1x LBYT, cache result
ldt ,b 2 / ldx ,b 3 / lbyt       # null check
copy sa dd                        # D = byte value (cached)
skp dd ueq 0 / jmp L271
min ,b 3                          # s++ (increment X component)
stt ,b -3                         # store D as argument
jpl i [.word _putch]
```

Saves: ~5 instructions (LDD, STD, LDT, LDX, LBYT).

**Optimization 2: Avoid full save/restore for post-increment**

Currently the compiler saves the entire T,X pair before incrementing,
then reloads the saved copy. For `*s++`, the increment is on X only
(MIN on stack), so the T value doesn't change. The compiler could
reload only T from the original stack slot:

```
; Current
ldd ,b 2 / std ,b -2              # save pair
min ,b 3                          # increment X
ldt ,b -2 / ldx ,b -1             # reload from save

; Optimized
min ,b 3                          # increment X (on stack)
ldt ,b 2                          # T didn't change, use original
ldx ,b 3                          # X at stack is now incremented...
; Wait -- this loads the POST-increment value.
; Need X BEFORE increment. So save just X:
ldx ,b 3                          # Load current X
copy sx da                        # Save X in A (1 reg, not 2 words)
min ,b 3                          # Increment X on stack
copy sa dx                        # Restore pre-increment X
ldt ,b 2                          # T unchanged
lbyt
```

This is marginally better but still awkward.

**Optimization 3: Combine null-check + dereference for while(*s)**

Recognize that `while (*s)` followed by use of `*s` in the body can
share the LBYT result. This requires the optimizer to see across the
branch boundary.

**Pros**:
- No ABI changes
- Low risk of breaking existing code
- Can be implemented incrementally
- Each optimization is independent

**Cons**:
- Limited gains (~3-5 instructions saved per iteration)
- Complex pattern matching required in the optimizer
- Only helps specific code patterns
- Fundamental 32-bit pointer overhead remains
- Does not help with register pressure or CLASSB contention

**Complexity**: Low risk, medium implementation effort. Requires
changes to `myoptim()` or adding a peephole pass.

**Estimated `*s++` improvement**: ~12-14 instructions (from ~17).

#### Option D: Compiler Flag for Mode Selection

`-mchar-mode=packed|word|byte16`

- `packed` (default): Current 32-bit T+X approach
- `word`: Treat chars as 16-bit words (Option B)
- `byte16`: 16-bit encoded byte pointers (Option A)

**Pros**:
- Maximum flexibility
- Programmer chooses per compilation unit
- `word` mode for self-contained performance-critical code
- `packed` mode for external-data-compatible code
- `byte16` as middle ground

**Cons**:
- Cannot link objects compiled with different modes if they pass
  `char *` across function boundaries
- Triples the testing burden
- Three sets of table.c templates to maintain
- `void *` and standard library compatibility across modes is complex
- libc would need to be compiled for each mode

**Complexity**: Very high. Three complete code generation strategies,
all validated. Only worthwhile if Options A and B both have use cases.

#### Option E: MOVB/BFILL for String Library Functions

Write hand-optimized assembly implementations of string functions
using the ND100 block byte instructions.

**Functions to implement**:

| Function | Instruction | Registers |
|----------|-------------|-----------|
| memcpy | MOVB | A,D=src; X,T=dst |
| memmove | MOVBF | Same (overlap-safe) |
| memset | BFILL | X=dst, T=descriptor, A=byte |
| strcpy | MOVB + LBYT loop | Hybrid |
| strlen | LBYT loop | T,X for scanning |
| memcmp | LBYT loop | Two T,X pairs (save/restore) |

**Example: memset using BFILL**:

```
_memset:
    ; Args: B+2=dst (T component), B+3=dst (X component),
    ;        B+4=byte, B+5=count
    ldt ,b 5                    # T = count (field descriptor)
    ldx ,b 2                    # X = dst word address
    ; Set T bit 15 from dst X component (starting byte position)
    ; Set T bits 0-11 = count
    lda ,b 4                    # A = fill byte
    bfill                       # Fill bytes
    ; Return dst pointer in TX
    jmp i [.word cret]
```

**Pros**:
- Significant speedup for bulk string operations
- MOVB is likely much faster than byte-at-a-time LBYT/SBYT loops
  (memory bus efficiency, possible microcode optimization)
- No ABI changes required
- Works with ANY pointer representation strategy
- Can be implemented independently of other optimizations
- BFILL can zero-fill stack frames, initialize arrays, etc.
- Standard library improvement benefits all programs

**Cons**:
- Only helps library-level operations, not compiler-generated
  `*s++` patterns in user code
- Register setup for MOVB/BFILL is specific (A,D for source;
  X,T for destination; field descriptors need careful encoding)
- MOVB field descriptor encoding (bits 0-11 count, bit 14 APT,
  bit 15 byte position) needs careful implementation
- Need to handle alignment: if char pointer X component is not
  0 or 1, normalization is required before MOVB/BFILL
- Requires writing and testing assembly routines
- cptr_norm may already be needed for pointer normalization

**Complexity**: Low (isolated library routines). Always beneficial
regardless of other choices.

#### Option F: Register Caching for Non-Calling Loops

Keep T,X loaded across loop iterations when no function call clobbers
them.

**Applicable pattern** (no call in loop body):

```c
int strlen(char *s) {
    int n = 0;
    while (*s++) n++;
    return n;
}
```

**Current code (estimated)**:

```
L_loop:
    ldt ,b 2                   # Reload T from stack every iteration
    ldx ,b 3                   # Reload X from stack every iteration
    lbyt                       # Load byte
    min ,b 3                   # Increment X on stack
    skp da ueq 0               # Test null
    jmp L_done
    min ,b -1                  # n++
    jmp L_loop
```

**Optimized (T,X cached in registers)**:

```
    ldt ,b 2                   # Load T once before loop
    ldx ,b 3                   # Load X once before loop
L_loop:
    lbyt                       # Load byte (T,X already loaded)
    rinc dx                    # X++ (in register, not memory)
    skp da ueq 0               # Test null
    jmp L_done
    min ,b -1                  # n++
    jmp L_loop
```

Saves 2 instructions per iteration (LDT, LDX reload eliminated).

**Pros**:
- Measurable improvement for tight loops without function calls
- No ABI changes
- Conceptually simple optimization

**Cons**:
- Only works for loops without function calls. Any JPL clobbers L
  and the called function's csav clobbers A, B (and potentially
  T, X, D). Since T and X are TEMPREG, they are caller-saved and
  assumed clobbered after any call.
- The register allocator would need to recognize that T,X can be
  "live" across the loop back-edge without spilling
- If the loop body uses T or X for other purposes (e.g., another
  char pointer, or an unrelated computation), caching fails
- Limited applicability in practice (most interesting loops call
  functions)

**Complexity**: Medium. Requires register allocator awareness of
loop-carried live ranges for specific registers.

**Estimated improvement**: 2-3 instructions per iteration for
qualifying loops.

---

## Challenge 2: Register Pressure and Pair Overlap

### 2.1 The Problem

The ND100 has very few registers available for computation. Of the 8
named CPU registers (A, D, T, X, B, L, P, STS), only 4 are available
as general-purpose temporary registers. The compiler organizes these
into overlapping classes, meaning that using a register pair for one
purpose unavoidably blocks registers from other uses.

### 2.2 Current Register Model

`arch/nd100/macdefs.h:128-143`:

**Individual registers (CLASSA)**:

| PCC Name | HW Reg | Status | Notes |
|----------|--------|--------|-------|
| RegA (0) | A | SAREG, TEMPREG | Accumulator, general purpose |
| RegD (1) | D | SAREG, TEMPREG | Data register |
| RegT (2) | T | SAREG, TEMPREG | Temporary / byte base |
| RegX (3) | X | SAREG, TEMPREG | Index / byte offset |
| RegL (4) | L | 0 | Link register -- NOT allocatable |
| RegB (5) | B | 0 | Frame pointer -- NOT allocatable |
| RegP (6) | P | 0 | Program counter -- NOT allocatable |

**Register pairs/triples (CLASSB/CLASSC)**:

| PCC Name | Components | Class | Used For |
|----------|------------|-------|----------|
| RegAD (7) | A + D | CLASSB (SBREG) | long, ulong |
| RegTX (9) | T + X | CLASSB (SBREG) | char *, uchar * |
| RegADT (8) | A + D + T | CLASSC (SCREG) | float, double (48-bit) |

**Register overlap table** (`macdefs.h:146-150`):

```
RegA   overlaps: RegAD, RegADT
RegD   overlaps: RegAD, RegADT
RegT   overlaps: RegTX, RegADT
RegX   overlaps: RegTX
RegAD  overlaps: RegA, RegD, RegADT
RegADT overlaps: RegA, RegD, RegT, RegAD, RegTX
RegTX  overlaps: RegT, RegX, RegADT
```

When RegADT (float) is allocated, it consumes A, D, AND T, leaving
only X as a free CLASSA register. This makes floating-point operations
extremely register-hungry.

### 2.3 Pressure Scenarios

#### Scenario 1: Long + Char Pointer (total register exhaustion)

An expression involving both a `long` and a `char *`:

```c
long val = *lp;
char ch = *cp;
```

- `lp` dereference needs RegAD (A+D) for the result -> A, D consumed
- `cp` dereference needs RegTX (T+X) for the pointer -> T, X consumed
- **All 4 CLASSA registers are consumed**: A, D, T, X
- No registers left for any intermediate computation
- The allocator must spill one of the values to the stack

**COLORMAP analysis** (`local2.c:780-790`):

```c
case CLASSB:
    if (r[CLASSC])
        break;                          /* No room if float active */
    if (r[CLASSB]) {
        if (r[CLASSB] == 1 && r[CLASSA] == 0)
            num = 1;                    /* 1 CLASSB + 0 CLASSA = OK */
        break;
    }
    if (r[CLASSA] < 2)
        num = 1;                        /* Need < 2 CLASSA for 1 CLASSB */
    break;
```

CLASSB allocation succeeds only if:
- No CLASSC (float) is active, AND
- At most 1 other CLASSB is active with 0 CLASSA, OR
- No CLASSB active and fewer than 2 CLASSA

With 1 RegAD (long) + 1 RegTX (char ptr) = 2 CLASSB active: the
COLORMAP returns 0 (cannot allocate). The allocator must spill.

#### Scenario 2: Float + Anything (near-total exhaustion)

```c
float f = *fp;
int x = a + b;
```

- `fp` dereference needs RegADT (A+D+T) -> A, D, T consumed
- Only X remains free
- Any computation needing 2 CLASSA registers must spill

**COLORMAP for CLASSA with CLASSC active** (`local2.c:766-769`):

```c
case CLASSA:
    if (r[CLASSC]) {
        if ((r[CLASSA]|r[CLASSB]) == 0)
            num = 1;                    /* OK only if nothing else active */
        break;
    }
```

With CLASSC (float) active, CLASSA allocation succeeds only if
there are ZERO other CLASSA or CLASSB allocations. Effectively,
only 1 CLASSA register is available alongside a float.

#### Scenario 3: Two Char Pointers (impossible without spill)

```c
char *src, *dst;
*dst++ = *src++;
```

- `src` needs RegTX -> T, X consumed
- `dst` also needs RegTX -> but only ONE RegTX exists!
- Cannot have two RegTX simultaneously
- One pointer must be spilled to stack, loaded into T,X when needed,
  then the other pointer loaded

This is a critical limitation: **the compiler cannot hold two char
pointers in registers simultaneously**. Every `strcpy`-like operation
must constantly save/restore T,X between source and destination.

#### Scenario 4: Constraints Removing Registers from Consideration

Many table.c entries use NEEDS constraints that further restrict
available registers:

- `NEVER(RegD)` (`table.c:280,287,308`): D must not be used. Appears
  in OPLTYPE entries for loading constants into A. This is because
  some ND100 load instructions clobber D as a side effect.
- `NOTL` = `NEEDS(NOLEFT(RegL),NOLEFT(RegD))` (`table.c:41`): Neither
  L nor D may be in the left operand. Used for FUNARG and pointer
  arithmetic.
- `NOLEFT(RegA), NOLEFT(RegD), NOLEFT(RegT)` (`table.c:212-213`):
  For zero-store to memory (STZ), A, D, and T must not be the left
  operand. This constraint exists because STZ may need these registers
  for addressing.

These constraints reduce effective register availability below the
theoretical 4 CLASSA registers.

#### Scenario 5: Multiplication

`arch/nd100/table.c:424-428`:

```c
{ MUL, INAREG,
    SOREG, TINT,
    SAREG, TINT,
        NEEDS(NRIGHT(RegA)), RRIGHT,
        "	mpy AL\n", },
```

The MPY instruction requires the multiplier in RegA. This pins A to
a specific value, leaving only D, T, X for other operands. If a
multiplication appears in an expression with char pointers (needing T,X)
or longs (needing A,D), severe conflicts arise.

### 2.4 Options and Suggestions

#### Option A: Eliminate CLASSB for Char Pointers (via 16-bit byte pointers)

If char pointers are reduced to 16 bits (Challenge 1, Option A), they
no longer need CLASSB. They become CLASSA values like `int` pointers.

**Impact on register pressure**:
- 2 char pointers can coexist in 2 separate CLASSA registers
- A char pointer and a long can coexist (long in AD, char ptr in T or X)
- CLASSB is only used for longs -- less contention
- Two separate char pointers no longer impossible without spill

This is the single most impactful change for register pressure.

#### Option B: Reduce Char Pointer Demand by Caching in CLASSA

For operations that only need the word-address component of a char
pointer (e.g., passing to a function that treats it as `int *`), allow
the T component to be cached in any CLASSA register, not just RegT.

Currently, RegTX is the only CLASSB resource for char pointers because
LBYT/SBYT hardwire T and X. But between byte access operations, the
pointer value could live in any register pair.

**Approach**: Split char pointer operations into:
1. "Holding" phase: pointer can be in any two CLASSA registers
2. "Access" phase: pointer must be moved into T,X just before LBYT/SBYT

This would require new table entries that copy an arbitrary register
pair into T,X before byte access, adding 2 COPY instructions but
freeing up T,X for other uses between byte accesses.

**Pros**: More flexible allocation during holding phase
**Cons**: Extra copies at each byte access point; questionable net gain

#### Option C: Spill Strategy Optimization

Improve the spill heuristic to minimize reload cost. Currently the
graph-coloring allocator spills to the stack and reloads. Possible
improvements:

1. **Prefer spilling short-lived values**: If a value is used once and
   then dead, spill it immediately rather than keeping it live.
2. **Rematerialize constants**: Instead of spilling and reloading a
   constant, recompute it from the immediate value.
3. **Prefer spilling to memory over spilling register pairs**: When a
   long value in RegAD must be spilled, use STD to save both words in
   one instruction, rather than two separate STA/STD.

**Pros**: Better code quality within current framework
**Cons**: Complex allocator changes; moderate benefit

#### Option D: Alternative Calling Convention for Leaf Functions

Leaf functions (those that make no calls) do not need csav/cret and
do not clobber registers through nested calls. For these functions:

1. Skip csav/cret entirely (save ~16 instructions of overhead)
2. Use L register directly for return (EXIT instead of cret)
3. B register access requires the caller to have set up the frame,
   but arguments could be accessed via a different convention
   (e.g., passed in registers rather than stack)

**Pros**: Significant speedup for small leaf functions
**Cons**: Requires ABI extension; caller must know if callee is leaf;
does not help with intra-function register pressure

#### Option E: Register Variables for B-Relative Locals

Allow frequently-used local variables to be "pinned" to specific
registers across the function body (register variables).

The current compiler supports register variables (no `NOREGVARS`
define), but in practice the register pressure may prevent effective
use. Targeted improvements:

1. Prefer pinning loop counters to RegA or RegD
2. Prefer pinning loop char pointers to RegTX across the loop
3. Use profiling feedback to choose which variables benefit most

**Pros**: Reduces memory traffic for hot variables
**Cons**: Pins registers that could be used for expression evaluation;
may increase spill pressure elsewhere

---

## Challenge 3: T,X Register Conflicts

### 3.1 The Problem

The T and X registers have **three competing roles** in the ND100 PCC
compiler:

1. **CLASSA general-purpose computation**: T and X are two of the four
   allocatable CLASSA temp registers (A, D, T, X). They are needed for
   arithmetic, comparisons, and intermediate values.

2. **CLASSB char pointer pair (RegTX)**: When allocated as the RegTX
   pair, both T and X are consumed to hold a char pointer's word address
   and byte offset.

3. **Hardware byte instruction operands**: LBYT and SBYT hardwire T as
   the byte base address and X as the byte offset. There is no way to
   use other registers for byte access. Even if a char pointer value is
   temporarily in A,D, it must be moved to T,X before any LBYT/SBYT.

Additionally:

4. **X is used for B-relative addressing**: Several table entries
   require `NLEFT(RegX)` (`table.c:367,374,495,508`), meaning X must
   contain the base register for certain OREG addressing modes. The
   ND100's memory reference instructions use X as an index register.

5. **T is part of the float triple (RegADT)**: When a float operation
   is active, T is consumed as part of the A+D+T triple, making it
   unavailable for both general computation AND byte operations.

### 3.2 Competing Demands on T and X

#### T Register Demands

| Use | When | Priority |
|-----|------|----------|
| LBYT/SBYT base address | Every char dereference | Hardware-mandated |
| RegTX MSW (char ptr word addr) | Char pointer in register | Allocation |
| RegADT component | Float operations | Allocation |
| CLASSA computation | Arithmetic, temp values | General |
| MOVB destination descriptor | Block byte moves | Hardware-mandated |
| BFILL field descriptor | Block byte fills | Hardware-mandated |

#### X Register Demands

| Use | When | Priority |
|-----|------|----------|
| LBYT/SBYT byte offset | Every char dereference | Hardware-mandated |
| RegTX LSW (char ptr byte ofs) | Char pointer in register | Allocation |
| OREG base register | Memory access via B-reg | Addressing |
| CLASSA computation | Arithmetic, temp values | General |
| MOVB destination word address | Block byte moves | Hardware-mandated |
| BFILL destination word address | Block byte fills | Hardware-mandated |
| Shift count | SH instruction | Hardware-mandated |

### 3.3 Constraint Evidence in table.c

The table.c entries reveal the conflict through explicit register
constraints:

**NLEFT(RegTX) -- Char dereference locks T AND X**:

```c
/* unsigned char dereference */
{ UMUL, INAREG,
    SBREG, TPTRTO|TUCHAR,
    SOREG, TUCHAR,
        NEEDS(NREG(A, 1), NRES(RegA), NSL(A),
            NEVER(RegA), NLEFT(RegTX)), RESC1,
        "	lbyt\n", },
```

`NLEFT(RegTX)` means: the left operand (the pointer) MUST be in RegTX.
This is non-negotiable because LBYT is hardwired to T,X.

**NLEFT(RegX) -- Word dereference requires X for addressing**:

```c
/* word dereference */
{ UMUL, INAREG,
    SANY, TANY,
    SOREG, TPOINT|TWORD,
        NEEDS(NREG(A, 1), NSL(A), NLEFT(RegX)), RESC1,
        "	ldZA AR\n", },
```

Even word-type derefs need X as the base register for OREG addressing.

**NLEFT(RegX) -- Pointer increment on stack**:

```c
/* any pointer on stack plus 1 */
{ PLUS, FOREFF,
    SOREG, TPOINT,
    SONE,  TANY,
        NEEDS(NLEFT(RegX)), RLEFT,
        "	min AL\n", },
```

MIN (memory increment) uses X-relative addressing.

**NRIGHT(RegA), NLEFT(RegTX) -- Char assignment**:

```c
{ ASSIGN, FOREFF|INAREG,
    SNAME|SOREG, TCHAR|TUCHAR,
    SAREG,       TCHAR|TUCHAR,
        NEEDS(NLEFT(RegTX), NRIGHT(RegA)), RDEST,
        "	sbyt\n", },
```

SBYT needs: T=destination base, X=byte offset, A=value. That is 3 of
4 CLASSA registers pinned to specific roles, leaving only D free.

**NRIGHT(RegA), NLEFT(RegTX) -- Char pointer subtraction**:

```c
{ MINUS, INBREG,
    SBREG, TPTRTO|TCHAR|TUCHAR,
    SAREG, TWORD,
        NEEDS(NRIGHT(RegA), NLEFT(RegTX)), RLEFT,
        "	jpl [.word cptr_sub ]\n", },
```

The subtraction operand must be in A, and the char pointer must be in
TX. A, T, X all pinned, only D free.

**NEVER(RegD) -- Load constant excludes D**:

```c
{ OPLTYPE, INAREG,
    SANY, TANY,
    SCON, TWORD|TCHAR|TUCHAR|TPOINT,
        NEEDS(NREG(A,1), NEVER(RegD)), RESC1,
        "	ldZA AR\n", },
```

Constant loads exclude D (probably because the LD instruction has side
effects on D for some ND100 addressing modes). This means constants
can only be loaded into A, T, or X -- not D.

**NOTL = NOLEFT(RegL), NOLEFT(RegD)**:

```c
#define NOTL NEEDS(NOLEFT(RegL),NOLEFT(RegD))
```

Used in FUNARG and pointer add entries. The left operand must not be
in L (not allocatable anyway) or D. This means function arguments and
pointer arithmetic values can only be in A, T, or X.

### 3.4 Options and Suggestions

#### Option A: Eliminate T,X Dependency (16-bit byte pointers)

If char pointers are encoded as 16-bit values (Challenge 1, Option A),
the T,X pair is no longer needed as a permanent char pointer register.

**Byte access sequence becomes**:

```
; char pointer in any CLASSA register (e.g., D)
copy sd dt              # Move to T (for LBYT)
copy sd dx              # Move to X (for LBYT)
sha dt zin 01           # T = ptr >> 1
lbyt                    # Load byte
```

T and X are occupied only for the 4-instruction decode+LBYT sequence,
then immediately free for other uses. The char pointer value stays
in its original register (D in this example) and T,X are transient.

**Impact**: T and X are no longer "locked" by char pointer allocation.
They become available for general computation between byte accesses.
This eliminates the CLASSB contention and the "two char pointers
impossible" problem entirely.

#### Option B: Decouple Register Pair from Hardware Requirement

Instead of requiring char pointers to always be in RegTX, allow them
to live in any CLASSB pair (including RegAD) and insert copy
instructions to move values into T,X just before LBYT/SBYT.

**New table entries**:

```c
/* char deref from AD pair -- copy to TX first */
{ UMUL, INAREG,
    SBREG, TPTRTO|TUCHAR,
    SOREG, TUCHAR,
        NEEDS(NREG(A, 1), NRES(RegA), NSL(A),
            NEVER(RegA)), RESC1,
        "	copy sAL dt\n"
        "	copy sUL dx\n"
        "	lbyt\n", },
```

This allows a char pointer to live in RegAD (A+D) during computation,
only moving to T,X at the moment of byte access.

**Pros**: More flexible allocation; char pointers and longs can share
the same CLASSB pair at different times
**Cons**: 2 extra COPY instructions per byte access; increases code
size; T,X still consumed during LBYT/SBYT

#### Option C: Use the Stack as a T,X Cache

Instead of keeping char pointers in register pairs, keep them on the
stack and load T,X only when needed for byte access. This is actually
what the current code often does (e.g., `ldt ,b 2 / ldx ,b 3`), but
the compiler still allocates RegTX for the value.

If the allocator could recognize that a char pointer whose only use is
`*ptr` (dereference) does not need to stay in a register -- it can
live on the stack and be loaded into T,X for each access -- then T and
X would be free for other computation between accesses.

**Approach**: Add SOREG variants of the char dereference templates that
load T,X directly from a stack slot:

```c
/* char deref directly from stack (OREG) */
{ UMUL, INAREG,
    SOREG, TPTRTO|TUCHAR,
    SOREG, TUCHAR,
        NEEDS(NREG(A, 1), NRES(RegA)), RESC1,
        "	ldt AL\n"
        "	ldx UL\n"
        "	lbyt\n", },
```

**Pros**: Frees T,X between byte accesses; no CLASSB allocation needed
**Cons**: 2 extra LDT/LDX per access; same cost as current spill
pattern but formalized

#### Option D: Separate T and X into Independent Roles

Currently T and X overlap with RegTX (CLASSB pair) and with RegADT
(CLASSC triple). The overlap constraints mean allocating ANY of these
compound registers blocks the individual registers.

An alternative register model could treat T and X as having
**independent CLASSA roles** that are temporarily co-opted for CLASSB
when needed:

1. Allocate T and X independently for CLASSA work
2. When a char pointer is needed, "borrow" T and X together, saving
   any values they held
3. After the byte access, restore T and X to their CLASSA roles

This would require changes to the register allocator to support
temporary register borrowing with automatic save/restore.

**Pros**: Maximizes CLASSA availability
**Cons**: Complex allocator changes; save/restore overhead may exceed
benefits; PCC's graph-coloring allocator may not support this model

#### Option E: Use A,D for Byte Access (software decode)

Instead of using the hardwired T,X-based LBYT, implement byte access
through a software sequence that uses any two registers.

If a char pointer is in A,D (AD pair):

```
; A = word address, D = byte offset
; Need to get byte without using T,X
copy sa dt              # T = word address
copy sd dx              # X = byte offset
lbyt                    # Load byte into A
```

This is essentially the same as Option B but explicitly acknowledges
that the copy cost is unavoidable because LBYT is hardwired.

For the case where we do NOT want to clobber A (e.g., A holds a
computation result):

```
; Char pointer on stack at B+2, B+3
; A holds a value we need to keep
copy sa dd              # Save A in D (if D is free)
ldt ,b 2                # T = word address from stack
ldx ,b 3                # X = byte offset from stack
lbyt                    # A = byte
copy sa dt              # Save byte in T (clobbers T)
copy sd da              # Restore A from D
; Now byte is in T, original A value is back in A
; But T is clobbered... which is the fundamental problem
```

**Conclusion**: There is no way around the T,X hardware requirement for
LBYT/SBYT. The only real solution is to minimize how long T,X are
"locked" by char pointer allocation (Options A, B, or C).

---

## Challenge Interactions

The three challenges are deeply interrelated:

```
Challenge 1 (32-bit char ptrs)
     |
     +--- causes ---> Challenge 2 (register pressure)
     |                     |
     |                     +--- because char ptrs consume CLASSB
     |                     |    leaving no room for longs
     |                     |
     +--- causes ---> Challenge 3 (T,X conflicts)
                           |
                           +--- because char ptrs lock T,X
                                via RegTX allocation AND
                                LBYT/SBYT hardware requirement
```

**Solving Challenge 1 with 16-bit byte pointers (Option A) substantially
mitigates both Challenge 2 and Challenge 3**:

- Challenge 2: Char pointers move from CLASSB to CLASSA, eliminating
  contention with longs. Two char pointers can coexist in two separate
  CLASSA registers.
- Challenge 3: T,X are only needed transiently for LBYT/SBYT decode,
  not permanently locked by RegTX allocation. Between byte accesses,
  T and X are free for general computation.

Conversely, peephole optimization of the current approach (Challenge 1,
Option C) does NOT help Challenges 2 or 3 because the fundamental
32-bit pointer representation and RegTX allocation remain.

---

## Prioritized Recommendations

### Tier 1: Immediate, Low Risk

1. **Implement MOVB/BFILL string library (Ch1 Option E)**
   - Independent of all other changes
   - Always beneficial
   - Moderate implementation effort (hand-written assembly)
   - No ABI impact

2. **Peephole: eliminate redundant LBYT (Ch1 Option C, Opt 1)**
   - Targets the most egregious code bloat pattern
   - ~3-5 instruction savings in common loops
   - Low risk, no ABI impact
   - Can be done as a post-pass in myoptim()

3. **Leaf function detection (Ch2 Option D)**
   - Skip csav/cret for functions that make no calls
   - ~16 instructions saved per leaf function call
   - Moderate implementation effort
   - No ABI impact (caller doesn't need to know)

### Tier 2: Medium-Term, Significant Impact

4. **16-bit encoded byte pointers (Ch1 Option A)**
   - Addresses root cause of all three challenges
   - Largest potential performance improvement
   - Requires careful analysis of address range impact
   - ABI change -- must be coordinated with runtime library

### Tier 3: Long-Term, Maximum Flexibility

5. **Compiler flag for mode selection (Ch1 Option D)**
   - Only if both 32-bit and 16-bit pointer modes have valid use cases
   - High maintenance burden
   - Consider only after 16-bit mode is proven viable

---

## Appendix: Incomplete Code Markers

The codebase contains `!!!!` markers in table.c indicating instructions
that are known to be incorrect or incomplete:

| Location | Template | Issue |
|----------|----------|-------|
| `table.c:347` | `rinc dx` (char ptr +1) | May need normalization |
| `table.c:435-436` | `ldt AR / ldx UR` (ulong mod) | T,X used as temp for runtime call args |
| `table.c:443-444` | Same pattern (ulong mod variant) | Same issue |
| `table.c:451-452` | `ldt AL / ldx UL` (ulong mod) | Same |
| `table.c:460-461` | Same (ulong div) | Same |
| `table.c:468-469` | Same (ulong div variant) | Same |
| `table.c:502` | `ldt AL / ldx UL` (umul charptr) | char ptr from OREG |

These markers suggest that T,X are being used as a "convenient temp
register pair" for passing arguments to runtime subroutines (ulrem,
uldiv), which conflicts with their role as the byte pointer pair.
This is a concrete manifestation of Challenge 3.

Additionally, `comperr` and `cerror` calls mark unimplemented features:

| Location | Function | Issue |
|----------|----------|-------|
| `code.c:146` | efcode() | Struct return not implemented |
| `code.c:184` | bfcode() | Struct argument handling incomplete |
| `local2.c:470` | zzzcode 'M' | Numeric constant in char ptr |
| `local2.c:530` | flshape() | Bitfield shapes not implemented |
| `local2.c:608` | insput() | Instruction put not implemented |
| `local2.c:706` | cbgen() | Conditional branch gen not implemented |
| `local.c:251` | spalloc() | Dynamic stack allocation not implemented |

---

## Addendum: Concrete Bugs and Missing Features (2026-02-13)

After getting 110 tests passing at compile/assemble level and 10
validation tests passing at run level on the ND100 emulator, here is an
updated inventory of known bugs and gaps, organized by severity.

### BUG 1: Char Local Variable Byte Addressing (ACTIVE, WORKED AROUND)

**Severity**: HIGH - generates wrong code at run level
**Status**: Worked around in v08_char_return test, NOT FIXED

When a function declares `char c;` as a local variable and later reads
it back (e.g., `return c;`), the compiler generates wrong byte pointer
code. The store path uses a word store (`sta ,b -N`), but the load path
constructs a UMUL-based byte pointer that loses the stack offset.

**Example**: `int test() { char c; c = 42; return c; }`

Generated return-path code:
```asm
    rclr dx          # X = 0
    copy sb dt       # T = B  -> TX = (B, 0)
    lbyt             # reads byte 0 of word at B (WRONG - this is the
                     # saved frame pointer, not the char variable!)
```

The char `c` was stored at B-N (some word offset), but the load reads
from (B, 0). The OREG offset is lost during byte pointer construction.

**Root cause**: On WORD_ADDRESSED machines, PCC converts char OREG access
to UMUL through a byte pointer. The template chain that materializes the
byte pointer from the OREG offset is broken - the D register (byte
offset component) is not initialized before the `rinc dd` instruction
that adjusts it.

**Tests affected** (would fail at run level with char locals):

| Test | Char Local Usage | Risk |
|------|-----------------|------|
| 27_cast.c | `char c; c = (char)a; x = (int)c;` | HIGH |
| 47_char_type.c | `char c; c = a; c = c + 1; return c;` | HIGH |
| 48_type_convert.c | `char c; c = a; x = c;` | HIGH |
| 90_byte_deref.c | `char c; c = 0x42; return read_byte(&c);` | HIGH |
| 91_byte_store.c | `char c; write_byte(&c, 0x41); return c;` | HIGH |
| 76_union_basic.c | `union { int i; char c; } u;` | MEDIUM |
| 26_sizeof.c | `char b;` (sizeof only, no value access) | LOW |

**Workaround**: Use `int` locals to hold char values. The v08 test does:
```c
char get_char() { return 65; }  /* char return works fine */
int main() {
    int x;           /* NOT char - avoids byte addressing bug */
    x = get_char();  /* char->int conversion happens in return */
}
```

**Fix approaches**:
1. Make char locals occupy full words on stack, use `lda`/`sta` (word
   load/store) instead of byte pointer access. The ASSIGN template
   already does word stores; the OPLTYPE/SCONV return path should also
   use word loads.
2. Fix the UMUL byte-pointer construction to correctly incorporate the
   OREG offset into the T,X pair computation.

### BUG 2: Struct By-Value Arguments (XFAIL)

**Severity**: MEDIUM - `cerror("bfcode")` blocks compilation
**Status**: XFAIL (test 75_struct_arg)
**Location**: `code.c:184`

Passing a struct by value to a function fails. Requires:
- STARG template in table.c for copying struct onto outgoing arg area
- Remove `cerror("bfcode")` guard
- A helper function `__stcpy` for multi-word copies

### BUG 3: Struct Return (XFAIL)

**Severity**: MEDIUM - `cerror("efcode")` blocks compilation
**Status**: XFAIL (test 77_struct_return)
**Location**: `code.c:146`

Returning a struct by value fails. Requires hidden pointer argument
convention: caller allocates space and passes pointer, callee copies
result. The `cerror("efcode")` blocks this before the (incomplete)
struct copy code can execute.

### GAP 4: Incomplete Long Comparisons

**Severity**: MEDIUM - `comperr` for some long comparison operators
**Locations**: `local2.c:349` (lzero), `local2.c:377` (lcmp)

`lzero()` (compare long against 0): handles EQ, NE, GE, LT, LE but
missing GT.

`lcmp()` (compare two longs): only handles LE. Missing EQ, NE, GE, GT,
LT, plus all unsigned variants (UGE, UGT, ULE, ULT).

### GAP 5: Bitfield Operations

**Severity**: MEDIUM - `cerror("flshape")` blocks compilation
**Location**: `local2.c:568`

`flshape()` immediately errors. No bitfield support at all. Test
107_bitfield.c exists but uses manual bit masking, not C bitfield syntax.

### GAP 6: Unsigned Long Division/Modulo

**Severity**: MEDIUM - templates exist but call missing runtime helpers
**Location**: table.c:560-583

Templates call `ulrem`, `ulrem2`, `uldiv`, `uldiv2` helper functions
that don't exist in `lib/nd100/` yet.

### GAP 7: Register Move for Long/Double

**Severity**: LOW - only triggers under register pressure
**Location**: `local2.c:793`

`rmove()` calls `comperr("rmove")` when asked to move long/ulong
between register pairs (e.g., RegAD to RegTX). Rare but possible.

### GAP 8: Char Pointer Constant Loading

**Severity**: LOW - `comperr("FIXME: constant in char *")`
**Location**: `local2.c:508`

Loading a numeric constant into a char pointer register pair fails.
Only named constants (function pointers, string literals) work.

### GAP 9: Floating Point (entire subsystem)

**Severity**: LOW (not expected to work) - no templates, no library
**Location**: macdefs.h:180 "XXX - fixme!"

No FP operations implemented. Would require a full software FP library.

### GAP 10: VLA / alloca

**Severity**: LOW - `cerror("spalloc")`
**Location**: `local2.c:251`, `local.c:251`

No support for variable-length arrays or `alloca()`.

### GAP 11: Inline Assembly Operands

**Severity**: LOW - `comperr("insput")`
**Location**: `local2.c:646`

Basic inline asm strings work (test 96_inline_asm passes), but operand
constraints (`%0`, `%1`) would fail.

### GAP 12: Builtin Functions

**Severity**: LOW - `cerror()` for all
**Location**: `code.c:314-338`

`__builtin_return_address()`, `__builtin_frame_address()`, and
`__builtin_cfa()` all error.

### Summary Table

| # | Issue | Type | Severity | Status |
|---|-------|------|----------|--------|
| 1 | Char local byte addressing | BUG | HIGH | Worked around |
| 2 | Struct by-value args | XFAIL | MEDIUM | Blocked by cerror |
| 3 | Struct return | XFAIL | MEDIUM | Blocked by cerror |
| 4 | Long comparisons incomplete | GAP | MEDIUM | Partial |
| 5 | Bitfield operations | GAP | MEDIUM | Not implemented |
| 6 | ULONG div/mod helpers | GAP | MEDIUM | Missing runtime |
| 7 | Register move long | GAP | LOW | Rare trigger |
| 8 | Char ptr constant load | GAP | LOW | FIXME in code |
| 9 | Floating point | GAP | LOW | Not implemented |
| 10 | VLA/alloca | GAP | LOW | Not implemented |
| 11 | Inline asm operands | GAP | LOW | Not implemented |
| 12 | Builtin functions | GAP | LOW | Not implemented |

### Suggested Edge-Case Tests

To expose these issues, the following new tests would be useful:

```
v10_char_local.c      - char local variable store+load (exposes Bug 1)
v11_char_local_arith.c - char local arithmetic (a + b into char c)
v12_char_addr.c       - take address of char local (&c)
v13_long_compare.c    - all long comparison operators
v14_ulong_divmod.c    - unsigned long division and modulo
v15_two_char_ptrs.c   - two char pointers active simultaneously
v16_char_ptr_null.c   - char * = (char *)0 (numeric constant)
v17_mixed_types.c     - expression mixing long + char ptr + int
```
