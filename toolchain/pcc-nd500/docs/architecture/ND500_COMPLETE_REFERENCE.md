# ND-500/ND-5000 Complete Architecture Reference

**Source:** ND-500 Reference Manual + NDIX-C Assembler source code  
**Date:** October 10, 2025  
**Files Analyzed:** Official Reference Manual, instrtab.h, codetab.h, oprndtab.h, optable.c, instrs.c, pass2.c

---

## 📊 Quick Facts

- **Total Instructions:** 241 mnemonics
- **Addressing Modes:** 13 types
- **Data Type Prefixes:** 6 (bi, by, h, w, f, d)
- **Registers:** 4 integer accumulators (I1-I4), 4 float accumulators (A1-A4), addressing registers (P, L, B, R)
- **Instruction Encoding:** Variable length (1-5 words/bytes)

---

## 🔢 Register Architecture

**Source:** Reference Manual Chapter 2

### Integer Accumulators (32-bit)

| Physical Register | Purpose |
|-------------------|---------|
| **I1** | Integer accumulator/index register 1 |
| **I2** | Integer accumulator/index register 2 |
| **I3** | Integer accumulator/index register 3 |
| **I4** | Integer accumulator/index register 4 |

**Register Naming by Data Type:**

The I1-I4 registers have different names in assembly depending on the operation data type:

| Data Type | Register 1 | Register 2 | Register 3 | Register 4 | Size | Physical |
|-----------|------------|------------|------------|------------|------|----------|
| Bit field | **BI1** | **BI2** | **BI3** | **BI4** | 1-32 bits | I1-I4 |
| Byte | **BY1** | **BY2** | **BY3** | **BY4** | 8 bits | I1-I4 |
| Halfword | **H1** | **H2** | **H3** | **H4** | 16 bits | I1-I4 |
| Word | **W1** | **W2** | **W3** | **W4** | 32 bits | I1-I4 |

**Example:**
```asm
W1 := b.20      # Load I1 as word (32-bit) from local offset 20
H1 + $5         # Add to I1 as halfword (16-bit)
BY1 := W2       # Move I2 to I1 as byte (8-bit)
```

### Floating-Point Accumulators (32/64-bit)

| Accumulator (32-bit) | Extension (32-bit) | Single (32-bit) | Double (64-bit) |
|----------------------|--------------------|-----------------|-----------------|
| **A1** | **E1** | **F1** | **D1** (A1+E1) |
| **A2** | **E2** | **F2** | **D2** (A2+E2) |
| **A3** | **E3** | **F3** | **D3** (A3+E3) |
| **A4** | **E4** | **F4** | **D4** (A4+E4) |

**Usage:**
- **Fn** (F1-F4): Single-precision float (uses A1-A4)
- **Dn** (D1-D4): Double-precision float (uses A1-A4 + E1-E4 as pair)

### Addressing Registers (32-bit)

| Register | Name | Purpose |
|----------|------|---------|
| **P** | Program Counter | Current instruction address |
| **L** | Link | Subroutine return address |
| **B** | Base | Local variable frame pointer |
| **R** | Record | Record/structure base pointer |

### Special Registers (32-bit)

| Register | Purpose |
|----------|---------|
| **TOS** | Top Of Stack - stack overflow detection |
| **LL** | Low Limit - memory access lower bound |
| **HL** | High Limit - memory access upper bound |
| **THA** | Trap Handler Address - exception handler entry |

### Status and Trap Enable Registers (64-bit pairs)

| Register | Lower 32-bit | Upper 32-bit | Purpose |
|----------|--------------|--------------|---------|
| **ST** | ST1 | ST2 | Status register (condition codes) |
| **OTE** | OTE1 | OTE2 | Own Trap Enable |
| **CTE** | CTE1 | CTE2 | Child Trap Enable |
| **MTE** | MTE1 | MTE2 | Mother Trap Enable |
| **TEMM** | TEMM1 | TEMM2 | Trap Enable Modification Mask |

### Register Encoding in Instructions

**From Reference Manual:**
> "The two lower bits of the instruction code specify the register number"

**Instruction code bits 1-0:**
- 00 = Register 1 (I1/A1)
- 01 = Register 2 (I2/A2)
- 10 = Register 3 (I3/A3)
- 11 = Register 4 (I4/A4)

**Example opcodes:**
- 0x000C = `W1 :=` (load word to I1)
- 0x000D = `W2 :=` (load word to I2)
- 0x000E = `W3 :=` (load word to I3)
- 0x000F = `W4 :=` (load word to I4)

**Address code register encoding (bits 1-0):**
- For modes like 0xD4+y (local post-indexed):
  - 0xD4 = R1, 0xD5 = R2, 0xD6 = R3, 0xD7 = R4

---

## 🎯 Instruction Format

**Source:** Reference Manual Chapter 8 + Assembler source code

### Overall Structure (Reference Manual)

```
[Instruction Code 1-2 bytes] [Operand Specifier] [Operand Specifier] ...
```

Each instruction consists of:
1. **Instruction Code** (1-2 bytes)
2. **Zero or more Operand Specifiers** (1-9 bytes each)

### Operand Specifier Format (Reference Manual §8.2)

```
[Prefix(es) 0-2B] [Address Code 0-1B] [Data Part 0-8B]
```

**Components:**
- **Prefix**: Optional (ALT=0xC8, DESC=0xF0+reg)
- **Address Code**: Encodes addressing mode and data size
- **Data Part**: Displacement, address, or constant value

### Instruction Code Formats (Reference Manual §9)

The ND-500 has **four instruction code formats:**

#### 1. Short Instruction Code (8-bit)
- **Size:** 1 byte
- **Format:** Bits 7-0 contain instruction code
- **Range:** 0x00-0xFF
- **Example:** `RET` = 0x80

#### 2. Short Register Instruction Code (8-bit)
- **Size:** 1 byte
- **Format:** Bits 7-3 = instruction, bits 2-0 = register number
- **Example:** `W1 :=` uses register in opcode

#### 3. Long Instruction Code (16-bit)
- **Size:** 2 bytes
- **Format:** Bits 15-12 = "1111" (0xF prefix), bits 11-0 = instruction
- **Range:** 0xF000-0xFFFF (octal 170000-177777)
- **Example:** `BI1 :=` = 0xFC04

#### 4. Long Register Instruction Code (16-bit)
- **Size:** 2 bytes
- **Format:** Bits 15-12 = "1111", bits 11-3 = instruction, bits 2-0 = register
- **Range:** 0xF000-0xFFFF
- **Example:** Register variant in long opcode

### Opcode Encoding (Assembler: `instrs.c:135-141`)

```c
code.val = *(instr.instr->codes + codevarnr);
if (instr.instr->prefixes & R_N) 
    code.val += instr.rn - 1;  // Add register number to bits 1-0
```

**Opcode = Base Code + Register Variant**

### Address Code Byte Decoding (Reference Manual §8.2.1)

**Critical:** The leftmost 2 bits determine the format:

**Bits 7-6 of address code byte:**
- **00** (0x00-0x3F): Constant short - 6-bit value embedded in bits 5-0
- **01** (0x40-0x7F): Local short - 6-bit displacement×4 in bits 5-0
- **10** (0x80-0xBF): Record short - 6-bit displacement×4 in bits 5-0
- **11** (0xC0-0xFF): Full address code - bits 5-0 encode mode and size

**For 0xC0-0xFF range (from assembler `optable.c`):**
- **Bits 7-4:** Major addressing mode type
- **Bits 3-2:** Data part size indicator
- **Bits 1-0:** Register number (when applicable)

---

## 📋 Complete Addressing Mode Table

From `src/as/optable.c:836-856`:

```c
unsigned char op_code [N_OTYPS] [N_DPLS+1] = {
    /*--------------:------------------------------------------------:
    |               |               Size of Data Part                |
    |---------------+-------:-------:-------:-------:-------:--------|
    | Operand Type  |  :s   |  :b   |  :h   | :w/:f |  :d   | none   |
    |---------------+-------+-------+-------+-------+-------+--------|
    | LOCAL         */ 0x40 , 0xc1  , 0xc2  , 0xc3  ,  0    ,  0,   /*
    | LOCAL PI.     */  0   , 0xd4  , 0xd8  , 0xdc  ,  0    ,  0,   /*
    | LOC. IND.     */  0   , 0xc5  , 0xc6  , 0xc7  ,  0    ,  0,   /*
    | LOC. IND. PI. */  0   , 0xe4  , 0xe8  , 0xec  ,  0    ,  0,   /*
    | RECORD        */ 0x80 , 0xc9  , 0xca  , 0xcb  ,  0    ,  0,   /*
    | PRE-IND.      */  0   , 0xf4  , 0xf8  , 0xfc  ,  0    ,  0,   /*
    | ABSOLUTE      */  0   ,  0    ,  0    , 0xc4  ,  0    ,  0,   /*
    | ABSOLUTE PI.  */  0   ,  0    ,  0    , 0xe0  ,  0    ,  0,   /*
    | CONSTANT      */ 0x00 , 0xcd  , 0xce  , 0xcf  , 0xcc  ,  0,   /*
    | REGISTER      */  0   ,  0    ,  0    ,  0    ,  0    , 0xd0, /*
    | DESCRIPTOR    */  0   ,  0    ,  0    ,  0    ,  0    , 0xf0, /*
    | ALTERNATIVE   */  0   ,  0    ,  0    ,  0    ,  0    , 0xc8  /*
    `---------------'-------'-------'-------'-------'-------'-------*/
};
```

### Addressing Mode Details

#### Mode 1: LOCAL
**Assembly Syntax:** `b.N`, `h.N`, `w.N`, `N`  
**Address Code:** 0xC1 (byte), 0xC2 (half), 0xC3 (word), 0x40+N (short)  
**Data Part:** Offset from frame pointer  
**Register Variant:** Add 0-3 for r1-r4

#### Mode 2: LOCAL Post-Indexed (PI)
**Assembly Syntax:** `b.N+`, `h.N+`, `w.N+`  
**Address Code:** 0xD4 (byte), 0xD8 (half), 0xDC (word)  
**Data Part:** Offset  
**Register Variant:** Add 0-3

#### Mode 3: LOCAL Indirect
**Assembly Syntax:** `@b.N`, `@h.N`, `@w.N`  
**Address Code:** 0xC5 (byte), 0xC6 (half), 0xC7 (word)  
**Data Part:** Pointer offset

#### Mode 4: LOCAL Indirect Post-Indexed
**Assembly Syntax:** `@b.N+`, `@h.N+`, `@w.N+`  
**Address Code:** 0xE4 (byte), 0xE8 (half), 0xEC (word)

#### Mode 5: RECORD
**Assembly Syntax:** `b.N,r`, `h.N,r`, `w.N,r`, `N,r`  
**Address Code:** 0xC9 (byte), 0xCA (half), 0xCB (word), 0x80+N (short)  
**Data Part:** Record offset

#### Mode 6: Pre-Indexed
**Assembly Syntax:** `b.(N)`, `h.(N)`, `w.(N)`  
**Address Code:** 0xF4 (byte), 0xF8 (half), 0xFC (word)

#### Mode 7: ABSOLUTE
**Assembly Syntax:** `$address`  
**Address Code:** 0xC4  
**Data Part:** 32-bit address

#### Mode 8: ABSOLUTE Post-Indexed
**Assembly Syntax:** `$address+`  
**Address Code:** 0xE0

#### Mode 9: CONSTANT (Immediate)
**Assembly Syntax:** `$value`  
**Address Code:** 0xCD (byte), 0xCE (half), 0xCF (word), 0xCC (double), 0x00+value (6-bit short)  
**Data Part:** Immediate value

#### Mode 10: REGISTER
**Assembly Syntax:** `r1`, `r2`, `r3`, `r4`  
**Address Code:** 0xD0, 0xD1, 0xD2, 0xD3  
**No Data Part**

#### Mode 11: DESCRIPTOR
**Address Code:** 0xF0 + register variant

#### Mode 12: ALTERNATIVE
**Address Code:** 0xC8

---

## 🔢 Instruction Table (Sample - 241 Total)

From `instrtab.h` and `codetab.h`:

### Assignment Operations

| Mnemonic | Prefixes | Opcodes (Octal) | Operands | Description |
|----------|----------|-----------------|----------|-------------|
| `:=` | bi,by,h,w,f,d,r1-r4 | 0176004, 0004, 0010, 0014, 0020, 0024 | 1 | Assign to register |
| `b:=` | none | 0176010 | 1 | Assign to B register |
| `r:=` | none | 0030 | 1 | Assign to R register |
| `=:` | bi,by,h,w,f,d,r1-r4 | 0176014, 0034, 0176020, 0040, 0044, 0050 | 1 | Assign from register |
| `move` | bi,by,h,w,f,d | 0176013, 0031, 0176024, 0032, 0033, 0054 | 2 | Move data |
| `swap` | bi,by,h,w,f,d | 0176275, 0176276, 0176277, 0122, 0176334, 0176335 | 2 | Swap values |

### Arithmetic Operations

| Mnemonic | Prefixes | Opcodes (Octal) | Operands | Description |
|----------|----------|-----------------|----------|-------------|
| `+` | bi,by,h,w,f,d,r1-r4 | 0176030, 0060, 0176034, 0064, 0070, 0074 | 1 | Add |
| `-` | bi,by,h,w,f,d,r1-r4 | 0176025, 0055, 0176026, 0056, 0057, 0100 | 1 | Subtract |
| `*` | bi,by,h,w,f,d,r1-r4 | 0176040, 0110, 0176044, 0114, 0120, 0124 | 1 | Multiply |
| `/` | bi,by,h,w,f,d,r1-r4 | 0177220, 0177224, 0226, 0221, 0222, 0223 | 1 | Divide |
| `mod` | bi,by,h,w,r1-r4 | 0177244, 0177250, 0177254, 0177260 | 1 | Modulo |
| `neg` | by,h,w,f,d,r1-r4 | 0177010, 0177014, 0220, 0224, 0224 | 0 | Negate |
| `abs` | by,h,w,f,d,r1-r4 | 0177400, 0177404, 0177410, 0177414, 0177414 | 0 | Absolute value |

### Logical Operations

| Mnemonic | Prefixes | Opcodes (Octal) | Operands | Description |
|----------|----------|-----------------|----------|-------------|
| `and` | bi,by,h,w,r1-r4 | 0176050, 0130, 0176054, 0134, 0140 | 1 | Bitwise AND |
| `or` | bi,by,h,w,r1-r4 | 0176060, 0150, 0176064, 0154, 0160 | 1 | Bitwise OR |
| `xor` | bi,by,h,w,r1-r4 | 0176070, 0170, 0176074, 0174, 0200 | 1 | Bitwise XOR |
| `inv` | bi,by,h,w,r1-r4 | 0177020, 0177024, 0177030, 0230 | 0 | Bitwise NOT |

### Compare and Test

| Mnemonic | Prefixes | Opcodes (Octal) | Operands | Description |
|----------|----------|-----------------|----------|-------------|
| `comp` | bi,by,h,w,f,d,r1-r4 | 0176030, 0060, 0176034, 0064, 0070, 0074 | 1 | Compare |
| `comp2` | bi,by,h,w,f,d | 0176025, 0055, 0176026, 0056, 0057, 0100 | 2 | Compare 2 ops |
| `test` | bi,by,h,w,f,d | 0101, 0102, 0103, 0104, 0105, 0106 | 1 | Test bits |

### Control Flow

| Mnemonic | Prefixes | Opcodes (Octal) | Operands | Description |
|----------|----------|-----------------|----------|-------------|
| `go` | none | 0270 | 1 | Unconditional jump |
| `goif` | none | 0271, 0272, ... | 1 | Conditional jump |
| `ret` | none | 0034 | 0 | Return |
| `rets` | none | 0317 | 0 | Return short |
| `ents` | none | 0032 | 1 | Enter subroutine |

---

## 🔤 Data Type Prefixes

From `structs.h`:

| Prefix | Bit | Value | Size | Description |
|--------|-----|-------|------|-------------|
| **bi** | 0 | 0x01 | varies | Binary integer |
| **by** | 1 | 0x02 | 1 byte | Byte |
| **h** | 2 | 0x04 | 2 bytes | Half-word (16-bit) |
| **w** | 3 | 0x08 | 4 bytes | Word (32-bit) |
| **f** | 4 | 0x10 | 4 bytes | Float (32-bit) |
| **d** | 5 | 0x20 | 8 bytes | Double (64-bit) |

**Bit 6 (R_N = 0x40):** Register number required

---

## 🏗️ Binary Encoding (from `instrs.c` and `optable.c`)

### How Instructions Are Written

From `instrs.c:88-141` (`instr_out` function):

```c
// 1. Calculate which opcode variant to use
codevarnr = variant_from_dts * minor_variants + d_o_variant;

// 2. Get opcode from table
code.val = *(instr.instr->codes + codevarnr);

// 3. Add register number if needed
if (instr.instr->prefixes & R_N) 
    code.val += instr.rn - 1;

// 4. Write opcode (1 or 2 bytes)
if (code.ch[0])
    lit_add(if_nr, 1, &code.ch[0]);
lit_add(if_nr, 1, &code.ch[1]);
```

### How Operands Are Written

From `optable.c:895-967` (`ops_out` function):

```c
// For each operand:

// 1. Write prefix if needed (ALT or DESC)
if (op->prefix & O_ALT) 
    write_byte(0xC8);
if (op->prefix & O_DES)
    write_byte(0xF0 + register_num);

// 2. Write address code (if not direct mode)
if (!(op->mask & O_DIR) && (op->sz != O_SS)) {
    addr_code = op_code[mode_type][size] + register_offset;
    write_byte(addr_code);
}

// 3. Write data part (if present)
if (has_data_part) {
    write_bytes(data_value, data_size);
}
```

---

## 📚 Source Code References

### Assembler Source Files

| Data | File | Lines | Format |
|------|------|-------|--------|
| **Instruction names** | `src/as/instrtab.h` | 2173 | C struct array |
| **Opcodes** | `src/as/codetab.h` | 1025 | Unsigned short array (OCTAL!) |
| **Operand templates** | `src/as/oprndtab.h` | 269 | Unsigned int array |
| **Addressing modes** | `src/as/optable.c` | Lines 836-856 | 2D array |
| **Encoding logic** | `src/as/instrs.c` | Lines 88-141 | C code |
| **Write logic** | `src/as/optable.c` | Lines 895-967 | C code |

### Complete Instruction List (241 Instructions)

From `grep -E '^\s*\{' src/as/instrtab.h`:

```
:=, b:=, r:=, =:, b=:, r=:, move, swap, comp, comp2, test, neg, inv, invc, 
abs, clr, stz, set1, incr, decr, and, or, xor, shl, sha, shr, getbi, putbi, 
clebi, setbi, tstbi, max, min, popcnt, lsb, msb, bset, getw, putw, clew, 
setw, tstw, cmpswp, exch, fxu, ufx, +, -, *, /, mod, sqrt, fop, fsqrt, sin, 
cos, tan, asin, acos, atan, sinh, cosh, tanh, log, log10, log2, exp, exp2, 
exp10, pow, atan2, hypot, go, goif, skip, call, callr, callx, ret, rets, 
iopr, iopp, iopw, ioxx, iopxt, iopxu, mon, wait, brkpt, rtc, float, fix, 
round, trunc, pushbit, popbit, pushw, popw, load, store, cache, tlb, ...
(and 150+ more)
```

---

## 📖 How to Use This Information

### For Understanding Assembly

**Example:** `w move $8,b.16`

- **w** = word data type prefix
- **move** = instruction mnemonic  
- **$8** = constant immediate (addressing mode 9)
- **b.16** = local byte at offset 16 (addressing mode 1)

**Binary encoding:**
1. Opcode for `w move` (from codetab.h, variant for 'w' prefix)
2. Address code for first operand (constant)
3. Data part: value 8
4. Address code for second operand (local byte) 
5. Data part: offset 16

### For Building Disassembler

**Steps needed:**
1. Convert all OCTAL opcodes to HEX
2. Create reverse lookup: `{opcode: {mnemonic, prefix, reg}}`
3. Read first 2 bytes as opcode
4. Lookup in table
5. Decode operands using address code table
6. Format output

---

## 🎯 Why This is Complex

### Variable-Length Instructions

**Simple:** `ret` = 1 word (just opcode)  
**Medium:** `w1 := r2` = 2 words (opcode + address code for r2)  
**Complex:** `w move $8,b.16` = 5+ words:
- Opcode (2 bytes)
- Constant address code (1 byte)
- Constant value (4 bytes for word)
- Local address code (1 byte)
- Local offset (1 byte for byte offset)

### Multiple Variants

**Same mnemonic, different opcodes:**
- `bi :=` = opcode 0x7E04 (variant 0)
- `by :=` = opcode 0x0004 (variant 1)
- `h :=` = opcode 0x0010 (variant 2)
- `w :=` = opcode 0x0014 (variant 3)
- `f :=` = opcode 0x0020 (variant 4)
- `d :=` = opcode 0x0024 (variant 5)

Plus register variants:
- `w1 :=` = opcode + 0
- `w2 :=` = opcode + 1
- `w3 :=` = opcode + 2
- `w4 :=` = opcode + 3

---

## ✅ What We Can Document NOW

We have COMPLETE information for:
1. ✅ All 241 instruction mnemonics
2. ✅ All opcodes (need octal→hex conversion)
3. ✅ Complete addressing mode table
4. ✅ Data type prefix system
5. ✅ Register variants
6. ✅ Encoding logic (assembler source)

**We can create:**
- Complete instruction reference manual
- Addressing mode guide
- Binary format specification
- Opcode lookup table

---

## 🚀 Next Steps

### Immediate (Documentation)
1. Extract all 241 instructions to markdown table
2. Convert opcodes octal → hex
3. Create quick reference cards
4. Document instruction format fully

### Short Term (Disassembler)
1. Build opcode → mnemonic reverse lookup
2. Implement multi-word instruction reading
3. Integrate with existing addressing mode decoder
4. Test against known assembly

### Long Term
1. Complete disassembler with all 241 instructions
2. Add symbolic address resolution
3. Control flow analysis
4. Integration with emulator

---

## 📝 Summary

**Question:** "Why don't you have an instruction table when you have an assembler?"

**Answer:** We DO have it! All 241 instructions with opcodes in:
- `src/as/instrtab.h` (instruction names, prefixes, operands)
- `src/as/codetab.h` (opcodes in OCTAL)
- `src/as/optable.c` (addressing mode encoding table)

**The data is all there - it just needs to be:**
1. Extracted from C arrays
2. Converted (octal → hex)
3. Organized into reverse lookup
4. Integrated into disassembler

**All the information exists - we just need to process it properly!**

