# NDIX-C Integration Status

**Date:** October 10, 2025  
**Purpose:** Integrate NDIX-C assembler and linker for ND-500 cross-compilation toolchain

## ✅ What We've Accomplished

### 1. Project Restructuring Complete
- ✅ Created `nd100/` directory for ND-100 project separation
- ✅ Moved all ND-100 documentation to `nd100/docs/`
- ✅ Moved ND-100 assembler binary to `nd100/bin/nd100-as`
- ✅ Moved ND-100 linker design to `nd100/planning/linker-design/`
- ✅ Updated README.md to clarify ND-500 cross-compiler focus

### 2. NDIX-C Tools Copied
- ✅ Assembler source: `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/as/` → `src/as/` (25 files)
- ✅ Linker source: `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/ld/` → `src/ld/` (1 file)
- ✅ Created Makefiles for both

### 3. Build System Adaptations
- ✅ Created `src/as/Makefile` for NDIX-C assembler
- ✅ Created `src/ld/Makefile` for NDIX-C linker
- ✅ Created `src/as/nd500_aout.h` - ND-500 a.out format header (cross-compilation)
- ✅ Fixed `perror()` naming conflict → `as_error()`
- ✅ Added include guards to `structs.h`
- ✅ Fixed `literals.h` to use ND-500 a.out format instead of host system format
- ✅ Fixed `stab.c` FILE pointer declaration bug
- ✅ Added missing includes (`<stdlib.h>`, `<string.h>`)

## ⚠️ Current Build Status

### NDIX-C Assembler
**Status:** ❌ Build fails at linking stage

**Issue:** `yyless` undefined reference

**Cause:** The assembler uses lex/yacc for parsing:
- `lex.l` → generates `lex.c` (lexer)
- `parse.y` → generates `parse.c` (parser)

The copied `lex.c` was generated with old lex tool and references `yyless()` function.

**Modern flex doesn't generate compatible code from old lex.l**

### NDIX-C Linker
**Status:** ⏳ Not yet built (waiting for assembler)

### Compiler (PCC-ND500)
**Status:** ✅ Builds successfully, generates ND-500 assembly

## 🎯 Cross-Compilation Architecture

### What This Is

**PCC-ND500 is a cross-compiler:**

```
Host System (Linux/BSD/x86_64)
    ↓
PCC-ND500 Compiler (runs on host)
    ↓
ND-500/ND-5000 assembly code (target)
    ↓
NDIX-C Assembler (runs on host)
    ↓
ND-500/ND-5000 object files (target)
    ↓  
NDIX-C Linker (runs on host)
    ↓
ND-500/ND-5000 executable (target)
    ↓
ND-500 Emulator (future - runs on host, executes target code)
```

**Key point:** All tools run on modern Linux but generate code for ND-500/ND-5000 target.

### File Format Issues (Fixed)

**Problem:** `literals.h` was including host system's `<a.out.h>`  
**Solution:** Created `nd500_aout.h` with ND-500 target format  
**Result:** ✅ Correct cross-compilation headers

## 🔧 Build Error Details

### yyless() Undefined Reference

**Error:**
```
/usr/bin/ld: lex.o: in function `yylex':
lex.c:532: undefined reference to `yyless'
```

**Analysis:**
- `lex.c` line 532 calls `yyless()`
- `yyless()` is a lex-generated function
- The copied `lex.c` was generated with old lex (1988)
- Modern systems use `flex` which has different internals

**Options:**

### Option 1: Use Prebuilt Binaries (RECOMMENDED)
Find or compile NDIX-C assembler on a compatible system and use the binary.

**Pros:**
- Simplest approach
- Guaranteed compatibility
- Works immediately

**Cons:**
- Need to find/build binary elsewhere
- Platform-dependent

### Option 2: Fix lex/yacc Generation
Regenerate `lex.c` and `parse.c` using modern flex/bison.

**Pros:**
- Builds from source
- Maintainable

**Cons:**
- lex.l incompatible with modern flex
- Significant porting effort needed
- May introduce bugs

### Option 3: Build in Vintage Environment
Use old toolchain (lex, yacc, gcc 2.x) to build.

**Pros:**
- Original build process
- No source changes needed

**Cons:**
- Requires vintage tools
- Not reproducible on modern systems

### Option 4: Stub yyless()
Define a minimal `yyless()` function to satisfy linker.

**Pros:**
- Quick hack to get building

**Cons:**
- May break lexer functionality
- Not a real solution

## 📋 Recommended Next Steps

### Immediate: Search for Prebuilt Binary

```bash
# Check if NDIX-C has prebuilt 'as' binary
find <drive-e>/Dev/Ronny/NDIX-C -name "as" -type f -executable

# Or check GitHub releases
# https://github.com/RonnyA/ndix-c/releases
```

### Alternative: Build on Compatible System

If you have access to:
- Older Linux (with traditional lex/yacc)
- BSD system with lex
- Docker container with vintage tools

Build there and copy binary.

### Fallback: Stub Implementation

For now, create minimal stub to get linking:

```c
// In a new file: src/as/lex_compat.c
int yyless(int n) {
    /* Stub - may need proper implementation */
    return n;
}
```

## 📊 Project Status Summary

### ✅ Completed
1. Source code reorganized (compiler in subdirectories)
2. ND-100 work separated to `nd100/`
3. README updated for ND-500 focus
4. NDIX-C tools copied
5. Build system created
6. Cross-compilation headers fixed
7. Most build errors resolved

### ⚠️ Blocked
1. NDIX-C assembler - `yyless()` linking error
2. NDIX-C linker - waiting for assembler
3. Full toolchain testing - waiting for assembler + linker

### 🎯 Goal
Working ND-500 cross-compiler toolchain:
- Compiler ✅ (PCC-ND500)
- Assembler ⚠️ (NDIX-C - build issue)
- Linker ⏳ (NDIX-C - not yet attempted)
- Emulator 📋 (future)

## 📚 Files Modified/Created

### Modified (5 files)
- `src/as/as.c` - Renamed `perror()` to `as_error()`
- `src/as/literals.h` - Use `nd500_aout.h` instead of system `<a.out.h>`
- `src/as/structs.h` - Added include guards
- `src/as/asci.c` - Added `<stdlib.h>`, `<string.h>`
- `src/as/pass2.c` - Added `<string.h>`, use `nd500_aout.h`
- `src/as/stab.c` - Fixed `FILE *obj_fptr` declaration

### Created (3 files)
- `src/as/Makefile` - Build system for assembler
- `src/as/nd500_aout.h` - ND-500 target a.out format
- `src/ld/Makefile` - Build system for linker (not yet used)

## 🔍 Next Actions

**Priority 1:** Get assembler building
- Search for prebuilt NDIX-C assembler binary
- Or build in compatible environment
- Or implement yyless() stub

**Priority 2:** Build linker
- Once assembler works, build linker

**Priority 3:** Test pipeline
- Compile test.c → asm
- Assemble asm → obj
- Link obj → executable

**Priority 4:** Document success
- Update README with build instructions
- Create integration test
- Demonstrate working toolchain

---

**Current blocker:** lex/yacc compatibility  
**Workaround available:** Use prebuilt binary or stub function  
**Long-term solution:** Port lex.l to modern flex


