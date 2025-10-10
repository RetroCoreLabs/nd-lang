# NDIX-C Build Strategy - Conservative Approach

## Critical Discovery

**From NDIX-C readme.md:**
> "Ndix-C uses the PCC-500 compiler from ACE"

**This means:**
1. ✅ NDIX-C assembler/linker DESIGNED for PCC-500 output
2. ✅ Should be 100% compatible
3. ✅ They were tested together on real systems
4. ⚠️ Crashes likely from our build environment, not code incompatibility

## Conservative Build Strategy

### Principle: Change ONLY What's Absolutely Necessary

**DO change:**
1. Function names that conflict with POSIX (perror, round)
2. Add necessary #includes for build
3. Fix obvious build errors

**DON'T change:**
1. Algorithm logic
2. Data structures (unless proven wrong)
3. NULL checks (unless proven necessary)
4. Code flow

### Header File Strategy

**Key insight:** NDIX-C was built ON ND-500 systems where:
```c
#include <a.out.h>  // Was ND-500 system header
```

**For cross-compilation on Linux:**
We need ND-500 target format, not Linux format.

**Sources for correct format:**
1. Check if NDIX-C shipped system headers
2. Extract from working NDIX-C binaries
3. Check PCC-500 sources for format definition
4. Use BSD 4.3 a.out.h as base (NDIX-C based on 4.3BSD)

## Minimal Required Changes

### 1. as.c - Function Rename Only
```c
// Change perror() calls to as_perror()
// Define as_perror() at end of file
// NO other logic changes
```

### 2. ld.c - Function Rename Only
```c
// Change round() to ld_round()
// NO other changes
```

### 3. Build System Only
```c
// Makefile with proper flags
// NO source code modifications
```

## Testing Strategy

### Test 1: Does Original NDIX-C Assembler Work?

Try to build with MINIMAL changes:
```bash
# Only fix build-breaking issues
# Don't add NULL checks yet
# Test if it works without my "fixes"
```

**If it works:** My NULL checks were unnecessary/wrong  
**If it crashes:** Original code has bugs, needs careful fixes

### Test 2: What Input Works?

Test original NDIX-C assembler on:
```bash
# 1. Minimal assembly
.text
_main:
    ret

# 2. NDIX-C's own examples
<drive-e>/Dev/Ronny/NDIX-C/baseline/lib/libc/compat-4.1/reset.s

# 3. PCC-500 output
tests/1_compiler/arithmetic/test_arithmetic.s
```

**This reveals:** What syntax it actually supports

## Next Actions

1. **Find BSD 4.3 a.out.h** - Since NDIX-C based on 4.3BSD
2. **Use that as ND-500 format** - Should be correct
3. **Build with minimal changes** - Just conflicts, no logic
4. **Test systematically** - See what actually works

---

**Philosophy:** Trust the original code first, modify only when proven necessary.

