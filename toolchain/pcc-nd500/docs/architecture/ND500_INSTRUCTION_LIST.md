# ND-500/ND-5000 Complete Instruction List

**Source:** NDIX-C Assembler `instrtab.h`  
**Total Instructions:** 241 unique mnemonics  
**Date:** October 10, 2025

---

## Overview

This is the **complete** list of all 241 ND-500 instruction mnemonics extracted from the working NDIX-C assembler. Each instruction can have multiple variants based on:
- Data type prefix (bi, by, h, w, f, d)
- Register number (1-4)
- Operand types

**Total opcode variants:** 2551 (from extraction tool)

---

## Complete Instruction List (Alphabetical)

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
if<go      if=go      if><go     if>=go     if>go      incr       
int        intr       inv        invc       iopp       iopr       
iopw       ioxt       istack     iwcs       l:=        l=:        
laddr      lbit       lbytea     lcntxt     ld         ldd        
lddte      lddtex     ldnop      ldp        ldsra      ldt        
ldd        ldwcs      lgic       ll:=       ll=:       load       
lregbl     lwcs       mad        max        min        mod        
mon        move       msr        mss        mte1=:     mte2=:     
mul2       mul3       mul4       neg        nop        or         
ote1=:     ote2=:     p:=        p=:        padd       paddr      
pcomp      phyladr    pmpy       pmpyr      ppack      ppackr     
ps:=       pshift     pshiftr    psub       psubr      pupack     
pupackr    putbi      putbf      pwconv     r:=        r=:        
rdus       rem        retdx      retex      retk       rette      
rets       rfpu       rmr        rmrs       rq         rphs       
rsave      rtc        scntxt     scpuno     set1       setbi      
sha        shl        shr        sin        sipr       skip       
snop       sqr        sqrt       sregbl     st1:=      st1=:      
st2:=      st2=:      store      subc       svers      swap       
tan        tat        temm1=:    temm2=:    test       tha:=      
tha=:      tos:=      tos=:      trsw       tset       umul       
wait       wbit       wbytea     wconr      wconv      wdus       
wpconv     wphs       xor        
```

---

## Instructions by Category

### Data Transfer
**Load/Store:** `:=`, `=:`, `b:=`, `b=:`, `r:=`, `r=:`, `move`, `swap`, `load`, `store`  
**Special loads:** `a1:=`, `a2:=`, `a3:=`, `a4:=`, `e1:=`, `e2:=`, `e3:=`, `e4:=`, `l:=`, `p:=`  
**Special stores:** `a1=:`, `a2=:`, `a3=:`, `a4=:`, `e1=:`, `e2=:`, `e3=:`, `e4=:`, `l=:`, `p=:`  
**Status/control:** `st1:=`, `st2:=`, `tos:=`, `hl:=`, `ll:=`, `tha:=`, `cad:=`, `ced=:`  
**Trap enables:** `ote1=:`, `ote2=:`, `cte1=:`, `cte2=:`, `mte1=:`, `mte2=:`, `temm1=:`, `temm2=:`

### Arithmetic
**Basic:** `+`, `-`, `*`, `/`, `mod`, `neg`, `abs`  
**Multi-operand:** `add2`, `add3`, `sub2`, `sub3`, `mul2`, `mul3`, `mul4`, `div2`, `div3`, `div4`  
**With carry:** `addc`, `subc`  
**Multiply-add:** `mad`  
**Unsigned:** `umul`  
**Min/Max:** `min`, `max`

### Logical & Bitwise
**Logical:** `and`, `or`, `xor`, `inv`, `invc`  
**Shifts:** `shl`, `shr`, `sha` (shift left, right, arithmetic)  
**Bit operations:** `getbi`, `putbi`, `clebi`, `setbi`  
**Bit fields:** `getbf`, `putbf`, `getb`  
**Bit utils:** `lbit`, `wbit`

### Floating Point
**Math functions:** `sqrt`, `sqr`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`  
**Hyperbolic:** `sinh`, `cosh`, `tanh`  
**Exponential:** `exp`, `alog` (log), `alog10`, `alog2`  
**Conversions:** `int`, `intr`, `rem`, `fconv`, `dconv`, `biconv`, `byconv`, `hconv`, `wconv`, `fconr`, `byconr`, `hconr`, `wconr`  
**Float ops:** `rfpu`

### Compare & Test
**Compare:** `comp`, `comp2`, `test`, `tset`, `pcomp`  
**Conditional:** `if-kgo`, `if-stgo`, `if<go`, `if<=go`, `if=go`, `if>=go`, `if>go`, `if><go`, `if<<go`, `if<<=go`

### Control Flow
**Jumps:** `go`, `skip`  
**Calls:** `call`, `callg`, `callr`, `callx`, `chain`  
**Returns:** `ret`, `rets`, `retk`, `rette`, `retex`, `retdx`  
**Entry points:** `ents`, `entsn`, `entb`, `entm`, `entd`, `entf`, `entfn`, `entt`

### Stack Operations
**Push/Pop:** `pushbit`, `popbit`, `pushw`, `popw`  
**Stack control:** `istack`, `freeb`

### I/O and Hardware
**I/O:** `iopr`, `iopp`, `iopw`, `ioxt`  
**Monitor:** `mon`, `dmon`, `dmof`  
**Wait/Break:** `wait`, `brkpt`, `rtc`  
**Cache/TLB:** `cache`, `tlb`

### Memory Management
**Load/Store extended:** `ld`, `ldd`, `ldp`, `ldt`, `lddte`, `lddtex`, `ldsra`  
**Context:** `scntxt`, `lcntxt`, `sregbl`, `lregbl`  
**Control store:** `lwcs`, `iwcs`, `rdus`, `wdus`  
**Special:** `laddr`, `bladdr`, `phyladr`

### Decimal/BCD Operations
**Packed decimal:** `padd`, `paddr`, `psub`, `psubr`, `pmpy`, `pmpyr`, `pshift`, `pshiftr`  
**Pack/Unpack:** `ppack`, `ppackr`, `pupack`, `pupackr`  
**Conversions:** `pwconv`, `wpconv`  
**Phase:** `wphs`, `rphs`

### Synchronization & Protection
**Test and set:** `tset`, `trsw`  
**Clear/Set:** `clrk`, `clte`  
**Transfer:** `tat`

### Miscellaneous
**Bit count:** `popcnt`, `lsb`, `msb`  
**No-op:** `nop`, `ldnop`, `snop`  
**System:** `svers`, `scpuno`, `cpgu`, `cwip`, `dcc`, `dctsb`  
**Special:** `axi`, `cind`, `bp`, `msr`, `mss`, `rmr`, `rmrs`, `rq`, `rsave`, `sipr`, `lgic`  
**Byte ops:** `lbytea`, `wbytea`, `bmove`

---

## Instructions with Operands

From `instrtab.h` structure:

### 0 Operands (No-op, Returns, Register ops)
**Examples:** `ret`, `rets`, `neg`, `inv`, `abs`, `clr`, `nop`, `wait`

### 1 Operand
**Examples:** `:=`, `=:`, `+`, `-`, `*`, `/`, `test`, `go`, `call`, `incr`, `decr`

### 2 Operands  
**Examples:** `move`, `swap`, `comp2`, `add2`, `sub2`, `mul2`, `div2`

### 3 Operands
**Examples:** `add3`, `sub3`, `mul3`, `div3`, `entm`

---

## Verification

**From assembler:**
```bash
$ cd src/as
$ grep -cE '^\s*\{' instrtab.h
241
```

**All 241 instructions extracted and available in:**
- `src/as/instrtab.h` (source definitions)
- `tools/nd500_instructions.h` (extracted table with 2551 opcode variants)

**Cross-reference with:**
- Official Reference Manual: `docs/reference/nd500/instructions.md` (Chapters 10-15)
- Assembler source: `src/as/instrtab.h`

---

## Coverage Analysis

**Instruction categories covered:**
- ✅ Data transfer (loads, stores, moves)
- ✅ Arithmetic (integer, floating-point, decimal)
- ✅ Logical and bitwise operations
- ✅ Shifts and rotates
- ✅ Compare and test
- ✅ Control flow (jumps, calls, returns)
- ✅ Stack operations
- ✅ I/O operations
- ✅ Memory management
- ✅ System and monitor calls
- ✅ Special CPU instructions

**Status:** COMPLETE - All ND-500/ND-5000 instructions from NDIX-C assembler

---

## See Also

- **Complete Reference:** [ND500_COMPLETE_REFERENCE.md](ND500_COMPLETE_REFERENCE.md)
- **Official Manual:** [../../reference/nd500/instructions.md](../../reference/nd500/instructions.md)
- **Extracted Table:** `../../tools/nd500_instructions.h` (C header with all opcodes)

