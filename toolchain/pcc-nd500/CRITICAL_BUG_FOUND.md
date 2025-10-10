# 🚨 CRITICAL BUG: Compiler Output Incompatible with Assembler

## The Problem

**Our "34 passing tests" are completely WRONG!**

The compiler generates assembly that **CANNOT BE ASSEMBLED** by the ND-100 assembler.

## What We Just Discovered

### Test Result
```
✅ test_arithmetic.c - PASS (compilation succeeded)
```

### Reality Check
```bash
$ cc -B/path/to/bin/ -S test_arithmetic.c
✅ Compilation succeeded

$ as -u test_arithmetic.s -o test_arithmetic.o
❌ ERROR: Syntax errors!
   - line 6: unexpected command 'IDENT'
   - line 6: junk '$' after statement
   - line 7: unexpected command 'IDENT'
   ... (many more errors)
```

**The generated assembly is UNUSABLE!**

## The Syntax Mismatch

### What the Compiler Generates (ND-500 syntax?)

```asm
_add:
    ents    $LFU1           # Error: assembler doesn't understand '$'
    w move  $8,b.16         # Error: assembler doesn't understand 'w move'
    w1 :=   b.20            # Error: assembler doesn't understand ':='
    w1 +    b.24            # Error: assembler doesn't understand 'w1 +'
    go      L12             # Error: assembler doesn't understand 'go'
```

### What the Assembler Expects (ND-100 syntax)

```asm
; From norsk_data/nd100-as/test.asm
lda foo                     # Simple instruction
sta bar                     # Simple instruction
opcom                       # Simple instruction
jmp 0                       # Simple instruction

bar: .word 11               # Data directive
foo: .word 22               # Data directive
```

## Why This Happened

The PCC compiler was adapted from **ND-500** (32-bit) sources but the assembler is for **ND-100** (16-bit).

**They speak different assembly languages!**

It's like:
- Compiler speaks French 🇫🇷
- Assembler understands German 🇩🇪
- Tests only check if compiler produces words (any words!)
- Tests never check if assembler understands them

## Impact Assessment

### What Tests Currently Validate
- ✅ Compiler doesn't crash
- ✅ Assembly file is created
- ✅ Assembly file is not empty

### What Tests DON'T Validate
- ❌ Assembly syntax is correct
- ❌ Assembly can be assembled
- ❌ Object code can be linked
- ❌ Program can be executed
- ❌ Program produces correct results

### Actual Test Value
**Current "34 passing tests" → 0% confidence in working compiler**

The compiler is generating **INVALID OUTPUT** that cannot be used!

## The Fix Required

### Option 1: Fix the Compiler (HARD)
Update the code generator (cc2) to output ND-100 assembly syntax instead of ND-500 syntax.

**Affected files:**
- `src/compiler/cc2/table.c` - Instruction templates
- `src/compiler/cc2/order.c` - Code generation
- `src/compiler/common/mac2defs.h` - ND-100 definitions

**Effort:** 1-2 weeks of work

### Option 2: Write Assembly Translator (MEDIUM)
Create a tool to translate ND-500 syntax → ND-100 syntax.

```bash
cc -S test.c -o test_nd500.s
translate_asm test_nd500.s > test_nd100.s
as -u test_nd100.s -o test.o
```

**Effort:** 3-5 days

### Option 3: Update Assembler (HARD)
Modify the ND-100 assembler to understand ND-500 syntax.

**Effort:** 1-2 weeks

## Immediate Actions Needed

### 1. Document the Syntax Differences
Create a complete mapping:
```
ND-500 Syntax         →  ND-100 Syntax
---------------          ---------------
ents $LFU1            →  ???
w move $8,b.16        →  ???
w1 := b.20            →  ???
w1 + b.24             →  ???
go L12                →  ???
```

### 2. Update Tests to Actually Validate
```bash
# Current (WRONG):
compile test.c → ✅ PASS

# Correct:
compile test.c
assemble test.s  → ✅ PASS or ❌ FAIL
link test.o
execute test.out → ✅ PASS (exit code correct)
```

### 3. Create Syntax Translation Layer

The code generator needs to output valid ND-100 assembly, not ND-500 assembly.

## The Bottom Line

**We have a compiler that generates output the assembler cannot process.**

This is discovered because we tried to actually USE the compiler output, not just check if it was created.

**Our test suite gave us 34 green checkmarks for a non-functional compiler.** ❌

This is exactly why we need:
1. **Assembler tests** - Verify assembly is valid
2. **Linker tests** - Verify object code is valid
3. **Emulator tests** - Verify programs work correctly

**Current status:** The compiler is more broken than we thought.

---

**Priority:** 🔥 CRITICAL - Fix this before anything else  
**Impact:** Complete - No generated code can be assembled  
**Root Cause:** ND-500 → ND-100 port incomplete (syntax incompatibility)  
**Solution:** Fix code generator to output correct ND-100 assembly syntax

