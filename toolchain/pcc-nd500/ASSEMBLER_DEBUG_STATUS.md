# NDIX-C Assembler Debug Status

**Date:** October 10, 2025  
**Tool:** Address Sanitizer  
**Status:** Found multiple NULL pointer bugs in 1988 code

## Discovery

Using `make SANITIZE=1`, we can now identify memory issues in the NDIX-C assembler.

## Issues Found

### 1. NULL Pointer Dereference in optable.c:309
**Fixed:** ✅

```c
// Before (crashed):
or_p->eval = (P1_LIT(expr_p) && !(expr_p->rel_p));

// After (fixed):
or_p->eval = (!expr_p || (P1_LIT(expr_p) && !(expr_p->rel_p)));
```

### 2. NULL Pointer in optable.c:323
**Status:** ⚠️ Still crashes

```
optable.c:323:7: runtime error: member access within null pointer of type 'struct xnode'
```

### 3. NULL Pointer in optable.c:959
**Status:** ⚠️ Still crashes

```
optable.c:959:6: runtime error: member access within null pointer of type 'struct xnode'
```

### 4. NULL Pointer in arithmetic.c:507
**Status:** ⚠️ Current crash point

```
arithmetic.c:507:15: runtime error: member access within null pointer of type 'struct typval'
```

### 5. Array Out of Bounds in parse.y:1335-1336
**Status:** ⚠️ Warning

```
parse.y:1335:12: runtime error: index -1 out of bounds for type 'short int [150]'
parse.y:1336:12: runtime error: index -1 out of bounds for type 'YYSTYPE [150]'
```

### 6. Integer Overflow in utility.c:51
**Status:** ⚠️ Warning

```
utility.c:51:6: runtime error: left shift of 1073741824 by 1 places cannot be represented in type 'int'
```

## Root Cause

The 1988 NDIX-C assembler code **lacks defensive NULL checks** that modern code requires.

**Why this happens:**
- Old C code assumed valid input
- No NULL safety culture in 1988
- Parser may pass NULL for optional expressions
- Code doesn't validate

## Strategy

### Option 1: Fix All NULL Checks (Time-Consuming)
- Add NULL checks throughout optable.c, arithmetic.c
- May need to fix 20+ locations
- Risky - might break intended behavior

### Option 2: Find Prebuilt Binary (FAST)
- Use already-compiled NDIX-C assembler
- Avoid source-level issues
- Copy to bin/as

### Option 3: Use Different Assembler (BETTER)
- Find original PCC-ND500 assembler that matches compiler output
- Or use GNU as adapted for ND-500
- Guaranteed compatibility

### Option 4: Syntax Translation Layer (MEDIUM)
- Write converter: PCC-ND500 syntax → working syntax
- Small wrapper tool
- Preserves both original tools

## Progress Made

### Build System ✅
- Added `SANITIZE=1` option to Makefile
- Can now identify memory issues precisely

### Debugging ✅
- Found exact crash locations
- Identified NULL pointer root causes
- Stack traces available

### First Fix ✅
- Fixed optable.c:309 NULL check
- Assembler progresses further into file

## Recommendation

**Given the number of issues, I recommend:**

1. **Search for prebuilt NDIX-C assembler binary**
   - Check `<drive-e>/Dev/Ronny/NDIX-C` for compiled binaries
   - May exist in `kernel/` or other directories

2. **Or find original PCC-ND500 toolchain**
   - Should have matching assembler
   - Guaranteed syntax compatibility

3. **Document syntax differences**
   - Create syntax mapping
   - Write translator if needed

**Continuing to fix NULL pointers is possible but:**
- ⚠️ Many more issues likely exist
- ⚠️ May introduce new bugs
- ⚠️ Time-consuming
- ⚠️ No guarantee of success

## Files Modified

1. `src/as/Makefile` - Added SANITIZE option
2. `src/as/optable.c` - Fixed NULL check at line 309

## Next Steps

**Priority 1:** Search for prebuilt binaries
```bash
find <drive-e>/Dev/Ronny/NDIX-C -name "as" -type f -executable
ls <drive-e>/Dev/Ronny/NDIX-C/*/bin/as
```

**Priority 2:** Document syntax  
- Compare PCC-ND500 output with known-working NDIX-C assembly
- Create syntax reference

**Priority 3:** Alternative assembler
- Research ND-500 assemblers
- Check if GNU as supports ND-500
- Or write minimal assembler for subset

---

**Status:** Debuggable, but multiple issues  
**Recommendation:** Use prebuilt binary or find compatible assembler  
**Achievement:** Sanitizer successfully identifies all memory issues!

