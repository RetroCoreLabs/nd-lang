# Need Guidance: NDIX-C Integration

## Critical Discovery

From `<drive-e>/Dev/Ronny/NDIX-C/readme.md`:
> **"Ndix-C uses the PCC-500 compiler from ACE"**

**This means:**
- ✅ NDIX-C assembler/linker were DESIGNED for PCC-500 output
- ✅ They SHOULD be 100% compatible
- ✅ Same compiler we have!

**Therefore:** The crashes are likely from:
1. My modifications (introduced bugs)
2. Build environment differences (Linux vs ND-500)
3. Missing system headers (a.out.h for ND-500)

## What I Need

### 1. ND-500 System Headers

**Question:** Where can I find the original ND-500/NDIX `a.out.h` header?

**Searched:**
- ❌ `<drive-e>/Dev/Ronny/NDIX-C/baseline/usr.5include/` - Not found
- ❌ `<drive-e>/Dev/Ronny/NDIX-C/kernel/MASTER/sys/` - Not found
- ❌ `<drive-e>/Dev/Ronny/NDIX-C/baseline/bin/lang/*/include/` - Not found
- ❌ BSD sources SRC/7, SRC/8 - Not found

**Options:**
a) Is there a different location in NDIX-C?
b) Is it on GitHub? https://github.com/RonnyA/ndix-c
c) Should I extract from a working NDIX binary?
d) Can you point me to the correct location?

### 2. Build Verification

**Question:** Do you have a working NDIX-C assembler binary I can test against?

**Purpose:** To verify if:
- Original assembler works on PCC-500 output
- Or if there are known issues

### 3. Header Strategy Confirmation

**For cross-compilation, which is correct?**

a) **Use Linux <a.out.h>** (defines Linux format) ❌  
   - Wrong target format
   - Won't generate ND-500 binaries

b) **Create custom nd500_aout.h** (my current approach) ❓
   - Defines ND-500 format
   - But is my format definition correct?

c) **Use original NDIX <a.out.h>** (ideal) ✅
   - Guaranteed correct
   - But where is it?

d) **Use BSD 4.3 <a.out.h>** (since NDIX-C based on 4.3BSD) ❓
   - Close to correct
   - May need ND-500 specific modifications

## What I've Done

### Changes to NDIX-C Source

**Minimal necessary changes:**
1. ✅ `perror` → `as_error` (avoid stdlib conflict)
2. ✅ `round` → `ld_round` (avoid math.h conflict)
3. ❓ `#include <a.out.h>` → `#include "nd500_aout.h"` (cross-compilation)
4. ❓ Added NULL checks in optable.c (defensive programming)
5. ❓ Created lex_compat.c (stub for yyless)

**Question:** Which of these are correct/necessary?

### Current Status

**Assembler:**
- ✅ Builds with my changes
- ❌ Crashes on PCC-500 output (NULL pointer bugs)
- ❓ Are crashes from original code or my changes?

**Linker:**
- ⚠️ Build errors (header conflicts)
- ❓ Need correct headers

## Recommended Next Steps

### Option A: Use Prebuilt Binaries (FASTEST)
If you have working NDIX-C assembler/linker binaries:
1. Copy to `bin/as` and `bin/ld`
2. Test with PCC-500 output
3. Document if they work

### Option B: Find Correct Headers (BEST)
If you can locate original ND-500 system headers:
1. Copy to `src/include/`
2. Use those instead of my nd500_aout.h
3. Rebuild with minimal changes

### Option C: Test Original Code (DIAGNOSTIC)
Let me build 100% original NDIX-C code (no changes except perror rename) and test:
1. Does it build?
2. Does it crash?
3. On what input?

This will prove if issues are pre-existing or introduced.

## Questions for You

1. **Do you know where the original ND-500/NDIX system headers are?**
   - Specifically `a.out.h`, `exec.h`
   - These define the TARGET format

2. **Do you have working NDIX-C binaries (as, ld)?**
   - Either from NDIX-C build or other source
   - We can test compatibility directly

3. **Should I continue fixing NULL pointer bugs?**
   - Or find/use prebuilt binaries instead?

4. **Is there NDIX-C documentation about the build process?**
   - Original Makefiles?
   - Build instructions?
   - Expected environment?

## Current Recommendation

**PAUSE fixing bugs until we:**
1. ✅ Get correct ND-500 headers (or confirm mine are right)
2. ✅ Verify original code behavior
3. ✅ Decide on minimal vs comprehensive fix strategy

**This ensures we don't:**
- ❌ Fix bugs that don't exist
- ❌ Break working code
- ❌ Go down wrong path

---

**Status:** Awaiting guidance on headers and strategy  
**Achievement:** Identified the core issues clearly  
**Need:** Original ND-500 headers or working binaries to proceed correctly

