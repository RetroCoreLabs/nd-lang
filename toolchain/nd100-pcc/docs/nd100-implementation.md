# ND100 PCC Backend: Implementation Guide

## Status: Original Goals vs Reality

### The Original Idea

The challenge: generate code for an instruction set where operations are tied to
specific registers.  Most compilers assume general-purpose registers where any
operation can use any register.  The ND100 has none of that -- arithmetic must
happen in A, indexing must use B or X, byte pointers live in TX, long values
occupy AD.

The proposed solution had three layers:

1. **Emulate general registers** by swapping values into the correct physical
   register before each operation, then back out.  Inefficient but correct.
2. **Post-processor** to clean up redundant swaps and handle constant placement
   (literal pools for the limited addressing range).
3. **Long-term**: optimal register allocation using expression tree costs.

### What Was Actually Built

Layer 1 is **done and working** -- PCC's template-based code generator with
register constraints (`NEEDS`/`NEVER`/`NLEFT`/`NRIGHT` macros) implements
exactly the "swap into correct register" strategy.  PCC's register allocator
automatically spills/reloads when pressure exceeds available registers.

Layer 2 is **partially done** -- the assembler's `[.word X]` delay mechanism
handles literal pool placement.  Branch relaxation (indirect jumps + literal
fences) handles limited jump ranges.  There is no peephole optimizer yet for
removing redundant register shuffles.

Layer 3 is **not started** -- PCC uses a fixed template-matching strategy, not
expression-tree-cost-based allocation.

**Test results**: 121 of 122 tests pass at all levels (compile, assemble, run
on emulator).  One test is XFAIL (struct return, needs additional template work).

---

## Architecture Overview

### The Compilation Pipeline

```mermaid
flowchart LR
    A["C Source<br/>.c file"]:::blue --> B["cpp<br/>Preprocessor"]:::teal
    B --> C["ccom<br/>Pass 1: Parse + IR"]:::teal
    C --> D["ccom<br/>Pass 2: Templates + Regs"]:::teal
    D --> E["ND100 Assembly<br/>.s file"]:::green
    E --> F["nd100-as<br/>Assembler"]:::purple
    F --> G["a.out<br/>Object file"]:::green
    G --> H["nd100-ld<br/>Linker"]:::purple
    H --> I["Binary<br/>Executable"]:::green

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef purple fill:#F3E5F5,stroke:#7B1FA2,color:#7B1FA2
```

### The ND100 Register Problem

```mermaid
graph TB
    subgraph problem["The Problem: Non-General Registers"]
        direction TB
        A1["A Register<br/>Arithmetic, comparisons,<br/>function return"]:::blue
        D1["D Register<br/>Second word of AD pair,<br/>MUL/DIV clobbers"]:::blue
        T1["T Register<br/>Index base (with X),<br/>byte pointer word addr"]:::blue
        X1["X Register<br/>Index offset,<br/>byte pointer byte select"]:::blue
        B1["B Register<br/>Frame pointer ONLY<br/>Cannot be used freely"]:::orange
        L1["L Register<br/>Link/return address<br/>Clobbered by calls"]:::orange
    end

    subgraph pairs["Register Pairs"]
        direction TB
        AD["AD Pair<br/>Long integers (32-bit)<br/>MUL/DIV results"]:::teal
        TX["TX Pair<br/>Char pointers (byte addr)<br/>LBYT/SBYT operand"]:::teal
        ADT["ADT Triple<br/>Floating point (48-bit)<br/>Only 1 available"]:::purple
    end

    subgraph classes["PCC Register Classes"]
        direction TB
        CA["CLASSA (SAREG)<br/>A, D, T, X<br/>4 regs for int/ptr"]:::green
        CB["CLASSB (SBREG)<br/>AD, TX<br/>2 pairs -- TIGHT"]:::orange
        CC["CLASSC (SCREG)<br/>ADT<br/>1 triple -- SCARCE"]:::orange
    end

    A1 & D1 --> AD
    T1 & X1 --> TX
    A1 & D1 & T1 --> ADT

    AD & TX --> CB
    ADT --> CC
    A1 & D1 & T1 & X1 --> CA

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef purple fill:#F3E5F5,stroke:#7B1FA2,color:#7B1FA2
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
```

The fundamental constraint: **CLASSB has only 2 register pairs**, but long
integers AND char pointers both need CLASSB.  Any expression mixing `long` and
`char *` values immediately creates pressure that forces spills to memory.

---

## How "Register Emulation" Works

### The Template System

PCC's code generator uses a table of **95 templates** (in `table.c`).  Each
template specifies:

- What C operation it handles (PLUS, MUL, ASSIGN, etc.)
- What shapes the operands must be in (register, memory, constant)
- What register constraints apply (NEEDS/NEVER/NLEFT/NRIGHT)
- What assembly to emit (with Zx escape codes for register names)

```mermaid
flowchart TD
    IR["IR Tree Node<br/>e.g. MUL(REG, REG)"]:::blue --> Match["Template Matching<br/>geninsn() in match.c"]:::teal
    Match --> |"No match"| Rewrite["Rewrite Hooks<br/>setbin() / setasg() / setuni()"]:::orange
    Rewrite --> |"FRETRY"| Match
    Match --> |"Match found"| Alloc["Register Allocation<br/>regs.c allocates physical regs"]:::teal
    Alloc --> |"Needs spill"| Spill["Spill to Stack<br/>Store reg, load into required reg"]:::orange
    Spill --> Alloc
    Alloc --> |"Regs assigned"| Emit["Code Emission<br/>expand() + zzzcode()"]:::green

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
```

### Example: How `a * b` Gets Compiled

For `int result = a * b`, the compiler must get both operands into specific
registers because `RMPY` requires one operand in A:

```mermaid
sequenceDiagram
    participant IR as IR Tree
    participant TM as Template Matcher
    participant RA as Reg Allocator
    participant CG as Code Generator

    IR->>TM: MUL(a, b) needs INAREG
    TM->>TM: Find template: RMPY<br/>NEEDS(NLEFT(RegA), NEVER(RegD))
    TM->>RA: Left must be in RegA<br/>Right must NOT be in RegD
    RA->>RA: Allocate: left -> A<br/>right -> T (avoid D)
    Note over RA: If A occupied, spill<br/>current value to stack
    RA->>CG: Emit with regs assigned
    CG->>CG: rmpy sT da<br/>copy sd da
    Note over CG: Result: A = low 16 bits<br/>of T * A
```

The actual template in `table.c`:

```c
/* Int mul reg * reg via RMPY: AD = right * left, low 16 in D */
{ MUL,  INAREG,
  SAREG,  TWORD,       /* left: any A-class reg */
  SAREG,  TWORD,       /* right: any A-class reg */
    NEEDS(NLEFT(RegA), NEVER(RegD)),  RLEFT,
    "  rmpy sAR da\n  copy sd da\n", },
```

- `NLEFT(RegA)`: force left operand into register A
- `NEVER(RegD)`: right operand must not be in D (RMPY clobbers it)
- `RLEFT`: result is in the left operand's register (A)
- PCC handles the shuffling automatically

### Example: How Register Spilling Works

When compiling `n - (n/10)*10`, register A is needed for both division and
multiplication.  PCC automatically spills:

```mermaid
sequenceDiagram
    participant Stack as Stack Memory
    participant A as Reg A
    participant D as Reg D
    participant T as Reg T

    Note over A: A = n (from argument)
    A->>Stack: std ,b -1 (save n)
    Note over A: A = n (still there)
    Note over D: D = 10 (load divisor)
    A->>A: rdiv sd da (A = n/10)
    Note over A: A = n/10
    Note over T: T = 10 (reload for mul)
    A->>A: rmpy sT da (AD = (n/10)*10)
    D->>A: copy sd da (A = low word)
    Stack->>T: ldt ,b -1 (reload n)
    T->>A: rsub sA dT... (T = n - (n/10)*10)
```

---

## The Constraint Mechanisms

### NEEDS Macro: Forcing Registers

```mermaid
graph LR
    subgraph constraints["NEEDS Constraints Used"]
        direction TB
        NL["NLEFT(reg)<br/>Left operand must<br/>be in specific reg"]:::blue
        NR["NRIGHT(reg)<br/>Right operand must<br/>be in specific reg"]:::blue
        NV["NEVER(reg)<br/>Operand must NOT<br/>be in this reg"]:::orange
        NR2["NRES(reg)<br/>Result goes into<br/>specific reg"]:::green
        NS["NSL(class)<br/>Shared left: result<br/>overwrites left"]:::teal
        NO["NOLEFT(reg)<br/>Left must not<br/>be in this reg"]:::orange
    end

    subgraph examples["ND100 Usage Examples"]
        direction TB
        E1["MUL: NLEFT(RegA)<br/>A register required<br/>for multiply"]:::blue
        E2["MUL: NEVER(RegD)<br/>D clobbered by RMPY<br/>keep operands out"]:::orange
        E3["DIV: NRES(RegA)<br/>Division result<br/>always lands in A"]:::green
        E4["SCONV: NLEFT(RegD)<br/>Long-to-int: need D<br/>(low word of AD)"]:::blue
    end

    NL --> E1
    NV --> E2
    NR2 --> E3
    NL --> E4

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
```

### OREG Validation: What Addressing Modes Exist

The ND100 only supports B-relative and X-relative addressing.  `notoff()` in
`order.c` enforces this:

```mermaid
graph TD
    OREG["OREG Node<br/>Memory reference: base + offset"]:::blue --> Check{"Base register?"}:::teal

    Check -->|"RegB"| OK1["Valid<br/>,b offset<br/>Stack frame access"]:::green
    Check -->|"RegX"| OK2["Valid<br/>,x offset<br/>Array indexing"]:::green
    Check -->|"RegTX"| OK3["Valid<br/>Byte pointer<br/>ZR/ZS zzzcodes"]:::green
    Check -->|"RegA"| FAIL["REJECTED<br/>No A-relative mode"]:::orange
    Check -->|"RegT"| FAIL2["REJECTED<br/>No T-relative mode"]:::orange
    Check -->|"RegD"| FAIL3["REJECTED<br/>No D-relative mode"]:::orange

    OK1 --> OffCheck{"Offset in<br/>-128..127?"}:::teal
    OK2 --> OffCheck
    OK3 --> OffCheck

    OffCheck -->|"Yes"| EMIT["Emit: ld/st ,base offset"]:::green
    OffCheck -->|"No"| REJECT["REJECTED<br/>Offset out of range"]:::orange

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
```

---

## The Byte Pointer System

### Problem: Word-Addressed Machine, Byte-Sized Data

The ND100 is **word-addressed** -- each memory address points to a 16-bit word.
To access individual bytes within a word, char pointers use a **two-word
representation** stored in the TX register pair:

```mermaid
graph TB
    subgraph memory["ND100 Word-Addressed Memory"]
        direction LR
        W0["Addr 0<br/>Word 0<br/>[byte0|byte1]"]:::blue
        W1["Addr 1<br/>Word 1<br/>[byte2|byte3]"]:::blue
        W2["Addr 2<br/>Word 2<br/>[byte4|byte5]"]:::blue
    end

    subgraph txpair["TX Register Pair (char *)"]
        direction TB
        T["T Register<br/>Word address<br/>(16 bits)"]:::teal
        X["X Register<br/>Byte select<br/>0 = MSB, 1 = LSB"]:::teal
    end

    subgraph ops["Byte Access Instructions"]
        direction TB
        LB["LBYT<br/>Load byte from TX to A<br/>word = T + X/2<br/>byte = X & 1"]:::green
        SB["SBYT<br/>Store A to byte at TX<br/>Same addressing"]:::green
    end

    T --> |"Points to"| W1
    X --> |"Selects byte"| W1

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
```

### Byte Pointer Arithmetic

Adding/subtracting from a char pointer requires helper routines because the
TX representation is not a simple scalar:

```mermaid
flowchart TD
    subgraph add["cptr_add: TX += A bytes"]
        direction TB
        A1["delta = X + A"]:::blue
        A2["new_T = T + delta/2"]:::teal
        A3["new_X = delta & 1"]:::teal
        A4["TX = new_T:new_X"]:::green
        A1 --> A2 --> A3 --> A4
    end

    subgraph sub["cptr_sub: TX -= A bytes"]
        direction TB
        S1["delta = X - A<br/>(may be negative)"]:::blue
        S2["new_T = T + floor(delta/2)<br/>arithmetic right shift"]:::teal
        S3["new_X = delta & 1"]:::teal
        S4["TX = new_T:new_X"]:::green
        S1 --> S2 --> S3 --> S4
    end

    subgraph bug["Critical Fix: T*2 Overflow"]
        direction TB
        B1["Old code: sha zin 1<br/>(T * 2) loses bit 15<br/>when T >= 0x8000"]:::orange
        B2["Stack at ~0xFDBE<br/>ALWAYS overflows!"]:::orange
        B3["Fix: delta-based math<br/>Never computes T*2"]:::green
        B1 --> B2 --> B3
    end

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
```

### Byte Pointer Comparison (Zv Zzzcode)

Comparing two char pointers requires converting both TX pairs to scalar byte
addresses.  The `Zv` zzzcode in `local2.c` does this inline:

```
scalar_addr = T * 2 + X    (for values where T is small enough)
```

But for stack pointers, T is near 0xFDBE, so `T*2` overflows 16 bits.
The Zv code uses `sha zin 1` (shift left 1) which works in the A register
(16-bit wrap-around is acceptable for comparison since both sides wrap
identically).

---

## Branch Relaxation and Literal Pools

### The Problem

ND100 has no instruction that can jump to an arbitrary 16-bit address directly.
All jumps use **indirect addressing through a literal word** stored near the
jump instruction:

```mermaid
flowchart TD
    subgraph code["Generated Assembly"]
        direction TB
        J1["jmp i [.word L42 ]"]:::blue
        Note1["Assembler expands to:<br/>jmp i LA0<br/>...<br/>LA0: .word L42"]:::teal
    end

    subgraph delay["Assembler Delay Mechanism"]
        direction TB
        D1["[.word X] captured<br/>by delay_save()"]:::blue
        D2["Temporary label<br/>LA0, LA1, ... assigned"]:::teal
        D3["Literal dumped after<br/>next non-skip jmp"]:::green
    end

    subgraph fence["Literal Fence (Zq zzzcode)"]
        direction TB
        F1["After every conditional branch:<br/>jmp Lnext<br/>Lnext:"]:::orange
        F2["Forces literal dump<br/>before next code"]:::green
        F3["Prevents literal drift<br/>> 128 words from jpl"]:::green
        F1 --> F2 --> F3
    end

    J1 --> D1
    D1 --> D2 --> D3
    D3 --> fence

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
```

### Instruction Classes and Delay Rules

```mermaid
graph TD
    subgraph classes["ND100 Instruction Classes"]
        AEA["A_EA Class<br/>jmp, jpl<br/>Effective Address mode<br/>TRIGGERS delay_reload()"]:::green
        AOFF["A_OFF Class<br/>jaz, jxz, jpc<br/>Offset mode<br/>NO delay support"]:::orange
    end

    subgraph rules["Literal Dump Rules"]
        R1["Rule 1: Literals dump<br/>after non-skip-preceded jmp"]:::teal
        R2["Rule 2: Skip-preceded jmp<br/>does NOT trigger dump"]:::orange
        R3["Rule 3: jaz/jxz NEVER<br/>trigger dump"]:::orange
        R4["Solution: Literal fence<br/>jmp Lnext; Lnext:<br/>after every conditional"]:::green
    end

    AEA --> R1
    AEA --> R2
    AOFF --> R3
    R2 --> R4
    R3 --> R4

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
```

---

## Stack Frame and Calling Convention

```mermaid
graph TB
    subgraph frame["Stack Frame Layout (64 words fixed)"]
        direction TB
        BN[" B+N: argN-1 "]:::blue
        B3[" B+3: arg1 "]:::blue
        B2[" B+2: arg0 "]:::blue
        B1[" B+1: saved return addr "]:::purple
        B0[" B+0: saved old B "]:::purple
        BM1[" B-1: local 0 "]:::green
        BM2[" B-2: local 1 "]:::green
        DOTS[" ... "]:::green
        BM62[" B-62: outgoing args "]:::orange
    end

    subgraph csav["csav (prologue)"]
        direction TB
        C1["1. A = caller return addr"]:::teal
        C2["2. L = addr of .word NNN"]:::teal
        C3["3. new_B = old_B - (NNN+2)"]:::teal
        C4["4. MEM[new_B] = old_B"]:::teal
        C5["5. MEM[new_B+1] = ret addr"]:::teal
        C6["6. PC = L+1 (skip .word)"]:::teal
        C1 --> C2 --> C3 --> C4 --> C5 --> C6
    end

    subgraph cret["cret (epilogue)"]
        direction TB
        R1["1. A = return value (kept)"]:::teal
        R2["2. B = MEM[B+0] (restore)"]:::teal
        R3["3. L = MEM[B+1] (ret addr)"]:::teal
        R4["4. exit (PC = L)"]:::teal
        R1 --> R2 --> R3 --> R4
    end

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef purple fill:#F3E5F5,stroke:#7B1FA2,color:#7B1FA2
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
```

The fixed frame size of 64 words (62 usable + 2 save area) enables separate
compilation: the caller always knows where to place outgoing arguments
(at B-62) without knowing the callee's local variable count.

---

## The Zzzcode System

Zzzcodes are single-character escape sequences in template strings that trigger
custom code generation in `local2.c`.  They handle operations too complex for
simple template strings.

```mermaid
graph TD
    subgraph register_ops["Register Name Zzzcodes"]
        ZA["ZA: reg name for '1'"]:::blue
        Za["Za: reg name for '2'"]:::blue
        ZD["ZD/Zd: first/second<br/>char of reg name"]:::blue
        ZI["ZI/Zi: first char of<br/>left/result reg"]:::blue
    end

    subgraph memory_ops["Memory Operation Zzzcodes"]
        ZH["ZH: load CLASSB<br/>(ldd or ldt+ldx)"]:::teal
        ZK["ZK: store CLASSB<br/>(std or stt+stx)"]:::teal
        ZB["ZB: store word FUNARG<br/>st<reg> ,b offset"]:::teal
        ZC["ZC: store char ptr/long<br/>FUNARG to stack"]:::teal
        ZO["ZO: struct FUNARG<br/>word copy loop"]:::teal
    end

    subgraph byte_ops["Byte Pointer Zzzcodes"]
        ZR["ZR: LBYT with offset<br/>rinc/rdcr loop"]:::green
        ZS["ZS: SBYT with offset<br/>rinc/rdcr loop"]:::green
        ZM["ZM: const to char ptr<br/>load word + rclr"]:::green
        Zv["Zv: char ptr compare<br/>scalar byte addrs"]:::green
    end

    subgraph control_ops["Control Flow Zzzcodes"]
        ZF["ZF: compare against 0<br/>skp + jmp"]:::orange
        Zq["Zq: literal fence<br/>jmp Lnext; Lnext:"]:::orange
        ZJ["ZJ: long compare<br/>via twolcomp()"]:::orange
        ZZ["ZZ: long compare<br/>against 0"]:::orange
    end

    subgraph misc_ops["Misc Zzzcodes"]
        Zl["Zl: small const load<br/>saa or lda"]:::purple
        ZG["ZG/Zg: shift amount<br/>(normal/negated)"]:::purple
        Ze["Ze: char store via<br/>word-addressed OREG"]:::purple
    end

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef purple fill:#F3E5F5,stroke:#7B1FA2,color:#7B1FA2
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
```

---

## Pass 1 Transformations (local.c)

`clocal()` rewrites the IR tree before code generation to handle ND100-specific
constraints:

```mermaid
flowchart TD
    subgraph char_locals["Char Local Variables"]
        CL1["NAME node: char local<br/>at word offset N"]:::blue
        CL2["Rewrite to:<br/>UMUL(PLUS(REG(B),<br/>ICON(N)), CHAR)"]:::teal
        CL3["Effect: word load/store<br/>instead of LBYT/SBYT"]:::green
        CL1 --> CL2 --> CL3
    end

    subgraph char_arrays["Char Array Locals"]
        CA1["NAME node: char array<br/>at word offset N"]:::blue
        CA2["Rewrite to:<br/>byte pointer base<br/>boff = 2*N (MSB)"]:::teal
        CA3["Wrapped in PCONV<br/>to prevent re-transform"]:::green
        CA1 --> CA2 --> CA3
    end

    subgraph addr_of["Address of Char Local"]
        AO1["PLUS(REG(B), ICON(N))<br/>typed PTR|CHAR"]:::blue
        AO2["Rewrite to:<br/>PLUS(PCONV(REG(B)),<br/>ICON(2*N+1))"]:::teal
        AO3["Produces valid TX<br/>byte pointer"]:::green
        AO1 --> AO2 --> AO3
    end

    subgraph setbin_rewrite["setbin() Rewriting"]
        SB1["MINUS(a, b)"]:::blue
        SB2["PLUS(a, UMINUS(b))<br/>or PLUS(a, ICON(-b))"]:::teal
        SB3["More templates exist<br/>for PLUS than MINUS"]:::green
        SB1 --> SB2 --> SB3
    end

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
```

---

## Runtime Library

The runtime consists of 9 hand-written ND100 assembly files:

```mermaid
graph TD
    subgraph startup["Program Lifecycle"]
        CRT0["crt0.s<br/>Initialize B=0xFE00<br/>Call _main, HALT"]:::blue
        CSAV["csav.s<br/>Function prologue<br/>Save B, ret addr, new frame"]:::teal
        CRET["cret.s<br/>Function epilogue<br/>Restore B, return"]:::teal
    end

    subgraph shifts["Shift Helpers"]
        LSH["__lsh.s<br/>Left shift by var"]:::green
        RSH["__rsh.s<br/>Arithmetic right shift"]:::green
        URSH["__ursh.s<br/>Logical right shift"]:::green
    end

    subgraph byteptr["Byte Pointer Helpers"]
        ADD["cptr_add.s<br/>TX += A bytes"]:::purple
        SUB["cptr_sub.s<br/>TX -= A bytes"]:::purple
        NORM["cptr_norm.s<br/>Normalize TX pair"]:::purple
    end

    CRT0 --> |"calls"| CSAV
    CSAV --> |"returns via"| CRET

    classDef blue fill:#E3F2FD,stroke:#0D47A1,color:#0D47A1
    classDef teal fill:#E0F7FA,stroke:#00838F,color:#00838F
    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef purple fill:#F3E5F5,stroke:#7B1FA2,color:#7B1FA2
```

---

## Template Coverage

### What C Constructs Work

```mermaid
graph TD
    subgraph working["Working (121 tests pass)"]
        direction TB
        W1["Arithmetic: +, -, *, /, %<br/>(int and unsigned)"]:::green
        W2["Bitwise: &, |, ^, ~<br/>Shifts: <<, >>"]:::green
        W3["Comparisons: all 10 ops<br/>(signed + unsigned)"]:::green
        W4["Control: if/else, while,<br/>for, do-while, switch"]:::green
        W5["Pointers: int*, char*,<br/>struct*, function*"]:::green
        W6["Structs: access, assign,<br/>pass by value"]:::green
        W7["Arrays: int[], char[],<br/>struct[], multi-dim"]:::green
        W8["Strings: literals, copy,<br/>compare, manipulate"]:::green
        W9["Long: 32-bit add, sub,<br/>compare, load, store"]:::green
        W10["Misc: enums, unions,<br/>ternary, comma"]:::green
    end

    subgraph xfail["XFAIL (1 test)"]
        X1["Struct return from<br/>function (needs template)"]:::orange
    end

    subgraph future["Not Yet Attempted"]
        F1["Floating point<br/>(48-bit ND100 format)"]:::purple
        F2["Long multiply/divide<br/>(uses helper functions)"]:::purple
        F3["Bit fields"]:::purple
    end

    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
    classDef purple fill:#F3E5F5,stroke:#7B1FA2,color:#7B1FA2
```

### Template Categories (95 total)

| Category | Count | Key Zzzcodes |
|----------|-------|--------------|
| Conversions (SCONV/PCONV) | 9 | ZI, ZH |
| Comparisons (EQ/NE/LT/GT/...) | 14 | ZF, Zq, Zv, ZJ |
| Assignments (ASSIGN) | 8 | ZK, Ze, ZS |
| Loads (OPLTYPE) | 10 | Zl, ZH, ZM |
| Arithmetic (PLUS/MINUS/UMINUS) | 9 | -- |
| Multiply/Divide/Mod | 9 | -- |
| Indirection (UMUL) | 6 | ZR |
| Function calls (CALL/UCALL) | 8 | -- |
| Function args (FUNARG) | 5 | ZB, ZC, ZO |
| Shifts (LS/RS) | 7 | ZG |
| Long comparisons (OPLOG) | 6 | ZJ, ZZ |
| Misc (COMPL/FREE/OPSIMP) | 4 | -- |

---

## What Remains: The Path Forward

```mermaid
graph LR
    subgraph done["Done"]
        D1["Template-based codegen<br/>with register constraints"]:::green
        D2["Literal pool placement<br/>via assembler delay"]:::green
        D3["Branch relaxation<br/>indirect jumps + fences"]:::green
        D4["121/122 tests pass<br/>at run level"]:::green
    end

    subgraph next["Next Steps"]
        N1["Peephole optimizer<br/>Remove redundant<br/>register shuffles"]:::orange
        N2["Struct return<br/>template"]:::orange
        N3["Floating point<br/>support"]:::orange
    end

    subgraph longterm["Long-Term Vision"]
        L1["Expression tree<br/>cost-based register<br/>allocation"]:::purple
        L2["Instruction cost<br/>model for ND100"]:::purple
        L3["Optimal code for<br/>constrained ISA"]:::purple
    end

    D1 --> N1
    D2 --> N1
    D3 --> N1
    N1 --> L1
    N2 --> L1
    N3 --> L1
    L1 --> L2 --> L3

    classDef green fill:#E8F5E9,stroke:#2E7D32,color:#2E7D32
    classDef orange fill:#FFF3E0,stroke:#E65100,color:#E65100
    classDef purple fill:#F3E5F5,stroke:#7B1FA2,color:#7B1FA2
```

### Peephole Optimizer Opportunities

The current code contains many patterns that a peephole optimizer could improve:

```
; Current: save to stack, load back immediately
  sta ,b -3          ; save A to local
  lda ,b -3          ; load it right back  <-- eliminate

; Current: copy through intermediate
  copy sa dt          ; A -> T
  copy st da          ; T -> A  <-- eliminate both

; Current: redundant register shuffle for MUL
  lda ,b -1           ; load n into A
  sta ,b -3           ; spill A (for later)
  ...                  ; division sequence
  ldt ,b -3           ; reload n into T  <-- could keep in T from start
```

A post-pass peephole optimizer scanning for these patterns could significantly
reduce code size and improve performance without changing the fundamental
template-based approach.

---

## File Reference

| File | Lines | Purpose |
|------|-------|---------|
| `arch/nd100/macdefs.h` | 182 | Register definitions, sizes, classes |
| `arch/nd100/table.c` | 895 | 95 code generation templates |
| `arch/nd100/local2.c` | 1104 | 24 zzzcodes, prologue/epilogue, addressing |
| `arch/nd100/local.c` | 565 | Pass 1 IR rewrites (clocal) |
| `arch/nd100/code.c` | 347 | Calling convention, segments |
| `arch/nd100/order.c` | 190 | OREG validation, MINUS rewriting |
| `lib/nd100/*.s` | ~300 | 9 runtime assembly helpers |
| `tests/nd100/` | 122 | Test suite (121 pass, 1 xfail) |
