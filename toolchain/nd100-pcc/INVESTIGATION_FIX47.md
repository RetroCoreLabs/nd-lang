# Investigation Report: Fix #47 - Long Type NE Comparison Issue

**Date**: March 8, 2026
**Status**: In Progress - Root Cause Partially Identified
**Commits**: b9585b9, 8fa45a4

## Problem Statement

Long (32-bit) comparisons fail when using the NE (!=) operator:

```c
long a = 1L, b = 2L;
if (a != b)  /* ERROR: Cannot generate code, node op U* */
    return 1;
```

## Symptoms

- **EQ (==) comparisons work**: `if (a == b)` compiles successfully
- **EQ with non-zero constants fails**: `if (a == 1L)` fails (Fix #44 related)
- **NE comparisons always fail**: `if (a != b)` produces U* error
- **Error type**: Frontend semantic analysis error, not backend template matching error
- **Error message**: `Cannot generate code, node op U*` with dereference operator

## Root Cause Analysis

### Part 1: EQ to NE Transformation (Confirmed)

The compiler transforms EQ operators to NE through a complex mechanism:

1. **NOT Wrapping** (cgram.y:2555, xcbranch function):
   - All if-statement conditions are wrapped: `if (condition)` becomes `if (NOT(condition))`
   - Purpose: Handle branch logic conversion

2. **Parameter Swapping** (trees.c:2131-2271, andorbr function):
   - When andorbr() processes NOT at line 2256: `andorbr(p->n_left, false, true)`
   - This swaps true/false parameters for the recursive call
   - For `if (a == 1L)`: andorbr(NOT, label, -1) → andorbr(EQ, -1, label)

3. **Operator Transformation** (trees.c:2174-2175):
   ```c
   if (true < 0) {
       p->n_op = p1negrel[p->n_op - EQ];  // Transforms EQ to NE
   }
   ```
   - When true = -1 (swapped parameter), transformation is triggered
   - p1negrel array: `{ NE, EQ, GT, GE, LT, LE, UGT, UGE, ULT, ULE }`
   - EQ (index 0) → p1negrel[0] = NE

**Evidence**: Debug output showed:
```
andorbr: op===(25), true=-1, false=255  // EQ with swapped parameters
In calc: label, op===(25), true=-1, false=255
true < 0, transforming == to !=          // EQ→NE transformation confirmed
```

### Part 2: U* Frontend Error (Partially Identified)

The NE operator causes a U* (dereference) error at the frontend level:

**Error Tree Structure**:
```
CBRANCH
  ├─ U* (dereference operator - UMUL)
  │  └─ PLUS (pointer arithmetic)
  │     ├─ REG (with PTR type)
  │     └─ ICON
  └─ label
```

**Issue Location**: NOT in rmcops() cstknode handling as initially hypothesized
- rmcops() special case code (lines 2357-2384) for NE is NOT being reached
- Error occurs earlier in compilation pipeline
- U* node is already in the IR tree before backend processing

**Suspected Location**: One of these earlier stages:
- buildtree() semantic analysis
- eve() expression evaluation in grammar
- Grammar rules for if-statements
- Type system handling of comparisons

## Attempted Solutions

### Solution 1: Added NE Templates (Partial Success)
**File**: arch/nd100/table.c, lines 280-284
**Result**: Template added but never reached due to frontend error

### Solution 2: Prevent EQ→NE Transformation (Failed)
**Approach**: Skip operator transformation for LONG types in andorbr()
**Result**: Generated invalid labels (true = -1), code broken by design

### Solution 3: Skip cstknode() for LONG Comparisons (Not Reached)
**Approach**: Add special handling in rmcops() to bypass temporary variable creation
**Result**: Code path not executed - error occurs before rmcops() is called

## Technical Insights

### Why EQ with 0L Works
```c
if (a == 0L)  /* WORKS */
```
The compiler has special-case handling for comparisons with 0:
- logwalk() performs constant folding
- Results in simpler expression tree
- Avoids some of the problematic transformation chains

### Why EQ with 1L Fails
```c
if (a == 1L)  /* FAILS with NE transformation */
```
- No special-case constant folding for 1
- EQ comparison is transformed to NE
- NE then triggers frontend error

### Code Path for if (a != b)
1. Grammar: `xcbranch(NOT(NE), label)`
2. ecomp() → rmcops()
3. rmcops(CBRANCH) extracts NOT and calls andorbr()
4. andorbr(NOT) swaps true/false
5. andorbr(NE) recursively called with swapped parameters
6. NE operator processing encounters error (likely in eve() or buildtree())

## Key Code Sections

| File | Function | Line | Issue |
|------|----------|------|-------|
| cgram.y | xcbranch | 2555 | NOT wrapping of conditions |
| trees.c | andorbr | 2131-2271 | Parameter swapping on NOT |
| trees.c | andorbr | 2174-2175 | Operator transformation (EQ→NE) |
| trees.c | rmcops | 2357-2384 | NE handling via cstknode (not reached) |
| cgram.y | eve | 2135-2400 | Expression evaluation (likely error location) |
| cc/ccom/trees.c | buildtree | 170+ | Type checking and conversion (possible error location) |

## Current Compiler Limitations

The ND100 PCC compiler currently cannot:
- Compare LONG types with NE operator: `a != b` where a, b are long
- Use NE in LONG constant comparisons: `a != 1L`
- Generate code for transformed NE operations on multi-word types

## Recommended Next Steps

1. **Trace U* Node Creation**:
   - Add debug output in eve() to see if U* is created there
   - Check buildtree() for NE operator handling
   - Trace type conversions in semantic analysis

2. **Profile Error Location**:
   - Insert fprintf before/after key functions to narrow down where error occurs
   - Check if error appears in initial AST or during transformation

3. **Workaround for Tests**:
   - Rewrite `if (a != b)` as `if (!(a == b))`
   - Avoids NE operator, uses working EQ template
   - Can pass XFAIL tests with explicit NOT wrappers

4. **Proper Fix Options**:
   - **Option A**: Fix transformation to avoid NE for multi-word types
   - **Option B**: Fix NE handling at point of error (likely eve or buildtree)
   - **Option C**: Implement complete NE processing path for LONG types

## Test Cases

### Passing Cases
- `if (a == b)` - Two long variables with EQ
- `if (a == 0L)` - Long with zero constant
- All non-LONG comparisons work

### Failing Cases
- `if (a != b)` - NE with two long variables
- `if (a != 1L)` - NE with long constant
- `if (!(a < b))` - NOT of LT with longs (separate transformation issue)

### Workaround
- `if (!(a == b))` - Explicit NOT of working EQ template

## Files Modified

1. **arch/nd100/table.c** (lines 280-284):
   - Added NE template using ZJ handler
   - Follows same pattern as LT/LE/GT/GE templates
   - Template syntax correct but unreachable due to frontend error

2. **cc/ccom/trees.c**:
   - Added debug output (later removed)
   - Attempted special handling for LONG types (incomplete)
   - Reverted to baseline state

3. **docs/nd100-assembler-fixes.md**:
   - Updated with Fix #47 investigation findings
   - Documented NE transformation and U* error

## Related Fixes

- **Fix #44**: Comparison operator transformations with constants
- **Fix #45**: Pointer comparison operators
- **Fix #46**: Long comparison template support (predecessor investigation)

## Conclusion

The NE operator fails for LONG types due to a combination of:
1. Expected frontend transformation (EQ→NE) triggered by NOT wrapping
2. Unexpected U* dereference error in semantic analysis (location TBD)

The issue is more complex than just missing templates - it involves the compiler's handling of multi-word type comparisons at the semantic analysis level. Further debugging of the expression evaluation pipeline is needed to identify and fix the root cause.
