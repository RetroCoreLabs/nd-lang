# Project Restructuring Status

**Date:** October 10, 2025  
**Purpose:** Correctly focus PCC-ND500 on ND-500 target, separate ND-100 work

## ✅ Completed Tasks

### 1. Directory Structure Created
- ✅ Created `nd100/` directory for ND-100 project separation
- ✅ Created subdirectories: `docs/{challenges,toolchain}`, `tests`, `planning`, `bin`

### 2. ND-100 Files Moved
- ✅ Moved `docs/toolchain/assembler/ASSEMBLER_ANALYSIS.md` → `nd100/docs/toolchain/assembler/`
- ✅ Moved `docs/toolchain/linker/CREATE_LINKER.md` → `nd100/docs/toolchain/linker/`
- ✅ Moved `bin/as` (ND-100 assembler) → `nd100/bin/nd100-as`
- ✅ Moved `src/linker/` (ND-100 linker design) → `nd100/planning/linker-design/`

### 3. ND-100 Documentation
- ✅ Created comprehensive `nd100/README.md` explaining:
  - Separation from PCC-ND500
  - ND-100 specific challenges
  - Test framework concepts
  - Future work directions

### 4. NDIX-C Tools Located
- ✅ Found NDIX-C sources at `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/`
- ✅ Assembler: `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/as/` (25 .c files)
- ✅ Linker: `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/ld/` (1 ld.c file)

### 5. NDIX-C Tools Copied
- ✅ Copied assembler to `src/as/` (25 source files + headers)
- ✅ Copied linker to `src/ld/` (ld.c)
- ✅ Created Makefiles for both

## ⚠️ Current Issues

### Build Errors in NDIX-C Assembler
The assembler has compilation errors due to conflicts with modern C libraries:

**Problem:**
```c
// as.c line 268 - Custom perror() conflicts with stdlib
perror(str, s1, s2, s3, s4, s5, s6)
```

**Error:**
```
as.c:268:1: warning: conflicting types for 'perror'
/usr/include/stdio.h:804:13: note: previous declaration of 'perror'
```

**Cause:** NDIX-C code from 1988 has custom implementations that now conflict with POSIX standards.

### Solutions Needed

1. **Rename conflicting functions:**
   ```c
   perror → nd_perror  // or as_perror
   ```

2. **Fix old-style declarations:**
   ```c
   // Old style (K&R)
   perror(str, s1, s2)
   char *str;
   
   // Modern (ANSI C)
   void nd_perror(char *str, ...)
   ```

3. **Add missing includes:**
   ```c
   #include <stdlib.h>  // for exit()
   #include <string.h>  // for string functions
   ```

## 📋 Pending Tasks

### Immediate (Assembler Build Fix)
1. ❌ Rename `perror()` to `nd_perror()` or `as_error()` in as.c
2. ❌ Update all calls to use new name
3. ❌ Add missing standard includes
4. ❌ Fix other function conflicts
5. ❌ Successfully build assembler

### Short Term (Linker Build)
1. ❌ Build NDIX-C linker
2. ❌ Fix any compilation issues
3. ❌ Test with simple object file

### Medium Term (Integration)
1. ❌ Test PCC-ND500 → NDIX as → NDIX ld pipeline
2. ❌ Verify assembly syntax compatibility
3. ❌ Document any format differences
4. ❌ Create integration tests

### Documentation Updates
1. ❌ Update main README.md to clarify ND-500 focus
2. ❌ Remove ND-100 references from main docs
3. ❌ Create NDIX-C migration guide
4. ❌ Document build process

## 🎯 Next Steps

### Priority 1: Fix Assembler Build

**File to modify:** `src/as/as.c`

1. Find all custom stdlib/stdio function implementations
2. Rename them to avoid conflicts:
   - `perror` → `nd_perror` or `as_error`
   - Check for other conflicts
3. Update all call sites
4. Add proper includes
5. Test build

### Priority 2: Test ND-500 Pipeline

Once assembler builds:

```bash
# 1. Generate ND-500 assembly
bin/cc -B/path/ -S test.c -o test.s

# 2. Assemble with NDIX as
bin/as test.s -o test.o

# 3. Link with NDIX ld (once linker builds)
bin/ld test.o -o test.out

# 4. Document results
```

### Priority 3: Update Documentation

- Update README.md for ND-500 focus
- Create NDIX-C tools documentation
- Update test strategy for ND-500

## 📊 Project Status

### Before Restructuring
- ❌ Confused ND-100 and ND-500 targets
- ❌ Using incompatible ND-100 tools
- ❌ Documenting wrong architecture

### After Restructuring
- ✅ Clear ND-500 focus
- ✅ ND-100 work properly separated
- ✅ NDIX-C tools imported (needs build fixes)
- ⚠️ Build errors to resolve

### Final Goal
- ✅ Working ND-500 toolchain
- ✅ PCC-ND500 → NDIX as → NDIX ld → executable
- ✅ ND-100 project cleanly separated
- ✅ No architecture confusion

## 📁 New Directory Structure

```
pcc-nd500/
├── src/
│   ├── compiler/        ✅ ND-500 compiler (working)
│   ├── as/              ✅ NDIX-C assembler (copied, needs build fix)
│   └── ld/              ✅ NDIX-C linker (copied, not yet built)
│
├── bin/
│   ├── cc, cc1, cc2     ✅ Compiler binaries
│   ├── as               ⏳ Will be NDIX assembler (when built)
│   └── ld               ⏳ Will be NDIX linker (when built)
│
├── tests/
│   ├── 1_compiler/      ✅ ND-500 syntax tests
│   ├── 2_assembler/     📋 For NDIX as tests
│   ├── 3_linker/        📋 For NDIX ld tests
│   └── ...
│
├── nd100/               ✅ ND-100 project (separate)
│   ├── README.md        ✅ Explains separation
│   ├── docs/            ✅ ND-100 documentation
│   ├── bin/             ✅ nd100-as (reference)
│   └── planning/        ✅ linker-design/
│
└── docs/                ⏳ Needs ND-500 updates
```

## 🔧 Technical Notes

### NDIX-C Assembler Files (25 files)
- Main: as.c
- Arithmetic: arithmetic.c
- Expression handling: expr1.c, expr2.c
- Symbol table: symtab.c
- Instruction tables: instrs.c, optable.c
- Output: pass2.c, intfiles.c
- Headers: codetab.h, instrtab.h, externals.h, etc.

### NDIX-C Linker Files (1 file)
- Single file: ld.c (53KB)

### Build Environment
- Compiler: gcc
- Flags: -g -Wall (with suppressions for old code)
- Target: ND-500 assembly/object format

## 📚 References

- **NDIX-C Source:** `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/`
- **GitHub:** `https://github.com/RonnyA/ndix-c`
- **ND-100 Project:** `nd100/README.md`
- **Plan Document:** `update-createlinker-md.plan.md`

---

**Status:** In progress - Build fixes needed  
**Next:** Fix assembler compilation errors  
**Goal:** Working ND-500 toolchain (compile → assemble → link)

