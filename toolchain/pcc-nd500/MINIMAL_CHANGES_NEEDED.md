# Minimal Changes Required for NDIX-C Cross-Compilation

## Analysis of Required Changes

### 1. Function Name Conflicts (MUST FIX)

**Issue:** `perror()` in as.c conflicts with POSIX `perror()`  
**Change:** Rename to `as_error()` or `as_perror()`  
**Reason:** Build error, not optional  
**Risk:** None - just renaming

**Issue:** `round()` in ld.c conflicts with math.h `round()`  
**Change:** Rename to `ld_round()`  
**Reason:** Build error  
**Risk:** None - just renaming

### 2. Header Files for Cross-Compilation (MUST UNDERSTAND)

**Original:**
```c
#include <a.out.h>  // In literals.h, pass2.c, ld.c
```

**Problem:**
- When built on NDIX/ND-500 system (original): `<a.out.h>` = ND-500 format ✅
- When built on Linux (cross-compile): `<a.out.h>` = Linux x86_64 format ❌

**Options:**

#### Option A: Use System <a.out.h> (WRONG)
```c
#include <a.out.h>  // Gets Linux format - WRONG for ND-500 target!
```
**Result:** Generates Linux format files, not ND-500 ❌

#### Option B: Create ND-500 Target Header (CORRECT)
```c
#include "nd500_aout.h"  // Defines ND-500 target format
```
**Result:** Generates ND-500 format files ✅

#### Option C: Find Original NDIX <a.out.h> (IDEAL)
```bash
# Find NDIX system's original a.out.h
find <drive-e>/Dev/Ronny/NDIX-C -path "*/sys/*" -name "a.out.h"
# Copy to src/include/nd500_aout.h
```
**Result:** Uses exact original ND-500 format ✅✅

### 3. Include Guards (SHOULD FIX)

**Issue:** `structs.h` missing include guards  
**Symptom:** Redefinition errors when included multiple times  
**Change:** Add `#ifndef STRUCTS_H`  
**Risk:** None - standard practice

### 4. Missing Standard Headers (MUST FIX)

**Issue:** Old code doesn't include `<stdlib.h>`, `<string.h>`  
**Symptom:** Implicit function declarations  
**Change:** Add includes where needed  
**Risk:** Low - just declarations

### 5. NULL Pointer Bugs (ANALYSIS NEEDED)

**Question:** Are these in original code or did I introduce them?

**Test:** Build original code with sanitizer and test

**If pre-existing:**
- These are latent bugs in 1988 code
- May have worked on their specific inputs
- Need defensive NULL checks

**If introduced:**
- Rollback my changes
- Find correct approach

## Recommended Approach

### Step 1: Find Original NDIX <a.out.h>

```bash
# Search NDIX-C thoroughly
find <drive-e>/Dev/Ronny/NDIX-C -name "a.out.h" -o -name "exec.h"

# Check kernel sources
ls <drive-e>/Dev/Ronny/NDIX-C/kernel/*/include/
ls <drive-e>/Dev/Ronny/NDIX-C/baseline/*/include/

# Check sys includes  
find <drive-e>/Dev/Ronny/NDIX-C -path "*/sys/a.out.h"
```

### Step 2: Apply Only Essential Changes

**Essential (build won't work without):**
1. ✅ Rename `perror` → `as_error`
2. ✅ Rename `round` → `ld_round`
3. ✅ Add include guards to structs.h
4. ❓ Use correct a.out.h (original or recreated)

**NOT changing:**
- Original logic
- Algorithm flow
- Data structures

### Step 3: Test Original Behavior

Build with sanitizer and test on:
1. Minimal assembly (works?)
2. NDIX-C's own assembly examples
3. PCC-ND500 output

**This will show if bugs are:**
- ✅ Pre-existing (in original)
- ❌ Introduced (by my changes)

### Step 4: Minimal NULL Checks Only If Needed

If crashes are pre-existing, add ONLY the minimal NULL checks needed to:
- Make it work
- Not change intended behavior
- Document what/why

## Key Insight

**For cross-compilation, we MUST have ND-500 format headers.**

The question is: Use the correct original headers, or recreate them?

**Best approach:** Find original NDIX system headers if possible.

---

**Next:** Search exhaustively for original ND-500 a.out.h in NDIX-C tree

