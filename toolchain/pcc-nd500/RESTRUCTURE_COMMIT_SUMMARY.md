# Major Restructuring: ND-500 Focus + ND-100 Separation

## Summary

Restructured project to correctly focus on **ND-500** (32-bit) architecture and separated **ND-100** (16-bit) work into dedicated directory. Imported NDIX-C assembler and linker for proper ND-500 toolchain.

## The Problem We Fixed

**What was wrong:**
- Repository was confused about target architecture
- Mixing ND-500 compiler with ND-100 assembler/linker
- Documentation mixed two different architectures
- Testing ND-500 output against incompatible ND-100 tools

**Root cause:**
- PCC-ND500 → targets ND-500 (32-bit) ✅
- PCC for ND-100 → different project (16-bit word-addressed) 
- We were treating them as the same! ❌

## Changes Made

### 1. Created ND-100 Separation (`nd100/`)

**New directory structure:**
```
nd100/
├── README.md              Comprehensive documentation
├── docs/
│   ├── challenges/        (Reserved for ND-100 challenges docs)
│   └── toolchain/
│       ├── assembler/     ASSEMBLER_ANALYSIS.md (moved)
│       └── linker/        CREATE_LINKER.md (moved)
├── bin/
│   └── nd100-as           ND-100 assembler (moved from bin/as)
├── planning/
│   └── linker-design/     ND-100 linker design (moved from src/linker/)
└── tests/
    ├── concepts/          (Reserved for test concepts)
    └── framework/         (Reserved for framework ideas)
```

**Files moved:**
- `docs/toolchain/assembler/ASSEMBLER_ANALYSIS.md` → `nd100/docs/toolchain/assembler/`
- `docs/toolchain/linker/CREATE_LINKER.md` → `nd100/docs/toolchain/linker/`
- `bin/as` → `nd100/bin/nd100-as`
- `src/linker/` → `nd100/planning/linker-design/`

### 2. Imported NDIX-C Tools

**Source:** `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/`

**Copied:**
- **Assembler** → `src/as/` (25 source files + headers)
  - Main: as.c, arithmetic.c, expr1.c, expr2.c
  - Symbol table: symtab.c
  - Instructions: instrs.c, optable.c
  - Output: pass2.c, intfiles.c
  - Headers: codetab.h, instrtab.h, externals.h, etc.

- **Linker** → `src/ld/` (1 file)
  - ld.c (53KB)

**Created:**
- `src/as/Makefile` - Build system for assembler
- `src/ld/Makefile` - Build system for linker

### 3. Updated Documentation

**README.md changes:**
- Title: "PCC-ND100" → "PCC-ND500"
- Target: "16-bit word-addressed ND-100" → "32-bit ND-500"
- Added: NDIX-C integration
- Added: Link to nd100/ directory for ND-100 work
- Updated: Project status and features

**New documents:**
- `nd100/README.md` - Comprehensive ND-100 project documentation
- `RESTRUCTURING_STATUS.md` - Current status and next steps
- `CRITICAL_BUG_FOUND.md` - Documenting the incompatibility discovery
- `TESTING_REALITY_CHECK.md` - Test suite analysis

### 4. Directory Structure Changes

**Before:**
```
pcc-nd500/
├── src/
│   ├── compiler/        ✅ ND-500 compiler
│   └── linker/          ❌ ND-100 linker (wrong!)
├── bin/
│   └── as               ❌ ND-100 assembler (wrong!)
└── docs/
    └── toolchain/       ❌ Mixed ND-100 docs
```

**After:**
```
pcc-nd500/
├── src/
│   ├── compiler/        ✅ ND-500 compiler
│   ├── as/              ✅ NDIX-C ND-500 assembler
│   └── ld/              ✅ NDIX-C ND-500 linker
├── bin/
│   ├── cc, cc1, cc2     ✅ Compiler binaries
│   ├── as               ⏳ Will be NDIX as (when built)
│   └── ld               ⏳ Will be NDIX ld (when built)
├── nd100/               ✅ ND-100 project (separated)
│   ├── README.md
│   ├── docs/            ✅ ND-100 specific docs
│   ├── bin/             ✅ nd100-as
│   └── planning/        ✅ ND-100 linker design
└── docs/                ✅ ND-500 focused (cleaned)
```

## Current Status

### ✅ Completed
1. ND-100 work separated into `nd100/` directory
2. NDIX-C tools copied to project
3. Makefiles created
4. Documentation updated
5. Clear architecture focus established

### ⚠️ Known Issues
1. **NDIX-C assembler build errors** - Conflicts with modern stdlib
   - Custom `perror()` conflicts with POSIX `perror()`
   - Old K&R style declarations
   - Needs renaming and modernization

2. **NDIX-C linker not yet built** - Pending assembler fix

### 📋 Next Steps
1. Fix assembler compilation (rename conflicting functions)
2. Build linker
3. Test ND-500 pipeline: PCC-ND500 → NDIX as → NDIX ld
4. Verify assembly syntax compatibility
5. Create integration tests

## Technical Details

### NDIX-C Source Location
- **Local:** `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/`
- **GitHub:** `https://github.com/RonnyA/ndix-c`

### Build Environment
- **Compiler:** gcc
- **Flags:** `-g -Wall -Wno-deprecated-declarations`
- **Target:** ND-500 (32-bit architecture)

### Correct Toolchain Pipeline

**Before (WRONG):**
```
PCC-ND500 → ND-100 assembler ❌ INCOMPATIBLE
```

**After (CORRECT):**
```
PCC-ND500 → NDIX-C assembler → NDIX-C linker → ND-500 executable ✅
```

## Impact

### Clarity
- ✅ Clear separation of ND-500 and ND-100 projects
- ✅ No more architecture confusion
- ✅ Proper toolchain for each target

### Correctness
- ✅ ND-500 tools for ND-500 compiler
- ✅ ND-100 work preserved but separated
- ✅ Can develop both without interference

### Future Work
- ✅ ND-500: Fix NDIX-C build, complete toolchain
- ✅ ND-100: Independent development in `nd100/`
- ✅ Clear documentation for both

## Files Changed

### Created (11 files)
- `nd100/README.md`
- `nd100/docs/toolchain/assembler/` (directory + moved file)
- `nd100/docs/toolchain/linker/` (directory + moved file)
- `src/as/` (25 files + Makefile)
- `src/ld/` (1 file + Makefile)
- `RESTRUCTURING_STATUS.md`
- `CRITICAL_BUG_FOUND.md` (earlier)
- `TESTING_REALITY_CHECK.md` (earlier)

### Modified (2 files)
- `README.md` - Updated for ND-500 focus
- Various documentation cleanups

### Moved (4 items)
- `docs/toolchain/assembler/ASSEMBLER_ANALYSIS.md` → `nd100/docs/toolchain/assembler/`
- `docs/toolchain/linker/CREATE_LINKER.md` → `nd100/docs/toolchain/linker/`
- `bin/as` → `nd100/bin/nd100-as`
- `src/linker/` → `nd100/planning/linker-design/`

## Commit Message

```
refactor: Restructure for ND-500 focus, separate ND-100 project

BREAKING CHANGE: Major project restructuring

- Correctly focus PCC-ND500 on ND-500 (32-bit) target
- Separate ND-100 (16-bit) work to nd100/ directory
- Import NDIX-C assembler and linker for ND-500 toolchain
- Move ND-100 specific docs and tools to nd100/
- Update README to clarify ND-500 target
- Create Makefiles for NDIX-C tools

Architecture clarity:
- PCC-ND500 → ND-500 (32-bit) ✅
- ND-100 PCC → separate project in nd100/ ✅
- No more confusion between targets

NDIX-C integration:
- Copied assembler from <drive-e>/Dev/Ronny/NDIX-C/baseline/bin/as/
- Copied linker from <drive-e>/Dev/Ronny/NDIX-C/baseline/bin/ld/
- Created build infrastructure
- Build fixes needed (known issue with stdlib conflicts)

Files moved:
- docs/toolchain/assembler/ASSEMBLER_ANALYSIS.md → nd100/
- docs/toolchain/linker/CREATE_LINKER.md → nd100/
- bin/as → nd100/bin/nd100-as
- src/linker/ → nd100/planning/linker-design/

See RESTRUCTURING_STATUS.md for details and next steps.
```

## References

- **Plan:** `update-createlinker-md.plan.md`
- **Status:** `RESTRUCTURING_STATUS.md`
- **ND-100 Info:** `nd100/README.md`
- **NDIX-C:** `https://github.com/RonnyA/ndix-c`

---

**Date:** October 10, 2025  
**Impact:** Major restructuring, no backward compatibility  
**Status:** In progress - NDIX-C build fixes needed  
**Goal:** Working ND-500 toolchain with proper architecture separation

