# ND-500/ND-5000 Register Architecture

**Complete reference for all ND-500 CPU registers**

**Last Updated:** October 11, 2025  
**Source:** ND-500 Reference Manual Chapter 2, NDIX-C Assembler source

---

## Table of Contents

1. [Overview](#overview)
2. [Integer Registers (I1-I4)](#integer-registers-i1-i4)
3. [Floating-Point Registers (A1-A4, E1-E4)](#floating-point-registers-a1-a4-e1-e4)
4. [Addressing Registers (P, L, B, R)](#addressing-registers-p-l-b-r)
5. [Special-Purpose Registers](#special-purpose-registers)
6. [Status and Control Registers](#status-and-control-registers)
7. [Register Encoding in Instructions](#register-encoding-in-instructions)
8. [Comparison with Other Architectures](#comparison-with-other-architectures)

---

## Overview

The ND-500 has a **32-bit register architecture** with distinct register sets for:
- **Integer operations** (I1-I4)
- **Floating-point operations** (A1-A4, E1-E4)
- **Addressing** (P, L, B, R)
- **Special purposes** (TOS, LL, HL, THA, etc.)

### Register Summary

| Category | Count | Width | Names |
|----------|-------|-------|-------|
| **Integer Accumulators** | 4 | 32-bit | I1-I4 (also BI1-BI4, BY1-BY4, H1-H4, W1-W4) |
| **Float Accumulators** | 4 | 32-bit | A1-A4 (also F1-F4) |
| **Float Extensions** | 4 | 32-bit | E1-E4 (used with A1-A4 for doubles) |
| **Addressing** | 4 | 32-bit | P, L, B, R |
| **Special Purpose** | 4+ | 32-bit | TOS, LL, HL, THA, etc. |
| **Status/Control** | 5+ | 64-bit | ST, OTE, CTE, MTE, TEMM |

**Total visible registers:** 20+ general-purpose, 10+ special-purpose

---

## Integer Registers (I1-I4)

### Physical Registers

The ND-500 has **four 32-bit integer accumulator/index registers:**

| Register | Name | Width | Purpose |
|----------|------|-------|---------|
| **I1** | Integer register 1 | 32 bits | General purpose accumulator/index |
| **I2** | Integer register 2 | 32 bits | General purpose accumulator/index |
| **I3** | Integer register 3 | 32 bits | General purpose accumulator/index |
| **I4** | Integer register 4 | 32 bits | General purpose accumulator/index |

### Data Type Aliasing

**CRITICAL DIFFERENCE FROM x86:**

Unlike x86 where AL/AH/AX/EAX are **nested subsets** (AL is bits 0-7 of AX, which is bits 0-15 of EAX), the ND-500 uses **data type context** to interpret the **same physical 32-bit register** at different widths.

#### How It Works

All names (BI1-BI4, BY1-BY4, H1-H4, W1-W4) refer to the **same 4 physical 32-bit registers** (I1-I4), but the instruction's **data type prefix** determines how many bits are used:

| Data Type | Assembly Name | Bits Used | Same Physical Register |
|-----------|---------------|-----------|------------------------|
| **Bit field** | BI1-BI4 | 1-32 bits (variable) | I1-I4 |
| **Byte** | BY1-BY4 | Lower 8 bits | I1-I4 |
| **Halfword** | H1-H4 | Lower 16 bits | I1-I4 |
| **Word** | W1-W4 | All 32 bits | I1-I4 |

**Example:**

```
Physical Register I1 (32 bits):
┌────────────────────────────────────────────────────┐
│ Bit 31─────────────────────────────────────Bit 0   │
├────────────────────────────────────────────────────┤
│                W1 (Word - 32 bits)                 │
├────────────────────────────────────────────────────┤
│  Upper 16 bits unused  │    H1 (Halfword - 16)    │
├────────────────────────────────────────────────────┤
│      24 bits unused    │  BY1 (Byte - 8)          │
├────────────────────────────────────────────────────┤
│     BI1 (Bit field - 1 to 32 bits)                │
└────────────────────────────────────────────────────┘
```

#### Key Insight

When you write:
```asm
W1 := $100      ; Load 100 into all 32 bits of I1
H1 := $50       ; Load 50 into lower 16 bits of I1 (upper 16 bits undefined)
BY1 := $5       ; Load 5 into lower 8 bits of I1 (upper 24 bits undefined)
```

**All three instructions modify the SAME physical register (I1)**. The data type prefix (w, h, by) determines:
1. How many bits are written
2. What opcode variant is used
3. How the ALU interprets the value

This is **NOT like x86** where:
- AL = bits 0-7 of EAX
- AH = bits 8-15 of EAX
- AX = bits 0-15 of EAX

In ND-500, there's no "high byte" vs "low byte" - just different interpretations of the same register.

### Complete Naming Table

| Physical | Bit Field | Byte | Halfword | Word |
|----------|-----------|------|----------|------|
| **I1** | BI1 | BY1 | H1 | W1 |
| **I2** | BI2 | BY2 | H2 | W2 |
| **I3** | BI3 | BY3 | H3 | W3 |
| **I4** | BI4 | BY4 | H4 | W4 |

### Usage Examples

```asm
; All these operate on physical register I1:
W1 := $0x12345678      ; I1 = 0x12345678 (full 32 bits)
H1 + $0x0010           ; Add 0x0010 to lower 16 bits (I1 = 0x12345688)
BY1 := $0xFF           ; Set lower 8 bits to 0xFF (I1 = 0x123456FF)
BI1 := field           ; Bit field operation on I1

; Each data type uses different opcodes but same physical register!
```

---

## Floating-Point Registers (A1-A4, E1-E4)

### Physical Registers

The ND-500 has **eight 32-bit floating-point registers** organized as:
- **4 accumulators:** A1, A2, A3, A4 (32-bit each)
- **4 extensions:** E1, E2, E3, E4 (32-bit each)

### Register Pairing for Double Precision

For double-precision (64-bit) operations, accumulators and extensions are **paired**:

```
Double Register D1 (64 bits):
┌─────────────────┬─────────────────┐
│  A1 (high 32)   │  E1 (low 32)    │
└─────────────────┴─────────────────┘
  Bits 63-32        Bits 31-0

Double Register D2:
┌─────────────────┬─────────────────┐
│  A2 (high 32)   │  E2 (low 32)    │
└─────────────────┴─────────────────┘

(and so on for D3, D4)
```

### Complete Float Register Names

| Accumulator (32-bit) | Extension (32-bit) | Single (32-bit) | Double (64-bit) |
|----------------------|--------------------|-----------------|-----------------|
| **A1** | **E1** | **F1** (= A1) | **D1** (A1 high : E1 low) |
| **A2** | **E2** | **F2** (= A2) | **D2** (A2 high : E2 low) |
| **A3** | **E3** | **F3** (= A3) | **D3** (A3 high : E3 low) |
| **A4** | **E4** | **F4** (= A4) | **D4** (A4 high : E4 low) |

### How Float Registers Work

**Single-precision (32-bit):**
```asm
F1 := b.20         ; Load 32-bit float into A1
F1 + F2            ; Add A2 to A1 (single precision)
F1 * $3.14         ; Multiply A1 by constant
```

**Double-precision (64-bit):**
```asm
D1 := b.20         ; Load 64-bit double into A1+E1 pair
D1 + D2            ; Add (A2+E2) to (A1+E1) as double
D1 / $2.0          ; Divide D1 by constant
```

**Key Points:**
- F1 uses **only A1** (E1 unused)
- D1 uses **both A1 and E1** (as 64-bit pair)
- Writing to F1 leaves E1 undefined
- Writing to D1 sets both A1 and E1

---

## Addressing Registers (P, L, B, R)

### The Four Addressing Registers

All addressing registers are **32-bit** and used for memory access:

| Register | Full Name | Purpose | Usage |
|----------|-----------|---------|-------|
| **P** | Program Counter | Current instruction address | Automatic (CPU managed) |
| **L** | Link | Return address | Set by `CALL`, used by `RET` |
| **B** | Base | Local variable frame | Stack frame base pointer |
| **R** | Record | Structure base | Record/structure pointer |

### Detailed Description

#### P (Program Counter)
- **Width:** 32 bits
- **Purpose:** Points to current instruction being executed
- **Usage:** Automatically updated by CPU during instruction fetch
- **Programmer access:** Can be read (for PC-relative addressing), rarely written

#### L (Link Register)
- **Width:** 32 bits
- **Purpose:** Stores return address for subroutine calls
- **Usage:** 
  - Set by `CALL` instruction (saves return address)
  - Used by `RET` instruction (return to saved address)
  - Similar to x86's saved return address on stack

**Example:**
```asm
CALL _function      ; P+N → L, then P := _function
; ... function code ...
RET                 ; P := L (return to caller)
```

#### B (Base Register)
- **Width:** 32 bits
- **Purpose:** Base pointer for local variable frame
- **Usage:** Local addressing mode uses B as base
  - `b.20` = memory at address B+20
  - Stack frame pointer (like x86 EBP)

**Example:**
```asm
W1 := b.20          ; Load from [B + 20]
W1 + b.24           ; Add from [B + 24]
```

#### R (Record Register)
- **Width:** 32 bits
- **Purpose:** Base pointer for record/structure access
- **Usage:** Record addressing mode uses R as base
  - `r.16` = memory at address R+16
  - Structure/record base (like x86 segment registers)

**Example:**
```asm
W1 := r.4           ; Load from [R + 4]
H2 := r.8           ; Load halfword from [R + 8]
```

### Addressing Register Interaction

```
Stack Frame Layout (using B register):
┌─────────────────────┐
│  Parameters         │ ← B + N (positive offset)
├─────────────────────┤
│  B register    ────>│ Frame base
├─────────────────────┤
│  Local variables    │ ← B - N (negative offset)
└─────────────────────┘

Record Access (using R register):
┌─────────────────────┐
│  Field 1            │ ← R + 0
├─────────────────────┤
│  Field 2            │ ← R + 4
├─────────────────────┤
│  Field 3            │ ← R + 8
└─────────────────────┘
```

---

## Special-Purpose Registers

### Memory Protection Registers

| Register | Width | Purpose |
|----------|-------|---------|
| **TOS** | 32-bit | Top Of Stack - stack overflow detection limit |
| **LL** | 32-bit | Low Limit - lower bound for memory access checks |
| **HL** | 32-bit | High Limit - upper bound for memory access checks |

**Usage:** These registers define the valid memory range. Hardware checks:
- Memory access < LL → Trap
- Memory access > HL → Trap
- Stack pointer > TOS → Stack overflow trap

### Trap/Exception Registers

| Register | Width | Purpose |
|----------|-------|---------|
| **THA** | 32-bit | Trap Handler Address - entry point for exceptions |

**Usage:** When a trap occurs, CPU jumps to address in THA.

---

## Status and Control Registers

### 64-bit Register Pairs

Several control registers are **64 bits wide**, implemented as **pairs of 32-bit registers**:

| Register | Lower 32-bit | Upper 32-bit | Total Width | Purpose |
|----------|--------------|--------------|-------------|---------|
| **ST** | ST1 | ST2 | 64 bits | Status register (condition codes, flags) |
| **OTE** | OTE1 | OTE2 | 64 bits | Own Trap Enable (trap mask for current level) |
| **CTE** | CTE1 | CTE2 | 64 bits | Child Trap Enable (trap mask for child processes) |
| **MTE** | MTE1 | MTE2 | 64 bits | Mother Trap Enable (trap mask from parent) |
| **TEMM** | TEMM1 | TEMM2 | 64 bits | Trap Enable Modification Mask |

### Status Register (ST)

The ST register contains condition codes set by arithmetic and logical operations:

**Common flags (typical for ST1):**
- **Z** - Zero flag
- **N** - Negative flag
- **C** - Carry flag
- **V** - Overflow flag
- **P** - Parity flag (possibly)

**Usage:**
```asm
W1 - W2             ; Subtract, sets flags in ST
IF=GO label         ; Branch if equal (Z flag set)
IF<GO label         ; Branch if less than (N flag set)
```

### Trap Enable Registers (OTE, CTE, MTE)

These 64-bit registers control which traps (exceptions) are enabled:
- **OTE** - Own Trap Enable (current process)
- **CTE** - Child Trap Enable (inherited by child processes)
- **MTE** - Mother Trap Enable (set by parent process)

Each bit corresponds to a specific trap type (divide by zero, overflow, illegal instruction, etc.).

---

## Register Encoding in Instructions

### Opcode Encoding (Bits 1-0)

Many instructions encode the register number in the **lower 2 bits** of the opcode:

```
Opcode Bit Pattern:
┌─────────────────────────┬────────┐
│  Bits 15-2 or 7-2       │ Bits 1-0 |
│  (Instruction variant)  │ (Register) |
└─────────────────────────┴────────┘

Bits 1-0 mapping:
  00 = Register 1 (I1/A1)
  01 = Register 2 (I2/A2)
  10 = Register 3 (I3/A3)
  11 = Register 4 (I4/A4)
```

**Example: Load Word (W :=) instruction**

| Mnemonic | Opcode | Bits 1-0 | Physical Register |
|----------|--------|----------|-------------------|
| `W1 :=` | 0x000C | 00 | I1 |
| `W2 :=` | 0x000D | 01 | I2 |
| `W3 :=` | 0x000E | 10 | I3 |
| `W4 :=` | 0x000F | 11 | I4 |

**Calculation:**
```c
// Extract register from opcode
int register_num = (opcode & 0x0003) + 1;  // Result: 1-4

// For opcode 0x000C:
// 0x000C & 0x0003 = 0x0000 → register 1
```

### Address Code Encoding

For addressing modes that include a register (post-indexed, pre-indexed, etc.), the register is encoded in the **address code byte bits 1-0**:

```
Address Code Byte:
┌─────────────────────────┬────────┐
│  Bits 7-2               │ Bits 1-0 |
│  (Mode and size)        │ (Register) |
└─────────────────────────┴────────┘
```

**Examples:**

| Address Code | Mode | Register | Meaning |
|--------------|------|----------|---------|
| 0xD0 | Register direct | 00 | R1 |
| 0xD1 | Register direct | 01 | R2 |
| 0xD2 | Register direct | 10 | R3 |
| 0xD3 | Register direct | 11 | R4 |
| 0xD4 | Local PI :B | 00 | R1 + auto-increment |
| 0xD5 | Local PI :B | 01 | R2 + auto-increment |

---

## Comparison with Other Architectures

### ND-500 vs x86 Register Model

**x86 (nested subsets):**
```
EAX (32 bits):
┌────────────────┬────────────────┐
│  Bits 31-16    │     AX (16)    │
│                ├────────┬───────┤
│                │ AH (8) │ AL (8)│
└────────────────┴────────┴───────┘

Writing to AL affects only bits 0-7
Writing to AH affects only bits 8-15
Writing to AX affects bits 0-15
Writing to EAX affects all 32 bits
```

**ND-500 (data type context):**
```
I1 (32 bits):
┌────────────────────────────────────┐
│         W1 (all 32 bits)           │
├────────────────────────────────────┤
│  (bits 16-31)  │  H1 (bits 0-15)  │
├────────────────────────────────────┤
│   (bits 8-31)  │ BY1 (bits 0-7)   │
└────────────────────────────────────┘

Writing to BY1 sets bits 0-7 (rest undefined)
Writing to H1 sets bits 0-15 (rest undefined)
Writing to W1 sets all 32 bits
```

**Key Differences:**

| Feature | x86 | ND-500 |
|---------|-----|--------|
| **Register subset** | AL/AH/AX are parts of EAX | BY1/H1/W1 are interpretations of I1 |
| **Partial writes** | Yes (AL only, AH only) | Partial (but upper bits undefined) |
| **High byte access** | Yes (AH = bits 8-15) | No (only low-order access) |
| **Name changes with type** | No (always EAX) | Yes (W1, H1, BY1 for same register) |

### ND-500 vs ARM Register Model

**ARM (orthogonal):**
- 16 general-purpose registers (R0-R15)
- All are 32-bit, uniform access
- No data type naming variants

**ND-500:**
- 4 general-purpose integer registers (I1-I4)
- Same registers accessed as BI/BY/H/W variants
- Data type embedded in instruction, not register name

### ND-500 vs RISC-V Register Model

**RISC-V:**
- 32 integer registers (x0-x31)
- Fixed 32-bit (RV32) or 64-bit (RV64)
- Separate float registers (f0-f31)

**ND-500:**
- 4 integer registers (I1-I4) with data type variants
- Separate float registers (A1-A4, E1-E4)
- More complex addressing register set (P, L, B, R)

---

## Register Usage Conventions

### Function Call Convention (Typical)

While ND-500 doesn't mandate a specific ABI, common patterns:

**Caller-saved (volatile):**
- I1-I2 (W1-W2) - Used for return values and temporaries
- A1-A2 (F1-F2) - Float return values

**Callee-saved (non-volatile):**
- I3-I4 (W3-W4) - Preserved across calls
- A3-A4 (F3-F4) - Float preserved registers

**Special:**
- L - Automatically saved/restored by CALL/RET
- B - Stack frame base (usually preserved)
- R - Record pointer (preserved if used)

### Parameter Passing

**Method 1: Stack (via B register)**
```asm
; Caller:
W1 := param1
W move W1,b.-4      ; Push to stack
CALL _function

; Callee:
_function:
    W1 := b.4       ; Get parameter from stack
```

**Method 2: Registers**
```asm
; Pass in W1, W2
_function:
    W3 := W1        ; Use parameters
    W3 + W2
```

### Return Values

**Integer:**
- W1 (I1) - 32-bit integer return
- H1 (I1) - 16-bit integer return
- BY1 (I1) - 8-bit return

**Float:**
- F1 (A1) - Single-precision return
- D1 (A1+E1) - Double-precision return

---

## Register Persistence and Side Effects

### Writing Partial Registers

**Important:** Writing to a smaller data type (BY, H) leaves upper bits **undefined**:

```asm
W1 := $0x12345678    ; I1 = 0x12345678

H1 := $0xABCD        ; I1 = 0x????ABCD (upper 16 bits undefined)
                     ; NOT 0x1234ABCD - don't assume preservation!

BY1 := $0x42         ; I1 = 0x??????42 (upper 24 bits undefined)
```

**Best practice:** If you need upper bits preserved, use full-width operations:
```asm
W1 := W1 and $0xFFFF0000    ; Clear lower 16 bits
W1 := W1 or $0x0000ABCD     ; Set lower 16 bits
```

### Register Aliases in Same Instruction

You **can** use different data type names for the same physical register in one instruction:

```asm
W1 := H1        ; Copy I1 to I1 (effectively sign-extends lower 16 bits)
BY1 := W1       ; Copy I1 to I1 as byte (truncate to 8 bits)
```

---

## Register Groups and Addressing Modes

### Register Mode (0xD0-0xD3)

When an operand uses "register mode", it refers to I1-I4 directly:

```asm
W1 := r2        ; Copy I2 to I1
                ; Address code: 0xD1 (register mode, register 2)
```

**Address code encoding:**
- 0xD0 = R1 (I1)
- 0xD1 = R2 (I2)
- 0xD2 = R3 (I3)
- 0xD3 = R4 (I4)

### Pre-Indexed Mode (0xF4-0xFF)

Uses addressing register (I1-I4) with displacement:

```asm
W1 := r1.(20)   ; Load from [I1 + 20]
                ; Uses I1 as pointer, adds 20
                ; Address code: 0xFC (pre-indexed word, register 1)
```

---

## Complete Register Reference

### All Programmer-Visible Registers

| Register | Width | Count | Access | Purpose |
|----------|-------|-------|--------|---------|
| **I1-I4** | 32-bit | 4 | Read/Write | Integer accumulator/index |
| **A1-A4** | 32-bit | 4 | Read/Write | Float accumulator (single) |
| **E1-E4** | 32-bit | 4 | Read/Write | Float extension (double high) |
| **P** | 32-bit | 1 | Read/(Write) | Program counter |
| **L** | 32-bit | 1 | Read/Write | Link (return address) |
| **B** | 32-bit | 1 | Read/Write | Base (frame pointer) |
| **R** | 32-bit | 1 | Read/Write | Record (structure pointer) |
| **TOS** | 32-bit | 1 | Read/Write | Top of stack limit |
| **LL** | 32-bit | 1 | Read/Write | Low memory limit |
| **HL** | 32-bit | 1 | Read/Write | High memory limit |
| **THA** | 32-bit | 1 | Read/Write | Trap handler address |
| **ST** | 64-bit | 1 | Read/Write | Status flags (ST1+ST2) |
| **OTE** | 64-bit | 1 | Read/Write | Own trap enable (OTE1+OTE2) |
| **CTE** | 64-bit | 1 | Read/Write | Child trap enable (CTE1+CTE2) |
| **MTE** | 64-bit | 1 | Read/Write | Mother trap enable (MTE1+MTE2) |
| **TEMM** | 64-bit | 1 | Read/Write | Trap enable modification mask |

**Total:** 16 general-purpose (I1-I4, A1-A4, E1-E4, P, L, B, R) + 9 special-purpose

---

## Register Summary Table

### By Function

| Purpose | Registers | Total Bits | Notes |
|---------|-----------|------------|-------|
| **Integer operations** | I1-I4 | 4 × 32 = 128 bits | Also named BI/BY/H/W variants |
| **Float single** | A1-A4 (as F1-F4) | 4 × 32 = 128 bits | Uses A registers |
| **Float double** | A1-A4 + E1-E4 (as D1-D4) | 4 × 64 = 256 bits | Paired registers |
| **Addressing** | P, L, B, R | 4 × 32 = 128 bits | Program flow and memory |
| **Memory bounds** | TOS, LL, HL | 3 × 32 = 96 bits | Protection |
| **Exception** | THA | 1 × 32 = 32 bits | Trap handler |
| **Status/Control** | ST, OTE, CTE, MTE, TEMM | 5 × 64 = 320 bits | Flags and trap masks |

**Grand total:** ~1,088 bits of register state (compared to x86's ~256 bits in base registers)

---

## Data Type Context

### The Same Register, Different Names

This is the most important concept to understand about ND-500 registers:

**There are only 4 physical integer registers (I1-I4), but they have 16 assembly names:**

| Physical | All Possible Names |
|----------|-------------------|
| **I1** | I1, BI1, BY1, H1, W1 |
| **I2** | I2, BI2, BY2, H2, W2 |
| **I3** | I3, BI3, BY3, H3, W3 |
| **I4** | I4, BI4, BY4, H4, W4 |

**When you write:**
```asm
W1 := $100      ; Uses opcode for "w" data type, targets I1
H1 := $50       ; Uses opcode for "h" data type, targets I1
BY1 := $5       ; Uses opcode for "by" data type, targets I1
```

**All three instructions modify I1**, but:
1. Use different opcodes (0x000C vs 0x0008 vs 0x0004)
2. Write different widths (32, 16, 8 bits)
3. Have different semantics (word, halfword, byte)

### Instruction Variants

The data type is encoded in the **opcode**, not just the register name:

| Instruction | Variant | Opcode | Data Type | Register |
|-------------|---------|--------|-----------|----------|
| `:=` | BI1 | 0xFC04 | Bit field | I1 |
| `:=` | BY1 | 0x0004 | Byte | I1 |
| `:=` | H1 | 0x0008 | Halfword | I1 |
| `:=` | W1 | 0x000C | Word | I1 |
| `:=` | F1 | 0x0010 | Float | A1 |
| `:=` | D1 | 0x0014 | Double | A1+E1 |

---

## Assembly Syntax

### Register References

**Integer registers (in operands):**
```asm
W1 := r2        ; Copy I2 to I1
                ; "r2" in operand = register mode, register 2
```

**In mnemonic (instruction name):**
```asm
W1 + b.20       ; "W1" in mnemonic = word operation on register 1
F2 * $3.14      ; "F2" in mnemonic = float operation on register 2
```

### Complete Examples

```asm
; Integer operations
W1 := $1000         ; Load constant into I1 (word)
W2 := b.20          ; Load from [B+20] into I2
W1 + W2             ; Add I2 to I1 (word operation)
BY1 := W1           ; Extract byte from I1

; Float operations
F1 := $3.14         ; Load float into A1
F2 := b.40          ; Load float from [B+40] into A2
F1 * F2             ; Multiply A1 by A2 (single precision)

; Double precision
D1 := $2.718        ; Load double into A1+E1 pair
D1 / D2             ; Divide D1 by D2 (uses A1+E1 and A2+E2)

; Addressing registers
W1 := b.20          ; Uses B register implicitly
W2 := r.16          ; Uses R register implicitly
W3 := r1.(20)       ; Uses I1 as pointer (pre-indexed)

; Register-to-register
W1 := r2            ; I2 → I1
W3 + r4             ; I3 += I4
```

---

## Register State and Context Switching

### Registers to Save on Context Switch

For a complete context switch, save:

**Essential (always):**
- I1-I4 (4 × 32 = 128 bits)
- P (32 bits)
- L (32 bits)
- B (32 bits)
- R (32 bits)
- ST (64 bits)

**If using floats:**
- A1-A4 (4 × 32 = 128 bits)
- E1-E4 (4 × 32 = 128 bits)

**Protection and traps:**
- TOS, LL, HL (3 × 32 = 96 bits)
- OTE, CTE, MTE, TEMM (4 × 64 = 256 bits)

**Total minimum:** ~800 bits (100 bytes) for full CPU state

---

## See Also

- **ND500_COMPLETE_REFERENCE.md** - Architecture overview
- **ND500_INSTRUCTION_DECODE.md** - Instruction encoding details
- **ND500_OPCODE_REFERENCE.md** - All instruction variants

---

## Quick Reference

### Register Groups

```
INTEGER:    I1-I4 (BI1-BI4, BY1-BY4, H1-H4, W1-W4)
FLOAT:      A1-A4 (F1-F4), E1-E4 (for doubles: D1-D4)
ADDRESSING: P, L, B, R
SPECIAL:    TOS, LL, HL, THA
CONTROL:    ST, OTE, CTE, MTE, TEMM
```

### Common Patterns

```asm
; Load and operate
W1 := b.20          ; Load from local
W1 + $5             ; Add immediate
W1 * r2             ; Multiply by register

; Float operations
F1 := b.40          ; Load single
D1 := b.48          ; Load double (uses A1+E1)

; Address manipulation
W1 := b.20          ; Base-relative
W2 := r.16          ; Record-relative
W3 := r1.(20)       ; Indexed through I1
```

---

