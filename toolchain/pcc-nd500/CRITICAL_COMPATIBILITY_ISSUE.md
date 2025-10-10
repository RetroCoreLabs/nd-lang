# 🚨 CRITICAL: PCC-ND500 Assembly Incompatible with NDIX-C Assembler

**Date:** October 10, 2025  
**Severity:** HIGH - Blocks complete toolchain

## The Problem

The NDIX-C assembler **crashes** (SIGSEGV) when trying to assemble PCC-ND500 output.

### Test Case

```bash
# Step 1: Generate ND-500 assembly with PCC-ND500
$ bin/cc -B$(pwd)/bin/ -S tests/1_compiler/arithmetic/test_arithmetic.c
✅ SUCCESS - Generated test_arithmetic.s

# Step 2: Assemble with NDIX-C assembler  
$ bin/as test_arithmetic.s -o test_arithmetic.o
❌ CRASH - Segmentation fault (exit code 139)
```

## PCC-ND500 Assembly Output

```asm
# pcc2 : Version: 3.4
	.data
LL0:
	.text
_add:
	ents	$LFU1
	w move $8,b.16	#k1
	w1 := b.20	#q9
	w1 + b.24	#q9
	go	L12
L12:
	ret
	.set LFU1, 28
```

**Syntax elements:**
- `# comments`
- `.data`, `.text`, `.set` directives
- `ents` instruction
- `w move`, `w1 :=`, `w1 +` instruction syntax
- `$` for immediate values
- `b.16`, `b.20` addressing modes
- `#k1`, `#q9` suffixes (code generator annotations?)

## What NDIX-C Assembler Expects

**Unknown at this point** - We need to:
1. Find NDIX-C assembler documentation
2. Find example ND-500 assembly files from NDIX-C
3. Compare syntax differences

## Root Cause Analysis

### Hypothesis 1: Different Assembler Syntax Dialects
- PCC-ND500 may use ACE syntax (Amsterdam-based)
- NDIX-C may use different syntax (NDIX-specific)
- Both target ND-500 but use different assembly language syntax

### Hypothesis 2: Instruction Set Mismatch
- PCC-ND500 might target ND-500 
- NDIX-C assembler might target ND-5000 (different ISA?)
- Incompatible instruction sets

### Hypothesis 3: Version/Dialect Issues
- PCC-ND500 (1985-1988 ACE sources)
- NDIX-C (1988-1991 NDIX sources)
- Different time periods, possibly different standards

## Investigation Needed

### 1. Find NDIX-C Compiler Output
```bash
# Look for C compiler in NDIX-C that generates assembly
find <drive-e>/Dev/Ronny/NDIX-C -name "cc" -o -name "pcc"

# Find example .s files
find <drive-e>/Dev/Ronny/NDIX-C -name "*.s" -o -name "*.asm"

# Compare with PCC-ND500 output
diff ndix_example.s pcc_nd500_example.s
```

### 2. Check NDIX-C Documentation
```bash
# Look for assembler manual/docs
find <drive-e>/Dev/Ronny/NDIX-C -name "*as*" -name "*.doc" -o -name "*.txt"

# Look for README files
find <drive-e>/Dev/Ronny/NDIX-C/baseline/bin/as -name "README*"
```

### 3. Debug Assembler Crash
```bash
# Run with debugger
gdb bin/as
(gdb) run test_arithmetic.s -o test.o
(gdb) where  # Get stack trace

# Or add -d flag if assembler has debug mode
bin/as -d test_arithmetic.s
```

## Options Forward

### Option 1: Find Compatible Assembler
- Search for assembler that matches PCC-ND500 output syntax
- May exist in ACE sources or other ND-500 toolchains

### Option 2: Translate Assembly Syntax
- Write `asm_translator` tool
- Convert PCC-ND500 syntax → NDIX-C syntax
- Pipeline: `cc → translator → as`

### Option 3: Find/Adapt PCC-ND500 Assembler
- Original PCC-ND500 toolchain should have matching assembler
- Look in ACE sources
- Or in pcc-nd500 historical archives

### Option 4: Fix PCC-ND500 Code Generator
- Update `src/compiler/cc2/table.c` to generate NDIX-C compatible syntax
- Major refactoring of code generator
- Risky but permanent solution

### Option 5: Fix NDIX-C Assembler Parser
- Debug why it crashes on PCC-ND500 syntax
- Add parser support for PCC-ND500 syntax
- Make assembler accept both dialects

## Immediate Actions

### 1. Document Syntax Differences
Create comparison table:
```
PCC-ND500          | NDIX-C        | Purpose
-------------------|---------------|------------------
# comment          | ? comment     | Comments
ents $LFU1         | ? ents        | Enter subroutine
w move $8,b.16     | ? move        | Move instruction
w1 := b.20         | ? :=          | Assignment
w1 + b.24          | ? add         | Addition
go L12             | ? jmp/goto    | Jump
.set LFU1, 28      | ? .set        | Set value
```

### 2. Find Working Example
```bash
# Does NDIX-C have its own C compiler?
ls -la <drive-e>/Dev/Ronny/NDIX-C/baseline/bin/lang/c/

# Find example assembly from NDIX-C toolchain
find <drive-e>/Dev/Ronny/NDIX-C -name "*.s" | xargs head -20
```

### 3. Create Issue Tracker
Document this as blocker:
- **Issue:** PCC-ND500 assembly syntax incompatible with NDIX-C assembler
- **Impact:** Cannot create object files
- **Priority:** CRITICAL
- **Status:** Under investigation

## Impact Assessment

### What Works
- ✅ PCC-ND500 compiler builds
- ✅ Generates assembly output
- ✅ NDIX-C assembler builds
- ✅ Assembler runs

### What Doesn't Work
- ❌ Assembler cannot process compiler output
- ❌ Cannot create object files
- ❌ Cannot test linker
- ❌ No complete toolchain

### Actual Status
**We have two working tools that don't talk to each other.**

It's like having:
- A French-speaking person 🇫🇷 (PCC-ND500)
- A German-speaking person 🇩🇪 (NDIX-C assembler)
- They both exist, but can't communicate!

## Bottom Line

**We successfully integrated NDIX-C tools but discovered they're incompatible with PCC-ND500.**

This is a **critical blocker** for having a working toolchain.

**Next steps:**
1. Investigate syntax differences
2. Find compatible assembler or translator
3. Or fix one component to match the other

---

**Status:** Build successful, integration failed  
**Blocker:** Assembly syntax incompatibility  
**Priority:** CRITICAL - Must resolve before proceeding  
**Investigation:** Required immediately

