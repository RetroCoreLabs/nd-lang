# Fix #42: LDD vs LDA Bug in Array Element Loading

## Status
**IN PROGRESS** - Bug identified but not fully fixed. 132/133 tests passing.

## The Bug
When loading an integer array element into a B-class register pair (AD), the compiler generates:
```assembly
ldd ,x 0    # Load DOUBLE word (2 words)
```

Instead of:
```assembly
lda ,x 0    # Load SINGLE word
copy sa dd  # Copy A to D if needed
```

## Root Cause
The `ZH` zzzcode in `arch/nd100/local2.c` always expands to `ldd` (load double word) when the target is a B-class register (AD or TX). This is correct for LONG types but WRONG for WORD/INT types.

## Impact on loop_test4

**Test Code:**
```c
static int name_a[] = { 117, 110, 105, 120, 0 };
static int name_b[] = { 117, 110, 105, 120, 0 };

for (i = 0; i < n; i++) {
    if (a[i] != b[i]) return 0;  // Should match
}
return 1;
```

**What Happens:**
1. Load `a[i]` correctly into A
2. Load `b[i]` incorrectly into AD:
   - `ldd ,x 0` loads:
     - A = b[i] (correct - first word)
     - D = b[i+1] (WRONG - second word!)
3. Compare: A vs D = 0165 vs 0156 (unequal, even though arrays match)
4. Function returns 0 instead of 1

## Technical Details

### ND100 Load Instructions
- `lda ,x N` - Load single word from X+N into A
- `ldd ,x N` - Load TWO words: A from X+N, D from X+N+1
- `ldt ,x N` - Load single word from X+N into T
- `ldx ,x N` - Load single word from X+N into X

### Template Matching
The compiler has these UMUL INBREG (load into B-class) templates:

1. **Line 655-659:** `SOREG TPTRTO|TUCHAR` → char pointer dereference
2. **Line 669-673:** `SOREG TLONG|TULONG` → long dereference (uses ZH → `ldd`)
3. **Line 674-678:** `SOREG TWORD` → word dereference (new template, attempted fix)

The problem: No existing template matched `SOREG TPOINT|TWORD` loading into B-class, so the compiler fell back to the LONG template.

## Attempted Fixes

### Fix 1: Modified ZH Handler
**File:** `arch/nd100/local2.c`, case 'H'
**Attempted:** Check target type and use `lda` for non-LONG

**Status:** FAILED - Still generates `ldd` (type information not available or not set)

### Fix 2: Added WORD Template
**File:** `arch/nd100/table.c`, line 674-678
**Attempted:** Add explicit template for SOREG TWORD → INBREG

**Status:** INCOMPLETE - Template not matching (unclear why)

## What Needs to Happen

Option A: **Fix in local2.c case 'H'**
```c
case 'H':
    if (isLongType(operand)) {
        expand(p, 0, "	ldd AL\n");
    } else {
        expand(p, 0, "	lda AL\n	copy sa dd\n");  // or use T if needed
    }
```

Option B: **Add more specific templates in table.c**
Ensure that WORD array loads use a template with `lda` before the LONG template with `ldd`.

Option C: **Rework ZH to differentiate WORD vs LONG**
Implement size detection in the template variable substitution.

## Test Results
- 132/133 tests passing
- Only loop_test4 fails
- Failure: Returns exit code 1 instead of 0
- Root cause: Arrays reported as different when they're identical

## Files Involved
- `toolchain/nd100-pcc/arch/nd100/local2.c` - ZH handler (line 471)
- `toolchain/nd100-pcc/arch/nd100/table.c` - UMUL templates (line 649-673)
- `toolchain/nd100-pcc/tests/nd100/loop_test4.c` - Failing test

## Additional Context
This bug was discovered thanks to ChatGPT's analysis pointing out that the wrong value was being loaded into register D before the comparison. The `ldd` instruction loads TWO consecutive words instead of one, causing subsequent array elements to be compared instead of the current elements.
