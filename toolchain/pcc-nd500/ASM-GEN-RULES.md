# ND-500 Assembly Generation Rules

## Document Purpose

This document analyzes the ND-500 instruction set operand encoding and provides rules for generating valid assembly code. It is based on analysis of:
- Instruction metadata from nd500-opcodes (1078 instruction variants)
- Working assembly examples from the PCC compiler
- Assembler source code (nd500-as)

## 1. Instruction Structure

### 1.1 Complete Instruction Format

```
[prefix] mnemonic operand1[,operand2[,operand3]]
```

Where:
- **prefix**: Data type specifier (optional, depends on context)
- **mnemonic**: Instruction name (`:=`, `+`, `move`, `comp`, etc.)
- **operands**: 0-3 operands depending on instruction

### 1.2 Data Type Prefixes

| Prefix | Meaning | Size | Used For |
|--------|---------|------|----------|
| `bi` | Bit | 1 bit | Bit operations |
| `by` | Byte | 8 bits | Byte operations |
| `h` | Half-word | 16 bits | Short integers |
| `w` | Word | 32 bits | Integers, pointers (default) |
| `f` | Float | 32 bits | Single precision |
| `d` | Double | 64 bits | Double precision |
| `r1`-`r4` | Register variant | 32 bits | Register-specific operations |

**CRITICAL RULE**: Prefixes are only used with **memory operands**, not register-to-register operations.

## 2. Addressing Modes

### 2.1 All Addressing Modes

| Mode | Syntax | Example | Description | Prefix Required? |
|------|--------|---------|-------------|------------------|
| **REGISTER** | `wN` | `w1`, `w2`, `w3`, `w4` | Working registers | NO |
| **CONSTANT** | `$value` | `$42`, `$0xFF`, `$-10` | Immediate values | NO |
| **LOCAL** | `b.offset` | `b.4`, `b.16`, `b.100` | Base register + offset | YES (for stores) |
| **RECORD** | `r.offset` or `rN.offset` | `r.4`, `r1.8` | Record register + offset | YES |
| **ABSOLUTE** | `label` | `_main`, `test_var` | Memory address | YES |
| **PRE_INDEXED** | `label,wN` | `array,w1` | Address + index register | YES |

### 2.2 When to Use Prefixes

#### Rule 1: Register-to-Register Operations (NO PREFIX)
```assembly
w1 := w2          ✓ CORRECT - no prefix
w w1 := w2        ✗ WRONG - crashes assembler
w1 + w2           ✓ CORRECT
w1 - w2           ✓ CORRECT
```

#### Rule 2: Memory Operations (PREFIX REQUIRED)
```assembly
w w1 := b.4       ✓ CORRECT - load from memory
w b.4 := w1       ✓ CORRECT - store to memory  
w move b.4,b.8    ✓ CORRECT - memory-to-memory
by move $48,r1.0  ✓ CORRECT - byte store
```

#### Rule 3: Constants (NO PREFIX)
```assembly
w1 := $42         ✓ CORRECT
w1 + $10          ✓ CORRECT
$42 + w1          ✗ WRONG - constant must be second operand
```

## 3. Operand Metadata

### 3.1 Operand Role

From JSON metadata:
```json
"metadata": ["new(OperandRole.Source, OperandAccess.Read, OperandDataTypeConstraint.SameAsInstruction)"]
```

**Roles:**
- `Source`: Input operand (can be register, memory, or constant)
- `Destination`: Output operand (must be register or memory, NOT constant)
- `SourceDestination`: Both input and output (e.g., `w1 + w2` modifies `w1`)

### 3.2 Operand Access

- `Read`: Operand is only read
- `Write`: Operand is only written
- `ReadWrite`: Operand is modified in-place

### 3.3 Data Type Constraints

- `SameAsInstruction`: Must match instruction prefix (w, h, by, etc.)
- `None`: Any data type allowed

## 4. Instruction Classes and Operand Patterns

### 4.1 MOVE Class (144 instructions)

**Patterns:**
```assembly
# Pattern 1: Register assignment (w1-w4 as target)
w1 := source       # source can be register, constant, or memory

# Pattern 2: Memory store (requires prefix)
w dest =: source   # dest is memory location

# Pattern 3: Two-operand move
w move source,dest # Both can be memory (with prefix)
```

**Valid Examples:**
```assembly
w1 := w2           # Register to register
w1 := $42          # Constant to register
w1 := b.4          # Memory to register (w prefix inferred)
w w1 =: b.4        # Register to memory (w prefix required)
w move b.4,b.8     # Memory to memory
```

### 4.2 ARITHMETIC Class (288 instructions)

**Pattern:**
```assembly
dest op source     # dest is modified: dest = dest op source
```

**Operand Rules:**
- **First operand (dest)**: Must be register or writable memory
- **Second operand (source)**: Can be register, constant, or memory

**Valid Examples:**
```assembly
w1 + w2            # w1 = w1 + w2
w1 + $10           # w1 = w1 + 10
w1 + b.4           # w1 = w1 + [b+4]
w b.4 + w1         # [b+4] = [b+4] + w1 (prefix required for memory dest)
```

**Special Cases:**
```assembly
# Unary operations (neg, abs, incr, decr)
w1 neg             # w1 = -w1
w incr b.4         # [b+4] = [b+4] + 1 (prefix required)
w decr b.8         # [b+8] = [b+8] - 1
```

### 4.3 LOGICAL Class (68 instructions)

Same rules as ARITHMETIC:
```assembly
w1 & w2            # w1 = w1 AND w2
w1 | $0xFF         # w1 = w1 OR 0xFF
w1 ^ b.4           # w1 = w1 XOR [b+4]
```

### 4.4 COMPARE Class (38 instructions)

**Pattern:**
```assembly
source1 comp source2   # Compare, set P register flags
```

**Both operands are read-only:**
```assembly
w1 comp w2         # Compare registers
w1 comp $42        # Compare register with constant
w1 comp b.4        # Compare register with memory
b.4 comp b.8       # Compare memory locations (prefix required)
```

### 4.5 BRANCH Class (63 instructions)

**Pattern:**
```assembly
if condition go label
```

**Addressing Modes for Branches:**
```assembly
if = go label      # Simple label
if <> go label     # Not equal
if >= go label     # Greater or equal
```

**CRITICAL**: Do NOT use `:h` suffix in conditionals:
```assembly
if <> go _error    ✓ CORRECT
if <> go _error:h  ✗ WRONG - crashes assembler
```

### 4.6 CALL Class (21 instructions)

**Pattern:**
```assembly
call label,$stack_adjustment
```

**Valid Examples:**
```assembly
call _add,$0       ✓ CORRECT
w call _test:h     ✗ WRONG - 'w' prefix not valid for call
```

## 5. Write-Only Instructions

### 5.1 Identifying Write-Only Operations

From metadata analysis:
```json
"metadata": ["new(OperandRole.Destination, OperandAccess.Write, ...)"]
```

**Write-only instructions** (e.g., `incr`, `decr`, `stz`, `clr`) **MUST use memory operands**, not registers:

```assembly
# WRONG - crashes assembler:
w incr w1          ✗ Register cannot be write-only destination

# CORRECT - memory destination:
w incr b.4         ✓ Memory location
w decr b.8         ✓ Memory location
w stz b.12         ✓ Store zero to memory
```

### 5.2 Rule for Write-Only Operand Generation

**Priority order for write-only operands:**
1. LOCAL (`b.offset`)
2. RECORD (`r.offset`)
3. ABSOLUTE (`label`)
4. PRE_INDEXED (`label,wN`)
5. REGISTER (avoid - causes crashes)

## 6. Instruction Variants

### 6.1 Understanding Variants

The same mnemonic can have multiple opcodes based on:
- Data type prefix (w, h, by, bi, f, d)
- Register number variant (r1-r4)
- Operand addressing modes

**Example: `:=` instruction has 144 variants:**
- 24 variants for each prefix (w, h, by, bi, f, d)
- Multiple opcodes for different addressing mode combinations

### 6.2 Variant Selection Strategy

For test generation, prefer:
1. **Word (w) prefix** - most common, 32-bit operations
2. **Register operands** - simplest, no memory access
3. **Local addressing** - when memory access required

## 7. Common Pitfalls and Assembler Crashes

### 7.1 Known Crash Causes

| Problem | Example | Fix |
|---------|---------|-----|
| Double prefix | `w w1 := w2` | Remove first `w`: `w1 := w2` |
| Write-only to register | `w incr w1` | Use memory: `w incr b.4` |
| `:h` in conditionals | `if <> go _error:h` | Remove `:h`: `if <> go _error` |
| Prefix on call | `w call _func:h` | Use: `call _func,$0` |
| Invalid operand order | `$42 + w1` | Reverse: `w1 + $42` |

### 7.2 Assembler Bugs

**Current known bugs in nd500-as:**
- **CRITICAL**: Assembler crashes on semicolon comments (`;`)
  - Use `#` for comments instead
- **CRITICAL**: AddressSanitizer errors suggest buffer overflows in lexer
- Stack/array operations appear broken (push/pop don't exist)

## 8. Code Generation Rules Summary

### 8.1 Decision Tree for Operand Generation

```
Is operand write-only? (metadata: Destination + Write)
├─ YES: Generate memory operand (LOCAL > RECORD > ABSOLUTE)
│   └─ Use prefix: w, h, by, bi, f, or d
└─ NO: Is it read-only or read-write?
    ├─ Prefer REGISTER mode (w1, w2, w3, w4)
    │   └─ No prefix needed for register-to-register
    ├─ Or CONSTANT mode ($value)
    │   └─ No prefix needed
    └─ Or memory modes with appropriate prefix
```

### 8.2 Prefix Decision Rules

```
Does instruction involve memory operand?
├─ YES: 
│   ├─ Is destination memory? → Prefix required
│   └─ Is source memory? → Prefix typically required
└─ NO (all operands are registers or constants):
    └─ NO PREFIX
```

### 8.3 Safe Test Generation Strategy

For automated test generation:

1. **MOVE instructions:**
   ```assembly
   w1 := w2           # Register-to-register (no prefix)
   w w1 =: b.4        # Register-to-memory (prefix required)
   w1 := b.4          # Memory-to-register (prefix inferred)
   ```

2. **ARITHMETIC instructions:**
   ```assembly
   w1 := $42          # Initialize
   w1 + $10           # Operate with constant
   w1 + w2            # Operate with register
   ```

3. **LOGICAL instructions:**
   ```assembly
   w1 := $0xFF        # Initialize
   w1 & $0x0F         # Bitwise with constant
   ```

4. **COMPARE + BRANCH:**
   ```assembly
   w1 := $42          # Initialize
   w2 := $42          # Expected
   w1 comp w2         # Compare
   if <> go _error    # Branch (no :h suffix!)
   ```

## 9. Validation Code Pattern

### 9.1 Safe Self-Validating Test Structure

```assembly
.data
error_code: .word 0

.text
_start:
    # Initialize base register
    b := $_start
    
    # Test N: <instruction>
    w1 := $N              # Test number
    w2 := $input1         # Input value 1
    w3 := $input2         # Input value 2 (if needed)
    w4 := $0              # Result register (clear)
    
    # Execute instruction under test
    w4 := w2              # Example: copy operation
    
    # Validate
    w3 := $expected       # Load expected value
    w4 comp w3            # Compare actual with expected
    if <> go _error       # Jump to error if mismatch
    
    # ... more tests ...
    
_success:
    w1 := $0              # Success code
    bp                    # Breakpoint for emulator
    ret
    
_error:
    w1 =: error_code      # Store test number that failed
    bp                    # Breakpoint for emulator
    ret
```

### 9.2 Memory Initialization for Tests

```assembly
.data
test_input: .word 42
test_output: .word 0

.text
    # Initialize memory test data
    w b.4 := $42          # Store 42 to [b+4]
    
    # Test memory operation
    w w1 =: b.4           # Load from [b+4]
    w1 comp $42           # Should equal 42
    if <> go _error
```

## 10. Instruction Class Reference

### 10.1 Class-Specific Operand Patterns

| Class | Operand Count | Pattern | Example |
|-------|---------------|---------|---------|
| MOVE | 1-2 | `dest := src` or `dest =: src` | `w1 := w2` |
| ARITHMETIC | 1-2 | `dest op src` | `w1 + w2` |
| LOGICAL | 1-2 | `dest op src` | `w1 & $0xFF` |
| COMPARE | 2 | `src1 comp src2` | `w1 comp $42` |
| BRANCH | 1 | `if cond go label` | `if = go L1` |
| CALL | 1-2 | `call label,$N` | `call _func,$0` |
| BITFIELD | 2-3 | Various | Complex patterns |
| SHIFT | 1-2 | `dest shift count` | `w1 shl $2` |
| CONTROL | 0-1 | `instr [operand]` | `bp`, `noop`, `ret` |

### 10.2 Operand Combinations

**Single Operand Instructions:**
- Source-only: Can be any addressing mode
- Destination-only: Must be writable (NOT constant)

**Two Operand Instructions:**
- First operand usually destination (modified)
- Second operand usually source (read-only)

**Three Operand Instructions:**
- Typically: `instr src1,src2,dest`
- All three must support required addressing modes

## 11. Implementation Guidelines

### 11.1 For nd500-gentest Tool

1. **Parse metadata field** to determine operand role and access
2. **Prioritize safe operands:**
   - Write operands → Memory (LOCAL/RECORD/ABSOLUTE)
   - Read operands → Register > Constant > Memory
3. **Apply prefix rules** based on addressing modes used
4. **Avoid known problematic patterns** (see section 7.1)

### 11.2 For Emulator Development

Use generated test files to verify:
- Register modifications match expected values
- Memory writes are correct
- P register flags set properly (from compare instructions)
- Branch conditions evaluate correctly

### 11.3 Error Handling Strategy

When test fails:
1. `w1` contains test number (loaded before each test)
2. `error_code` memory location stores failing test number
3. Emulator breaks at `bp` instruction in `_error` handler
4. Examine registers and memory to diagnose issue

## 12. Future Improvements

### 12.1 Enhanced Operand Generation

- Parse `operandTemplates` field for precise bit patterns
- Generate all valid addressing mode combinations per instruction
- Test register variants (r1-r4 prefixes)

### 12.2 Coverage Analysis

- Track which instruction variants have been tested
- Generate minimal test set for full coverage
- Cross-reference with emulator implementation

### 12.3 Assembler Fixes

- Fix buffer overflow in lexer (crashes on valid code)
- Support semicolon comments
- Better error messages for invalid operand combinations

---

## Appendix A: Quick Reference

### Valid Register-to-Register Operations (No Prefix)
```assembly
w1 := w2
w1 + w2
w1 - w2
w1 * w2
w1 / w2
w1 & w2
w1 | w2
w1 comp w2
```

### Valid Memory Operations (Prefix Required)
```assembly
w w1 := b.4      # Load
w w1 =: b.4      # Store
w move b.4,b.8   # Copy
w incr b.4       # Increment
w decr b.4       # Decrement
```

### Control Flow (No Prefix)
```assembly
if = go label
if <> go label
if >= go label
if < go label
bp
ret
call label,$0
```

---

**Document Version:** 1.0  
**Last Updated:** 2025-10-16  
**Author:** Analysis of nd500-opcodes metadata and PCC-generated assembly

---

## Appendix B: Addressing Mode Encoding (from nd500-dis.c)

This section documents the exact encoding used by the ND-500 hardware based on the disassembler's decode logic.

### Address Code Structure

Every operand (except DIRECT operands in branches/calls) consists of:
1. **Address Code byte** (1 byte) - Specifies addressing mode and register
2. **Data Part** (0, 1, 2, 4, or 8 bytes) - Offset, displacement, or constant value

### Address Code Format

```
Address Code Byte: 8 bits
┌────────┬────────────────┐
│ 7  6  5│ 4  3  2  1  0 │
├────────┼────────────────┤
│ Mode   │ Value/Register │
└────────┴────────────────┘
```

### Short Codes (0x00-0xBF)

#### Constant Short (0x00-0x3F)
- **Range**: 0x00 to 0x3F
- **Data part**: None
- **Syntax**: `$N` where N = addr_code & 0x3F
- **Range**: $0 to $63
- **Example**: `0x2A` → `$42`

#### Local Short (0x40-0x7F)
- **Range**: 0x40 to 0x7F
- **Data part**: None
- **Syntax**: `b.offset` where offset = (addr_code & 0x3F) * 4
- **Range**: b.0 to b.252 (multiples of 4)
- **Example**: `0x41` → `b.4`, `0x42` → `b.8`

#### Record Short (0x80-0xBF)
- **Range**: 0x80 to 0xBF
- **Data part**: None
- **Syntax**: `r.offset` where offset = (addr_code & 0x3F) * 4
- **Range**: r.0 to r.252 (multiples of 4)
- **Example**: `0x81` → `r.4`, `0x82` → `r.8`

### Full Codes (0xC0-0xFF)

#### Register Mode (0xD0-0xD3)
- **Codes**: 0xD0, 0xD1, 0xD2, 0xD3
- **Data part**: None
- **Syntax**: `rN` where N = (addr_code & 0x03) + 1
- **Registers**: r1 (w1), r2 (w2), r3 (w3), r4 (w4)
- **Examples**: 
  - `0xD0` → `r1` (w1)
  - `0xD1` → `r2` (w2)

#### Local Mode (0xC1, 0xC2, 0xC3)
- **0xC1**: 1-byte signed offset → `b.N` (N = -128..127)
- **0xC2**: 2-byte signed offset → `b.N` (N = -32768..32767)
- **0xC3**: 4-byte signed offset → `b.N` (N = -2^31..2^31-1)
- **Data part**: Offset value (little-endian)

#### Local Post-Indexed (0xD4-0xDF)
- **0xD4-0xD7**: 1-byte + register → `b.N+` where register = (code & 0x03) + 1
- **0xD8-0xDB**: 2-byte + register → `b.N+`
- **0xDC-0xDF**: 4-byte + register → `b.N+`
- **Use**: Array indexing with base offset

#### Local Indirect (0xC5, 0xC6, 0xC7)
- **0xC5**: 1-byte offset → `@b.N`
- **0xC6**: 2-byte offset → `@b.N`
- **0xC7**: 4-byte offset → `@b.N`
- **Meaning**: Address stored at [B + offset]

#### Local Indirect Post-Indexed (0xE4-0xEF)
- **0xE4-0xE7**: 1-byte → `@b.N+`
- **0xE8-0xEB**: 2-byte → `@b.N+`
- **0xEC-0xEF**: 4-byte → `@b.N+`

#### Record Mode (0xC9, 0xCA, 0xCB)
- **0xC9**: 1-byte signed offset → `r.N`
- **0xCA**: 2-byte signed offset → `r.N`
- **0xCB**: 4-byte signed offset → `r.N`

#### Pre-Indexed Mode (0xF4-0xFF)
- **0xF4-0xF7**: 1-byte displacement → `rN.(offset)` where N = (code & 0x03) + 1
- **0xF8-0xFB**: 2-byte displacement → `rN.(offset)`
- **0xFC-0xFF**: 4-byte displacement → `rN.(offset)`
- **Use**: Record field access with index register

#### Absolute Mode (0xC4)
- **Code**: 0xC4
- **Data part**: 4 bytes (little-endian address)
- **Syntax**: `$0xNNNNNNNN` or label name
- **Use**: Direct memory address

#### Absolute Post-Indexed (0xE0-0xE3)
- **Codes**: 0xE0-0xE3
- **Data part**: 4 bytes (address) + register index
- **Syntax**: `$0xNNNNNNNN+`
- **Register**: (code & 0x03) + 1

#### Constant Mode (0xCD, 0xCE, 0xCF, 0xCC)
- **0xCD**: 1-byte unsigned → `$N` (0..255)
- **0xCE**: 2-byte unsigned → `$N` (0..65535)
- **0xCF**: 4-byte unsigned → `$N` (0..4294967295)
- **0xCC**: 8-byte double → `$<double>`

#### Special Codes
- **0xC8**: ALTERNATIVE prefix (modifies next operand)
- **0xF0-0xF3**: DESCRIPTOR prefix with register → `DESC(rN)`

### Data Part Size Table

| Address Code Range | Data Part Size | Addressing Mode |
|-------------------|----------------|-----------------|
| 0x00-0x3F | 0 | Constant short |
| 0x40-0x7F | 0 | Local short |
| 0x80-0xBF | 0 | Record short |
| 0xC1, 0xC5, 0xC9, 0xCD | 1 | Byte modes |
| 0xC2, 0xC6, 0xCA, 0xCE | 2 | Halfword modes |
| 0xC3, 0xC4, 0xC7, 0xCB, 0xCF | 4 | Word modes |
| 0xC8 | 0 | ALTERNATIVE prefix |
| 0xCC | 8 | Double constant |
| 0xD0-0xD3 | 0 | Register direct |
| 0xD4-0xD7 | 1 | Local post-indexed (byte) |
| 0xD8-0xDB | 2 | Local post-indexed (half) |
| 0xDC-0xDF | 4 | Local post-indexed (word) |
| 0xE0-0xE3 | 4 | Absolute post-indexed |
| 0xE4-0xE7 | 1 | Local indirect post-indexed (byte) |
| 0xE8-0xEB | 2 | Local indirect post-indexed (half) |
| 0xEC-0xEF | 4 | Local indirect post-indexed (word) |
| 0xF0-0xF3 | 0 | DESCRIPTOR prefix |
| 0xF4-0xF7 | 1 | Pre-indexed (byte) |
| 0xF8-0xFB | 2 | Pre-indexed (half) |
| 0xFC-0xFF | 4 | Pre-indexed (word) |

### Opcode Length Detection

```c
/* Determine if opcode is 1 or 2 bytes */
uint8_t first_byte = code[offset];
uint8_t second_byte = code[offset + 1];

/* Little-endian: long opcodes have high byte >= 0xFC */
/* In memory: [low_byte] [high_byte] */
if (second_byte >= 0xFC) {
    /* Long opcode: 0xFC00-0xFFFF */
    opcode = first_byte | (second_byte << 8);
    opcode_len = 2;
} else {
    /* Short opcode: 0x00-0xFBFF */
    opcode = first_byte;
    opcode_len = 1;
}
```

### Direct Operands (Special Case)

Some instructions use **DIRECT operands** (no address code byte):
- **CALL/CALLG**: Operand 0 is 4-byte absolute address
- **Branch instructions (GO, IF*GO)**: PC-relative displacement
  - Variant 0: 1-byte signed displacement
  - Variant 1: 2-byte signed displacement
  - Variant 2: 4-byte signed displacement

**Example - Branch Encoding:**
```
if = go label     ; Variant 2 (word displacement)

Bytes: [opcode] [disp_low] [disp_mid_low] [disp_mid_high] [disp_high]
       0x????   displacement (4 bytes, signed, little-endian)
       
Target PC = Current PC + instruction_length + displacement
```

**Example - Call Encoding:**
```
call _func,$0

Bytes: [opcode] [addr_low] [addr_mid_low] [addr_mid_high] [addr_high] [0xC8] [0x00]
       0x????   absolute_address (4 bytes)                   arg_count (short constant)
```

### Register Variant Encoding

Instructions with `R_N` prefix (w1-w4) encode register in **opcode bits 1-0**:

```
Opcode bits 1-0:
  00 → register 1 (w1, h1, by1, etc.)
  01 → register 2 (w2, h2, by2, etc.)
  10 → register 3 (w3, h3, by3, etc.)
  11 → register 4 (w4, h4, by4, etc.)
```

**Example:**
```
w1 := $42        ; Uses opcode variant with bits[1:0] = 00
w2 := $42        ; Uses opcode variant with bits[1:0] = 01
```

### Complete Instruction Encoding Example

**Instruction:** `w1 + b.16`

**Breakdown:**
```
1. Opcode: 2 bytes for '+' with w prefix and register 1
   [low_byte] [high_byte where high >= 0xFC]
   
2. Operand (b.16):
   - Offset 16 in range 0-252, multiple of 4
   - Use LOCAL SHORT: 0x40 + (16/4) = 0x44
   - No data part needed
   
Complete: [opcode_low] [opcode_high] [0x44]
```

**Instruction:** `w move b.4,b.8`

**Breakdown:**
```
1. Opcode: 'move' with w prefix
   
2. Operand 1 (b.4): 0x41 (LOCAL SHORT for offset 4)
3. Operand 2 (b.8): 0x42 (LOCAL SHORT for offset 8)

Complete: [opcode_low] [opcode_high] [0x41] [0x42]
```

**Instruction:** `w1 := $1000`

**Breakdown:**
```
1. Opcode: ':=' with w prefix and register 1
   
2. Operand ($1000):
   - Value 1000 > 63, can't use constant short
   - Value 1000 fits in 2 bytes (halfword)
   - Use CONSTANT HALFWORD: 0xCE + 2-byte value
   
Complete: [opcode_low] [opcode_high] [0xCE] [0xE8] [0x03]
          (0x03E8 = 1000 in little-endian)
```

### Code Generation Strategy from Disassembler

To generate valid assembly, follow this priority:

1. **For constants 0-63**: Use short constant (no data part)
2. **For local offsets 0-252 (multiples of 4)**: Use local short
3. **For record offsets 0-252 (multiples of 4)**: Use record short
4. **For registers w1-w4**: Use register mode (0xD0-0xD3)
5. **For other offsets**: Use appropriate sized full code (C1/C2/C3)
6. **For large constants**: Use appropriate sized constant mode (CD/CE/CF)

### Validation Rule

**Every generated operand must match one of these patterns exactly:**
- Short codes (0x00-0xBF): Just address code byte, no data
- Register (0xD0-0xD3): Just address code byte
- Full codes with data: Address code + 1, 2, 4, or 8 data bytes

**Never generate:**
- Address codes outside defined ranges
- Wrong data part sizes for address code
- Direct operands for non-branch/call instructions

---

**Document Version:** 1.1  
**Last Updated:** 2025-10-16  
**Additional Source:** nd500-dis.c (decode_addressing_mode function)
