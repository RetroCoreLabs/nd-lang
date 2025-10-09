# Key Challenges: Code Locations and Implementation Details

This document identifies where the three key architectural challenges of the ND-500/ND-100 port are handled in the codebase.

## Challenge 1: Word Addressing vs Byte Pointers

### Problem
C `char*` requires 17 bits (16-bit word address + 1-bit byte offset), but ND-100 is word-addressed with 16-bit words.

### Implementation Strategy
Byte pointers are represented using **two registers**:
- **T register**: 16-bit word address
- **X register**: Bit 15 = byte offset (0=left byte, 1=right byte)

### Key Code Locations

#### 1. **`src/macdefs.h`** - Size Definitions
```c
#define SZCHAR 8        // 8 bits per char
#define SZPOINT 32      // 32 bits per pointer (2 words!)
```

**Location**: Lines 34, 40
**Purpose**: Defines that pointers are 32 bits (2 x 16-bit words) to accommodate byte addressing.

#### 2. **`src/local.c:offcon()`** - Structure Offset Calculation
```c
NODE *
offcon( off, t, d, s ) OFFSZ off; TWORD t; {
    register NODE *p;
    p = bcon(0);
    p->tn.lval = off/SZCHAR;  // Convert bit offset to byte offset
    return(p);
}
```

**Location**: Lines 216-230
**Purpose**: Converts bit offsets to byte offsets for structure member access. The division by `SZCHAR` (8) converts bit offset to byte offset.

#### 3. **`src/local.c:clocal()` PCONV** - Pointer Conversions
```c
case PCONV:
    /* do pointer conversions for char and longs */
    ml = p->in.left->in.type;
    if( ( ml==CHAR || ml==UCHAR || ml==SHORT || ml==USHORT ) &&
        p->in.left->in.op != ICON ) break;

    /* pointers all have the same representation; the type is inherited */
```

**Location**: Lines 99-112
**Purpose**: Handles pointer type conversions. For `char*` and `short*`, special handling ensures proper pointer representation.

#### 4. **`src/table.c`** - Type Definitions for Pointers
```c
#define TWORD  TINT | TUNSIGNED | TPOINT | TLONG | TULONG
```

**Location**: Line 127
**Purpose**: Defines `TWORD` to include `TPOINT` (pointer types), ensuring templates can match pointer operations.

#### 5. **`src/table.c`** - Char Type Templates
```assembly
SCONV,  INTAREG|FORCC,
    AWD,        TCHAR|TUCHAR,
    SANY,       TCHAR|TUCHAR,
    0,          RLEFT|RESCC,
    "\t#a2.2\n",
```

**Location**: Lines 194-197
**Purpose**: Special templates for `TCHAR` and `TUCHAR` type conversions to avoid generating invalid "by byconv" instructions.

#### 6. **`src/local2.c:prtype()`** - Type-Specific Assembly Output
```c
prtype(n) NODE *n; {
    switch (n->in.type) {
        case CHAR:
        case UCHAR:
            fputs( "by", fout);  // Output "by" for byte operations
            return;
        // ...
    }
}
```

**Location**: Lines 116-154
**Purpose**: Outputs correct assembly type prefix (`by` for bytes, `h` for half-words, `w` for words).

#### 7. **`src/local2.c:zzzcode()` - Special Code Expansion**
```c
case 'A':  /* Assignment and load register */
    // Special handling for char types
    r = getlr(p, 'R');
    if( r->in.op == ICON && r->in.name == NULL) {
        if (r->tn.lval == 0) {
            prtype(l);
            output(" stz ");  // Special zero handling
            adrput(l);
            return;
        }
    }
```

**Location**: Lines 282-335
**Purpose**: Handles special assembly generation for byte operations, including optimized zero stores.

---

## Challenge 2: Limited Registers (Only 3 General-Purpose)

### Problem
Only A, D, and T are freely usable for general computation. B and X are needed for indexed addressing, L for return addresses.

### Implementation Strategy
- Aggressive register spilling to stack
- Careful register allocation prioritizing A-class (A, D, T)
- No register variables (`NOREGVARS` defined)
- Temporary storage allocation on stack when registers exhausted

### Key Code Locations

#### 1. **`src/macdefs.h`** - Register Constraints
```c
#define STKREG 4        // Stack register convention
#define NOREGVARS       // NO register variables allowed!
#define MAXRVAR 2       // Maximum register variable number
#define MINRVAR 2       // Minimum register variable number
```

**Location**: Lines 72, 80-82
**Purpose**: Defines that register variables are **not allowed** due to extreme register pressure.

#### 2. **`src/mac2defs.h`** - Register Definitions
```c
/* ND 500 Registers */
/* scratch registers */
#define R1 0    // First scratch register
#define R2 1    // Second scratch register
/* register variables */
#define R3 2    // First register variable
#define R4 3    // Second register variable
/* special purpose */
#define FP 4    // Frame pointer (base register for stack)
#define RR 5    // Record register

#define REGSZ 6  // Total number of registers
```

**Location**: Lines 19-40
**Purpose**: Defines the compiler's internal register numbering. Only 4 general registers (R1-R4), plus FP and RR.

#### 3. **`src/local2.c:rnames[]`** - Assembly Output Names
```c
char *rnames[] = {  /* keyed to register number tokens */
    "r1", "r2",    // indices 0-1 (R1, R2)
    "r3", "r4",    // indices 2-3 (R3, R4)
    "b",  "r",     // indices 4-5 (FP=b, RR=record reg)
};

int rstatus[] = {
    SAREG|STAREG, SAREG|STAREG,  // r1, r2 are A-class temp regs
    SAREG|STAREG, SAREG,          // r3 is A-class temp, r4 needed by pc
    SBREG,        SBREG,           // b (FP) and r are B-class
};
```

**Location**: Lines 201-212
**Purpose**: Maps compiler internal registers to assembly output names. Shows `r4` is needed for special purposes, limiting general use.

#### 4. **`src/local2.c:setregs()`** - Register Initialization
```c
void setregs() {
    register int i;

    /* use any unused variable registers as scratch register */
    fregs = maxtreg >= MINRVAR ? maxtreg + 1 : MINRVAR;

    if (fregs > MAXRVAR +1) /* Limit on free registers */
        fregs = MAXRVAR + 1;

    for (i = MINRVAR; i <= MAXRVAR; ++i)
        rstatus[i] = i < fregs ? SAREG|STAREG : SAREG;
}
```

**Location**: Lines 555-568
**Purpose**: Initializes available registers. Limits free registers to `MAXRVAR + 1` (only 3 registers!).

#### 5. **`src/allo.c:allo0()`** - Register Allocation Initialization
```c
void allo0() {
    register i;

    maxa = maxb = -1;
    mina = minb = 0;

    REGLOOP(i){
        busy[i] = 0;
        if( rstatus[i] & STAREG ){
            if( maxa<0 ) mina = i;
            maxa = i;
        }
        if( rstatus[i] & STBREG ){
            if( maxb<0 ) minb = i;
            maxb = i;
        }
    }
}
```

**Location**: Lines 53-71
**Purpose**: Initializes register allocation by identifying which registers are A-class (STAREG) and B-class (STBREG).

#### 6. **`src/allo.c:freereg()`** - Register Allocation
```c
freereg( p, n ) register NODE *p; {
    register j;

    // ... special handling for call registers ...

    if( n&NAMASK ){  // Need A-class register
        for( j=mina; j<=maxa; ++j ) if( rstatus[j]&STAREG ){
            if( usable(p,n,j) ){
                return( j );
            }
        }
    }
    else if( n &NBMASK ){  // Need B-class register
        for( j=minb; j<=maxb; ++j ) if( rstatus[j]&STBREG ){
            if( usable(p,n,j) ){
                return(j);
            }
        }
    }

    return( -1 );  // No register available!
}
```

**Location**: Lines 266-296
**Purpose**: Attempts to allocate a free register. Returns -1 if **all registers are busy** - triggers spilling!

#### 7. **`src/allo.c:usable()`** - Register Availability Check
```c
usable( p, n, r ) NODE *p; {
    // checks, for the moment
    if( !istreg(r) ) cerror( "usable asked about nontemp register %d", r );

    if( busy[r] > 1 ) return(0);  // Already too busy
    if( isbreg(r) ){
        if( n&NAMASK ) return(0);  // B-reg can't be used for A-reg need
    }
    else {
        if( n & NBMASK ) return(0);  // A-reg can't be used for B-reg need
    }
    if( busy[r] == 0 ) {
        busy[r] |= TBUSY;  // Mark temporarily busy
        return(1);
    }

    /* busy[r] is 1: is there chance for sharing */
    return( shareit( p, r, n ) );
}
```

**Location**: Lines 328-352
**Purpose**: Checks if a register can be used. Shows strict separation between A-class and B-class registers.

#### 8. **`src/allo.c:freetemp()`** - Stack Spilling
```c
freetemp( k ) {
    int t;

    if( k>1 ){
        SETOFF( tmpoff, ALDOUBLE );  // Align on double boundary
    }

    t = tmpoff;
    tmpoff += k*SZINT;  // Allocate k integers worth of stack space
    if( tmpoff > maxoff ) maxoff = tmpoff;
    if( tmpoff >= offsz )
        cerror( "stack overflow" );  // Out of stack space!
    if( tmpoff-baseoff > maxtemp ) maxtemp = tmpoff-baseoff;
    return(t);
}
```

**Location**: Lines 221-237
**Purpose**: Allocates temporary stack space when registers are exhausted. This is the **spilling mechanism**.

#### 9. **`src/allo.c:allo()` - Resource Allocation with Temps**
```c
allo( p, q ) NODE *p; struct optab *q; {
    // ... try to allocate A-class registers ...
    // ... try to allocate B-class registers ...

    /* If allocating a temporary storage, use OREG node for access */
    if( n & NTMASK ){
        resc[i].in.op = OREG;
        resc[i].tn.rval = TMPREG;  // Frame pointer register
        if( p->in.op == STCALL || ... ){
            resc[i].tn.lval = freetemp( ... );  // SPILL TO STACK!
        }
        resc[i].tn.lval = BITOOR(resc[i].tn.lval);  // Convert to bit offset
        resc[i].in.type = p->in.type;
        ++i;
    }

    // Check if allocation succeeded
    for( j=0; j<i; ++j ) if( resc[j].tn.rval < 0 ) return(0);
    return(1);
}
```

**Location**: Lines 103-191
**Purpose**: Main allocation routine. When registers unavailable (`NTMASK`), allocates **stack temporary** using `freetemp()`.

---

## Challenge 3: Index Register Conflicts

### Problem
Only B and X registers support indexed addressing, but they're also needed for byte pointers (X register for byte offset). Array indexing and byte pointer operations compete for the same registers.

### Implementation Strategy
- Careful template design to avoid simultaneous B/X usage
- Evaluation order optimization to minimize conflicts
- Spilling when both indexing and byte pointers needed

### Key Code Locations

#### 1. **`src/mfile2.h`** - Register Class Definitions
```c
#define SAREG 02   // same as INAREG (A-class register)
#define SBREG 010  // same as INBREG (B-class register)

#define isbreg(r) (rstatus[r]&SBREG)
```

**Location**: Lines 73, 75, 159
**Purpose**: Defines B-class registers used for **indexed addressing**.

#### 2. **`src/local2.c:rstatus[]`** - Register Status
```c
int rstatus[] = {
    SAREG|STAREG, SAREG|STAREG,  // r1, r2 (A-class)
    SAREG|STAREG, SAREG,          // r3, r4 (A-class, but r4 special)
    SBREG,        SBREG,           // b (FP), r (record) (B-class)
};
```

**Location**: Lines 208-212
**Purpose**: Only **2 B-class registers** available (b and r). The `b` register is the frame pointer (FP), so really only 1 B-register for general indexing!

#### 3. **`src/allo.c:freereg()` - B-Register Allocation**
```c
else if( n &NBMASK ){  // Need B-class register for indexing
    for( j=minb; j<=maxb; ++j ) if( rstatus[j]&STBREG ){
        if( usable(p,n,j) ){
            return(j);
        }
    }
}
```

**Location**: Lines 287-293
**Purpose**: Attempts to allocate a B-class register for indexed addressing. **Very limited availability!**

#### 4. **`src/allo.c:usable()` - Register Type Checking**
```c
if( isbreg(r) ){
    if( n&NAMASK ) return(0);  // Can't use B-reg for A-reg operations
}
else {
    if( n & NBMASK ) return(0);  // Can't use A-reg for B-reg operations
}
```

**Location**: Lines 338-343
**Purpose**: Enforces strict separation. **B-registers can ONLY be used for B-class operations** (indexing, base addressing).

#### 5. **`src/local2.c:swptree()`** - Operand Swapping Optimization
```c
swptree( p ) NODE *p; {
    NODE *temp;

    if (p->in.op == PLUS && ISPTR( p->in.type ) &&
        p->in.left->in.op != OREG && p->in.right->in.op == OREG ) {

        temp = p->in.left;
        p->in.left = p->in.right;
        p->in.right = temp;
    }
}
```

**Location**: Lines 1314-1323
**Purpose**: Swaps operands for pointer arithmetic to prefer OREG (register-relative) on left, reducing register pressure.

#### 6. **`src/table.c`** - Pointer Arithmetic Templates
```c
// Example: Pointer + Integer (requires index register!)
PLUS,   INTAREG|INTBREG,
    SAREG|SNAME|SOREG, TPOINT,  // Pointer in A-reg or memory
    SCON,              TANY,      // Constant offset
    NAREG, RESC1,                 // Allocate A-register for result
    "\tLDX A1,AL\n\tADDX A1,AR\n",  // LDX needs index register!
```

**Location**: Around lines 446-451 (example)
**Purpose**: Template for pointer arithmetic. `LDX` instruction requires an **index register** (B or X class).

#### 7. **`src/local.c:clocal()` - Pointer Type Handling**
```c
case PCONV:
    /* do pointer conversions for char and longs */
    ml = p->in.left->in.type;
    if( ( ml==CHAR || ml==UCHAR || ml==SHORT || ml==USHORT ) &&
        p->in.left->in.op != ICON ) break;
```

**Location**: Lines 99-102
**Purpose**: Special handling for char/short pointer conversions. If the pointer is **not a constant**, it may require two registers (word address + byte offset).

---

## Summary Table

| Challenge | Primary Files | Key Functions/Data | Line References |
|-----------|---------------|-------------------|-----------------|
| **Byte Pointers** | `macdefs.h` | `SZCHAR`, `SZPOINT` | 34, 40 |
| | `local.c` | `offcon()`, `PCONV` case | 216-230, 99-112 |
| | `local2.c` | `prtype()`, `zzzcode()` | 116-154, 282-335 |
| | `table.c` | `TCHAR` templates | 194-197, 334-339 |
| **Limited Registers** | `macdefs.h` | `NOREGVARS`, `STKREG` | 72, 80-82 |
| | `mac2defs.h` | `R1-R4`, `FP`, `REGSZ` | 19-40 |
| | `local2.c` | `rnames[]`, `rstatus[]`, `setregs()` | 201-212, 555-568 |
| | `allo.c` | `allo0()`, `freereg()`, `freetemp()`, `allo()` | 53-71, 266-296, 221-237, 103-191 |
| **Index Register Conflicts** | `mfile2.h` | `SAREG`, `SBREG`, `isbreg()` | 73, 75, 159 |
| | `local2.c` | `rstatus[]`, `swptree()` | 208-212, 1314-1323 |
| | `allo.c` | `freereg()` B-reg allocation, `usable()` | 287-293, 338-343 |
| | `table.c` | Pointer arithmetic templates | ~446-451 |

---

## Register Classes Summary

### Compiler Internal (mac2defs.h)
```
R1 (0) - Scratch A-class
R2 (1) - Scratch A-class
R3 (2) - Variable A-class
R4 (3) - Variable A-class (special: needed by PC)
FP (4) - Frame pointer B-class
RR (5) - Record register B-class
```

### Assembly Output (local2.c rnames[])
```
"r1", "r2", "r3", "r4", "b", "r"
```

### Actual ND-100 Hardware Registers
```
A, D, B, X, T, L, P, STS
(Mapped by assembler, not compiler)
```

### Usage Classification
- **A-class (arithmetic)**: R1, R2, R3 → mapped to hardware A, D, T
- **B-class (indexing)**: FP, RR → mapped to hardware B, X (but FP is reserved!)
- **Limited availability**: Effectively only **3 A-class** and **1 B-class** for general use

---

## Critical Observations

1. **Byte Pointers Not Fully Implemented**: Code shows infrastructure (SZPOINT=32, PCONV handling) but no evidence of actual 2-register byte pointer implementation with T+X register pairs.

2. **Extreme Register Pressure**: With `NOREGVARS` defined and only 3-4 usable registers, the `freetemp()` spilling mechanism is **critical** for any non-trivial expression.

3. **Index Register Bottleneck**: Only FP (b) and RR (r) are B-class, and FP is the **frame pointer**, leaving essentially 1 register for array indexing and pointer operations. This explains why `swptree()` optimization is essential.

4. **No Evidence of Byte Pointer Normalization**: Despite documentation mentioning "byte pointer normalization in local2.c", there's no `normalize` function or byte offset handling code found. This appears to be **planned but not implemented**.

---

*Document created: 2025-10-09*
*Purpose: Code archaeology for PCC-ND500 development*
