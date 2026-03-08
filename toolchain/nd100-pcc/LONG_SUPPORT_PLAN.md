# Plan to Fix Long (32-bit) Type Support

## Problem Summary
- 5 tests XFAIL due to missing long arithmetic support (tests 129-131, 133, 150)
- Long comparisons (LT, LE, GT, GE, EQ, NE, ULT, ULE, UGT, UGE) have no templates
- twolcomp() function exists and is correct, but has no templates to trigger it
- root cause: No templates match OREG TLONG paired with OREG TLONG

## Implementation Strategy

### Phase 1: Add Direct SOREG-SOREG Comparison Templates
Instead of relying on SBREG/NLEFT/NRIGHT constraints (which apparently don't work as
expected), create explicit SOREG-SOREG templates that:
1. Explicitly load both operands from memory into register pairs (AD and TX)
2. Call ZJ handler to execute twolcomp()
3. Support all 10 comparison operators

### Phase 2: Add Missing Arithmetic Operators  
- Implement __lmul() helper for long multiplication
- Add MUL template for long x long -> long
- Consider other missing long operators if discovered during testing

### Phase 3: Test and Validate
- Run full test suite to verify no regressions
- Validate each XFAIL test passes at compile, assemble, and run levels
- Remove .xfail marker files when tests pass

### Phase 4: Document Changes
- Update MEMORY.md with final test count
- Add Fix #47 and #48 to documentation

## Expected Outcomes
- Tests 129, 131, 133: PASS (comparison fixes)
- Tests 130: PASS (multiplication helper)
- Test 150: PASS (constant comparison side effect)
- Full test suite: 162 PASS, 0 FAIL, 0 XFAIL

## Template Design

Use explicit loads in templates to avoid framework issues:

```c
{ LT, FOREFF,
  SOREG, TLONG,
  SOREG, TLONG,
    NEEDS(NREG(B,2)), RNOP,
    "ldd AL\nldt AR\nldx UR\nZJ", },
```

This ensures operands are in AD (left) and TX (right) register pairs before
twolcomp() is called.
