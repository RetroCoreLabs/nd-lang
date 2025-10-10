# ND-500/ND-5000 Complete Architecture Reference

**Primary Sources:**
- ND-500 Reference Manual (Chapters 2, 8-15)
- NDIX-C Assembler source code (`instrtab.h`, `codetab.h`, `optable.c`, `instrs.c`, `pass2.c`)

**Last Updated:** October 10, 2025

---

## Table of Contents

1. [Overview](#overview)
2. [Register Architecture](#register-architecture)
3. [Instruction Format](#instruction-format)
4. [Addressing Modes](#addressing-modes)
5. [Data Type Prefixes](#data-type-prefixes)
6. [Binary Encoding](#binary-encoding)
7. [Complete Instruction Set](#complete-instruction-set)
8. [Source Code References](#source-code-references)

---

## Overview

### Architecture Summary

| Feature | Details |
|---------|---------|
| **Total Instructions** | 241 unique mnemonics, 2,551 opcode variants |
| **Addressing Modes** | 13 types (short and full formats) |
| **Data Type Prefixes** | 6 types: bi, by, h, w, f, d |
| **Integer Registers** | I1-I4 (32-bit accumulators/index) |
| **Float Registers** | A1-A4 (32-bit), E1-E4 (32-bit extensions) |
| **Addressing Registers** | P, L, B, R (32-bit) |
| **Instruction Length** | Variable (1-10+ bytes) |
| **Byte Order** | Little-endian |

---

## Register Architecture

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

## Instruction Format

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

## Addressing Modes

**Source:** `src/as/optable.c:836-856`

The ND-500 supports 13 distinct addressing modes with both short (embedded) and full (separate data part) formats.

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

## Data Type Prefixes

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

## Binary Encoding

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

## Complete Instruction Set

**Total Instructions:** 241 unique mnemonics  
**Total Opcode Variants:** 2,551 (including all data type and register variants)

### Instruction Examples

**Simple (no operands):**
```asm
ret                 # Return from subroutine (opcode 0x0080)
noop                # No operation
clr                 # Clear register (implicit register)
```

**Single operand:**
```asm
w1 := b.20          # Load word to I1 from local offset 20
+ $5                # Add immediate 5 to register
go label            # Jump to label
```

**Two operands:**
```asm
w move $8,b.16      # Move constant 8 to local byte at offset 16
comp2 r1,r2         # Compare two registers
```

**Three operands:**
```asm
add3 r1,r2,r3       # r3 = r1 + r2
mul3 $2,b.4,w.8     # Multiply constant 2 by local at 4, store at 8
```

### All Instructions (Alphabetical)

```
*          +          -          /          :=         =:         
a1:=       a1=:       a2:=       a2=:       a3:=       a3=:       
a4:=       a4=:       abs        acos       add2       add3       
addc       alog       alog10     alog2      and        asin       
atan       atan2      axi        b:=        b=:        biconv     
bladdr     bmove      bp         byconr     byconv     cad:=      
cad=:      call       callg      ced=:      chain      cind       
clebi      clr        clrk       clte       comp       comp2      
cos        cpgu       cte1=:     cte2=:     cwip       dcc        
dconv      dctsb      ddirt      decr       div2       div3       
div4       dmof       dmon       e1:=       e1=:       e2:=       
e2=:       e3:=       e3=:       e4:=       e4=:       entb       
entd       entf       entfn      entm       ents       entsn      
entt       exp        fconr      fconv      freeb      getb       
getbf      getbi      go         hconr      hconv      hl:=       
hl=:       if-kgo     if-stgo    if<<=go    if<<go     if<=go     
if<go      if=go      if><go     if>=go     if>>=go    if>>go     
if>go      ifkgo      ifkret     ifstgo     incr       init       
int        intr       inv        invc       iopp       iopr       
iopw       ioxt       istack     ixi        iwcs       jumpg      
jumps      l:=        l=:        laddr      lbit       lbytea     
lcntxt     ld         ldd        lddte      lddtex     ldnop      
ldp        ldsra      ldt        ldwcs      lgic       lind       
ll:=       ll=:       load       loop       loopd      loopi      
lregbl     lwcs       mad        max        min        mod        
mon        move       msr        mss        mte1=:     mte2=:     
mul2       mul3       mul4       mulad      neg        noop       
or         ote1:=     ote1=:     ote2:=     ote2=:     p:=        
p=:        padd       paddr      pcc        pcomp      pctsb      
phyladr    pmof       pmpy       pmpyr      poly       popcnt     
ppack      ppackr     ps:=       pshift     pshiftr    psum       
psub       psubr      pupack     pupackr    putbi      putbf      
pwconv     r:=        r=:        rdus       rem        ret        
retb       retbk      retd       retdx      retex      retk       
rett       rette      rets       rfpu       riom       rladdr     
rmr        rmrs       rq         rpgu       rphs       rsave      
rtc        rwip       scntxt     scopa      scopt      scotr      
scpuno     set1       sete       setbi      setk       sfill      
sfilln     sha        shl        shr        sin        sipr       
skip       sloca      smatch     smove      smovn      smvtr      
smvtu      smvun      smvwh      snop       solo       sqr        
sqrt       sregbl     sscan      sskip      sspar      sspan      
st1:=      st1=:      st2:=      st2=:      store      stz        
subc       sub2       sub3       svers      swap       tan        
tat        temm1=:    temm2=:    test       tha:=      tha=:      
tos:=      tos=:      trsw       tset       tutti      udiv       
umul       wait       wbit       wbytea     wconv      wconr      
wdus       wpconv     wphs       xor        zpgu       zwip       
```

### Instructions by Category

#### Data Transfer (40 instructions)
**Load to registers:** `:=`, `b:=`, `r:=`, `a1:=`, `a2:=`, `a3:=`, `a4:=`, `e1:=`, `e2:=`, `e3:=`, `e4:=`, `l:=`, `hl:=`, `ll:=`, `st1:=`, `st2:=`, `ote1:=`, `ote2:=`, `tos:=`, `tha:=`, `p:=`, `cad:=`, `ps:=`

**Store from registers:** `=:`, `b=:`, `r=:`, `a1=:`, `a2=:`, `a3=:`, `a4=:`, `e1=:`, `e2=:`, `e3=:`, `e4=:`, `l=:`, `hl=:`, `ll=:`, `st1=:`, `st2=:`, `ote1=:`, `ote2=:`, `tos=:`, `tha=:`, `p=:`, `cad=:`, `ced=:`, `ps=:`

**Move/swap:** `move`, `swap`, `smove`, `bmove`, `load`, `store`

**Stack:** `pushbit`, `popbit`, `pushw`, `popw`, `istack`, `getb`, `freeb`

#### Arithmetic (31 instructions)
**Basic:** `+`, `-`, `*`, `/`, `mod`, `neg`, `abs`, `max`, `min`

**Multi-operand:** `add2`, `add3`, `sub2`, `sub3`, `mul2`, `mul3`, `mul4`, `div2`, `div3`, `div4`

**With carry:** `addc`, `subc`

**Unsigned:** `umul`, `udiv`

**Multiply-accumulate:** `mad`, `mulad`, `psum`, `axi`, `ixi`, `poly`

**Increment/Decrement:** `incr`, `decr`, `clr`, `stz`, `set1`

#### Logical & Bitwise (16 instructions)
**Logical:** `and`, `or`, `xor`, `inv`, `invc`

**Shifts:** `shl`, `shr`, `sha`

**Bit operations:** `getbi`, `putbi`, `clebi`, `setbi`, `getbf`, `putbf`

**Bit utils:** `lbit`, `wbit`, `popcnt`, `lsb`, `msb`, `bset`

#### Floating Point (23 instructions)
**Trigonometric:** `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`

**Hyperbolic:** `sinh`, `cosh`, `tanh`

**Exponential/Log:** `exp`, `alog`, `alog10`, `alog2`, `sqrt`, `sqr`, `pow`, `hypot`

**Operations:** `rfpu`

**Rounding:** `int`, `intr`, `rem`

#### Type Conversions (10 instructions)
`biconv`, `byconv`, `hconv`, `wconv`, `fconv`, `dconv`, `byconr`, `hconr`, `wconr`, `fconr`

#### Compare & Test (5 instructions)
`comp`, `comp2`, `test`, `tset`, `pcomp`

#### Control Flow (48 instructions)
**Unconditional:** `go`, `skip`, `jumps`, `jumpg`

**Conditional jumps:** `if=go`, `if><go`, `if>go`, `if<go`, `if>=go`, `if>>=go`, `if<=go`, `if<<=go`, `if>>go`, `if<<go`, `ifkgo`, `if-kgo`, `ifstgo`, `if-stgo`

**Calls:** `call`, `callg`, `callr`, `callx`, `chain`, `init`

**Returns:** `ret`, `rets`, `retk`, `retd`, `retb`, `retbk`, `rett`, `rette`, `retex`, `retdx`, `ifkret`

**Entry points:** `ents`, `entsn`, `entb`, `entm`, `entd`, `entf`, `entfn`, `entt`

**Loops:** `loop`, `loopi`, `loopd`

#### I/O and Hardware (12 instructions)
**I/O operations:** `iopr`, `iopp`, `iopw`, `ioxt`

**Monitor/debugging:** `mon`, `dmon`, `dmof`, `pmon`, `pmof`, `brkpt`, `wait`, `rtc`

#### Memory Management (18 instructions)
**Load/Store extended:** `ld`, `ldd`, `ldp`, `ldt`, `lddte`, `lddtex`, `ldsra`, `ldnop`, `ldwcs`

**Context switching:** `scntxt`, `lcntxt`, `sregbl`, `lregbl`

**Address operations:** `laddr`, `rladdr`, `bladdr`, `phyladr`

**Control store:** `lwcs`, `iwcs`, `rdus`, `wdus`

**Indexing:** `lind`, `cind`

#### Decimal/BCD Operations (16 instructions)
**Arithmetic:** `padd`, `paddr`, `psub`, `psubr`, `pmpy`, `pmpyr`

**Comparison:** `pcomp`

**Shift:** `pshift`, `pshiftr`

**Pack/Unpack:** `ppack`, `ppackr`, `pupack`, `pupackr`

**Conversion:** `pwconv`, `wpconv`

**Phase:** `wphs`, `rphs`

#### String Operations (14 instructions)
**Move:** `smove`, `smovn`, `smvwh`, `smvtr`, `smvtu`, `smvun`

**Fill:** `sfill`, `sfilln`

**Compare:** `scomp`, `scotr`, `scopa`, `scopt`

**Search:** `sscan`, `sspan`, `smatch`, `sspar`, `schpar`, `sskip`, `sloca`

#### Synchronization & Protection (9 instructions)
**Test and set:** `tset`, `trsw`, `tat`

**Trap/event:** `sete`, `clte`, `setk`, `clrk`

**Process control:** `solo`, `tutti`, `bp`

#### Cache & TLB (3 instructions)
`cache`, `tlb`, `lgic`

#### System Control (9 instructions)
**CPU control:** `dcc`, `pcc`, `cpgu`, `rpgu`, `zpgu`

**Interrupts:** `cwip`, `rwip`, `zwip`

**Version/status:** `svers`, `scpuno`, `dctsb`, `pctsb`

**Special:** `ddirt`

#### Miscellaneous (6 instructions)
**No-op:** `noop`, `nop`, `snop`

**Byte access:** `lbytea`, `wbytea`

**Others:** `msr`, `mss`, `rmr`, `rmrs`, `rq`, `rsave`, `sipr`

**Note:** For detailed opcode information for each instruction variant, see [ND500_OPCODE_REFERENCE.md](ND500_OPCODE_REFERENCE.md).

---

## Source Code References

### Assembler Source Files

| Data | File | Lines | Format |
|------|------|-------|--------|
| **Instruction names** | `src/as/instrtab.h` | 2173 | C struct array (241 instructions) |
| **Opcodes** | `src/as/codetab.h` | 1025 | Unsigned short array (OCTAL format) |
| **Operand templates** | `src/as/oprndtab.h` | 269 | Unsigned int array |
| **Addressing modes** | `src/as/optable.c` | Lines 836-856 | 2D array (13 modes × 6 sizes) |
| **Encoding logic** | `src/as/instrs.c` | Lines 88-141 | Opcode calculation |
| **Operand encoding** | `src/as/optable.c` | Lines 895-967 | Address code generation |

### Related Documentation

| Document | Purpose | Size |
|----------|---------|------|
| [ND500_OPCODE_REFERENCE.md](ND500_OPCODE_REFERENCE.md) | Complete opcode lookup (all 2,551 variants) | 6,349 lines |
| [Official Reference Manual](../../reference/nd500/instructions.md) | Hardware manual (Chapters 8-15) | PDF |

---

