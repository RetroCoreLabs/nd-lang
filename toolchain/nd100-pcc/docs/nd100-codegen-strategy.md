# ND100 Code Generation Strategy

How the Portable C Compiler generates code for an irregular minicomputer
architecture, and what it took to make it work.

---

## Table of Contents

1. [Introduction and Problem Statement](#1-introduction-and-problem-statement)
2. [The ND100 Register Architecture](#2-the-nd100-register-architecture)
3. [PCC's Register Class Model](#3-pccs-register-class-model)
4. [The Template System](#4-the-template-system)
5. [Zzzcode: Architectural Special Cases](#5-zzzcode-architectural-special-cases)
6. [First-Pass Transformations](#6-first-pass-transformations)
7. [Operand Ordering Strategy](#7-operand-ordering-strategy)
8. [The Post-Processor: cc2 Peephole Optimizer](#8-the-post-processor-cc2-peephole-optimizer)
9. [The Literal Pool Challenge](#9-the-literal-pool-challenge)
10. [The Byte Pointer Challenge](#10-the-byte-pointer-challenge)
11. [Challenges Encountered](#11-challenges-encountered)
12. [Results and Current State](#12-results-and-current-state)
13. [Future: Optimal Register Allocation in Expression Trees](#13-future-optimal-register-allocation-in-expression-trees)

---

## 1. Introduction and Problem Statement

### What PCC Expects

The Portable C Compiler (PCC) was designed in the late 1970s by Stephen
C. Johnson at Bell Labs to be retargetable across many architectures.
Its code generation model assumes a reasonably **orthogonal** instruction
set:

- **General-purpose registers** where any arithmetic operation can be
  performed on any register
- **Uniform addressing modes** available for all registers
- **Symmetric operands** where either side of a binary operation can
  be in a register or memory

PCC's register allocator assigns virtual registers from classes (A, B,
C) and expects that any register within a class can hold any value of
the appropriate type. The code generation templates then emit
instructions using whichever registers were allocated, and the machine
is expected to support those operations natively.

This model works naturally for architectures like the PDP-11, VAX,
m68k, and x86, where most instructions can operate on most registers.

### What the ND100 Provides

The Norsk Data ND100 is a 1970s-1980s Norwegian minicomputer with a
**heavily asymmetric** instruction set. Its register file is small and
constrained:

- **Arithmetic** (add, subtract, multiply, divide, shift, compare)
  works **only on the A register**
- **Byte operations** (LBYT/SBYT) are **hardwired to the TX register pair**
- **Long (32-bit) operations** are **hardwired to the AD register pair**
- **Indexed addressing** only supports B-relative and X-relative modes
- There are **no push/pop instructions** and no general-purpose stack
  operations

This is fundamentally incompatible with PCC's assumption of register
orthogonality. On the ND100, you cannot add two values in register T,
you cannot load a byte through the AD pair, and you cannot use
A-relative indexed addressing.

### The Core Idea: Emulate and Post-Process

The strategy we adopted has two phases:

1. **Emulate general registers** by freely inserting COPY instructions
   to shuttle values between physical registers. When PCC wants to add
   in register T, we emit `copy st da` (move T to A), perform the add,
   then `copy sa dt` (move result back to T). The templates "pretend"
   all registers are general-purpose by including these setup/teardown
   copies.

2. **Clean up with a peephole optimizer** (cc2) that runs as a
   post-processor between the compiler and assembler. It removes
   redundant store-load pairs, eliminates dead stores, and strips
   unnecessary literal fence jumps. This recovers much of the
   efficiency lost to the copy-heavy emulation approach.

The result is correct code that works within PCC's framework without
modifying the compiler's core register allocator or code generation
engine.

```mermaid
flowchart LR
    A["C Source<br/>.c file"]:::blue --> B["cpp<br/>Preprocessor"]:::teal
    B --> C["ccom<br/>Compiler"]:::teal
    C --> D["cc2<br/>Peephole<br/>Optimizer"]:::orange
    D --> E["as<br/>Assembler"]:::teal
    E --> F["nd100-ld<br/>Linker"]:::teal
    F --> G["nd100x<br/>Emulator"]:::green

    classDef blue fill:#E3F2FD,stroke:#0D47A1,stroke-width:2px,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
```

The pipeline from C source to running program. The cc2 peephole
optimizer (highlighted in orange) is mandatory -- without it, the
compiler's output contains many redundant COPY and store-load
sequences that bloat the code by approximately 2.4%.

---

## 2. The ND100 Register Architecture

### Physical Registers

The ND100 has eight programmer-visible 16-bit registers:

| Register | Name | Purpose | Available for Codegen? |
|----------|------|---------|----------------------|
| A | Accumulator | All arithmetic, comparisons, shifts | Yes |
| D | Data | LSW of AD pair, dividend extension | Yes |
| T | Top | MSW of TX pair, scratch | Yes |
| X | Index | LSW of TX pair, indexed addressing | Yes |
| B | Base | Frame pointer (reserved) | No |
| L | Link | Return address (subroutine linkage) | No |
| P | Program Counter | Instruction pointer | No |
| STS | Status | Flags (Z, S, C, O, etc.) | No |

Only **four registers** (A, D, T, X) are available for code generation.
The remaining four are reserved for hardware functions.

### The Asymmetry Problem

The ND100's instruction set is **A-centric**: almost every computational
instruction operates on or through register A.

**Arithmetic instructions** (RADD, RSUB, RMPY, RDIV, RAND, RORA,
REXO) have the form:

```
radd <source> d<dest>     ; dest = dest + source
```

While the destination can be any register, most practical operations
require A as the destination because:

- MPY (memory multiply) always places the result in A
- RDIV uses the AD pair as dividend and places the quotient in A
- SKP (skip/compare) tests destination register flags after the
  operation
- Conditional branches test A-register state

**Shift instructions** (SHA, SHD, SHT) each operate on a specific
register:

- `sha N` shifts A
- `shd N` shifts D
- `sht N` shifts T

There is no `shx` -- X cannot be shifted directly.

**Byte instructions** (LBYT, SBYT) are hardwired to the TX pair:

- T holds the word address
- X holds the byte offset (0 or 1)
- There is no way to use AD or any other register for byte operations

**Indexed addressing** only supports two base registers:

- `,b N` -- B-relative (stack frame access)
- `,x N` -- X-relative (pointer dereference)

There is no A-relative, D-relative, or T-relative addressing.

```mermaid
flowchart TB
    subgraph Physical["ND100 Physical Registers"]
        direction TB
        A["A<br/>Accumulator<br/>All arithmetic"]:::orange
        D["D<br/>Data<br/>Pair with A"]:::teal
        T["T<br/>Top<br/>Pair with X"]:::teal
        X["X<br/>Index<br/>Indexed addr"]:::teal
        B["B<br/>Base<br/>Frame pointer"]:::purple
        L["L<br/>Link<br/>Return addr"]:::purple
        P["P<br/>PC<br/>Instr pointer"]:::purple
        STS["STS<br/>Status<br/>Flags"]:::purple
    end

    subgraph Pairs["Hardware Register Pairs"]
        direction TB
        AD["AD Pair<br/>32-bit long<br/>A=MSW, D=LSW"]:::green
        TX["TX Pair<br/>Byte pointer<br/>T=word, X=byte"]:::green
        ADT["ADT Triple<br/>48-bit float<br/>A=MSW"]:::green
    end

    A --> AD
    D --> AD
    A --> ADT
    D --> ADT
    T --> TX
    T --> ADT
    X --> TX

    classDef orange fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
    classDef teal fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
    classDef purple fill:#F3E5F5,stroke:#7B1FA2,stroke-width:2px,color:#7B1FA2
```

The four codegen registers (A, D, T, X) form overlapping pairs:
AD for 32-bit longs, TX for byte pointers. Allocating one pair
consumes both of its constituent single registers.

---

## 3. PCC's Register Class Model

### Register Definitions (macdefs.h)

PCC maps the ND100's physical registers into three register classes,
defined in `arch/nd100/macdefs.h`:

```c
#define RegA    0       /* Individual 16-bit registers */
#define RegD    1
#define RegT    2
#define RegX    3
#define RegL    4       /* Reserved: link register */
#define RegB    5       /* Reserved: frame pointer */
#define RegP    6       /* Reserved: program counter */
#define RegAD   7       /* 32-bit pair: A (MSW) + D (LSW) */
#define RegADT  8       /* 48-bit triple: A + D + T (float) */
#define RegTX   9       /* Byte pointer pair: T (word) + X (byte) */

#define MAXREGS 10
```

**CLASSA** (SAREG): 4 individual 16-bit registers (A, D, T, X).
Used for `int`, `unsigned`, word pointers, and `char` values.

**CLASSB** (SBREG): 2 register pairs (AD and TX).
Used for `long`, `unsigned long`, and `char *` / `unsigned char *`.

**CLASSC** (SCREG): 1 register triple (ADT).
Used for 48-bit `float`/`double` (ND100 native floating point format).

### The Overlap Problem

The critical constraint is that register pairs **consume** their
constituent single registers:

- Allocating **AD** makes both **A** and **D** unavailable for CLASSA
- Allocating **TX** makes both **T** and **X** unavailable for CLASSA
- Allocating **ADT** consumes **A**, **D**, and **T**

This means:
- With 0 CLASSB registers in use: 4 CLASSA registers available
- With 1 CLASSB register in use: 2 CLASSA registers available
- With 2 CLASSB registers in use: 0 CLASSA registers available

The overlap is declared in the `ROVERLAP` table:

```c
#define ROVERLAP \
    { RegAD, RegADT, -1 },           /* A overlaps with AD, ADT */
    { RegAD, RegADT, -1 },           /* D overlaps with AD, ADT */
    { RegTX, RegADT, -1 },           /* T overlaps with TX, ADT */
    { RegTX, -1 },                   /* X overlaps with TX */
    { -1 }, { -1 }, { -1 },          /* L, B, P: no overlaps */
    { RegA, RegD, RegADT, -1 },      /* AD overlaps A, D, ADT */
    { RegA, RegD, RegT, RegAD, RegTX, -1 }, /* ADT overlaps everything */
    { RegT, RegX, RegADT, -1 }       /* TX overlaps T, X, ADT */
```

### COLORMAP: Register Allocation Feasibility

The `COLORMAP()` function tells PCC's graph-coloring register allocator
whether a register can be found given the current interference counts.
It encodes the overlap constraints:

```c
int
COLORMAP(int c, int *r)
{
    int num = 0;

    switch (c) {
    case CLASSA:
        if (r[CLASSC]) {
            /* ADT uses A+D+T, leaving only X */
            if ((r[CLASSA]|r[CLASSB]) == 0)
                num = 1;
            break;
        }
        if (r[CLASSB]) {
            /* One pair uses 2 of 4 CLASSA regs */
            if (r[CLASSB] == 1 && r[CLASSA] < 2)
                num = 1;
            break;
        }
        if (r[CLASSA] < 4)
            num = 1;
        break;

    case CLASSB:
        if (r[CLASSC])
            break;  /* ADT blocks both pairs */
        if (r[CLASSB]) {
            /* One pair already used; other pair available
               only if no CLASSA regs consume it */
            if (r[CLASSB] == 1 && r[CLASSA] == 0)
                num = 1;
            break;
        }
        if (r[CLASSA] < 2)
            num = 1;
        break;

    case CLASSC:
        /* ADT needs all of A+D+T: only works if nothing else used */
        if ((r[CLASSB]|r[CLASSC]|r[CLASSA]) == 0)
            num = 1;
    }
    return num;
}
```

This function returns 1 (colorable) or 0 (spill needed). The tight
constraints mean that register pressure is **extreme** on the ND100:
any expression involving both a `long` and a `char *` simultaneously
requires both CLASSB pairs, leaving zero CLASSA registers available.

```mermaid
flowchart TB
    subgraph CLASSA["CLASSA: 4 x 16-bit"]
        direction LR
        rA["A"]:::orange
        rD["D"]:::teal
        rT["T"]:::teal
        rX["X"]:::teal
    end

    subgraph CLASSB["CLASSB: 2 pairs"]
        direction LR
        rAD["AD<br/>long / ulong"]:::green
        rTX["TX<br/>char* / uchar*"]:::green
    end

    subgraph CLASSC["CLASSC: 1 triple"]
        direction LR
        rADT["ADT<br/>float / double"]:::purple
    end

    rA -.->|"consumed by"| rAD
    rD -.->|"consumed by"| rAD
    rT -.->|"consumed by"| rTX
    rX -.->|"consumed by"| rTX
    rA -.->|"consumed by"| rADT
    rD -.->|"consumed by"| rADT
    rT -.->|"consumed by"| rADT

    classDef orange fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
    classDef teal fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
    classDef purple fill:#F3E5F5,stroke:#7B1FA2,stroke-width:2px,color:#7B1FA2
```

When a CLASSB pair (green) is allocated, its two constituent
CLASSA registers (teal/orange) become unavailable. With both
pairs in use, zero single registers remain.

---

## 4. The Template System

### How Templates Work

PCC's code generation is driven by a table of **templates** in
`arch/nd100/table.c` (895 lines, 121 entries including rewrites). Each
template specifies:

1. **Operation** (ASSIGN, PLUS, MUL, UMUL, SCONV, EQ, ...)
2. **Result cookie** (INAREG, INBREG, FOREFF, ...)
3. **Left operand shape and type** (SAREG TWORD, SOREG TLONG, ...)
4. **Right operand shape and type**
5. **NEEDS clause** (register constraints)
6. **Result disposition** (RLEFT, RRIGHT, RESC1, RDEST, ...)
7. **Code string** (assembly template with macros)

The template matcher (`mip/match.c`) walks the table looking for the
first entry whose shapes and types match the current expression tree
node. When multiple templates match, the one with the lowest cost
(fewest register moves, simplest shapes) wins.

### Operand Shapes

| Shape | Meaning |
|-------|---------|
| SAREG | Value in a CLASSA register (A, D, T, or X) |
| SBREG | Value in a CLASSB register pair (AD or TX) |
| SCREG | Value in a CLASSC register triple (ADT) |
| SOREG | Value at a register-relative memory address |
| SNAME | Value at a global/static named address |
| SCON | Compile-time constant |
| SCCON | Small constant (-128 to 127) |
| SONE | The constant 1 |
| SZERO | The constant 0 |
| S8BIT | ND100-specific: signed 8-bit (-128 to 127) |

### The NEEDS Clause

The NEEDS clause is where the ND100's register asymmetry is handled.
It tells PCC's register allocator which registers must (or must not)
be used:

| Constraint | Meaning |
|------------|---------|
| `NREG(A, 1)` | Allocate 1 scratch register from CLASSA |
| `NREG(B, 1)` | Allocate 1 scratch register from CLASSB |
| `NLEFT(RegA)` | Left operand must be in register A |
| `NRIGHT(RegT)` | Right operand must be in register T |
| `NEVER(RegD)` | Never allocate register D (prevents SAD collision) |
| `NOLEFT(RegL)` | Left operand must NOT be in register L |
| `NRES(RegAD)` | Result must be in register AD |
| `NSL(A)` | Same as left for CLASSA |

### Template Examples

**Integer register-to-register copy:**

```c
{ ASSIGN,  FOREFF|INAREG,
    SAREG,  TWORD|TPOINT,
    SAREG,  TWORD|TPOINT,
        0,  RDEST,
        "	copy sAR dAL\n", },
```

This matches `reg = reg` for integer types. It emits a single COPY
instruction. `AR` expands to the right register name, `AL` to the
left. For example, if PCC allocates `left=T, right=A`, the output is
`copy sa dt`.

**Long register pair copy:**

```c
{ ASSIGN,  FOREFF|INBREG,
    SBREG,  TLONG|TULONG,
    SBREG,  TLONG|TULONG,
        0,  RDEST,
        "	copy sAR dAL\n	copy sUR dUL\n", },
```

This matches `long_reg = long_reg`. It emits TWO copies: one for the
MSW (`A` prefix = first letter of pair name) and one for the LSW
(`U` prefix = second letter). If allocated as `left=TX, right=AD`,
the output is `copy sa dt` then `copy sd dx`.

**Register-times-register multiply via RMPY:**

```c
{ MUL,  INAREG,
    SAREG,  TWORD,
    SAREG,  TWORD,
        NEEDS(NLEFT(RegA), NEVER(RegD)),  RLEFT,
        "	rmpy sAR da\n	copy sd da\n", },
```

This is a textbook example of emulating general registers. The ND100's
RMPY instruction computes `AD = source * A` -- the multiplicand MUST
be in A, and the 32-bit result always lands in the AD pair with the
useful 16-bit product in D. The template:

1. Forces the left operand into RegA via `NLEFT(RegA)`
2. Prevents D from being allocated for the right operand via
   `NEVER(RegD)` (RMPY would clobber it)
3. Emits `rmpy sAR da` (multiply A by whatever register holds the
   right operand)
4. Emits `copy sd da` (move the low 16-bit result from D back to A)

The `RLEFT` disposition means "the result is in the left operand's
register" (A), which is where PCC expects it.

**Word pointer to char pointer conversion:**

```c
{ PCONV,  INBREG,
    SAREG,  TPOINT|TWORD,
    SBREG,  TPTRTO|TCHAR|TUCHAR,
        NEEDS(NREG(B, 1)),  RESC1,
        "	rclr dU1\n	copy sAL dA1\n", },
```

This converts a 16-bit word pointer into a 32-bit byte pointer (TX
pair). It clears the byte offset (`rclr dU1` sets the LSW of the pair
to 0, meaning "byte 0 of the word") and copies the word address into
the MSW of the pair (`copy sAL dA1`).

```mermaid
flowchart TB
    Start["Expression Node<br/>e.g. MUL(reg, reg)"]:::blue --> Match["Template Matcher<br/>Walk table.c entries"]:::teal
    Match --> Check{"Shape +<br/>Type Match?"}:::teal
    Check -->|No| Next["Try Next<br/>Template"]:::teal
    Next --> Match
    Check -->|Yes| Needs["Apply NEEDS<br/>Constraints"]:::orange
    Needs --> Alloc["Register<br/>Allocator"]:::teal
    Alloc --> Emit["Emit Assembly<br/>from Template String"]:::green
    Emit --> Result["Assembly Output<br/>with COPY instructions"]:::green

    classDef blue fill:#E3F2FD,stroke:#0D47A1,stroke-width:2px,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
```

---

## 5. Zzzcode: Architectural Special Cases

When a template's code string cannot express the needed logic with
simple macro substitutions, PCC calls `zzzcode()` in
`arch/nd100/local2.c`. The template emits a `Z` followed by a
single-character dispatch code.

### Key Zzzcode Handlers

**'H' -- Load into B-class register pair:**

```c
case 'H':
    if (regno(getlr(p, '1')) == RegAD) {
        expand(p, 0, "	ldd AL\n");
    } else if (regno(getlr(p, '1')) == RegTX) {
        expand(p, 0, "	ldt AL\n	ldx UL\n");
    }
```

The ND100 has `LDD` (load double into AD) but no equivalent for TX.
ZH dispatches: `ldd` for AD, or two separate loads (`ldt` + `ldx`)
for TX. This is used by 5 OPLTYPE templates for loading longs and
char pointers from memory.

**'K' -- Store from B-class register pair:**

The mirror of ZH: `std` for AD, or `stt` + `stx` for TX.

**'l' -- Smart constant loading:**

```c
case 'l':
    if (cv >= -128 && cv < 128) {
        /* SAA is 1 word: immediate 8-bit value */
        expand(p, 0, "	saZA ");
        printf("0%o", cv & 0377);
    } else {
        /* LDA [.word N] is 1 word + literal */
        expand(p, 0, "	ldZA ");
        printf("[.word 0%o]", ...);
        /* emit literal fence */
    }
```

Small constants (-128 to 127) use the single-word SAA instruction.
Larger constants require LDA with a delayed literal `[.word N]`,
which also needs a literal fence to ensure the assembler places
the literal nearby.

**'v' -- Char pointer comparison:**

This is the most complex zzzcode, handling comparisons between two
byte pointers that may be in either register pair (AD or TX). It
converts both to scalar byte addresses, then performs a single-word
comparison:

```c
case 'v':
    /* Convert AD pair: byte_addr = A*2 + D */
    printf("\tsha zin 1\n");     /* A <<= 1 */
    printf("\tradd sd da\n");    /* A += D */
    printf("\tsta ,b -62\n");    /* save to temp */

    /* Convert TX pair: byte_addr = T*2 + X */
    printf("\tcopy st da\n");    /* A = T */
    printf("\tsha zin 1\n");     /* A <<= 1 */
    printf("\tradd sx da\n");    /* A += X */
    printf("\tcopy sa dt\n");    /* T = TX_byte_addr */
    printf("\tlda ,b -62\n");    /* A = AD_byte_addr */

    /* Now A and T hold scalar byte addresses;
       emit the appropriate SKP comparison */
```

The conversion `byte_addr = word_addr * 2 + byte_offset` turns a
two-register byte pointer into a single 16-bit linear address,
enabling comparison with a single SKP instruction.

```mermaid
flowchart TB
    Start["Char Ptr Compare<br/>AD vs TX"]:::blue --> ConvAD["Convert AD<br/>A = A*2 + D"]:::teal
    ConvAD --> Save["Save to temp<br/>sta ,b -62"]:::teal
    Save --> ConvTX["Convert TX<br/>T = T*2 + X"]:::teal
    ConvTX --> Load["Restore AD result<br/>lda ,b -62"]:::teal
    Load --> State["A = AD_byte_addr<br/>T = TX_byte_addr"]:::green
    State --> Cmp["SKP compare<br/>A vs T"]:::orange
    Cmp --> Branch["Conditional branch<br/>jmp i .word LC"]:::green

    classDef blue fill:#E3F2FD,stroke:#0D47A1,stroke-width:2px,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
```

**'R'/'S' -- Byte load/store with offset adjustment:**

LBYT and SBYT have no offset field -- they always operate on the byte
addressed by the TX pair directly. When an OREG has a non-zero offset,
ZR/ZS adjust the pointer with `rinc dx` (increment) or
`rdcr dt; rinc dx` (decrement) loops before the byte operation.

**'B'/'C'/'e' -- Function argument passing:**

- ZB stores a single-word argument to the outgoing argument area:
  `stR ,b (stkcallpos + offset)`
- ZC stores a double-word argument (long or char pointer), dispatching
  `std` for AD or `stt` + `stx` for TX
- Ze emits `stR` for any register, with a special case for RegB
  (no STB instruction exists, so it does `copy sb da; sta`)

**'O' -- Struct-by-value argument copy:**

Copies a struct word-by-word from the source address (in A via X) to
the outgoing argument area on the stack:

```asm
copy sa dx          ; X = source address
lda ,x 0            ; load word 0
sta ,b -62          ; store to outgoing arg[0]
lda ,x 1            ; load word 1
sta ,b -61          ; store to outgoing arg[1]
; ... repeat for struct size
```

**'q' -- Literal fence:**

Emits a no-op `jmp Lnext; Lnext:` sequence to force the assembler to
dump any accumulated `[.word]` literals. Used after every comparison,
large constant load, and long comparison.

---

## 6. First-Pass Transformations

### clocal(): AST Rewrites for ND100 Constraints

The `clocal()` function in `arch/nd100/local.c` rewrites the abstract
syntax tree during pass 1 to handle ND100-specific issues before code
generation begins.

**Char local variables -- word access instead of byte access:**

On a word-addressed machine, char locals occupy a full 16-bit word on
the stack. The standard PCC flow would create a byte pointer (TX pair)
and use LBYT/SBYT, but this is wasteful -- a simple `lda ,b N` /
`sta ,b N` loads and stores the char value perfectly well since it
has its own dedicated word.

`clocal()` intercepts char AUTO/PARAM names and rewrites them from
`stref()` (which creates PCONV + byte pointers) to direct
`UMUL(PLUS(REG(B), ICON(word_offset)), CHAR)`. In pass 2, this
becomes `OREG(B, offset, CHAR)` matching standard word-access
templates.

**Char arrays -- byte pointer base:**

Char arrays pack 2 bytes per 16-bit word and must use LBYT/SBYT for
element access. `clocal()` creates a byte pointer base with
`boff = 2 * word_offset` (targeting byte 0 / MSB of the first word)
and wraps the base in `PCONV` to prevent the PLUS handler from
re-transforming it.

**Address-of char locals (&c):**

When `&char_local` is taken, the compiler produces
`PLUS(REG(B), ICON(word_offset))` typed `PTR+CHAR`. This must become a
valid TX byte pointer. `clocal()` converts using
`byte_offset = 2 * word_offset + 1` (the +1 targets the low byte
where the char value lives in big-endian layout) and wraps in PCONV.

**PCONV -- pointer type conversions:**

`clocal()` removes unnecessary pointer-to-pointer conversions (both
sides are word pointers) but preserves conversions involving char
pointers (which need TX pair allocation).

**MINUS to PLUS+UMINUS rewrite** is handled in `setbin()` (see
Section 7) rather than `clocal()`, but serves the same purpose of
normalizing the tree for template matching.

### code.c: Stack Frame and Calling Convention

`arch/nd100/code.c` defines the calling convention:

**Fixed 64-word stack frame:**

```
B+N:   argN-1 (placed by caller)
...
B+3:   arg1
B+2:   arg0
B+1:   saved return address
B+0:   saved old B (caller's frame pointer)
B-1:   local 0
B-2:   local 1
...
B-62:  outgoing arg area / last local
```

Every function gets the same 62-word frame (plus 2-word save area).
This is critical for the calling convention: the caller stores
outgoing arguments at `B - 62 + offset`, and the callee finds them
at `B + 2 + offset`. With variable frame sizes, the caller cannot
know the callee's NNN, breaking argument passing across separately
compiled functions.

```mermaid
flowchart TB
    subgraph Frame["Stack Frame (64 words)"]
        direction TB
        args["B+2 ... B+N<br/>Incoming Arguments<br/>(placed by caller)"]:::blue
        retaddr["B+1<br/>Saved Return Address"]:::purple
        savedb["B+0<br/>Saved Old B"]:::purple
        locals["B-1 ... B-K<br/>Local Variables"]:::teal
        outgoing["B-62 ... B-62+M<br/>Outgoing Arg Area<br/>(for calls this fn makes)"]:::orange
    end

    caller["Caller's Frame<br/>(B+0 points here)"]:::green --> savedb
    args --> |"csav saves"| retaddr

    classDef blue fill:#E3F2FD,stroke:#0D47A1,stroke-width:2px,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
    classDef purple fill:#F3E5F5,stroke:#7B1FA2,stroke-width:2px,color:#7B1FA2
    classDef orange fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
```

**Prologue (csav):**

```asm
; Caller:
copy sl da                  ; save return address in A
jpl i [.word csav ]         ; call csav, L = addr of .word NNN
.word 076                   ; NNN = 62 (octal 076)

; csav routine:
copy sa dd                  ; D = return address
copy sl dx                  ; X = addr of .word NNN
lda ,x 0                   ; A = NNN (62)
rinc da                     ; A = 63
rinc da                     ; A = 64
copy sa dt                  ; T = 64
copy sb da                  ; A = old B
rsub st da                  ; A = old_B - 64 = new_B
; ... save old_B and return addr, set B = new_B
```

**Epilogue (cret):**

```asm
jmp i [.word cret ]         ; jump to cret

; cret routine:
copy sa dt                  ; T = return value (preserve A)
lda ,b 1                   ; A = saved return address
copy sa dl                  ; L = return address
lda ,b 0                   ; A = saved old B
copy sa db                  ; B = old B (restore frame)
copy st da                  ; A = return value (restore)
exit                        ; PC = L (return to caller)
```

**Return value registers:**

| Type | Return Register |
|------|----------------|
| int, unsigned, word pointer | A |
| long, unsigned long | AD (A=MSW, D=LSW) |
| char *, unsigned char * | TX (T=word, X=byte) |
| float, double | ADT (A=MSW) |

---

## 7. Operand Ordering Strategy

`arch/nd100/order.c` (210 lines) controls how PCC evaluates
sub-expressions and transforms binary operations.

### setorder(): Register Pressure Heuristic

With only 2 CLASSB pairs but 4 CLASSA registers, register pressure is
asymmetric. When a binary expression has one CLASSB child and one
CLASSA child, evaluating the CLASSB child first gives it first pick of
the scarce register pairs:

```c
int
setorder(NODE *p)
{
    int lc, rc;

    lc = gclass(p->n_left->n_type);
    rc = gclass(p->n_right->n_type);

    if (rc == CLASSB && lc != CLASSB)
        return -1;  /* right first */
    if (lc == CLASSB && rc != CLASSB)
        return 1;   /* left first */

    return 0;  /* default */
}
```

Without this heuristic, PCC would use its default evaluation order
(typically left-first), which might allocate both CLASSA registers
for the left subtree before discovering the right subtree needs a
CLASSB pair -- causing an unnecessary spill.

### setbin(): MINUS to PLUS+UMINUS

The ND100 has no memory-form subtraction that works symmetrically.
`setbin()` rewrites `a - b` as `a + (-b)`, allowing the PLUS
templates to handle both addition and subtraction:

```c
case MINUS:
    r = p->n_right;
    if (r->n_op == ICON && r->n_name[0] == 0) {
        /* Negate the constant in-place */
        setlval(r, -getlval(r));
    } else {
        /* Wrap right operand in UMINUS */
        s = talloc();
        s->n_type = r->n_type;
        s->n_op = UMINUS;
        s->n_left = r;
        p->n_right = s;
    }
    p->n_op = PLUS;
    return 1;
```

### notoff(): OREG Base Register Validation

`notoff()` prevents PCC from creating OREG nodes with invalid base
registers. The ND100 only supports B-relative (`,b N`) and X-relative
(`,x N`) addressing:

```c
int
notoff(TWORD t, int r, CONSZ off, char *cp)
{
    if (r != RegB && r != RegX && r != RegTX)
        return 1;  /* reject: invalid base register */
    if (off < -128 || off > 127)
        return 1;  /* reject: offset out of range */
    return 0;      /* accept */
}
```

Without this check, PCC would happily create `OREG(RegA, 0)` and emit
`lda ,a 0` -- an instruction that does not exist on the ND100.

---

## 8. The Post-Processor: cc2 Peephole Optimizer

### Why It Is Mandatory

The "emulate general registers with COPY" strategy produces correct
but verbose code. Consider a simple function:

```c
int add(int a, int b) { return a + b; }
```

Without cc2, the compiler output includes:

```asm
lda ,b 2          ; load a into A
sta ,b -1         ; spill to local (A needed for b)
lda ,b 3          ; load b into A
copy sa dt        ; move b to T (A needed for add)
lda ,b -1         ; reload a from local
radd st da        ; A = a + b
```

The `sta ,b -1` / `lda ,b -1` pair is a **redundant store-load**: the
value is stored to the stack and immediately loaded back. The cc2
optimizer removes this, producing:

```asm
lda ,b 2          ; load a into A
copy sa dt        ; move a to T
lda ,b 3          ; load b into A
radd st da        ; A = a + b (but this is b+a, not a+b)
```

Wait -- that is still not right. Let us look at the actual optimized
output. cc2's `optload` pass catches the consecutive `sta ,b -1` /
`lda ,b -1` pair and removes the load (the value is already in A).
The `optdead` pass may then remove the store if nothing else reads
from that offset.

### Pipeline

```
ccom (compiler) | cc2 (peephole) | as (assembler)
```

cc2 reads assembly text from stdin, processes one function at a time
(delimited by `#BEGFTN` / `#ENDFTN` markers), and writes optimized
assembly to stdout. Three optimization passes run on each function:

### Pass 1: optfence() -- Literal Fence Removal

The compiler inserts `jmp Lnext; Lnext:` sequences ("fences") after
every comparison, large constant load, and function prologue to force
the assembler to dump accumulated `[.word]` literals. Many of these
fences are unnecessary because:

- The comparison's `[.word LC]` literal is the only pending literal
  and `jpl` call literals are placed inline (not deferred)
- The next instruction is another jump that would trigger a dump anyway

`optfence()` scans for `jmp LXXX` where LXXX labels the immediately
following instruction. For each such fence, `has_literals()` walks
backward through the basic block counting deferred `[.word]` literals
(excluding `jpl` literals which are placed inline). If the count is
below the threshold, the fence is removed.

**Safety check:** `has_literals()` specifically excludes `jpl`
instructions because `jpl i [.word X]` literals are placed immediately
after the call instruction by the assembler, not deferred to a later
dump point. Only `jmp i`, `lda`, `sta`, `ldd`, `std`, etc. accumulate
deferred literals that need fences.

**Result:** 264 fence jumps removed across the test suite.

### Pass 2: optload() -- Store-Load Forwarding

Matches immediately consecutive store-load pairs on B-relative stack
offsets:

- **Same register:** `sta ,b 5` then `lda ,b 5` -- the load is
  removed (A already holds the value)
- **Different register:** `sta ,b 5` then `ldt ,b 5` -- replaced
  with `copy sa dt` (cheaper than a memory round-trip)

Only handles **immediately consecutive** pairs. Tracking across
intervening instructions would require full register liveness analysis,
which is beyond cc2's scope. Any label on the load instruction
prevents optimization (the store-load pair might not execute
sequentially).

**Exclusion:** `std`/`ldd` (double-word) instructions are excluded
because they read/write two consecutive locations, making the
same-offset check insufficient.

**Result:** 101 optimizations across the test suite (59 removals,
42 copy replacements).

### Pass 3: optdead() -- Dead Store Elimination

Within a basic block, tracks stores to stack offsets. When a second
store to the same offset appears with no intervening read, the first
store is dead and removed.

Read detection is conservative: any instruction containing `,b N`
that is not a recognized store is treated as a read. This catches
`mpy ,b N`, `radd` with memory operands, and any other instruction
that references the stack.

**Labels and control flow** reset all tracking (a branch target means
the store might be needed on an alternate path).

**Result:** 9 dead stores eliminated across the test suite.

### Total Impact

332 assembly lines removed across the full test suite (13,706 to
13,374 lines, approximately 2.4% reduction).

```mermaid
flowchart TB
    subgraph Before["Before cc2"]
        direction TB
        B1["lda ,b 2"]:::teal
        B2["sta ,b -1"]:::orange
        B3["lda ,b 3"]:::teal
        B4["sta ,b -2"]:::teal
        B5["jmp L99"]:::orange
        B6["L99:"]:::teal
        B7["lda ,b -1"]:::orange
        B8["radd ,b -2"]:::teal
    end

    subgraph After["After cc2"]
        direction TB
        A1["lda ,b 2"]:::teal
        A3["lda ,b 3"]:::teal
        A4["sta ,b -2"]:::teal
        A7["lda ,b -1"]:::teal
        A8["radd ,b -2"]:::teal
    end

    Before -->|"optfence<br/>removes jmp L99"| Mid["..."]:::darkteal
    Mid -->|"optload<br/>removes lda ,b -1<br/>after sta ,b -1"| After

    classDef teal fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    classDef orange fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
    classDef darkteal fill:#E0F2F1,stroke:#00695C,stroke-width:2px,color:#00695C
```

Orange-highlighted instructions are removed by cc2. The fence jump
(`jmp L99 / L99:`) is removed by optfence because no deferred
literals are pending. The redundant load (`lda ,b -1` after
`sta ,b -1`) is removed by optload.

---

## 9. The Literal Pool Challenge

### The Problem

The ND100's instruction word is 16 bits. Address operands use an 8-bit
signed displacement field (-128 to +127 words from the current PC).
This means a direct jump can only reach targets within 128 words.

For longer jumps and for referencing global symbols, the compiler uses
**indirect addressing** through inline literals:

```asm
jmp i [.word _target ]      ; jump to the address stored at _target
lda i [.word _global ]      ; load from the address stored at _global
```

The `[.word X]` syntax tells the assembler to place the value X in a
**literal pool** near the instruction. The assembler's "delay mechanism"
captures the literal content, assigns it a temporary label, substitutes
the label into the instruction, and later dumps the literal data at a
safe point (after an unconditional jump).

### The 128-Word Limit

The temporary label used for the literal must be within 128 words of
the referencing instruction. If too many instructions accumulate
between a literal reference and the next dump point, the label
distance exceeds 128 words and assembly fails with "symbol distance
too far."

### Branch Relaxation

To avoid the 128-word limit for conditional branches, ALL jumps in
the compiler output use indirect addressing:

```asm
; Before (direct, limited to 128-word range):
  skp dAL ueq sAR
    jmp LC                  ; 8-bit displacement, may overflow

; After (indirect, full 16-bit range):
  skp dAL ueq sAR
    jmp i [.word LC ]       ; literal holds full 16-bit address
```

The `jmp i [.word LC]` instruction is still one word (the literal is
placed elsewhere). The skip instruction still skips exactly one word.

### Literal Fences

To prevent literal accumulation from exceeding 128 words, the compiler
inserts **fences** -- no-op jumps that trigger the assembler's literal
dump mechanism:

```asm
  jmp L999                  ; unconditional jump triggers dump
                            ; <- assembler places .word data here
L999:                       ; execution continues normally
```

Fences are inserted at four points:

1. After the function prologue (flushes the `csav` literal)
2. After every comparison (flushes the branch target literal)
3. After long comparisons (flushes 2-3 accumulated literals)
4. After large constant loads (flushes the constant literal)

The cc2 optimizer then removes unnecessary fences (see Section 8).

### jpl vs jmp Literals

An important distinction: `jpl i [.word X]` (subroutine call) places
its literal **immediately** after the call instruction. The assembler
handles this inline because it knows exactly where the literal goes.
These do NOT accumulate and do NOT need fences.

Only `jmp i`, `lda i`, `sta i`, and similar instructions use deferred
literals that accumulate and need dump points.

---

## 10. The Byte Pointer Challenge

### Word-Addressed Architecture vs C Byte Addressing

The ND100 is a **word-addressed** machine: each memory address refers
to a 16-bit word, not an 8-bit byte. C assumes byte addressing, where
`char *p; p++` advances by one byte.

To bridge this gap, the ND100 uses a **two-register byte pointer**:

| Register | Field | Meaning |
|----------|-------|---------|
| T | Word address | Which 16-bit word in memory |
| X | Byte offset | 0 = MSB (high byte), 1 = LSB (low byte) |

The LBYT instruction reads the byte at `(T, X)` into A. SBYT writes
A's low 8 bits to the byte at `(T, X)`. RINC DX increments the byte
pointer: if X is 0, it becomes 1; if X is 1, T increments and X
becomes 0.

### SZPOINT: 32-bit Char Pointers

In `macdefs.h`, the `SZPOINT` macro returns the size of a pointer
based on its target type:

```c
#define SZPOINT(t) ((t) == (PTR|CHAR) || (t) == (PTR|UCHAR) ? 32 : 16)
```

Char pointers are 32 bits (two words: T and X). All other pointers
are 16 bits (one word). This affects:

- **Argument passing:** char pointer arguments occupy 2 words in the
  argument area
- **Return values:** char pointer returns use the TX pair
- **Register class:** char pointers use CLASSB (SBREG), not CLASSA

### Runtime Helpers

Three assembly routines handle byte pointer arithmetic:

**cptr_add (char pointer addition):**

```
; Entry: TX = byte pointer, A = count to add
; Exit: TX = new byte pointer
; Computes: delta = X + A
;           T += delta >> 1  (arithmetic shift)
;           X = delta & 1
```

**cptr_sub (char pointer subtraction):**

```
; Entry: TX = byte pointer, A = count to subtract
; Exit: TX = new byte pointer
; Computes: delta = X - A (can be negative!)
;           T += delta >> 1  (MUST use arithmetic shift)
;           X = delta & 1
```

**cptr_norm (char pointer normalization):**

Normalizes a byte pointer so that X is 0 or 1. Used after bulk
operations that might leave X outside the valid range.

### The Overflow Bug (Fix #35)

The original implementation converted (T, X) to a scalar byte address
using `T*2 + X`, performed the arithmetic, then converted back. The
`T*2` computation used `sha zin 1` (logical left shift by 1), which
overflows 16 bits when T >= 0x8000.

The ND100 stack is at approximately 0xFDBE, so T is always >= 0x8000
for stack-relative char pointers. This meant **every** char pointer
operation on local variables was broken.

The fix avoids the T*2 computation entirely:

```
; Instead of: scalar = T*2 + X + N, then T = scalar/2, X = scalar%2
; Compute:    delta = X + N (or X - N)
;             T += delta >> 1
;             X = delta & 1
```

For subtraction, delta can be negative, so arithmetic right shift
(`sha -1`, which preserves the sign bit) must be used instead of
logical right shift (`sha zin -1`, which shifts in zeros).

---

## 11. Challenges Encountered

### Bug Summary by Category

Over the course of development, 39 bugs were found and fixed. They
fall into four categories:

| Category | Fix Numbers | Count | Description |
|----------|-------------|-------|-------------|
| Assembler core | 1-6, 39 | 8 | Double-free, SEGV, missing mnemonics, range checks, realloc bugs |
| Compiler templates | 7-9, 11-22, 26, 29-33 | 22 | Missing/incorrect code generation templates |
| Runtime/ABI | 10, 23-25, 27-28, 34-36 | 9 | Calling convention, stack layout, byte pointer arithmetic |
| Toolchain/testing | 24, 37-38 | 3 | Emulator halt, shell escaping, peephole optimizer |

### Key Lessons

**Assembler bugs (1-6, 39):** The ND100 assembler had not been tested
with the specific instruction patterns that PCC generates. Every
function uses `[.word csav]` / `[.word cret]` which triggers the
delay mechanism -- and the delay mechanism had a double-free bug (#1)
and triggered uninitialized memory in the symbol table (#2). Large
files exposed a realloc size bug (#39) that only manifested with
>500 symbols.

**Template mismatches (7-9):** Early templates had incorrect register
prefixes (`copy a t` instead of `copy sa dt`), collisions between
register names and instruction mnemonics (SAD = shift instruction vs
"set arg to D"), and invalid addressing modes for function pointer
calls.

**The calling convention (10):** Variable frame sizes broke
cross-function argument passing. The fix to use a fixed 62-word frame
was inspired by the ND100's hardware ENTR instruction, which uses a
fixed 128-word frame.

**Char handling (23, 26, 26c):** Word-addressed machines need special
treatment for char types. The solution of using word-level `lda`/`sta`
for char locals (instead of byte pointers) and reserving LBYT/SBYT for
char array elements and pointer dereferences required changes to
`clocal()`, `macdefs.h`, and multiple templates.

**Byte pointer overflow (35):** The most subtle bug. The `sha zin 1`
overflow only manifests for addresses >= 0x8000, which is exactly where
the stack lives. All unit tests with small programs passed because the
stack was small enough that T was below 0x8000. The bug only appeared
in programs with deeper call stacks.

**Shell escaping (37):** Seven test failures were caused by dash's
`echo` interpreting `\0` in `.ascii "hello\0"` as a null byte. This
was misattributed to codegen bugs for days before the real cause was
found. The fix (using `printf '%s\n'` instead of `echo`) is a
reminder that test infrastructure bugs can masquerade as compiler bugs.

---

## 12. Results and Current State

### Test Suite

| Level | Pass | Fail | XFAIL | Total |
|-------|------|------|-------|-------|
| Compile | 121 | 0 | 1 | 122 |
| Assemble | 121 | 0 | 1 | 122 |
| Run | 121 | 0 | 1 | 122 |

The single XFAIL (test 77) is struct return by value, which requires
additional template work.

### Feature Coverage

The compiler successfully handles:

- **Arithmetic:** +, -, *, /, %, all bitwise ops, shifts (const and variable)
- **Control flow:** if/else, while, for, do-while, switch (up to 30 cases), goto, break, continue
- **Types:** int, unsigned, char, long, unsigned long, enums, unions
- **Pointers:** int pointers, char pointers (32-bit byte pointers), pointer arithmetic, pointer comparison, null pointers, pointer-to-pointer
- **Arrays:** local arrays, array indexing, array-pointer equivalence, multi-dimensional arrays, char arrays (byte-packed)
- **Structs:** basic, nested, pointer to struct, array of structs, struct arguments by value
- **Functions:** recursion, nested calls, many arguments, function pointers, mixed argument types
- **Strings:** string literals, string loops, strcpy/strcat/strcmp via libc

### Stress Test

The `menu_test.c` program (530 lines of C) exercises most compiler
features simultaneously:

- Compiles to 2,757 lines of assembly
- Produces 1,256 symbols
- Links with the ND100 libc (stdio, string, stdlib)
- Runs correctly on the emulator with interactive input

### Code Size

| Component | Lines |
|-----------|-------|
| `arch/nd100/macdefs.h` | 182 |
| `arch/nd100/table.c` | 895 |
| `arch/nd100/local2.c` | 1,106 |
| `arch/nd100/local.c` | 565 |
| `arch/nd100/order.c` | 210 |
| `arch/nd100/code.c` | 347 |
| `cc2/cc2.nd100.c` | 957 |
| **Total backend** | **4,262** |
| Runtime helpers (9 .s files) | ~200 |
| Test suite (122 .c files) | ~3,500 |

### Assembly Size Reduction from cc2

Across the full test suite:

| Metric | Before cc2 | After cc2 | Savings |
|--------|-----------|-----------|---------|
| Total lines | 13,706 | 13,374 | 332 (2.4%) |
| Fence jumps removed | - | - | 264 |
| Store-load optimizations | - | - | 101 |
| Dead stores eliminated | - | - | 9 |

---

## 13. Future: Optimal Register Allocation in Expression Trees

### The Vision

The current approach -- "emit copies everywhere, clean up later" --
works but leaves performance on the table. A more sophisticated
approach would use **cost-based instruction selection** within
expression trees to find the minimum-cost instruction sequence that
respects the ND100's register constraints.

### Sethi-Ullman Numbering

The classic algorithm for minimum-register evaluation of expression
trees is Sethi-Ullman numbering. For each node in the expression tree,
compute the minimum number of registers needed to evaluate it:

- Leaf (register): 1 register
- Leaf (memory): 0 registers (loaded on demand)
- Binary node: max(left_regs, right_regs) if they differ;
  left_regs + 1 if they are equal

On the ND100, this must be extended to account for register classes:
a node needing CLASSB consumes 2 CLASSA registers, so the "cost" of a
long subexpression is higher than its CLASSB register count suggests.

### Cost Model

Each ND100 instruction has a known execution time (in microseconds,
from the CPU documentation). A cost model could assign weights:

| Instruction | Cost | Notes |
|-------------|------|-------|
| copy s? d? | 1 | Register-register move |
| lda ,b N | 2 | Stack load |
| sta ,b N | 2 | Stack store |
| radd s? d? | 1 | Register add |
| radd ,b N | 3 | Memory add |
| rmpy s? d? | 4 | Register multiply |
| jmp i [.word] | 3 | Indirect jump |

The goal would be to minimize the total cost of the instruction
sequence for each expression tree, subject to the constraint that
certain operations (multiply, divide, byte ops) require specific
registers.

### Dynamic Programming Over Expression Trees

For each expression tree node, consider all possible "tilings" --
ways to cover the tree with instruction templates. Each tiling has a
cost (sum of instruction costs) and a register assignment. Dynamic
programming finds the minimum-cost tiling:

1. For each leaf, enumerate possible locations (register, memory)
2. For each internal node, enumerate applicable templates
3. For each template, compute the cost including any necessary COPYs
   to move operands into the required registers
4. Choose the minimum-cost tiling at each node, propagating upward

This is essentially the BURS (Bottom-Up Rewriting System) approach
used by more modern compilers like lcc and LLVM's instruction
selector.

```mermaid
flowchart TB
    subgraph Current["Current: Greedy + Cleanup"]
        direction TB
        C1["Emit template<br/>with COPYs"]:::orange --> C2["cc2 removes<br/>redundant ops"]:::teal --> C3["Final code<br/>(~2.4% overhead)"]:::green
    end

    subgraph Future["Future: Cost-Based Selection"]
        direction TB
        F1["Enumerate<br/>tilings per node"]:::blue --> F2["DP selects<br/>min-cost tiling"]:::teal --> F3["Final code<br/>(minimal COPYs)"]:::green
    end

    classDef blue fill:#E3F2FD,stroke:#0D47A1,stroke-width:2px,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,stroke-width:2px,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,stroke-width:2px,color:#E65100
```

### What Would Be Needed

1. **Instruction cost table:** Map each ND100 instruction to its
   execution time
2. **Extended Sethi-Ullman:** Account for register class interference
   (CLASSB consuming CLASSA registers)
3. **Tree pattern matching:** Enumerate all valid template coverings
   for each subtree
4. **Register pressure tracking:** Detect when a tiling would require
   spilling and include spill cost
5. **Integration with PCC:** Either extend PCC's existing template
   matcher or implement as a separate pass between tree construction
   and code emission

This would replace the current approach where PCC's template matcher
greedily selects the first matching template and relies on cc2 to
clean up the resulting redundancies. The benefit would be fewer COPYs,
fewer spills, and potentially better instruction scheduling -- though
the 2.4% improvement from cc2 suggests the current approach is already
reasonably efficient for most code patterns.

---

## Key Source Files

| File | Lines | Role |
|------|-------|------|
| `arch/nd100/macdefs.h` | 182 | Register definitions, classes, sizes, alignment |
| `arch/nd100/table.c` | 895 | Code generation templates (121 entries) |
| `arch/nd100/local2.c` | 1,106 | Zzzcode dispatch, prologue/epilogue, COLORMAP |
| `arch/nd100/local.c` | 565 | First-pass AST rewrites for ND100 |
| `arch/nd100/order.c` | 210 | Evaluation order, operand placement |
| `arch/nd100/code.c` | 347 | Calling convention, stack frame, return values |
| `cc2/cc2.nd100.c` | 957 | Peephole optimizer (optfence/optload/optdead) |
| `lib/nd100/crt0.s` | 36 | C runtime startup |
| `lib/nd100/csav.s` | 51 | Function prologue (callee save) |
| `lib/nd100/cret.s` | 26 | Function epilogue (callee restore) |
| `lib/nd100/cptr_add.s` | 35 | Byte pointer addition |
| `lib/nd100/cptr_sub.s` | 36 | Byte pointer subtraction |
| `docs/nd100-assembler-fixes.md` | 1,200 | All 39 bug fixes documented |
