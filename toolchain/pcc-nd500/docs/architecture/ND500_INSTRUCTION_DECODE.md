# ND-500/ND-5000 Instruction Decoding Guide

**Purpose:** Complete reference for decoding ND-500 machine code to assembly language  
**Audience:** Disassembler implementers, emulator developers, reverse engineers  
**Last Updated:** October 10, 2025

---

## Table of Contents

1. [Overview](#overview)
2. [Byte Order and Data Reading](#byte-order-and-data-reading)
3. [Instruction Structure](#instruction-structure)
4. [Opcode Decoding](#opcode-decoding)
5. [Register Variant Extraction](#register-variant-extraction)
6. [Operand Decoding](#operand-decoding)
7. [Addressing Mode Decoding](#addressing-mode-decoding)
8. [Data Part Reading](#data-part-reading)
9. [Building Disassembler Output](#building-disassembler-output)
10. [Lookup Table Structure](#lookup-table-structure)
11. [Complete Decoding Algorithm](#complete-decoding-algorithm)
12. [Worked Examples](#worked-examples)

---

## Overview

### What is Instruction Decoding?

**Instruction decoding** is the process of converting raw machine code bytes into human-readable assembly language. For the ND-500, this involves:

1. Reading variable-length instruction bytes
2. Identifying the opcode (instruction type)
3. Determining data type and register variants
4. Decoding operand addressing modes
5. Extracting displacement/constant values
6. Formatting the output assembly text

### Key Challenges

```mermaid
graph TD
    A[Machine Code Bytes] --> B{Variable Length?}
    B -->|1-2 bytes| C[Short Opcode]
    B -->|2 bytes| D[Long Opcode]
    C --> E{How Many Operands?}
    D --> E
    E -->|0| F[No Operands]
    E -->|1-3| G[Decode Operands]
    G --> H{Addressing Mode?}
    H -->|Short 0x00-0xBF| I[Embedded Data]
    H -->|Full 0xC0-0xFF| J[Separate Data Part]
    I --> K[Format Output]
    J --> L[Read Data Part]
    L --> K
    F --> K
    K --> M[Assembly String]
```

### Complexity Factors

| Factor | Impact |
|--------|--------|
| **Variable-length opcodes** | 1 or 2 bytes depending on value |
| **Variable operand count** | 0 to 3 operands per instruction |
| **Multiple variants** | Same mnemonic with different data types/registers |
| **Embedded vs separate data** | Address code determines data part size |
| **Little-endian byte order** | Multi-byte values read LSB first |
| **2,551 opcode variants** | Need efficient lookup structure |

---

## Byte Order and Data Reading

### Critical: ND-500 is Little-Endian

All multi-byte values in ND-500 machine code are stored **least significant byte first**.

**Example:** The value `0x1234` in memory:
```
Offset  Byte
------  ----
  0     0x34  (low byte)
  1     0x12  (high byte)
```

### Reading Multi-Byte Values

**Read 16-bit word (2 bytes):**
```c
uint16_t read_word(uint8_t *code, size_t offset) {
    return code[offset] | (code[offset + 1] << 8);
}
```

**Read 32-bit word (4 bytes):**
```c
uint32_t read_dword(uint8_t *code, size_t offset) {
    return code[offset] 
         | (code[offset + 1] << 8)
         | (code[offset + 2] << 16)
         | (code[offset + 3] << 24);
}
```

**Read signed values:**
```c
int16_t read_signed_word(uint8_t *code, size_t offset) {
    return (int16_t)read_word(code, offset);
}

int32_t read_signed_dword(uint8_t *code, size_t offset) {
    return (int32_t)read_dword(code, offset);
}
```

---

## Instruction Structure

### Overall Format

```
[Opcode 1-2 bytes] [Operand 1] [Operand 2] [Operand 3]
```

Each operand has the format:
```
[Prefix 0-1 bytes] [Address Code 0-1 bytes] [Data Part 0-8 bytes]
```

### Opcode Length Determination

```mermaid
graph TD
    A[Read first byte] --> B{Byte == 0xFC-0xFF?}
    B -->|Yes| C[Long opcode: Read 2 bytes]
    B -->|No| D[Short opcode: 1 byte only]
    C --> E[Opcode = byte0 | byte1 << 8]
    D --> F[Opcode = byte0]
    E --> G[Lookup instruction]
    F --> G
```

**Rule:** If the first byte is in range `0xFC-0xFF` (octal `0176000-0177777`), it's a 2-byte opcode.

**Reading opcodes:**
```c
uint16_t read_opcode(uint8_t *code, size_t offset, int *opcode_size) {
    uint8_t first_byte = code[offset];
    
    // Check if long opcode (0xFC-0xFF means bits 7-2 are all 1)
    if (first_byte >= 0xFC) {
        *opcode_size = 2;
        return code[offset] | (code[offset + 1] << 8);  // Little-endian!
    } else {
        *opcode_size = 1;
        return first_byte;
    }
}
```

---

## Opcode Decoding

### Opcode Ranges

| Range | Format | Example | Description |
|-------|--------|---------|-------------|
| `0x00-0xFB` | 8-bit | `0x80` = `ret` | Short instruction code |
| `0xFC00-0xFFFF` | 16-bit | `0xFC04` = `bi :=` | Long instruction code |

### Opcode Lookup Process

```mermaid
flowchart TD
    A[Read Opcode] --> B[Search lookup table]
    B --> C{Multiple matches?}
    C -->|Yes| D[Prefer lowest variant number]
    C -->|No| E[Found instruction]
    D --> E
    E --> F[Extract mnemonic]
    E --> G[Extract operand count]
    E --> H[Extract prefixes]
    F --> I[Return instruction info]
    G --> I
    H --> I
```

### Why Multiple Matches Occur

The same opcode can represent different instructions. Example:

| Opcode | Mnemonic | Variant | Reason |
|--------|----------|---------|--------|
| 0x0080 | `ret` | 0 | Return (preferred) |
| 0x0080 | `entm` | 8 | Enter subroutine (alternate) |
| 0x0080 | `entd` | 7 | Enter directory (alternate) |

**Resolution:** Always prefer the **lowest variant number** (variant 0 first, then 1, etc.).

---

## Register Variant Extraction

### How Registers are Encoded

Many instructions have register variants embedded in the opcode itself.

**Example: `:=` (assign to register)**

| Instruction | Opcode | Calculation |
|-------------|--------|-------------|
| `w1 :=` | 0x000C | Base (0x000C) + 0 |
| `w2 :=` | 0x000D | Base (0x000C) + 1 |
| `w3 :=` | 0x000E | Base (0x000C) + 2 |
| `w4 :=` | 0x000F | Base (0x000C) + 3 |

**Opcode bits 1-0 encode register number:**
- `00` = Register 1
- `01` = Register 2
- `10` = Register 3
- `11` = Register 4

### Extracting Register from Opcode

```c
// For instructions with register variants (r1-r4 in prefixes)
int get_register_variant(uint16_t opcode) {
    return (opcode & 0x0003) + 1;  // Bits 1-0, result is 1-4
}
```

**Important:** Only use this for instructions that have `r1-4` in their prefix field!

### Data Type Variants

Different data types create different opcode variants:

| Data Type | Prefix | Example Mnemonic |
|-----------|--------|------------------|
| **bi** | bi | `bi :=`, `bi move` |
| **by** | by | `by :=`, `by move` |
| **h** | h | `h :=`, `h move` |
| **w** | w | `w :=`, `w move` |
| **f** | f | `f :=`, `f move` |
| **d** | d | `d :=`, `d move` |

Each data type has its own opcode. The assembler selects which opcode based on the prefix used.

---

## Operand Decoding

### Operand Structure

Each operand consists of up to three parts:

```
[Optional Prefix] [Address Code] [Optional Data Part]
```

### Prefix Bytes

Two types of prefixes can appear before the address code:

| Prefix | Byte Value | Meaning | Usage |
|--------|------------|---------|-------|
| **ALT** | 0xC8 | Alternative addressing | Modifies next operand |
| **DESC** | 0xF0-0xF3 | Descriptor | 0xF0+register (r1-r4) |

**Detection:**
```c
bool has_alt_prefix = (byte == 0xC8);
bool has_desc_prefix = (byte >= 0xF0 && byte <= 0xF3);
int desc_register = (byte - 0xF0) + 1;  // If DESC, which register
```

### Address Code Byte

The address code byte determines the addressing mode and data part size.

**Classification by bits 7-6:**

```mermaid
graph TD
    A[Read Address Code Byte] --> B{Bits 7-6}
    B -->|00| C[Constant Short<br/>0x00-0x3F]
    B -->|01| D[Local Short<br/>0x40-0x7F]
    B -->|10| E[Record Short<br/>0x80-0xBF]
    B -->|11| F[Full Code<br/>0xC0-0xFF]
    C --> G[Value in bits 5-0<br/>No data part]
    D --> H[Displacement×4 in bits 5-0<br/>No data part]
    E --> I[Displacement×4 in bits 5-0<br/>No data part]
    F --> J[Mode in bits 5-0<br/>Has data part]
```

---

## Addressing Mode Decoding

### Complete Addressing Mode Table

From `src/as/optable.c`, the address code values for each mode and size:

| Mode | Short | :b (byte) | :h (half) | :w (word) | :d (double) |
|------|-------|-----------|-----------|-----------|-------------|
| **LOCAL** | 0x40-0x7F | 0xC1 | 0xC2 | 0xC3 | - |
| **LOCAL PI** | - | 0xD4-0xD7 | 0xD8-0xDB | 0xDC-0xDF | - |
| **LOCAL IND** | - | 0xC5 | 0xC6 | 0xC7 | - |
| **LOCAL IND PI** | - | 0xE4-0xE7 | 0xE8-0xEB | 0xEC-0xEF | - |
| **RECORD** | 0x80-0xBF | 0xC9 | 0xCA | 0xCB | - |
| **PRE-INDEXED** | - | 0xF4-0xF7 | 0xF8-0xFB | 0xFC-0xFF | - |
| **ABSOLUTE** | - | - | - | 0xC4 | - |
| **ABSOLUTE PI** | - | - | - | 0xE0-0xE3 | - |
| **CONSTANT** | 0x00-0x3F | 0xCD | 0xCE | 0xCF | 0xCC |
| **REGISTER** | - | - | - | - | 0xD0-0xD3 |
| **DESCRIPTOR** | - | - | - | - | 0xF0-0xF3 |
| **ALTERNATIVE** | - | - | - | - | 0xC8 |

### Decoding Each Mode

#### Mode 1: CONSTANT Short (0x00-0x3F)

**Format:** Value embedded in address code byte  
**Syntax:** `$value`

```c
if (addr_code >= 0x00 && addr_code <= 0x3F) {
    int value = addr_code & 0x3F;  // Bits 5-0
    sprintf(output, "$%d", value);
    return 0;  // No data part
}
```

**Example:** `0x08` → `$8`

#### Mode 2: LOCAL Short (0x40-0x7F)

**Format:** Displacement embedded, multiplied by 4  
**Syntax:** `b.displacement`

```c
if (addr_code >= 0x40 && addr_code <= 0x7F) {
    int displacement = (addr_code & 0x3F) * 4;  // Bits 5-0, ×4
    sprintf(output, "b.%d", displacement);
    return 0;  // No data part
}
```

**Example:** `0x44` → `b.16` (0x04 × 4 = 16)

#### Mode 3: RECORD Short (0x80-0xBF)

**Format:** Displacement embedded, multiplied by 4  
**Syntax:** `r.displacement` or `displacement,r`

```c
if (addr_code >= 0x80 && addr_code <= 0xBF) {
    int displacement = (addr_code & 0x3F) * 4;  // Bits 5-0, ×4
    sprintf(output, "r.%d", displacement);
    return 0;  // No data part
}
```

**Example:** `0x85` → `r.20` (0x05 × 4 = 20)

#### Mode 4: LOCAL :B/:H/:W (0xC1-0xC3)

**Format:** 1, 2, or 4-byte displacement follows  
**Syntax:** `b.N`

```c
if (addr_code == 0xC1) {  // LOCAL :B
    int8_t disp = code[offset];
    sprintf(output, "b.%d", disp);
    return 1;  // 1-byte data part
}
if (addr_code == 0xC2) {  // LOCAL :H
    int16_t disp = read_signed_word(code, offset);
    sprintf(output, "b.%d", disp);
    return 2;  // 2-byte data part
}
if (addr_code == 0xC3) {  // LOCAL :W
    int32_t disp = read_signed_dword(code, offset);
    sprintf(output, "b.%d", disp);
    return 4;  // 4-byte data part
}
```

**Example:** `0xC1 0x10` → `b.16`

#### Mode 5: LOCAL Post-Indexed (0xD4-0xDF)

**Format:** Displacement + register in bits 1-0  
**Syntax:** `b.N+` or `b.N+(rN)`

```c
if (addr_code >= 0xD4 && addr_code <= 0xDF) {
    int reg = (addr_code & 0x03) + 1;  // Bits 1-0, result 1-4
    int data_size = 0;
    
    if (addr_code >= 0xD4 && addr_code <= 0xD7) {  // :B
        int8_t disp = code[offset];
        sprintf(output, "b.%d+", disp);
        data_size = 1;
    } else if (addr_code >= 0xD8 && addr_code <= 0xDB) {  // :H
        int16_t disp = read_signed_word(code, offset);
        sprintf(output, "b.%d+", disp);
        data_size = 2;
    } else if (addr_code >= 0xDC && addr_code <= 0xDF) {  // :W
        int32_t disp = read_signed_dword(code, offset);
        sprintf(output, "b.%d+", disp);
        data_size = 4;
    }
    
    return data_size;
}
```

**Example:** `0xD4 0x14` → `b.20+` (register 1 implicit)

#### Mode 6: LOCAL Indirect (0xC5-0xC7)

**Format:** Displacement to pointer  
**Syntax:** `@b.N`

```c
if (addr_code >= 0xC5 && addr_code <= 0xC7) {
    int data_size = (addr_code == 0xC5) ? 1 :
                    (addr_code == 0xC6) ? 2 : 4;
    
    int32_t disp;
    if (data_size == 1) {
        disp = (int8_t)code[offset];
    } else if (data_size == 2) {
        disp = read_signed_word(code, offset);
    } else {
        disp = read_signed_dword(code, offset);
    }
    
    sprintf(output, "@b.%d", disp);
    return data_size;
}
```

**Example:** `0xC6 0x20 0x00` → `@b.32`

#### Mode 7: LOCAL Indirect Post-Indexed (0xE4-0xEF)

**Format:** Displacement + register  
**Syntax:** `@b.N+`

```c
if (addr_code >= 0xE4 && addr_code <= 0xEF) {
    int reg = (addr_code & 0x03) + 1;
    int data_size = 0;
    
    if (addr_code >= 0xE4 && addr_code <= 0xE7) {  // :B
        int8_t disp = code[offset];
        sprintf(output, "@b.%d+", disp);
        data_size = 1;
    } else if (addr_code >= 0xE8 && addr_code <= 0xEB) {  // :H
        int16_t disp = read_signed_word(code, offset);
        sprintf(output, "@b.%d+", disp);
        data_size = 2;
    } else if (addr_code >= 0xEC && addr_code <= 0xEF) {  // :W
        int32_t disp = read_signed_dword(code, offset);
        sprintf(output, "@b.%d+", disp);
        data_size = 4;
    }
    
    return data_size;
}
```

#### Mode 8: RECORD (0xC9-0xCB)

**Format:** Record offset  
**Syntax:** `r.N` or `N,r`

```c
if (addr_code >= 0xC9 && addr_code <= 0xCB) {
    int data_size = (addr_code == 0xC9) ? 1 :
                    (addr_code == 0xCA) ? 2 : 4;
    
    int32_t offset_val;
    if (data_size == 1) {
        offset_val = (int8_t)code[offset];
    } else if (data_size == 2) {
        offset_val = read_signed_word(code, offset);
    } else {
        offset_val = read_signed_dword(code, offset);
    }
    
    sprintf(output, "r.%d", offset_val);
    return data_size;
}
```

#### Mode 9: Pre-Indexed (0xF4-0xFF, excluding 0xFC-0xFF range)

**Format:** Register with displacement  
**Syntax:** `rN.(disp)`

```c
if ((addr_code >= 0xF4 && addr_code <= 0xFB)) {
    int reg = (addr_code & 0x03) + 1;
    int data_size = 0;
    
    if (addr_code >= 0xF4 && addr_code <= 0xF7) {  // :B
        int8_t disp = code[offset];
        sprintf(output, "r%d.(%d)", reg, disp);
        data_size = 1;
    } else if (addr_code >= 0xF8 && addr_code <= 0xFB) {  // :H
        int16_t disp = read_signed_word(code, offset);
        sprintf(output, "r%d.(%d)", reg, disp);
        data_size = 2;
    }
    
    return data_size;
}

// Note: 0xFC-0xFF are handled separately as word pre-indexed
if (addr_code >= 0xFC && addr_code <= 0xFF) {  // :W
    int reg = (addr_code & 0x03) + 1;
    int32_t disp = read_signed_dword(code, offset);
    sprintf(output, "r%d.(%d)", reg, disp);
    return 4;
}
```

#### Mode 10: ABSOLUTE (0xC4)

**Format:** 32-bit absolute address  
**Syntax:** `$address`

```c
if (addr_code == 0xC4) {
    uint32_t addr = read_dword(code, offset);
    sprintf(output, "$0x%08X", addr);
    return 4;  // 4-byte data part
}
```

#### Mode 11: ABSOLUTE Post-Indexed (0xE0-0xE3)

**Format:** 32-bit address + register  
**Syntax:** `$address+`

```c
if (addr_code >= 0xE0 && addr_code <= 0xE3) {
    int reg = (addr_code & 0x03) + 1;
    uint32_t addr = read_dword(code, offset);
    sprintf(output, "$0x%08X+", addr);
    return 4;  // 4-byte data part
}
```

#### Mode 12: CONSTANT (0xCD-0xCF, 0xCC)

**Format:** Immediate value of various sizes  
**Syntax:** `$value`

```c
if (addr_code == 0xCD) {  // CONSTANT :B
    uint8_t val = code[offset];
    sprintf(output, "$%u", val);
    return 1;
}
if (addr_code == 0xCE) {  // CONSTANT :H
    uint16_t val = read_word(code, offset);
    sprintf(output, "$%u", val);
    return 2;
}
if (addr_code == 0xCF) {  // CONSTANT :W
    uint32_t val = read_dword(code, offset);
    sprintf(output, "$%u", val);
    return 4;
}
if (addr_code == 0xCC) {  // CONSTANT :D
    // Read 8 bytes for double
    sprintf(output, "$<double>");  // Format as needed
    return 8;
}
```

#### Mode 13: REGISTER (0xD0-0xD3)

**Format:** Register number in bits 1-0  
**Syntax:** `r1`, `r2`, `r3`, `r4`

```c
if (addr_code >= 0xD0 && addr_code <= 0xD3) {
    int reg = (addr_code & 0x03) + 1;
    sprintf(output, "r%d", reg);
    return 0;  // No data part
}
```

### Unknown Address Codes

For any unrecognized address code, display a warning:

```c
sprintf(output, "[UNKNOWN:0x%02X]", addr_code);
return 0;  // Assume no data part, may cause misalignment
```

---

## Data Part Reading

### Data Part Size Determination

```mermaid
graph TD
    A[Address Code] --> B{Range?}
    B -->|0x00-0xBF| C[No data part<br/>Size = 0]
    B -->|0xC1,C5,C9<br/>D4-D7,E4-E7<br/>F4-F7| D[Byte data<br/>Size = 1]
    B -->|0xC2,C6,CA<br/>D8-DB,E8-EB<br/>F8-FB| E[Halfword data<br/>Size = 2]
    B -->|0xC3,C4,C7<br/>CB,CF<br/>DC-DF,E0-E3<br/>EC-EF,FC-FF| F[Word data<br/>Size = 4]
    B -->|0xCC| G[Double data<br/>Size = 8]
    B -->|0xC8,D0-D3<br/>F0-F3| H[No data part<br/>Size = 0]
```

### Data Part Size Function

```c
int get_data_part_size(uint8_t addr_code) {
    // Short codes: no data part
    if (addr_code < 0xC0) return 0;
    
    // Special codes: no data part
    if (addr_code == 0xC8) return 0;  // ALTERNATIVE
    if (addr_code >= 0xD0 && addr_code <= 0xD3) return 0;  // REGISTER
    if (addr_code >= 0xF0 && addr_code <= 0xF3) return 0;  // DESCRIPTOR
    
    // Byte modes
    if (addr_code == 0xC1 || addr_code == 0xC5 || addr_code == 0xC9 ||
        addr_code == 0xCD ||
        (addr_code >= 0xD4 && addr_code <= 0xD7) ||
        (addr_code >= 0xE4 && addr_code <= 0xE7) ||
        (addr_code >= 0xF4 && addr_code <= 0xF7)) {
        return 1;
    }
    
    // Halfword modes
    if (addr_code == 0xC2 || addr_code == 0xC6 || addr_code == 0xCA ||
        addr_code == 0xCE ||
        (addr_code >= 0xD8 && addr_code <= 0xDB) ||
        (addr_code >= 0xE8 && addr_code <= 0xEB) ||
        (addr_code >= 0xF8 && addr_code <= 0xFB)) {
        return 2;
    }
    
    // Double mode
    if (addr_code == 0xCC) return 8;
    
    // Word modes (everything else in 0xC0-0xFF range)
    return 4;
}
```

### Reading Data Parts

```c
int32_t read_data_part(uint8_t *code, size_t offset, int size) {
    switch (size) {
        case 0: return 0;
        case 1: return (int8_t)code[offset];
        case 2: return read_signed_word(code, offset);
        case 4: return read_signed_dword(code, offset);
        case 8: 
            // For double, might need special handling
            return 0;  // Placeholder
        default: return 0;
    }
}
```

---

## Building Disassembler Output

### Output Format

Standard ND-500 assembly format:
```
[prefix] mnemonic operand1,operand2,operand3
```

**Examples:**
```asm
ret                    # No operands
w1 := b.20             # Single operand with data type prefix
w move $8,b.16         # Two operands
add3 r1,r2,r3          # Three operands
```

### Construction Algorithm

```mermaid
flowchart TD
    A[Start] --> B[Get instruction info from lookup]
    B --> C[Start output with mnemonic]
    C --> D{Has data type prefix?}
    D -->|Yes| E[Prepend prefix: 'w move']
    D -->|No| F[Just mnemonic: 'ret']
    E --> G{Has register variant?}
    F --> G
    G -->|Yes| H[Append register: 'w1 :=']
    G -->|No| I[Continue]
    H --> I
    I --> J{Operand count?}
    J -->|0| K[Done]
    J -->|1+| L[Decode first operand]
    L --> M[Append to output]
    M --> N{More operands?}
    N -->|Yes| O[Append comma]
    O --> L
    N -->|No| K
    K --> P[Return assembly string]
```

### Formatting Rules

**1. Data type prefix placement:**
- Goes before mnemonic: `w move`, `by +`, `f sin`
- Exception: Register variants go after prefix: `w1 :=`, `f2 +`

**2. Register variant formatting:**
- Numeric suffix: `w1`, `w2`, `w3`, `w4`
- Or register name: `r1`, `r2`, `r3`, `r4`

**3. Operand separator:**
- Use comma: `move $8,b.16`
- Space after comma: `add3 r1, r2, r3` (optional)

**4. Addressing mode syntax:**
- Constant: `$8` (decimal) or `$0x08` (hex)
- Local: `b.16`
- Register: `r1`
- Indirect: `@b.20`
- Post-indexed: `b.20+`
- Pre-indexed: `r1.(20)`

---

## Lookup Table Structure

### Building from ND500_OPCODE_REFERENCE.md

The `ND500_OPCODE_REFERENCE.md` file contains all 2,551 opcode variants in this format:

```
| Opcode (Hex) | Opcode (Octal) | Mnemonic | Prefixes | Operands | Variant |
|--------------|----------------|----------|----------|----------|---------|
| 0x000C | 000014B | `:=` | bi,by,h,w,f,d,r1-4 | 1 | 3 |
```

### Data Structure Design

**C structure for lookup table:**

```c
typedef struct {
    uint16_t opcode;        // Opcode value (e.g., 0x000C)
    char mnemonic[16];      // Instruction name (e.g., ":=")
    char prefixes[32];      // Data type and register info (e.g., "bi,by,h,w,f,d,r1-4")
    uint8_t operand_count;  // Number of operands (0-4)
    uint8_t variant;        // Variant number for disambiguation
} nd500_instruction_t;
```

**Example entries:**
```c
nd500_instruction_t instruction_table[] = {
    { 0xFC04, ":=",    "bi,by,h,w,f,d,r1-4", 1, 0 },
    { 0x0004, ":=",    "bi,by,h,w,f,d,r1-4", 1, 1 },
    { 0x0008, ":=",    "bi,by,h,w,f,d,r1-4", 1, 2 },
    { 0x000C, ":=",    "bi,by,h,w,f,d,r1-4", 1, 3 },  // w1 :=
    { 0x000D, ":=",    "bi,by,h,w,f,d,r1-4", 1, 3 },  // w2 :=
    { 0x000E, ":=",    "bi,by,h,w,f,d,r1-4", 1, 3 },  // w3 :=
    { 0x000F, ":=",    "bi,by,h,w,f,d,r1-4", 1, 3 },  // w4 :=
    { 0x0080, "ret",   "none",                0, 0 },
    { 0x001A, "move",  "bi,by,h,w,f,d",       2, 3 },  // w move
    // ... 2,551 total entries
};
```

### Lookup Function

```c
nd500_instruction_t* lookup_instruction(uint16_t opcode) {
    nd500_instruction_t *best_match = NULL;
    int best_variant = 999;
    
    // Search for opcode
    for (int i = 0; i < INSTRUCTION_COUNT; i++) {
        if (instruction_table[i].opcode == opcode) {
            // Prefer lower variant numbers
            if (instruction_table[i].variant < best_variant) {
                best_match = &instruction_table[i];
                best_variant = instruction_table[i].variant;
            }
        }
    }
    
    return best_match;
}
```

### Determining Data Type from Variant

The variant number often corresponds to data type:

| Variant | Data Type | Prefix |
|---------|-----------|--------|
| 0 | bi (binary) | `bi` |
| 1 | by (byte) | `by` |
| 2 | h (halfword) | `h` |
| 3 | w (word) | `w` |
| 4 | f (float) | `f` |
| 5 | d (double) | `d` |
| 6+ | Register variants or other | varies |

**Mapping variant to prefix:**
```c
const char* get_prefix_from_variant(int variant, const char *prefix_list) {
    if (strstr(prefix_list, "r1-4") != NULL) {
        // Has register variants
        // Variant determines both data type and register
        // More complex mapping needed
        return "";  // Determined by opcode bits
    }
    
    if (strstr(prefix_list, "bi") && variant == 0) return "bi";
    if (strstr(prefix_list, "by") && variant == 1) return "by";
    if (strstr(prefix_list, "h") && variant == 2) return "h";
    if (strstr(prefix_list, "w") && variant == 3) return "w";
    if (strstr(prefix_list, "f") && variant == 4) return "f";
    if (strstr(prefix_list, "d") && variant == 5) return "d";
    
    return "";  // No prefix
}
```

### Enhanced Lookup Table with Metadata

For more accurate decoding, include additional metadata:

```c
typedef struct {
    uint16_t opcode;
    char mnemonic[16];
    uint8_t operand_count;
    uint8_t variant;
    
    // Enhanced metadata
    uint8_t has_register_variant;  // 1 if r1-4 in prefixes
    uint8_t data_type;              // 0=none, 1=bi, 2=by, 3=h, 4=w, 5=f, 6=d
    char prefix_str[8];             // Pre-computed: "w", "by", "f2", etc.
} nd500_instruction_ex_t;
```

---

## Complete Decoding Algorithm

### High-Level Process

```mermaid
flowchart TD
    A[Start: offset = 0] --> B[Read opcode 1-2 bytes]
    B --> C[Lookup instruction in table]
    C --> D{Found?}
    D -->|No| E[Output: ???]
    D -->|Yes| F[Get operand count]
    E --> Z[Done]
    F --> G[Build mnemonic with prefix]
    G --> H[offset += opcode_size]
    H --> I{operand_count > 0?}
    I -->|No| Z
    I -->|Yes| J[For each operand]
    J --> K[Check for prefix byte ALT/DESC]
    K --> L[Read address code byte]
    L --> M[Decode addressing mode]
    M --> N[Get data part size]
    N --> O[Read data part if needed]
    O --> P[Format operand string]
    P --> Q[Append to output]
    Q --> R[offset += 1 + data_size]
    R --> S{More operands?}
    S -->|Yes| J
    S -->|No| Z
    Z[Return assembly string]
```

### Detailed Pseudocode

```python
def disassemble_instruction(code, start_offset):
    offset = start_offset
    
    # Step 1: Read opcode
    first_byte = code[offset]
    if first_byte >= 0xFC:
        # Long opcode (2 bytes, little-endian)
        opcode = code[offset] | (code[offset + 1] << 8)
        offset += 2
    else:
        # Short opcode (1 byte)
        opcode = first_byte
        offset += 1
    
    # Step 2: Lookup instruction
    instr = lookup_instruction(opcode)
    if instr is None:
        return "???"
    
    # Step 3: Build mnemonic with prefix/register
    mnemonic = build_mnemonic(instr, opcode)
    
    # Step 4: Decode operands
    operands = []
    for i in range(instr.operand_count):
        # Check for prefix bytes
        prefix = ""
        while True:
            byte = code[offset]
            if byte == 0xC8:  # ALT prefix
                prefix += "ALT "
                offset += 1
            elif byte >= 0xF0 and byte <= 0xF3:  # DESC prefix
                reg = (byte & 0x03) + 1
                prefix += f"DESC(r{reg}) "
                offset += 1
            else:
                break  # Not a prefix
        
        # Read address code
        addr_code = code[offset]
        offset += 1
        
        # Decode addressing mode
        operand_str, data_size = decode_addressing_mode(addr_code, code, offset)
        offset += data_size
        
        # Add prefix if any
        if prefix:
            operand_str = prefix + operand_str
        
        operands.append(operand_str)
    
    # Step 5: Format output
    if len(operands) == 0:
        return mnemonic
    else:
        return f"{mnemonic} {','.join(operands)}"
```

### Building the Mnemonic String

```python
def build_mnemonic(instr, opcode):
    # Start with base mnemonic
    result = instr.mnemonic
    
    # Check if has register variant (r1-4)
    if "r1-4" in instr.prefixes or "r1-r4" in instr.prefixes:
        # Extract register from opcode bits 1-0
        reg_num = (opcode & 0x03) + 1
        
        # Check if has data type prefix
        data_type = get_data_type_from_variant(instr.variant)
        if data_type:
            result = f"{data_type}{reg_num} {result}"
        else:
            result = f"r{reg_num} {result}"
    else:
        # Just data type prefix (no register)
        data_type = get_data_type_from_variant(instr.variant)
        if data_type:
            result = f"{data_type} {result}"
    
    return result

def get_data_type_from_variant(variant):
    types = ["bi", "by", "h", "w", "f", "d"]
    if variant < len(types):
        return types[variant]
    return ""
```

---


## Worked Examples

### Example 1: `ret` (Simple, No Operands)

**Machine code:** `80`

**Decoding process:**

```mermaid
flowchart TD
    A[Byte: 0x80] --> B{0x80 >= 0xFC?}
    B -->|No| C[Short opcode<br/>opcode = 0x80]
    C --> D[Lookup 0x80]
    D --> E[Found: ret, variant 0]
    E --> F[Operands: 0]
    F --> G[Output: 'ret']
```

**Step-by-step:**
1. Read byte at offset 0: `0x80`
2. Not >= 0xFC, so 1-byte opcode
3. Opcode = `0x0080`
4. Lookup finds: mnemonic=`ret`, prefixes=`none`, operands=0, variant=0
5. No prefix, no register, no operands
6. Output: **`ret`**
7. Instruction length: 1 byte

### Example 2: `w move $8,b.16` (Two Operands)

**Machine code:** `1A 08 C1 10`

**Step-by-step decoding:**

1. **Read opcode:** `0x1A` (1 byte, since 0x1A < 0xFC)
2. **Lookup 0x001A:** mnemonic=`move`, prefixes=`D_BI + D_BY + D_H + D_W + D_F + D_D`, operands=2, variant=3
3. **Variant 3 = 'w'** (0=bi, 1=by, 2=h, 3=w)
4. **Mnemonic:** `w move`
5. **Operand 1:**
   - Read addr_code: `0x08`
   - Bits 7-6 = `00` → Constant short (0x00-0x3F)
   - Value = bits 5-0 = `0x08` = 8
   - Output: `$8`, data size=0
6. **Operand 2:**
   - Read addr_code: `0xC1` (LOCAL :B)
   - Read data part: `0x10` = 16 decimal
   - Output: `b.16`, data size=1
7. **Final:** `w move $8,b.16`
8. **Total length:** 1 (opcode) + 1 (addr1) + 0 (data1) + 1 (addr2) + 1 (data2) = **4 bytes**

**Key insight:** Constant values ≤ 63 use short format (embedded in address code), saving bytes.

### Example 3: `w1 := b.20` (Register Variant)

**Machine code:** `0C C1 14`

**Step-by-step decoding:**

1. **Read opcode:** `0x0C` (1 byte)
2. **Lookup 0x000C:** mnemonic=`:=`, prefixes=`D_BI + D_BY + D_H + D_W + D_F + D_D + R_N`, operands=1, variant=3
3. **Has register variant (R_N):** bits 1-0 of opcode = `00` → register 1
4. **Variant 3 = 'w'** (word)
5. **Mnemonic:** `w1 :=`
6. **Operand 1:**
   - Read addr_code: `0xC1` (LOCAL :B)
   - Read data part: `0x14` = 20 decimal
   - Output: `b.20`, data size=1
7. **Final:** `w1 := b.20`
8. **Total length:** 1 (opcode) + 1 (addr) + 1 (data) = **3 bytes**

**Note:** Displacement 20 fits in 1 byte, so LOCAL :B (0xC1) is used instead of LOCAL :H (0xC2).

### Example 4: `w1 + b.24` (Arithmetic)

**Machine code:** `54 C1 18`

**Step-by-step decoding:**

1. **Read opcode:** `0x54` (1 byte)
2. **Lookup 0x0054:** mnemonic=`+`, prefixes=`D_BY + D_H + D_W + D_F + D_D + R_N`, operands=1, variant=2
3. **Has register variant (R_N):** bits 1-0 of opcode = `00` → register 1
4. **Variant 2 = 'w'** (0=by, 1=h, 2=w for this instruction)
5. **Mnemonic:** `w1 +`
6. **Operand 1:**
   - Read addr_code: `0xC1` (LOCAL :B)
   - Read data part: `0x18` = 24 decimal
   - Output: `b.24`, data size=1
7. **Final:** `w1 + b.24`
8. **Total length:** 1 (opcode) + 1 (addr) + 1 (data) = **3 bytes**

**Important:** Opcode 0x0034 is `comp`, not `+`. The correct opcode for `w1 +` (variant 2) is 0x0054.

### Example 5: Complex with Multiple Modes

**Instruction:** `w move @b.100,r2`

**Machine code:** `1A C6 64 00 D1`

**Decoding:**

1. **Opcode:** `0x1A` = `move`, variant 3 (w)
2. **Mnemonic:** `w move`
3. **Operand 1:**
   - addr_code: `0xC6` = LOCAL INDIRECT :H
   - data: `0x0064` = 100
   - Output: `@b.100`
4. **Operand 2:**
   - addr_code: `0xD1` = REGISTER
   - bits 1-0 = 01 → register 2
   - Output: `r2`
5. **Final:** `w move @b.100,r2`
6. **Length:** 1 + 1 + 2 + 1 = **5 bytes**

---

## Handling Edge Cases

### Multiple Instructions with Same Opcode

When lookup returns multiple matches, use **lowest variant number**.

**Example:** Opcode `0x0080`

| Variant | Mnemonic | Selection |
|---------|----------|-----------|
| 0 | `ret` | ✅ **Choose this** (variant 0) |
| 7 | `entd` | ❌ Variant too high |
| 8 | `entm` | ❌ Variant too high |

### Data Type Ambiguity

Some instructions don't have data type prefixes, but variants still exist for different behaviors.

**Solution:** Check the `prefixes` field:
- If contains data types: use variant to select data type
- If `none`: variants represent different behaviors, use mnemonic as-is

### Register Encoding in Operands

Some addressing modes encode register in the address code byte (bits 1-0):
- Post-indexed modes: 0xD4-0xD7, 0xD8-0xDB, 0xDC-0xDF
- Absolute PI: 0xE0-0xE3
- Local indirect PI: 0xE4-0xE7, 0xE8-0xEB, 0xEC-0xEF
- Pre-indexed: 0xF4-0xF7, 0xF8-0xFB, 0xFC-0xFF
- Register mode: 0xD0-0xD3

**Always extract:** `register = (addr_code & 0x03) + 1`

### Alignment and Boundaries

ND-500 instructions are **not** required to be aligned. They can start at any byte offset.

**Important:** Track byte offset carefully, not word offset.

---

## Complete Decoding Implementation

### Master Disassembler Function

```c
typedef struct {
    char assembly[256];
    size_t length;
    bool valid;
} disasm_result_t;

disasm_result_t disassemble_nd500(uint8_t *code, size_t code_size, 
                                  size_t start_offset) {
    disasm_result_t result = {0};
    size_t offset = start_offset;
    
    // === STEP 1: READ OPCODE ===
    if (offset >= code_size) {
        strcpy(result.assembly, "???");
        result.length = 0;
        result.valid = false;
        return result;
    }
    
    uint16_t opcode;
    uint8_t first_byte = code[offset];
    
    if (first_byte >= 0xFC) {
        // Long opcode (2 bytes)
        if (offset + 1 >= code_size) {
            strcpy(result.assembly, "???");
            result.length = 1;
            result.valid = false;
            return result;
        }
        opcode = code[offset] | (code[offset + 1] << 8);
        offset += 2;
    } else {
        // Short opcode (1 byte)
        opcode = first_byte;
        offset += 1;
    }
    
    // === STEP 2: LOOKUP INSTRUCTION ===
    const nd500_instruction_t *instr = lookup_instruction(opcode);
    if (!instr) {
        sprintf(result.assembly, "??? ; opcode 0x%04X", opcode);
        result.length = offset - start_offset;
        result.valid = false;
        return result;
    }
    
    // === STEP 3: BUILD MNEMONIC ===
    char mnemonic[64] = "";
    build_mnemonic_string(mnemonic, sizeof(mnemonic), instr, opcode);
    
    // === STEP 4: DECODE OPERANDS ===
    char operands[3][64] = {""};
    int operand_count = instr->operand_count;
    
    for (int i = 0; i < operand_count; i++) {
        if (offset >= code_size) {
            strcpy(result.assembly, mnemonic);
            strcat(result.assembly, " [TRUNCATED]");
            result.length = offset - start_offset;
            result.valid = false;
            return result;
        }
        
        // Handle prefix bytes
        char prefix[32] = "";
        while (offset < code_size) {
            uint8_t byte = code[offset];
            if (byte == 0xC8) {  // ALT
                strcat(prefix, "ALT ");
                offset++;
            } else if (byte >= 0xF0 && byte <= 0xF3) {  // DESC
                char desc[16];
                sprintf(desc, "DESC(r%d) ", (byte & 0x03) + 1);
                strcat(prefix, desc);
                offset++;
            } else {
                break;
            }
        }
        
        // Read address code
        if (offset >= code_size) break;
        uint8_t addr_code = code[offset];
        offset++;
        
        // Decode mode and get data size
        char operand_str[64];
        int data_size = decode_addressing_mode(addr_code, code, offset, operand_str);
        
        // Check if we have enough bytes
        if (offset + data_size > code_size) {
            sprintf(operands[i], "[INCOMPLETE]");
            break;
        }
        
        offset += data_size;
        
        // Combine prefix and operand
        sprintf(operands[i], "%s%s", prefix, operand_str);
    }
    
    // === STEP 5: FORMAT OUTPUT ===
    format_disassembly(result.assembly, sizeof(result.assembly),
                      mnemonic, operands, operand_count);
    
    result.length = offset - start_offset;
    result.valid = true;
    return result;
}
```

### Building Mnemonic with Prefix

```c
void build_mnemonic_string(char *output, size_t size,
                          const nd500_instruction_t *instr,
                          uint16_t opcode) {
    // Determine if instruction has register variant
    bool has_reg_variant = (strstr(instr->prefixes, "r1-4") != NULL);
    
    // Get data type prefix
    const char *data_type = get_data_type_for_variant(instr);
    
    if (has_reg_variant) {
        // Extract register from opcode bits 1-0
        int reg = (opcode & 0x03) + 1;
        
        if (data_type[0]) {
            // Has both data type and register: "w1 :="
            snprintf(output, size, "%s%d %s", data_type, reg, instr->mnemonic);
        } else {
            // Just register: "r1 move"
            snprintf(output, size, "r%d %s", reg, instr->mnemonic);
        }
    } else {
        // No register variant
        if (data_type[0]) {
            // Just data type: "w move"
            snprintf(output, size, "%s %s", data_type, instr->mnemonic);
        } else {
            // Plain mnemonic: "ret"
            snprintf(output, size, "%s", instr->mnemonic);
        }
    }
}

const char* get_data_type_for_variant(const nd500_instruction_t *instr) {
    // Simple mapping for common cases
    static const char *types[] = {"bi", "by", "h", "w", "f", "d"};
    
    // Parse prefixes to see what types are available
    bool has_bi = strstr(instr->prefixes, "bi") != NULL;
    bool has_by = strstr(instr->prefixes, "by") != NULL;
    bool has_h = strstr(instr->prefixes, "h") != NULL;
    bool has_w = strstr(instr->prefixes, "w") != NULL;
    bool has_f = strstr(instr->prefixes, "f") != NULL;
    bool has_d = strstr(instr->prefixes, "d") != NULL;
    bool has_reg = strstr(instr->prefixes, "r1-4") != NULL;
    
    // Count data types
    int type_count = has_bi + has_by + has_h + has_w + has_f + has_d;
    
    if (type_count == 0) return "";  // No data type
    
    // Variant maps to data type
    int variant = instr->variant;
    
    // If has register variants, each data type has 4 variants (r1-r4)
    if (has_reg) {
        // Variant = data_type_index * 4 + register_index
        // But we only care about data type here
        // This is simplified; actual mapping may vary
        variant = variant / 4;
    }
    
    // Map variant to available data type
    int type_index = 0;
    if (has_bi && variant == type_index++) return "bi";
    if (has_by && variant == type_index++) return "by";
    if (has_h && variant == type_index++) return "h";
    if (has_w && variant == type_index++) return "w";
    if (has_f && variant == type_index++) return "f";
    if (has_d && variant == type_index++) return "d";
    
    return "";
}
```

---

## Summary

### Decoding Checklist

- [ ] Read opcode (1 or 2 bytes, check first byte >= 0xFC)
- [ ] Read little-endian (LSB first)
- [ ] Lookup in instruction table
- [ ] Handle multiple matches (prefer lowest variant)
- [ ] Extract register from opcode bits 1-0 (if applicable)
- [ ] Determine data type from variant number
- [ ] Build mnemonic string with prefix and register
- [ ] For each operand:
  - [ ] Check for ALT/DESC prefix bytes
  - [ ] Read address code byte
  - [ ] Classify by bits 7-6
  - [ ] Decode addressing mode
  - [ ] Determine data part size
  - [ ] Read data part (little-endian)
  - [ ] Format operand string
- [ ] Combine mnemonic and operands with proper syntax
- [ ] Track total instruction length

### Key Points to Remember

1. **Byte order:** Always little-endian (LSB first)
2. **Opcode size:** Check if first byte >= 0xFC for 2-byte opcode
3. **Variant selection:** Prefer lowest variant number
4. **Register extraction:** From opcode bits 1-0 when `r1-4` in prefixes
5. **Address code bits 7-6:** Determine short vs full mode
6. **Data part size:** Determined by specific address code value
7. **Operand order:** Read left-to-right as they appear in assembly
8. **Unknown codes:** Display `[UNKNOWN:0xXX]` for debugging

### Testing Your Decoder

Test with these verified instructions (tested with actual implementation):

| Assembly | Machine Code (hex) | Length | Notes |
|----------|-------------------|--------|-------|
| `ret` | `80` | 1 byte | Simple, no operands |
| `w move $8,b.16` | `1A 08 C1 10` | 4 bytes | Constant short + LOCAL :B |
| `w1 := b.20` | `0C C1 14` | 3 bytes | Register variant + LOCAL :B |
| `w1 + b.24` | `54 C1 18` | 3 bytes | Opcode 0x54, not 0x34! |
| `w1 := r2` | `0C D1` | 2 bytes | Register addressing mode |
| `w move @b.50,b.60` | `1A C5 32 C1 3C` | 5 bytes | LOCAL IND + LOCAL :B |
| `w move $100,b.200` | `1A CF 64 00 00 00 C3 C8 00 00 00` | 11 bytes | CONSTANT :W + LOCAL :W |

**All test cases above have been verified with the working nd500-dis implementation.**

---

## See Also

- **ND500_COMPLETE_REFERENCE.md** - Architecture and instruction format
- **ND500_OPCODE_REFERENCE.md** - Complete opcode table (2,551 entries)
- **tools/nd500-dis.c** - Reference disassembler implementation

---

