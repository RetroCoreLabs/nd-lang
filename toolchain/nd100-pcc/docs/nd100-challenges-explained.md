# ND100 Compiler Challenges Explained

A plain-language guide to why compiling C for the ND100 minicomputer is
hard, what the options are, and how to move forward.

---

## Table of Contents

1. [What Makes the ND100 Different](#1-what-makes-the-nd100-different)
2. [The Three Challenges](#2-the-three-challenges)
   - [Challenge 1: Bytes in a Word World](#challenge-1-bytes-in-a-word-world)
   - [Challenge 2: Too Few Registers](#challenge-2-too-few-registers)
   - [Challenge 3: T and X Do Too Many Jobs](#challenge-3-t-and-x-do-too-many-jobs)
3. [How the Challenges Connect](#3-how-the-challenges-connect)
4. [The Solutions](#4-the-solutions)
   - [Solution A: 16-Bit Encoded Byte Pointers](#solution-a-16-bit-encoded-byte-pointers)
   - [Solution B: Word-Sized Chars](#solution-b-word-sized-chars)
   - [Solution C: Peephole Optimization](#solution-c-peephole-optimization)
   - [Solution D: Hand-Written Runtime Library](#solution-d-hand-written-runtime-library)
   - [Solution E: Leaf Function Optimization](#solution-e-leaf-function-optimization)
   - [Solution F: Compiler Mode Flag](#solution-f-compiler-mode-flag)
5. [Comparison Tables](#5-comparison-tables)
6. [The Runtime Library Strategy](#6-the-runtime-library-strategy)
7. [Recommended Path Forward](#7-recommended-path-forward)

---

## 1. What Makes the ND100 Different

Most computers can address individual bytes in memory. The ND100 cannot.
It is a **word-addressed** machine -- the smallest unit of memory it can
read or write is a 16-bit word (2 bytes).

The C language assumes every byte has its own address. This assumption
is baked into how pointers work, how strings are stored, and how
`sizeof(char)` equals 1. The mismatch between C's model and the ND100's
hardware is the root cause of all three challenges.

```mermaid
graph LR
    subgraph "Byte-Addressed Machine (PDP-11, x86)"
        BA0["Addr 0<br/>Byte A"]
        BA1["Addr 1<br/>Byte B"]
        BA2["Addr 2<br/>Byte C"]
        BA3["Addr 3<br/>Byte D"]
    end

    subgraph "Word-Addressed Machine (ND100)"
        WA0["Addr 0<br/>Word = Byte A + Byte B"]
        WA1["Addr 1<br/>Word = Byte C + Byte D"]
    end

    style BA0 fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style BA1 fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style BA2 fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style BA3 fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style WA0 fill:#FFF3E0,stroke:#E65100,color:#000000
    style WA1 fill:#FFF3E0,stroke:#E65100,color:#000000
```

On a byte-addressed machine, a `char *` is just a number -- the address
of the byte you want. On the ND100, a `char *` needs TWO pieces of
information: which word, and which half of that word (left byte or right
byte).

---

## 2. The Three Challenges

### Challenge 1: Bytes in a Word World

#### The Problem in Simple Terms

Each ND100 word contains two bytes, packed side by side:

```mermaid
graph TB
    subgraph "One ND100 Word at Address W"
        direction LR
        MSB["Left Byte<br/>bits 15-8<br/>(MSB)"]
        LSB["Right Byte<br/>bits 7-0<br/>(LSB)"]
    end

    TX["To access a specific byte:<br/>T register = word address (W)<br/>X register = byte selector<br/>X bit 0: 0=left, 1=right"]

    MSB --> TX
    LSB --> TX

    style MSB fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style LSB fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style TX fill:#E0F7FA,stroke:#00838F,color:#000000
```

To point to a specific byte, you need:
- A **word address** (16 bits) -- stored in the T register
- A **byte selector** (1 bit minimum) -- stored in the X register

That is 17 bits of information. A single 16-bit register cannot hold it.

#### What the Current Compiler Does

The compiler uses **two registers** (T + X) as a pair, making every
`char *` a 32-bit value:

| Pointer Type | Size | Registers | Stack Words |
|:---|:---:|:---:|:---:|
| `int *` | 16 bits | 1 (any) | 1 |
| `long *` | 16 bits | 1 (any) | 1 |
| `struct foo *` | 16 bits | 1 (any) | 1 |
| `char *` | **32 bits** | **2 (T+X)** | **2** |
| `void *` | **32 bits** | **2 (T+X)** | **2** |

This means `char *` is a second-class citizen. It takes twice the space,
twice the registers, and generates many more instructions than any other
pointer type.

#### What This Costs

A simple `while (*s) putch(*s++);` loop -- printing a string character
by character -- compiles to **~17 instructions per character** on the
ND100.

The same code on other machines:

| Machine | Instructions per char | Why |
|:---|:---:|:---|
| PDP-11 | ~1-2 | Native byte addressing, auto-increment modes |
| x86 | ~3-4 | Native byte addressing |
| Nova (word-addressed) | ~5-8 | 16-bit pointers + software byte subroutines |
| **ND100 (current)** | **~17** | **32-bit pointers + LBYT + double-load** |

The ND100 is slower than the Nova despite having **better hardware**
(LBYT/SBYT instructions vs. software subroutines). The bloat comes from
the 32-bit pointer representation, not from the byte access itself.

---

### Challenge 2: Too Few Registers

#### The Problem in Simple Terms

The ND100 has 8 named registers, but only 4 are available for your
code to use:

```mermaid
graph TB
    subgraph "Available for Code (4 registers)"
        A["A<br/>Accumulator"]
        D["D<br/>Data"]
        T["T<br/>Temporary"]
        X["X<br/>Index"]
    end

    subgraph "Reserved by Hardware/Compiler (4 registers)"
        B["B<br/>Frame Pointer<br/>(locked)"]
        L["L<br/>Return Address<br/>(locked)"]
        P["P<br/>Program Counter<br/>(locked)"]
        S["STS<br/>Status Flags<br/>(locked)"]
    end

    style A fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style D fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style T fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style X fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style B fill:#F3E5F5,stroke:#7B1FA2,color:#000000
    style L fill:#F3E5F5,stroke:#7B1FA2,color:#000000
    style P fill:#F3E5F5,stroke:#7B1FA2,color:#000000
    style S fill:#F3E5F5,stroke:#7B1FA2,color:#000000
```

Four registers sounds workable, until you realize they overlap:

```mermaid
graph TB
    subgraph "How Register Pairs Overlap"
        direction TB

        A2["A"]
        D2["D"]
        T2["T"]
        X2["X"]

        AD["A+D Pair<br/>Used for: long"]
        TX["T+X Pair<br/>Used for: char *"]
        ADT["A+D+T Triple<br/>Used for: float"]
    end

    A2 --- AD
    D2 --- AD
    T2 --- TX
    X2 --- TX
    A2 --- ADT
    D2 --- ADT
    T2 --- ADT

    style A2 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style D2 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style T2 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style X2 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style AD fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style TX fill:#FFF3E0,stroke:#E65100,color:#000000
    style ADT fill:#F3E5F5,stroke:#7B1FA2,color:#000000
```

#### What Happens When Registers Run Out

When you use a `long` (A+D pair) and a `char *` (T+X pair) at the same
time, all 4 registers are consumed. The compiler has nowhere to put
intermediate results, so it must "spill" -- save a value to the stack
in memory, do the computation, then reload the value.

Every spill costs 2 instructions (store + load) and a memory access,
which is much slower than keeping values in registers.

Here are the worst scenarios:

| What You Are Doing | Registers Used | Free | Result |
|:---|:---|:---:|:---|
| One int variable | A (1 reg) | D, T, X | Fine |
| One long variable | A+D (2 regs) | T, X | Fine |
| One char pointer | T+X (2 regs) | A, D | Fine |
| Long + char pointer | A+D + T+X (4 regs) | **None** | Must spill |
| Two char pointers | T+X + T+X (**impossible**) | -- | One must live on stack |
| One float | A+D+T (3 regs) | X only | Almost nothing else fits |
| Float + anything | A+D+T + ??? | X | Constant spilling |

The critical insight: **you can never hold two char pointers in
registers at the same time**. There is only one T+X pair. A `strcpy`
or `memcmp` that works with source and destination char pointers must
constantly swap them in and out of T,X.

---

### Challenge 3: T and X Do Too Many Jobs

#### The Problem in Simple Terms

The T and X registers are pulled in five different directions:

```mermaid
graph TB
    TX["T and X Registers"]

    J1["General Math<br/>2 of your only 4<br/>computation registers"]
    J2["Char Pointer Storage<br/>T = word address<br/>X = byte offset"]
    J3["LBYT / SBYT Hardware<br/>Hardwired to T and X<br/>Cannot use other registers"]
    J4["Memory Addressing<br/>X needed as index<br/>for some instructions"]
    J5["Float Operations<br/>T consumed by<br/>A+D+T float triple"]

    TX --> J1
    TX --> J2
    TX --> J3
    TX --> J4
    TX --> J5

    style TX fill:#FFF3E0,stroke:#E65100,color:#000000
    style J1 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style J2 fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style J3 fill:#F3E5F5,stroke:#7B1FA2,color:#000000
    style J4 fill:#E0F7FA,stroke:#00838F,color:#000000
    style J5 fill:#E0F2F1,stroke:#00695C,color:#000000
```

The worst part is job #3: **the LBYT and SBYT instructions are hardwired
to T and X**. There is no option to use A and D instead. Every single
byte read or write in your program must go through T and X. This is a
hardware constraint that software cannot work around.

So when the compiler allocates T+X as a char pointer pair, those
registers are **locked** for the lifetime of that pointer. They cannot
be used for math, indexing, or anything else until the pointer is saved
to the stack and T,X are freed.

When you write `*s = 'A';` (store a byte through a char pointer), the
compiler needs:
- T = destination word address (hardwired for SBYT)
- X = byte offset (hardwired for SBYT)
- A = the byte value to store (hardwired for SBYT)

That is **3 of your 4 registers** pinned to specific roles by hardware,
leaving only D for anything else.

---

## 3. How the Challenges Connect

The three challenges are not independent. They form a chain where the
first problem causes the other two:

```mermaid
graph TB
    C1["Challenge 1<br/>C needs byte pointers<br/>ND100 is word-addressed<br/>Compiler uses 32-bit char *"]
    C2["Challenge 2<br/>32-bit char * consumes<br/>a register pair (T+X)<br/>Only 2 registers left"]
    C3["Challenge 3<br/>T and X are locked by<br/>char pointer allocation<br/>Cannot use for other work"]

    C1 -->|"causes"| C2
    C1 -->|"causes"| C3
    C2 <-->|"amplifies"| C3

    FIX["Fixing Challenge 1<br/>with 16-bit byte pointers<br/>substantially fixes<br/>Challenges 2 and 3"]

    C1 -.->|"solution cascades"| FIX
    FIX -.-> C2
    FIX -.-> C3

    style C1 fill:#FFF3E0,stroke:#E65100,color:#000000
    style C2 fill:#FFF3E0,stroke:#E65100,color:#000000
    style C3 fill:#FFF3E0,stroke:#E65100,color:#000000
    style FIX fill:#E8F5E9,stroke:#2E7D32,color:#000000
```

**Key insight**: If you solve Challenge 1 by making char pointers 16
bits, Challenges 2 and 3 are largely resolved as side effects. Char
pointers would fit in any single register, T and X would only be
briefly occupied during byte access, and two char pointers could
coexist in separate registers.

---

## 4. The Solutions

### Solution A: 16-Bit Encoded Byte Pointers

**The idea**: Pack the byte address into a single 16-bit value. Multiply
the word address by 2 and add the byte selector (0 or 1). Decode when
you actually need to access the byte.

```mermaid
graph LR
    subgraph "Current: 32-bit Char Pointer"
        T1["T register<br/>Word address<br/>(16 bits)"]
        X1["X register<br/>Byte offset<br/>(16 bits)"]
    end

    subgraph "Proposed: 16-bit Encoded Pointer"
        R1["Any register<br/>word_addr * 2 + byte_sel<br/>(16 bits)"]
    end

    subgraph "Decode for LBYT (4 instructions)"
        D1["T = ptr >> 1<br/>(word address)"]
        D2["X = ptr<br/>(bit 0 = byte sel)"]
        D3["LBYT<br/>(load byte)"]
    end

    R1 --> D1
    R1 --> D2
    D1 --> D3
    D2 --> D3

    style T1 fill:#FFF3E0,stroke:#E65100,color:#000000
    style X1 fill:#FFF3E0,stroke:#E65100,color:#000000
    style R1 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style D1 fill:#E0F7FA,stroke:#00838F,color:#000000
    style D2 fill:#E0F7FA,stroke:#00838F,color:#000000
    style D3 fill:#E0F7FA,stroke:#00838F,color:#000000
```

The Nova (Data General's word-addressed minicomputer) uses this
approach. The ND100 would do it even better because it has hardware
LBYT/SBYT instructions -- the Nova needs ~8 instructions in a
software subroutine to load a byte, the ND100 would need ~4.

**Trade-off**: Byte pointers can only address 32K words (half the 64K
word address space), because the top bit is used for byte selection.
For most ND100 user programs this is fine.

---

### Solution B: Word-Sized Chars

**The idea**: Store every `char` in a full 16-bit word. No byte packing,
no byte access overhead.

This is the fastest possible option -- `*s++` drops to ~3 instructions.
But strings use twice the memory, and you cannot interact with any
external data that uses packed bytes (I/O ports, file formats, network
data, existing Norsk Data software).

---

### Solution C: Peephole Optimization

**The idea**: Keep the current 32-bit char pointers but fix the worst
code patterns.

The biggest win: in `while (*s) putch(*s++);`, the byte at `*s` is
loaded twice -- once for the null check and once for the function
argument. Caching the first result would save ~5 instructions per
loop iteration.

This is low-risk but limited -- the fundamental overhead of 32-bit
pointers remains.

---

### Solution D: Hand-Written Runtime Library

**The idea**: Instead of (or alongside) changing the compiler, write
optimized assembly implementations of the most common string and memory
functions. These functions are where char pointer overhead hurts the
most.

This works with ANY pointer representation. See the detailed analysis in
[Section 6](#6-the-runtime-library-strategy).

---

### Solution E: Leaf Function Optimization

**The idea**: Functions that do not call other functions ("leaf
functions") do not need the full csav/cret save/restore overhead
(~16 instructions per call). The compiler could detect these and
generate simpler entry/exit code.

A typical leaf function like `putch` just does I/O and returns. Skipping
csav/cret would save significant overhead.

---

### Solution F: Compiler Mode Flag

**The idea**: Let the programmer choose the pointer strategy per file:
`-mchar-mode=packed` (current 32-bit), `-mchar-mode=byte16` (16-bit
encoded), or `-mchar-mode=word` (word-sized chars).

Maximum flexibility but high complexity. Objects compiled with different
modes cannot safely pass char pointers to each other.

---

## 5. Comparison Tables

### Solution Comparison: Performance Impact

| Solution | `*s++` Instructions | Improvement | Risk |
|:---|:---:|:---:|:---|
| **Current approach** | ~17 | baseline | -- |
| **A: 16-bit byte ptrs** | ~10-12 | ~30-40% | ABI change, 32K word limit |
| **B: Word-sized chars** | ~5 | ~70% | Double string memory, incompatible |
| **C: Peephole** | ~12-14 | ~18-25% | Low risk |
| **D: Runtime library** | per-function | varies | No risk to compiler |
| **E: Leaf functions** | ~17 (no change) | ~16 instr saved per call | Low risk |
| **F: Compiler flag** | varies by mode | varies | High complexity |

### Solution Comparison: Pros and Cons

| Solution | Pros | Cons |
|:---|:---|:---|
| **A: 16-bit byte ptrs** | Uniform pointer size; fixes register pressure; fixes T,X conflict; proven approach (Nova); ND100 LBYT makes it faster than Nova | Halves addressable range; ABI break; significant compiler changes |
| **B: Word-sized chars** | Maximum speed; simplest compiler; no register class issues | Doubles string memory; breaks sizeof assumptions; incompatible with external byte data; not practical for most real programs |
| **C: Peephole** | No ABI change; low risk; incremental | Limited gains; does not fix register pressure; complex pattern matching |
| **D: Runtime library** | No ABI change; no compiler changes needed; always beneficial; works with any pointer mode | Only helps library calls, not user `*s++` code; must write and test assembly routines |
| **E: Leaf functions** | Low risk; significant per-call savings; no ABI change | Does not help with byte pointer overhead; moderate compiler change |
| **F: Compiler flag** | Maximum flexibility; each mode optimal for its use case | Three code paths to maintain; ABI incompatibility between modes; high testing burden |

### Solution Comparison: What Each Fixes

| Solution | Challenge 1 (Byte ptrs) | Challenge 2 (Registers) | Challenge 3 (T,X conflict) |
|:---|:---:|:---:|:---:|
| **A: 16-bit byte ptrs** | Fixes | Mostly fixes | Mostly fixes |
| **B: Word-sized chars** | Eliminates | Eliminates | Eliminates |
| **C: Peephole** | Partially | No help | No help |
| **D: Runtime library** | Mitigates (in library) | No help | No help |
| **E: Leaf functions** | No help | No help | No help |
| **F: Compiler flag** | Depends on mode | Depends on mode | Depends on mode |

### Solution Comparison: Implementation Effort

| Solution | Compiler Changes | Runtime Changes | Testing Effort | Can Be Done Incrementally |
|:---|:---:|:---:|:---:|:---:|
| **A: 16-bit byte ptrs** | Major | Minor | High | No |
| **B: Word-sized chars** | Medium | Major | High | No |
| **C: Peephole** | Medium | None | Medium | Yes |
| **D: Runtime library** | None | Major | Medium | Yes |
| **E: Leaf functions** | Medium | None | Low | Yes |
| **F: Compiler flag** | Very high | Major | Very high | No |

---

## 6. The Runtime Library Strategy

### Why This Matters

Even with a perfect compiler, C programs spend a large percentage of
their time in a small number of library functions. If those functions
are hand-optimized in assembly, the char pointer overhead becomes less
painful because the hot paths are no longer compiler-generated.

This is a **complementary strategy** -- it works alongside any compiler
improvement and provides immediate benefit.

### What the ND100 Hardware Offers

The ND100 has specialized block byte instructions that the compiler
currently does not use:

```mermaid
graph TB
    subgraph "Single-Byte Instructions"
        LBYT["LBYT<br/>Load one byte<br/>T=base, X=offset<br/>Result in A"]
        SBYT["SBYT<br/>Store one byte<br/>T=base, X=offset<br/>Value from A"]
    end

    subgraph "Block Byte Instructions"
        MOVB["MOVB<br/>Copy N bytes<br/>Source: A,D<br/>Dest: X,T"]
        MOVBF["MOVBF<br/>Copy N bytes forward<br/>With overlap check"]
        BFILL["BFILL<br/>Fill N bytes<br/>Byte value from A<br/>Dest: X,T"]
    end

    subgraph "What They Enable"
        MC["memcpy / strcpy<br/>via MOVB"]
        MM["memmove<br/>via MOVBF"]
        MS["memset / bzero<br/>via BFILL"]
        SL["strlen / strcmp<br/>via LBYT loop"]
    end

    MOVB --> MC
    MOVBF --> MM
    BFILL --> MS
    LBYT --> SL

    style LBYT fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style SBYT fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style MOVB fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style MOVBF fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style BFILL fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style MC fill:#E0F7FA,stroke:#00838F,color:#000000
    style MM fill:#E0F7FA,stroke:#00838F,color:#000000
    style MS fill:#E0F7FA,stroke:#00838F,color:#000000
    style SL fill:#E0F7FA,stroke:#00838F,color:#000000
```

MOVB copies a block of bytes in a single instruction (or microcode
loop). This is likely much faster than a compiler-generated byte-at-a-
time loop because:
- No instruction fetch overhead per byte
- The microcode can optimize memory bus access
- No register reload between bytes

### Functions to Hand-Optimize

The following functions cover the vast majority of string/memory
operations in typical C programs:

#### Tier 1: Core Memory/String Operations

| Function | ND100 Instruction | Expected Speedup | Notes |
|:---|:---|:---:|:---|
| `memcpy(dst, src, n)` | MOVB | Very high | Block copy, fastest possible |
| `memmove(dst, src, n)` | MOVBF | Very high | Overlap-safe block copy |
| `memset(dst, c, n)` | BFILL | Very high | Block fill |
| `bzero(dst, n)` | BFILL (A=0) | Very high | Zero fill (memset variant) |
| `strlen(s)` | LBYT loop | Moderate | Must scan byte-by-byte |
| `strcpy(dst, src)` | LBYT/SBYT loop or MOVB | High | Copy until null |
| `strncpy(dst, src, n)` | LBYT/SBYT loop | High | Bounded copy |
| `strcmp(s1, s2)` | LBYT loop | Moderate | Byte-by-byte compare |
| `memcmp(s1, s2, n)` | LBYT loop | Moderate | Bounded compare |

#### Tier 2: Formatted I/O

| Function | Approach | Expected Impact | Notes |
|:---|:---|:---:|:---|
| `printf(fmt, ...)` | Assembly + C hybrid | High | Format parsing in C, output in asm |
| `sprintf(buf, fmt, ...)` | Same | High | Same but writes to buffer |
| `putchar(c)` | Inline or leaf-optimized | Very high | Called per character |
| `puts(s)` | LBYT loop + I/O | High | Print string + newline |
| `getchar()` | Inline or leaf-optimized | Very high | Called per character |
| `gets(buf)` | SBYT loop + I/O | Moderate | Read line into buffer |

#### Tier 3: Memory Allocation and Utility

| Function | Approach | Expected Impact | Notes |
|:---|:---|:---:|:---|
| `malloc(size)` | C implementation | Low | Not byte-access intensive |
| `free(ptr)` | C implementation | Low | Pointer manipulation |
| `calloc(n, size)` | malloc + BFILL | Moderate | Zero-fill benefits from BFILL |
| `atoi(s)` / `atol(s)` | LBYT loop | Moderate | String-to-number conversion |

### How MOVB Works (for memcpy)

```mermaid
graph LR
    subgraph "Register Setup"
        direction TB
        RA["A = source word address"]
        RD["D = source descriptor<br/>bits 0-11: byte count<br/>bit 15: starting byte"]
        RX["X = dest word address"]
        RT["T = dest descriptor<br/>bits 0-11: byte count<br/>bit 15: starting byte"]
    end

    MOVB_INSTR["MOVB<br/>instruction<br/>(single opcode)"]

    subgraph "Result"
        direction TB
        DONE["N bytes copied<br/>from source to dest"]
        REGS["A,X updated to<br/>point past end"]
    end

    RA --> MOVB_INSTR
    RD --> MOVB_INSTR
    RX --> MOVB_INSTR
    RT --> MOVB_INSTR
    MOVB_INSTR --> DONE
    MOVB_INSTR --> REGS

    style RA fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style RD fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style RX fill:#FFF3E0,stroke:#E65100,color:#000000
    style RT fill:#FFF3E0,stroke:#E65100,color:#000000
    style MOVB_INSTR fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style DONE fill:#E0F7FA,stroke:#00838F,color:#000000
    style REGS fill:#E0F7FA,stroke:#00838F,color:#000000
```

A hand-written `memcpy` using MOVB would be roughly:

```
_memcpy:
    ; Arguments on stack: dst (T,X pair), src (T,X pair), count (word)
    ; Load source into A,D
    ; Load destination into X,T (with field descriptors)
    ; Execute MOVB
    ; Return dst pointer
```

Compare with a compiler-generated memcpy using LBYT/SBYT in a loop:
the loop version needs ~10 instructions per byte (load source T,X,
LBYT, save result, load dest T,X, SBYT, increment both pointers,
check count). MOVB does all bytes in one instruction.

### How BFILL Works (for memset)

```mermaid
graph LR
    subgraph "Register Setup"
        direction TB
        RA2["A = fill byte<br/>(bits 0-7)"]
        RX2["X = dest word address"]
        RT2["T = field descriptor<br/>bits 0-11: byte count<br/>bit 15: starting byte"]
    end

    BFILL_INSTR["BFILL<br/>instruction<br/>(single opcode)"]

    subgraph "Result"
        direction TB
        DONE2["N bytes filled<br/>with value from A"]
    end

    RA2 --> BFILL_INSTR
    RX2 --> BFILL_INSTR
    RT2 --> BFILL_INSTR
    BFILL_INSTR --> DONE2

    style RA2 fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style RX2 fill:#FFF3E0,stroke:#E65100,color:#000000
    style RT2 fill:#FFF3E0,stroke:#E65100,color:#000000
    style BFILL_INSTR fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style DONE2 fill:#E0F7FA,stroke:#00838F,color:#000000
```

### Impact of Runtime Library on the 16-Bit Question

A comprehensive hand-written runtime library **reduces the pressure
to change pointer representation**, because the most byte-intensive
operations are handled in optimized assembly rather than
compiler-generated code.

Consider the trade-off:

```mermaid
graph TB
    subgraph "Without Runtime Library"
        direction TB
        NO1["Every string operation<br/>compiled by PCC<br/>~17 instr per byte"]
        NO2["Compiler changes<br/>are ESSENTIAL<br/>for acceptable performance"]
    end

    subgraph "With Runtime Library"
        direction TB
        YES1["String operations<br/>hand-optimized assembly<br/>MOVB/BFILL/fast LBYT loops"]
        YES2["Compiler changes<br/>are DESIRABLE<br/>but less urgent"]
    end

    NO1 --> NO2
    YES1 --> YES2

    style NO1 fill:#FFF3E0,stroke:#E65100,color:#000000
    style NO2 fill:#FFF3E0,stroke:#E65100,color:#000000
    style YES1 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style YES2 fill:#E8F5E9,stroke:#2E7D32,color:#000000
```

With a good runtime library:
- `strcpy`, `strcmp`, `strlen`, `memcpy`, `memset` are all fast
  regardless of the pointer representation
- The `*s++` pattern in user code is still slow (~17 instructions),
  but many programs spend most of their string-processing time in
  library calls, not in hand-written loops
- The compiler improvements (Solution A or C) still help user code,
  but the urgency is reduced
- The library works with the current 32-bit pointers AND with any
  future 16-bit pointer scheme

The runtime library and the compiler improvements are **complementary,
not competing** strategies. The library gives immediate gains with zero
compiler risk. The compiler changes give broader gains but require more
work and carry ABI change risk.

### What a Minimal libc for ND100 Looks Like

For a bare-metal or simple OS environment, the ND100 needs at minimum:

```mermaid
graph TB
    subgraph "Startup (crt0)"
        CRT0["crt0.s<br/>Stack setup<br/>csav / cret routines<br/>Call _main<br/>EXIT handler"]
    end

    subgraph "Core Library"
        direction TB
        MEM["Memory Functions<br/>memcpy (MOVB)<br/>memmove (MOVBF)<br/>memset (BFILL)<br/>memcmp (LBYT loop)"]
        STR["String Functions<br/>strlen (LBYT loop)<br/>strcpy (MOVB/LBYT)<br/>strcmp (LBYT loop)<br/>strcat, strncpy, etc."]
        IO["I/O Functions<br/>putchar (IOX)<br/>getchar (IOX)<br/>puts (LBYT+IOX loop)<br/>printf (C+asm hybrid)"]
        CONV["Conversion Functions<br/>atoi (LBYT loop)<br/>itoa (SBYT loop)"]
    end

    subgraph "Runtime Support"
        RT["Compiler Helpers<br/>cptr_norm (char ptr normalize)<br/>cptr_sub (char ptr subtract)<br/>ulrem / uldiv (long math)<br/>__stcpy (struct assign)"]
    end

    CRT0 --> MEM
    CRT0 --> STR
    CRT0 --> IO
    CRT0 --> CONV
    CRT0 --> RT

    style CRT0 fill:#F3E5F5,stroke:#7B1FA2,color:#000000
    style MEM fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style STR fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style IO fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style CONV fill:#E0F7FA,stroke:#00838F,color:#000000
    style RT fill:#FFF3E0,stroke:#E65100,color:#000000
```

The **crt0.s** startup file is critical because it must provide the
`csav` and `cret` routines that every compiled function calls. These
do not exist in the current nd100-pcc repository -- they are expected
to be provided at link time. Writing crt0.s is a prerequisite for
running any compiled code.

---

## 7. Recommended Path Forward

### Phase 1: Foundation (No Compiler Changes)

Build the runtime library. This gives immediate, concrete benefit and
is needed regardless of any compiler improvements.

```mermaid
graph LR
    P1A["Write crt0.s<br/>csav, cret<br/>startup code"]
    P1B["Write string.s<br/>memcpy (MOVB)<br/>memset (BFILL)<br/>strlen, strcpy<br/>strcmp"]
    P1C["Write stdio.s<br/>putchar, getchar<br/>puts"]
    P1D["Write helpers.s<br/>cptr_norm<br/>cptr_sub<br/>ulrem, uldiv"]

    P1A --> P1B
    P1B --> P1C
    P1B --> P1D

    style P1A fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style P1B fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style P1C fill:#E0F7FA,stroke:#00838F,color:#000000
    style P1D fill:#FFF3E0,stroke:#E65100,color:#000000
```

**Why first**: Without crt0.s (csav/cret), no compiled program can run.
Without the string functions, programs cannot do anything useful with
strings. These are prerequisites.

### Phase 2: Low-Risk Compiler Improvements

Peephole optimization and leaf function detection. These improve code
quality without any ABI changes.

```mermaid
graph LR
    P2A["Peephole: eliminate<br/>redundant LBYT<br/>in while(*s) patterns"]
    P2B["Detect leaf functions<br/>skip csav/cret<br/>use EXIT directly"]

    P2A --> P2C["~3-5 fewer instructions<br/>per string loop iteration"]
    P2B --> P2D["~16 fewer instructions<br/>per leaf function call"]

    style P2A fill:#E0F7FA,stroke:#00838F,color:#000000
    style P2B fill:#E0F7FA,stroke:#00838F,color:#000000
    style P2C fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style P2D fill:#E8F5E9,stroke:#2E7D32,color:#000000
```

### Phase 3: Major Compiler Improvement (if needed)

After Phase 1 and 2, evaluate whether the remaining byte pointer
overhead in user code is acceptable. If not, implement 16-bit encoded
byte pointers (Solution A).

```mermaid
graph LR
    P3A["Prototype 16-bit<br/>byte pointers"]
    P3B["Test: does the 32K<br/>word limit matter<br/>for target programs?"]
    P3C{"Acceptable?"}
    P3D["Implement fully<br/>SZPOINT=16<br/>New table.c entries<br/>Update mycallspec"]
    P3E["Stay with 32-bit ptrs<br/>+ runtime library<br/>+ peephole opts"]

    P3A --> P3B
    P3B --> P3C
    P3C -->|"Yes"| P3D
    P3C -->|"No"| P3E

    style P3A fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style P3B fill:#E0F7FA,stroke:#00838F,color:#000000
    style P3C fill:#FFF3E0,stroke:#E65100,color:#000000
    style P3D fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style P3E fill:#F3E5F5,stroke:#7B1FA2,color:#000000
```

### Summary

| Phase | What | Effort | Benefit | Risk |
|:---:|:---|:---:|:---:|:---:|
| 1 | Runtime library (crt0, string, I/O) | Medium | High | None |
| 2 | Peephole + leaf function opts | Medium | Moderate | Low |
| 3 | 16-bit byte pointers (if needed) | High | High | Medium (ABI) |

The key principle: **do the safe, always-beneficial things first**
(runtime library, peephole), then evaluate whether the harder
compiler changes (16-bit pointers) are still needed. The runtime
library alone may make the current 32-bit pointer approach acceptable
for many programs.

---

## 8. Thinking Outside the Box: Unconventional Solutions

The conventional solutions above all work within the ND100's register
model as the compiler currently defines it. But the hardware actually
offers more than the compiler uses. This section explores creative
ideas that could ease register pressure and improve code quality.

### 8.1. Using the L Register as a 5th General-Purpose Register

#### The Insight

The L register (Link register) holds the return address after a JPL
instruction. The very first thing every function does is save L:

```
copy sl da              # Save L into A
jpl i [.word csav]      # Call csav (which saves A to the stack)
```

After this, the return address is safely on the stack. L is **not
needed again until the function returns** (cret restores it). Between
the prologue and epilogue, L just sits there, holding a stale value,
doing nothing.

#### What the Hardware Supports

The L register is a **fully functional general-purpose register** on
the ND100. It supports:

| Operation | Supported | Example |
|:---|:---:|:---|
| COPY (read and write) | Yes | `copy sl da`, `copy sa dl` |
| RADD (add) | Yes | `radd sl da` (A = A + L) |
| RSUB (subtract) | Yes | `radd cm1 ad1 sl da` (A = A - L) |
| RAND (logical AND) | Yes | `rand sl da` |
| RORA (logical OR) | Yes | `rora sl da` |
| REXO (exclusive OR) | Yes | `rexo sl da` |
| RINC (increment) | Yes | `rinc dl` (L = L + 1) |
| RDCR (decrement) | Yes | `rdcr dl` (L = L - 1) |
| SKP (compare/skip) | Yes | `skp dl ueq 0` (skip if L == 0) |
| Load from memory (LDA) | **No** | Cannot do `ldl ,b offset` |
| Store to memory (STA) | **No** | Cannot do `stl ,b offset` |

The one limitation: **L cannot be loaded from or stored to memory
directly**. There is no `LDL` or `STL` instruction. To move a value
between L and memory, you must go through another register:

```
; Load memory into L (2 instructions)
lda ,b 2                # Load from stack into A
copy sa dl              # Copy A to L

; Store L to memory (2 instructions)
copy sl da              # Copy L to A
sta ,b -1               # Store A to stack
```

This costs one extra instruction per load/store compared to A, D, T,
or X. But L is still useful as a **computation register** for values
that stay in registers.

#### What This Would Give Us

Currently the compiler has 4 CLASSA registers: A, D, T, X. Adding L
would give 5:

```mermaid
graph TB
    subgraph "Current: 4 Registers"
        direction LR
        CA["A"]
        CD["D"]
        CT["T"]
        CX["X"]
    end

    subgraph "With L: 5 Registers"
        direction LR
        NA["A"]
        ND["D"]
        NT["T"]
        NX["X"]
        NL["L"]
    end

    subgraph "Impact on Worst Case"
        direction TB
        OLD["Long(A+D) + CharPtr(T+X)<br/>= 0 free registers<br/>(must spill)"]
        NEW["Long(A+D) + CharPtr(T+X)<br/>= 1 free register (L)<br/>(can still compute!)"]
    end

    style CA fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style CD fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style CT fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style CX fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style NA fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style ND fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style NT fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style NX fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style NL fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style OLD fill:#FFF3E0,stroke:#E65100,color:#000000
    style NEW fill:#E8F5E9,stroke:#2E7D32,color:#000000
```

The critical scenario -- long + char pointer -- goes from **0 free
registers** (immediate spill) to **1 free register** (L can hold an
intermediate value). That one extra register makes a real difference
in code quality.

#### The Rules for Using L

L can be used freely **between function calls**, but:

1. **JPL clobbers L**: Any function call (`jpl i [.word func]`) writes
   the return address into L, destroying whatever was stored there.
   This is the same as A, D, T, X -- they are all caller-saved and
   assumed clobbered after a call.

2. **MOVEW uses L as a counter**: The MOVEW (word block move)
   instruction uses L for the word count and zeroes it after execution.
   If the compiler ever generates MOVEW, L must not hold a live value.
   (Currently the compiler does not generate MOVEW.)

3. **No direct memory access**: Values must pass through another
   register (typically A) to get into or out of L from memory. This
   makes L slightly more expensive to spill/restore.

These rules mean L is most valuable for:
- Loop counters (incrementing L with RINC is fast)
- Intermediate computation results between function calls
- Holding a value while A, D, T, X are busy with register-pair
  operations

#### Implementation in the Compiler

The change to enable L is small. In `arch/nd100/macdefs.h`:

```c
/* Current */
#define RSTATUS \
    SAREG|TEMPREG, SAREG|TEMPREG, SAREG|TEMPREG, SAREG|TEMPREG, \
    0, 0, 0, SBREG|TEMPREG, SCREG|TEMPREG, SBREG|TEMPREG,

/* Proposed */
#define RSTATUS \
    SAREG|TEMPREG, SAREG|TEMPREG, SAREG|TEMPREG, SAREG|TEMPREG, \
    SAREG|TEMPREG, 0, 0, SBREG|TEMPREG, SCREG|TEMPREG, SBREG|TEMPREG,
```

That single change (position 4, RegL, from `0` to `SAREG|TEMPREG`)
tells the register allocator that L is available.

Additional changes needed:
- Update `ROVERLAP` to declare L's overlaps (none -- L is independent)
- Update `COLORMAP` to account for 5 CLASSA registers instead of 4
- Update `rmove()` to handle moves to/from L
- Some table.c entries use `NOTL` = `NEEDS(NOLEFT(RegL))` to exclude L
  from certain operations. These exist because the current compiler
  knows L is not allocatable, so they would need review. Many `NOTL`
  constraints can be relaxed or removed.
- Add table entries for loading/storing L via A (the 2-instruction
  sequences)
- Verify that the register names ("l") in assembly output work
  correctly with the assembler

The `NOTL` macro in table.c currently means "not L and not D":

```c
#define NOTL NEEDS(NOLEFT(RegL),NOLEFT(RegD))
```

This was defined because L was not allocatable. If L becomes
allocatable, this macro should be renamed (e.g., `NOTD`) and the
`NOLEFT(RegL)` constraint removed from entries where L is valid.
The `NOLEFT(RegD)` constraint should remain where D has genuine
hardware restrictions.

#### Risks and Caveats

- **L has no direct memory load/store**: Spilling L to the stack costs
  2 instructions instead of 1. If the allocator spills L frequently,
  the benefit is reduced.
- **Existing `NOTL` constraints**: Several table entries exclude L.
  Each must be reviewed to determine if the exclusion was just because
  L was not allocatable (can be removed) or because of a genuine
  hardware issue (must remain).
- **Assembly compatibility**: The assembler must accept `l` as a valid
  register name in COPY, RADD, SKP, etc. instructions.

#### Verdict

**Low risk, moderate benefit.** Adding L as a 5th CLASSA register is
one of the cheapest improvements available. It does not change the ABI,
does not affect pointer representation, and gives the register
allocator meaningful breathing room in the critical long + char pointer
scenario.

---

### 8.2. Memory Pseudo-Registers (Fixed Memory Locations)

#### The Insight

What if we designated fixed memory locations as "extra registers"?
Instead of spilling to the stack (which uses B-relative addressing),
we could use global variables at known addresses as named storage
slots.

#### How It Would Work

Reserve a small block of global memory as "pseudo-registers":

```
.data
_mr0:   .word 0         ; pseudo-register 0
_mr1:   .word 0         ; pseudo-register 1
_mr2:   .word 0         ; pseudo-register 2
_mr3:   .word 0         ; pseudo-register 3
```

Access them with absolute addressing:

```
sta @[.word _mr0]       ; "spill" A to pseudo-register 0
lda @[.word _mr0]       ; "reload" A from pseudo-register 0
```

#### Cost Comparison vs. Stack Spilling

| Method | Store | Load | Total per spill/reload |
|:---|:---|:---|:---:|
| Stack (B-relative) | `sta ,b -5` (1 word) | `lda ,b -5` (1 word) | 2 instructions |
| Memory pseudo-reg | `sta @[.word _mr0]` (2 words) | `lda @[.word _mr0]` (2 words) | 2 instructions + 2 extra code words |
| L register (via A) | `copy sa dl` (1 word) | `copy sl da` (1 word) | 2 instructions |

Memory pseudo-registers are **not faster** than stack spilling -- they
take the same number of instructions but use 2 words per instruction
(the instruction + the address constant) instead of 1 word for
B-relative access.

#### When Memory Pseudo-Registers ARE Useful

Despite not being faster for individual spills, they have advantages
in specific scenarios:

**1. Across function calls (global state)**

Stack slots belong to the current function's frame. If a value needs
to survive across function boundaries (without passing it as a
parameter), a memory pseudo-register provides a known fixed location.

Example: a "current string pointer" that multiple helper functions
can access without it being passed as an argument:

```
; In caller
sta @[.word _cur_str_t]     ; save T component
sta @[.word _cur_str_x]     ; save X component (via copy to A first)
jpl i [.word _helper]       ; helper can access _cur_str_t/x directly
```

**2. Paired value save/restore with STD/LDD**

The STD instruction stores both A and D as a double word. If we
designate a memory location as a "long save slot", saving/restoring
a long value becomes:

```
std @[.word _lr0]           ; save A+D pair in one instruction
; ... use A and D for something else ...
ldd @[.word _lr0]           ; restore A+D pair in one instruction
```

This is genuinely useful for the long + char pointer scenario: save
the long (A+D) in one instruction, use A+D for char pointer work,
then restore in one instruction.

**3. Char pointer save slot for two-pointer operations**

For operations needing two char pointers (strcpy, memcmp), a
dedicated memory save slot for the "other" pointer avoids multiple
stack operations:

```
; dst pointer in T,X -- save to pseudo-reg
stt @[.word _cp_save_t]    ; save dst T
stx @[.word _cp_save_x]    ; save dst X
; load src pointer into T,X
ldt ,b 2                   ; src T from stack
ldx ,b 3                   ; src X from stack
lbyt                       ; read source byte
; restore dst pointer
ldt @[.word _cp_save_t]
ldx @[.word _cp_save_x]
sbyt                       ; write byte to dst
```

This is primarily useful in hand-written assembly (runtime library),
not in compiler-generated code.

#### Verdict

**Niche benefit.** Memory pseudo-registers do not help general
compiler-generated code (stack spilling is equally fast). They are
useful for hand-written runtime library routines and for specific
patterns like paired save/restore with STD/LDD. Not worth adding
to the compiler's register allocator, but valuable as a technique
for the assembly programmer writing crt0, memcpy, etc.

---

### 8.3. Register Pair Save Slot (Fast T,X Swap)

#### The Insight

The most painful register conflict is when you need T,X for byte
access but they already hold a char pointer (or are needed for
something else). What if there was a fast, dedicated way to save and
restore the T,X pair?

#### The Problem with Current T,X Swapping

Saving T,X to the stack requires 2 stores:

```
stt ,b -2              ; save T to stack (1 instruction)
stx ,b -1              ; save X to stack (1 instruction)
```

Restoring requires 2 loads:

```
ldt ,b -2              ; restore T (1 instruction)
ldx ,b -1              ; restore X (1 instruction)
```

Total: 4 instructions per save/restore cycle.

#### Can We Do Better?

**Idea: Use STD/LDD for T,X** -- but STD stores A+D, not T+X. There
is no "store T+X as a double word" instruction. So no shortcut here.

**Idea: Use COPY to swap through L** -- if L is free:

```
copy st dl              ; L = T (save T in L)
; ... use T for something ...
copy sl dt              ; T = L (restore T from L)
```

This saves T in L with just 1 instruction (no memory access). X
could be saved in D (if D is free) similarly. This only works when
the "other" registers are available, but it avoids memory entirely.

**Idea: Designate a fixed memory pair for T,X save**:

```
; Save T,X (2 instructions)
stt @[.word _tx_save]
stx @[.word _tx_save+1]

; Restore T,X (2 instructions)
ldt @[.word _tx_save]
ldx @[.word _tx_save+1]
```

Same instruction count as stack-based save, but the address is fixed
and known, which matters in hand-written library routines where you
do not have B-relative frame access.

#### Verdict

**Useful for hand-written assembly.** Register-to-register swaps
through L (when L is available) are the fastest option. Fixed memory
save slots are useful in library routines. Neither changes the
compiler design, but both are techniques for the runtime library
programmer.

---

### 8.4. Batching Byte Operations (Phase-Based Register Use)

#### The Insight

Instead of interleaving byte operations with other computation (which
constantly fights for T,X), structure the code so that all byte
accesses happen in a "byte phase" and all other computation happens in
a "compute phase".

```mermaid
graph LR
    subgraph "Current: Interleaved"
        I1["Load T,X"] --> I2["LBYT"]
        I2 --> I3["Use A,D<br/>for math"]
        I3 --> I4["Load T,X<br/>again"]
        I4 --> I5["SBYT"]
        I5 --> I6["Use A,D<br/>for math"]
    end

    subgraph "Batched: Phased"
        B1["Byte Phase:<br/>Load T,X once<br/>LBYT, LBYT, LBYT<br/>(read all needed bytes)"]
        B2["Compute Phase:<br/>T,X free<br/>Use all 4 regs<br/>for math"]
        B3["Byte Phase:<br/>Load T,X once<br/>SBYT, SBYT<br/>(write results)"]
    end

    B1 --> B2
    B2 --> B3

    style I1 fill:#FFF3E0,stroke:#E65100,color:#000000
    style I2 fill:#FFF3E0,stroke:#E65100,color:#000000
    style I3 fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style I4 fill:#FFF3E0,stroke:#E65100,color:#000000
    style I5 fill:#FFF3E0,stroke:#E65100,color:#000000
    style I6 fill:#E3F2FD,stroke:#0D47A1,color:#000000
    style B1 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style B2 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style B3 fill:#E8F5E9,stroke:#2E7D32,color:#000000
```

#### Example: Processing a Byte Array

Instead of:

```c
for (i = 0; i < n; i++)
    buf[i] = buf[i] + offset;  // each iteration: load T,X, LBYT, add, load T,X, SBYT
```

Read multiple bytes first, process them, then write them back:

```
; Byte phase: read 2 bytes into A and D
ldt ,b 2 / ldx ,b 3 / lbyt     ; A = buf[i]
copy sa dd                      ; D = buf[i] (save)
rinc dx / lbyt                  ; A = buf[i+1]
; Now: D = buf[i], A = buf[i+1], T,X still loaded

; Compute phase: process both bytes (T,X can be reused if needed)
radd sl dd                      ; D = buf[i] + offset (using L for offset)
radd sl da                      ; A = buf[i+1] + offset

; Byte phase: write both bytes back
; T,X still valid from read phase (if no call happened)
sbyt                            ; buf[i+1] = A
rdcr dx / copy sd da / sbyt     ; buf[i] = D
```

This reduces T,X loads from 4 (2 per byte) to 1 (shared across 2
bytes), at the cost of using D and L as temporary storage.

#### Applicability

This works best for:
- Array processing loops without function calls
- Operations where multiple adjacent bytes are processed
- Hand-written library routines (the compiler cannot easily
  restructure loops this way)

The compiler would need instruction scheduling or loop transformation
passes to generate batched code automatically. This is complex to
implement in PCC's template-based code generator.

#### Verdict

**Valuable technique for hand-written library code.** Difficult to
implement in the compiler automatically. Most beneficial for routines
like `memcmp`, `toupper`-on-buffer, checksum calculations, etc.

---

### 8.5. Packed Byte Pairs in Registers

#### The Insight

A 16-bit register can hold TWO 8-bit chars. Instead of processing
one byte at a time, process bytes in pairs using word-level
operations where possible.

#### Example: Two-Character Comparison

```
; Compare s1[i] and s2[i] as a word (both bytes at once)
lda ,t 0                ; Load word containing 2 chars from s1
ldx ,t 0                ; Load word containing 2 chars from s2
; But wait -- this compares 2 chars simultaneously!
skp da ueq sx            ; Are both bytes the same?
  jmp different
```

This only works when both strings are word-aligned and you want to
compare 2 bytes simultaneously. For `strcmp`/`memcmp`, this could
halve the number of compare iterations.

#### Example: Word-at-a-Time strlen

Instead of loading one byte at a time with LBYT, load a whole word
and check both bytes:

```
; Load word containing 2 bytes
lda ,t 0
; Check if either byte is zero
; MSB (left byte): bits 15-8
; LSB (right byte): bits 7-0
; If neither byte is zero, the word has no null terminator
; This requires some bit manipulation to check both halves
```

This is how modern `strlen` implementations on 32/64-bit machines
work -- they check 4 or 8 bytes at once for the null terminator.
On the ND100, checking 2 bytes at once is a modest but real
improvement.

#### Limitations

- Only works for word-aligned data
- Requires careful byte-order handling (MSB vs LSB)
- Adds complexity for the odd-byte-out at the end of a string
- Does not help with byte-at-a-time operations like character
  classification (isalpha, toupper)

#### Verdict

**Useful for specific library routines** (strlen, memcmp, strcmp).
Not practical as a general compiler optimization. Best implemented
as hand-written assembly for the hot-path library functions.

---

### 8.6. Dedicated Char Pointer Routines (Subroutine-Based Approach)

#### The Insight

Instead of generating inline LBYT/SBYT sequences with full T,X setup
every time, call lightweight subroutines that handle the byte access.
This trades subroutine call overhead for smaller code size and
potentially better register usage.

```mermaid
graph TB
    subgraph "Current: Inline Byte Access (~5 instructions each)"
        direction TB
        INL1["ldt ,b 2<br/>ldx ,b 3<br/>lbyt<br/>(repeat everywhere)"]
        INL2["ldt ,b 4<br/>ldx ,b 5<br/>lbyt<br/>(repeat everywhere)"]
    end

    subgraph "Subroutine: Call Helper (~2 instructions + call)"
        direction TB
        SUB1["lda ,b 2<br/>jpl i [.word _lbyte]<br/>(A = byte)"]
        SUB2["lda ,b 4<br/>jpl i [.word _lbyte]<br/>(A = byte)"]
    end

    style INL1 fill:#FFF3E0,stroke:#E65100,color:#000000
    style INL2 fill:#FFF3E0,stroke:#E65100,color:#000000
    style SUB1 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style SUB2 fill:#E8F5E9,stroke:#2E7D32,color:#000000
```

This is exactly the Nova approach -- `lbyte` and `sbyte` subroutines
that handle all the byte mechanics. The key difference is that the
ND100 version would be faster because it uses hardware LBYT/SBYT
inside the subroutine.

#### With 16-Bit Pointers

If we adopt 16-bit encoded byte pointers (Solution A), a `_lbyte`
subroutine would be:

```
; _lbyte: Load byte from 16-bit encoded pointer in A
;   Input: A = encoded byte pointer (word_addr * 2 + byte_sel)
;   Output: A = byte value (zero-extended)
;   Clobbers: T, X
_lbyte:
    copy sa dt              ; T = ptr
    copy sa dx              ; X = ptr
    sha dt zin 01           ; T = ptr >> 1 (word address)
    lbyt                    ; A = byte at T[X>>1] sel by X&1
    exit                    ; Return (L not clobbered -- no JPL!)
```

Five instructions. And because it uses EXIT (not csav/cret), there
is no frame setup overhead. This is a **leaf subroutine** -- L holds
the return address and EXIT jumps back through L.

The call site becomes:

```
lda ,b 2                    ; A = char pointer (1 word from stack)
jpl i [.word _lbyte]        ; A = byte value
```

Two instructions at the call site + 5 in the subroutine = 7 total.
Compare with the current inline approach: LDT + LDX + LBYT = 3
instructions but requiring T,X to be available and the pointer to be
in 32-bit T,X format.

The subroutine approach **frees T and X at the call site** -- the
caller only needs A to hold the pointer and receives the result in A.
T and X are used internally by the subroutine and restored by the
time it returns (they are clobbered but the caller does not need them).

#### Without 16-Bit Pointers (Current 32-Bit)

Even with the current 32-bit char pointers, a helper subroutine
could simplify call sites. Pass the stack offset of the char pointer
in A, and the helper loads T,X from the stack:

```
; _lbyte_stk: Load byte from char* at stack offset
;   Input: A = B-relative offset of char pointer on stack
;   Output: A = byte value
_lbyte_stk:
    copy sa dx              ; X = offset
    copy sb da              ; A = B (frame pointer base)
    radd sx da              ; A = B + offset
    copy sa dx              ; X = B + offset (for indirect load)
    ldt 0,x                 ; T = word address from stack
    ldx 1,x                 ; X = byte offset from stack
    lbyt                    ; A = byte
    exit
```

More complex, but still isolates the T,X usage inside the subroutine.

#### Verdict

**Very promising with 16-bit byte pointers.** The combination of 16-bit
encoded pointers + lightweight EXIT-based byte access subroutines gives
a clean, simple model:
- Char pointers are normal 16-bit values in any register
- Byte access goes through a fast subroutine (no csav/cret overhead)
- T,X are only occupied inside the subroutine, free at the call site

Less compelling with 32-bit pointers because the subroutine must deal
with the two-word pointer, adding overhead.

---

### 8.7. Summary: Out-of-the-Box Ideas

```mermaid
graph TB
    subgraph "Quick Wins (Low Effort)"
        QW1["Enable L register<br/>as 5th CLASSA register<br/>(macdefs.h change)"]
        QW2["Use EXIT for leaf<br/>subroutines<br/>(no csav/cret overhead)"]
    end

    subgraph "Library Techniques (Assembly)"
        LT1["Memory save slots<br/>for T,X pairs in<br/>runtime library"]
        LT2["Batched byte access<br/>in string functions"]
        LT3["Word-at-a-time tricks<br/>for strlen, memcmp"]
        LT4["Lightweight _lbyte/_sbyte<br/>subroutines via EXIT"]
    end

    subgraph "Bigger Changes (More Effort)"
        BC1["16-bit byte pointers<br/>+ EXIT-based _lbyte<br/>(cleanest overall model)"]
    end

    QW1 --> LT1
    QW2 --> LT4
    LT4 --> BC1

    style QW1 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style QW2 fill:#E8F5E9,stroke:#2E7D32,color:#000000
    style LT1 fill:#E0F7FA,stroke:#00838F,color:#000000
    style LT2 fill:#E0F7FA,stroke:#00838F,color:#000000
    style LT3 fill:#E0F7FA,stroke:#00838F,color:#000000
    style LT4 fill:#E0F7FA,stroke:#00838F,color:#000000
    style BC1 fill:#E3F2FD,stroke:#0D47A1,color:#000000
```

| Idea | Effort | Benefit | Best For |
|:---|:---:|:---:|:---|
| L as 5th register | Low | Moderate | All code -- 25% more CLASSA headroom |
| Memory pseudo-registers | Low | Niche | Hand-written library routines |
| T,X swap via L | Low | Moderate | Code with 2 char pointers |
| Batched byte access | Medium | Moderate | Array processing loops |
| Packed byte pairs | Medium | Small-Moderate | strlen, memcmp, strcmp |
| _lbyte/_sbyte subroutines | Medium | High (with 16-bit ptrs) | All byte access code |

The standout ideas are:

1. **Enable L register** -- smallest change, broadest impact. One line
   in macdefs.h plus some table.c cleanup gives the compiler 25% more
   registers to work with. Should be done first.

2. **EXIT-based leaf subroutines** -- for the runtime library, using
   EXIT instead of csav/cret for simple helpers eliminates the ~16
   instruction call/return overhead. This applies to _lbyte, _sbyte,
   and any other short helper.

3. **16-bit byte pointers + _lbyte subroutine** -- the cleanest long-
   term model. Char pointers are simple 16-bit values, byte access
   goes through a fast EXIT-based subroutine, T and X are free at
   all call sites.
