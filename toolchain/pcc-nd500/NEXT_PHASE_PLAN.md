# Next Phase Planning - Completing the ND-500 Toolchain

**Date:** October 10, 2025  
**Commit:** 286a910  
**Current Status:** Restructured, assembler/linker copied but not functional

## What We Have Now

### ✅ Working Components

1. **Compiler (PCC-ND500)**
   - Builds successfully
   - Generates ND-500 assembly
   - 34/34 tests passing
   - Well-organized source structure

2. **Test Infrastructure**
   - Complete test framework
   - CI/CD with GitHub Actions
   - Auto-generated results
   - Dynamic badges

3. **Project Structure**
   - ND-500 focus clear
   - ND-100 work separated
   - Professional organization
   - Comprehensive documentation

### 🚧 In Progress

1. **NDIX-C Assembler**
   - ✅ Source copied
   - ✅ Builds (with fixes)
   - ❌ Crashes on PCC-500 output
   - ❓ Need proper headers

2. **NDIX-C Linker**
   - ✅ Source copied
   - ❌ Build errors
   - ❓ Need header resolution

## Critical Questions to Resolve

### 1. ND-500 System Headers

**Question:** Where are the original ND-500/NDIX `a.out.h` and related headers?

**Importance:** CRITICAL for cross-compilation

**Options to explore:**
- GitHub NDIX-C repository (check for include/ directories)
- `<drive-e>/Dev/Ronny/NDIX-C` (search more thoroughly)
- Extract from NDIX-C kernel sources
- Use BSD 4.3 headers as base (NDIX-C derived from 4.3BSD)

**Action:**
```bash
# Search GitHub
git clone https://github.com/RonnyA/ndix-c
find ndix-c -name "a.out.h"

# Or extract from NDIX documentation
```

### 2. NDIX-C Assembler Runtime Crashes

**Findings:**
- Builds successfully
- Crashes with NULL pointer errors on PCC-500 output
- Sanitizer found 6+ issues

**Questions:**
a) Are these bugs in original 1988 code?
b) Did my modifications introduce them?
c) Did original NDIX-C work with PCC-500 or need fixes?

**Testing needed:**
- Build 100% original code (minimal changes)
- Test on simple inputs
- Test on NDIX-C's own assembly examples
- Compare behavior

### 3. Alternative Approaches

**Question:** Should we:

a) **Continue fixing NDIX-C tools** (current approach)
   - Pro: Learn the code, full control
   - Con: Time-consuming, many unknowns
   - Time: 1-2 weeks?

b) **Find/use prebuilt NDIX binaries**
   - Pro: Immediate functionality
   - Con: Platform dependent, not from source
   - Time: 1 day if binaries exist

c) **Find original PCC-500 assembler/linker**
   - Pro: Guaranteed compatibility
   - Con: May not exist or be findable
   - Time: Unknown

d) **Write minimal ND-500 assembler/linker**
   - Pro: Clean, modern code, perfect fit
   - Con: Large effort
   - Time: 2-4 weeks

## Proposed Investigation Plan

### Phase 1: Understand Original NDIX-C Build (1-2 days)

**Tasks:**
1. Search GitHub NDIX-C for headers
2. Check if NDIX-C has build documentation
3. Look for original Makefiles
4. Find example working builds

**Deliverable:** Know how NDIX-C was originally built

### Phase 2: Minimal Working Build (2-3 days)

**Tasks:**
1. Get correct ND-500 headers
2. Apply ONLY essential fixes:
   - Function rename conflicts
   - Include guards
   - Missing includes
3. NO NULL checks unless proven necessary
4. Test if assembler works on simple input

**Deliverable:** NDIX-C tools building with minimal changes

### Phase 3: Compatibility Testing (1-2 days)

**Tasks:**
1. Test assembler on NDIX-C's own assembly files
2. Test assembler on PCC-500 output
3. Document what works vs what fails
4. Identify exact incompatibilities

**Deliverable:** Know if syntax translation needed

### Phase 4: Fix or Translate (1 week)

**Depending on Phase 3 results:**

**If mostly compatible:**
- Fix remaining NULL pointer bugs
- Add defensive checks
- Complete integration

**If incompatible syntax:**
- Document syntax differences
- Write translator tool
- Or update compiler backend

**Deliverable:** Working toolchain or clear path forward

## Research Tasks

### Task 1: GitHub NDIX-C Deep Dive

```bash
git clone https://github.com/RonnyA/ndix-c /tmp/ndix-c
cd /tmp/ndix-c

# Search for headers
find . -name "a.out.h" -o -name "exec.h" -o -name "nlist.h"

# Search for build docs
find . -name "README*" -o -name "BUILD*" -o -name "INSTALL*"

# Search for Makefiles
find baseline/bin/as -name "Makefile" -o -name "makefile"

# Search for example assembly
find . -name "*.s" -path "*/examples/*" -o -name "*.asm"
```

### Task 2: BSD 4.3 Headers

Since NDIX-C based on 4.3BSD:
```bash
# Check BSD sources you have
ls <drive-e>/Dev/Ronny/BSD/Sources/

# Extract 4.3BSD a.out.h if available
# Use as base for ND-500 format
```

### Task 3: PCC-500 Sources

**Question:** Do we have original PCC-500 sources beyond compiler?

Check if ACE PCC-500 distribution included:
- Assembler
- Linker  
- System headers
- Documentation

## Decision Points

### Decision 1: Header Source

**Options:**
- A) Find original NDIX headers (BEST)
- B) Use BSD 4.3 headers (GOOD)
- C) Recreate from documentation (OK)
- D) Extract from binaries (LAST RESORT)

**Waiting for:** Your input on where to find them

### Decision 2: Bug Fixing Approach

**Options:**
- A) Fix all NULL pointer bugs (THOROUGH)
- B) Minimal fixes only (CONSERVATIVE)
- C) Use prebuilt binaries (PRAGMATIC)
- D) Write new tools (LONG-TERM)

**Waiting for:** Your preference

### Decision 3: Timeline

**Options:**
- A) Get working ASAP (use binaries)
- B) Do it right (fix from source)
- C) Parallel (use binaries while fixing source)

**Waiting for:** Your priority

## Success Criteria

**Minimum:**
- ✅ Compile C → ND-500 assembly
- ✅ Assemble → ND-500 object files
- ✅ Link → ND-500 executables
- 📋 Validate format (without emulator)

**Ideal:**
- Above PLUS:
- ✅ Built from source (not binaries)
- ✅ ND-500 emulator integration
- ✅ Execution validation tests
- ✅ Complete test coverage

## Current Blockers

1. **Missing ND-500 headers** - Need for correct cross-compilation
2. **NDIX-C crashes** - NULL pointer bugs
3. **Linker build** - Header conflicts

All solvable, but need direction on approach.

---

**Status:** Committed at 286a910, pushed to main  
**Next:** Await guidance on headers, approach, and priorities  
**Ready for:** Investigation phase or pragmatic workarounds

