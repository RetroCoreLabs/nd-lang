# ND-100 Floating Point Support - Implementation Plan

## Current Status (Phase 1 implemented)

**Working**:
- FP constants (`double x = 3.14;`) - correct ND-100 48-bit format
- FP load/store (`ldf`/`stf`) from stack and globals
- FP arithmetic (`fad`/`fsb`/`fmu`/`fdv`) - all four operations
- FP negation (`rexo cm1 dt` - XOR sign bit)
- FP comparison (`fsb` + sign/zero test) - all 6 relational ops
- FP function calls/returns (CALL/UCALL INCREG)
- `fabs()` compiles correctly

**Not yet working**:
- `SCONV int->double` (NLZ) - COLORMAP conflict between CLASSA/CLASSC
- `SCONV double->int` (DNZ) - same issue
- `**(float **)ptr = atof(buf)` - complex double-deref FP store
- FP function arguments (FUNARG for 3-word push) - untested

## ND-100 Floating Point Hardware

### Format: 48-bit (3 x 16-bit words)

```
Word 0 (T register):  [S|EEEEEEEEEEEEEEE]  (1 sign + 15 exponent)
Word 1 (A register):  [MMMMMMMMMMMMMMMM]   (mantissa MSW)
Word 2 (D register):  [MMMMMMMMMMMMMMMM]   (mantissa LSW)

Total: 1 sign + 15 exponent + 32 mantissa = 48 bits
Exponent bias: 16384 (2^14, octal 040000)
Mantissa: normalized (MSB always 1)
Zero: T=0, A=0, D=0 (standardized)
Range: approximately 10^-4932 to 10^+4932
```

**Note**: float, double, and long double are ALL 48-bit on ND-100. There is no
separate single/double precision. `SZFLOAT = SZDOUBLE = SZLDOUBLE = 48`.

### Registers

FP values live in the general-purpose T, A, D registers (the same registers
used for integer operations). There are no dedicated FP registers.

| Register | Role in FP | Role in Integer |
|----------|-----------|-----------------|
| T | Sign + exponent | CLASSA single / CLASSB pair MSW |
| A | Mantissa MSW | CLASSA single / CLASSB pair MSW |
| D | Mantissa LSW | CLASSA single / CLASSB pair LSW |

This means **FP operations and integer operations compete for the same
registers**. A FP value in TAD occupies ALL of CLASSA (A, D, T) plus
potentially X if CLASSB pairs are involved.

PCC already defines `RegADT` (register 8) as the CLASSC triple register
with overlap entries in `ROVERLAP` for A, D, T, AD, TX.

### Instructions

All FP instructions use standard ND-100 addressing modes (8-bit displacement,
X/I/B modifier bits). The assembler (`nd100-as`) supports all of them.

#### Load/Store

| Instruction | Operation | Description |
|-------------|-----------|-------------|
| `ldf ea` | T=[ea], A=[ea+1], D=[ea+2] | Load 3 words into TAD |
| `stf ea` | [ea]=T, [ea+1]=A, [ea+2]=D | Store TAD to 3 words |

**Critical**: LDF/STF read/write 3 consecutive words. This affects:
- Stack frame layout (FP locals occupy 3 words)
- B-relative addressing (offset must be in [-128, 127] for all 3 words)
- Spill zone handling (far-zone FP spills need 3-word indirect access)

#### Arithmetic (accumulator + memory operand)

| Instruction | Operation | Description |
|-------------|-----------|-------------|
| `fad ea` | TAD += [ea,ea+1] | Add memory to accumulator |
| `fsb ea` | TAD -= [ea,ea+1] | Subtract memory from accumulator |
| `fmu ea` | TAD *= [ea,ea+1] | Multiply accumulator by memory |
| `fdv ea` | TAD /= [ea,ea+1] | Divide accumulator by memory |

**Critical**: FAD/FSB/FMU/FDV are accumulator instructions. The left operand
is always in TAD and the result stays in TAD. The right operand is read from
memory (2 words: mantissa only, not the exponent word). This is an unusual
design - the memory operand format is different from the full 3-word format.

**Wait - need to verify**: The CPU docs say FAD reads from `ea` and `ea+1`,
which is 2 words (not 3). The emulator code also uses `p_a[1]` and `p_a[2]`
(A and D only). Need to confirm whether FAD/FSB/FMU/FDV read 2 or 3 words
from memory. If 2 words, the exponent from memory is NOT used in the
operation (the accumulator T register provides the exponent context).

#### Integer <-> Float Conversion

| Instruction | Operation | Description |
|-------------|-----------|-------------|
| `nlz +16` | TAD = float(A) | Normalize: int in A -> FP in TAD |
| `dnz -16` | A = int(TAD) | Denormalize: FP in TAD -> int in A |

The scaling factor (+16 for NLZ, -16 for DNZ) is for standard integer
conversion. Other scaling factors allow fixed-point conversion.

#### No FP Compare Instruction

There is **no dedicated FP comparison instruction** on ND-100.
Comparison must be done by:
1. `fsb ea` (subtract)
2. Test sign bit of T register: `bskp zro 0100 dt` (check bit 15 of T)
3. Test for zero: check if T=0 AND A=0 AND D=0

Or alternatively, use DNZ to convert to integer and use SKP.

## What Already Exists in PCC

### macdefs.h (correct)

```c
#define SZFLOAT    48    /* all FP types are 48-bit */
#define SZDOUBLE   48
#define SZLDOUBLE  48
#define RegADT     8     /* TAD triple register */
#define PCLASS(p)  ... (p->n_type == FLOAT) ? SCREG : ...
#define RETREG(t)  ... t==DOUBLE ? RegADT : ...
```

Register class C (SCREG/CLASSC) is defined for FP with RegADT.
Overlap with A, D, T, AD, TX is correctly declared.

### code.c (correct)

```c
/* callspec: FP return value in RegADT */
if (t == DOUBLE) { cs->rv.reg[0] = RegADT; }
```

### local.c (partially implemented)

```c
case FCON:
    /* Creates static storage, calls ninval() -> FAILS */

case FLOAT: case DOUBLE: case LDOUBLE:
    cerror("ninval: floating-point initializers not implemented");
```

The FCON path in `myp2tree()` creates a static label and tries to emit
the constant via `ninval()`. The ninval handler just errors out.

### softfloat (WRONG format)

```c
#define FDFLOAT   /* This enables VAX D-float, NOT ND-100 format! */
```

The `FDFLOAT` define in macdefs.h enables VAX D-float format in the
softfloat library:
- VAX ffloat: 24-bit mantissa, 8-bit exponent, bias 128, 32-bit
- VAX dfloat: 56-bit mantissa, 8-bit exponent, bias 128, 64-bit

The ND-100 format is completely different:
- ND-100: 32-bit mantissa, 15-bit exponent, bias 16384, 48-bit

**This must be replaced with a custom softfloat format handler.**

### table.c (nothing)

No FP templates exist. No FLOAT/DOUBLE entries in the instruction table.

### local2.c (nothing)

No FP-related zzzcode handlers.

## Implementation Plan

### Phase 1: FP Constants (ninval)

**Goal**: `double x = 3.14;` compiles and emits correct 48-bit constant.

**Files**: `arch/nd100/local.c`

1. Replace the `cerror()` in ninval's FLOAT/DOUBLE/LDOUBLE case with code
   that converts the compile-time FP value to ND-100 48-bit format and
   emits 3 `.word` directives.

2. The softfloat infrastructure provides the FP constant as a `SFPX`
   (softfloat extended) value. Write a conversion function
   `nd100_fp_encode(SFPX *sfp, uint16_t out[3])` that:
   - Extracts sign, exponent, mantissa from the softfloat representation
   - Rebiases the exponent to ND-100 bias (16384)
   - Packs into 3 x 16-bit words: `out[0]=S|E`, `out[1]=M_hi`, `out[2]=M_lo`

3. Fix the `FDFLOAT` define - either replace with a custom ND-100 format
   handler, or convert from VAX D-float to ND-100 at output time.

**Verification**: `double x = 3.14;` should emit:
```asm
_x:
    .word <exp+sign>
    .word <mantissa_hi>
    .word <mantissa_lo>
```

### Phase 2: FP Load/Store Templates

**Goal**: `double a; a = b;` compiles (FP variable assignment).

**Files**: `arch/nd100/table.c`, `arch/nd100/local2.c`

Add instruction table entries:

```
OPLTYPE INCREG: OREG -> CREG (load FP from stack)
    "ldf AL"              ; B-relative load

OPLTYPE INCREG: NAME -> CREG (load FP from global)
    "ldf i [.word AL]"    ; indirect load

ASSIGN FOREFF: OREG = CREG (store FP to stack)
    "stf AL"              ; B-relative store

ASSIGN FOREFF: NAME = CREG (store FP to global)
    "stf i [.word AL]"    ; indirect store
```

Register constraints:
- NRES(RegADT) for load results
- NLEFT(RegADT) for store sources
- NEVER(RegX) to avoid clobbering X during indirect addressing

**Concern**: LDF/STF use the same B-relative addressing as LDA/STA.
The 8-bit displacement covers 3 consecutive words. For `ldf ,b -10`,
it reads from B-10, B-9, B-8. All three offsets must be in [-128, 127].
For large frames with spill, need to handle far-zone FP variables
(3 separate `lda/sta i [.word ...]` instead of `ldf/stf`).

### Phase 3: FP Arithmetic Templates

**Goal**: `a = b + c;` where a/b/c are doubles.

**Files**: `arch/nd100/table.c`, `arch/nd100/local2.c`

The ND-100 FP arithmetic is accumulator-based: the left operand must be
in TAD, the right operand comes from memory.

```
PLUS INCREG: CREG + OREG -> CREG
    NEEDS(NLEFT(RegADT), NRES(RegADT)), RLEFT
    "fad AR"

MINUS INCREG: CREG - OREG -> CREG
    NEEDS(NLEFT(RegADT), NRES(RegADT)), RLEFT
    "fsb AR"

MUL INCREG: CREG * OREG -> CREG
    NEEDS(NLEFT(RegADT), NRES(RegADT)), RLEFT
    "fmu AR"

DIV INCREG: CREG / OREG -> CREG
    NEEDS(NLEFT(RegADT), NRES(RegADT)), RLEFT
    "fdv AR"

UMINUS INCREG: -CREG -> CREG
    NEEDS(NLEFT(RegADT), NRES(RegADT)), RLEFT
    ; flip sign bit in T
    "bset 0100 dt"   ; set bit 15 of T (need to verify instruction)
    ; or: xor with 0x8000
```

**Critical issue**: FAD/FSB/FMU/FDV read only 2 words from memory
(mantissa A and D of the operand). The exponent+sign word (T) of the
memory operand is NOT at `ea` - instead `ea` points to the A word.
This means FP values stored as 3 words `[T, A, D]` at address `p`
must be accessed at `p+1` for FAD/FSB/FMU/FDV (to skip T), but at `p`
for LDF/STF (which read all 3 words).

**This needs very careful verification against the hardware documentation
and emulator behavior.** If FAD reads T from `ea` (not just A,D), then
the addressing is consistent with LDF. The CPU doc notation
`(A) <- (ea) + (T)` is ambiguous - it could mean the memory value at ea
goes to A (added to the existing T), not that ea contains a T-register
value.

### Phase 4: Integer <-> Float Conversion (SCONV)

**Goal**: `int i = 5; double d = i;` and `double d = 3.14; int i = d;`

**Files**: `arch/nd100/table.c`

```
SCONV INCREG: int -> double
    NEEDS(NLEFT(RegA), NRES(RegADT)), RESC1
    "nlz 020"          ; NLZ +16 (scaling for integer)

SCONV INAREG: double -> int
    NEEDS(NLEFT(RegADT), NRES(RegA)), RESC1
    "dnz -020"         ; DNZ -16 (scaling for integer)
```

Also need SCONV for:
- char -> double (load char to A first, then NLZ)
- long -> double (complex: need to handle 32-bit int to FP)
- double -> char (DNZ then mask)
- double -> long (DNZ gives 16-bit; need extended handling for 32-bit)

### Phase 5: FP Comparison

**Goal**: `if (a < b)` where a,b are doubles.

**Files**: `arch/nd100/table.c`, `arch/nd100/local2.c`

No dedicated FP compare instruction exists. Strategy:

1. Subtract: `fsb AR` (TAD = left - right)
2. Check result sign/zero using T register bits
3. Branch based on condition

```
EQ/NE/LT/LE/GT/GE for FLOAT:
    NEEDS(NLEFT(RegADT), NRES(RegADT))
    "fsb AR"
    ; then test T register sign bit and zero
```

Need a new zzzcode to emit the comparison logic:
- EQ: test T=0 AND A=0 AND D=0
- LT: test T bit 15 set (negative) AND not zero
- GT: test T bit 15 clear (positive) AND not zero
- LE/GE: combine above

This is the most complex part because PCC's comparison framework
expects RESCC (condition code result), and ND-100 doesn't have a
dedicated FP condition code.

### Phase 6: FP Function Arguments

**Goal**: `printf("%f", x);` where x is double.

**Files**: `arch/nd100/code.c`, `arch/nd100/table.c`

FP arguments are passed on the stack (3 words per argument).
The FUNARG template must store TAD to the outgoing argument area:

```
FUNARG FOREFF: push CREG
    "stf ,b <stkcallpos + offset>"
```

Need to update `argsize()` in local2.c to return 3 words (6 bytes)
for FLOAT/DOUBLE arguments.

### Phase 7: Softfloat Format Fix

**Goal**: Correct compile-time FP constant evaluation.

**Files**: `arch/nd100/macdefs.h`, `common/softfloat.c`, `common/softfloat.h`

The current `FDFLOAT` define enables VAX D-float format which is
wrong for ND-100. Options:

**Option A** (recommended): Keep `FDFLOAT` for the softfloat internal
representation, but write a conversion function in ninval() that
converts from VAX D-float bits to ND-100 48-bit format at output time.
This avoids modifying shared MIP code.

**Option B**: Define a new `NDFLOAT` format in softfloat.c/h with
the correct ND-100 parameters (15-bit exponent, bias 16384, 32-bit
mantissa, 48-bit storage). This is cleaner but requires modifying
shared code.

## Register Pressure Concerns

FP operations on ND-100 are unusually expensive in terms of register
pressure because FP lives in the general-purpose registers:

- `RegADT` (CLASSC) = T + A + D = 3 of the 4 AREG registers
- When a FP value is live, only X is free for integer work
- Two simultaneous FP values is impossible (would need 6 AREG regs)

This means:
- Functions mixing FP and charptr (CLASSB TX) will be very tight
- FP spill/reload via LDF/STF is essential
- May need classb_reduce()-style tree rewriting for FP expressions

## Implementation Order and Effort Estimate

| Phase | Description | Complexity | Prerequisite |
|-------|-------------|-----------|-------------|
| 1 | FP constants (ninval) | Low | None |
| 2 | Load/Store templates | Medium | Phase 1 |
| 3 | Arithmetic templates | Medium | Phase 2 |
| 4 | SCONV int<->float | Medium | Phase 2 |
| 5 | Comparison | High | Phase 3 |
| 6 | Function arguments | Medium | Phase 2 |
| 7 | Softfloat format | Medium | Phase 1 |

Phases 1-2 would enable basic FP variable storage and loading.
Phases 1-4 would enable `fabs()`, basic math.
All phases needed for full C float support.

## Open Questions

1. **FAD/FSB/FMU/FDV memory operand format**: Do these read 2 words
   (A,D mantissa only) or 3 words (T,A,D) from memory? The CPU docs
   and emulator code are ambiguous. Must test on emulator.

2. **FP comparison strategy**: Is FSB + sign-test reliable for all
   comparison types? What about NaN, infinity, underflow cases?
   ND-100 FP may not have IEEE semantics.

3. **Long <-> double conversion**: NLZ/DNZ only handle 16-bit integers.
   32-bit long conversion requires a multi-step algorithm.

4. **cc2 peephole optimizer**: Does cc2.nd100.c need updates for FP
   instruction patterns? LDF/STF are 3-word operations that may
   interact with the store-load forwarding and dead store elimination.

5. **BSD 2.11 FP usage**: How much of the kernel/userland actually needs
   FP? The kernel itself likely doesn't use FP, but userland programs
   like `df`, `dc`, `bc`, and scientific tools do.

## Test Plan

1. FP constant initialization: `double x = 3.14;`
2. FP assignment: `double a; a = b;`
3. FP arithmetic: `a = b + c; a = b * c;`
4. Int-to-float: `double d = (double)i;`
5. Float-to-int: `int i = (int)d;`
6. FP comparison: `if (a < b)`
7. FP function args: `f(3.14)`
8. FP return value: `double f() { return 1.0; }`
9. `fabs()` implementation from bug report #012
10. Mixed FP + integer expressions
