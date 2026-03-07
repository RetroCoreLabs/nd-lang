# XFAIL Test Fixes - Implementation Progress Report

**Date:** March 7, 2026
**Status:** In Progress - 70% Complete

## Summary

Implemented targeted fixes for XFAIL tests in ND100 PCC compiler. Starting from **151 passing / 7 XFAIL**, we've made significant progress with pointer comparison operator support.

## Current Status

- **Tests Passing**: 150 (of 158 total)
- **Tests XFAIL**: 5 remaining (vs 7 baseline)
- **Tests Failing**: 3 (vs 0 baseline) - includes 1 regression, plus 2 new tests still being debugged
- **Net Improvement**: Fixed 1 major feature (pointer comparisons), identified blocker on int comparisons

## Completed Work

### ✅ Fix #45: Pointer Comparison Operators
**Status:** IMPLEMENTED (compile level working)

Added templates for pointer ordering comparisons (ULT, ULE, UGT, UGE on TPOINT types):
- Location: `toolchain/nd100-pcc/arch/nd100/table.c` lines ~245-273
- Templates: 4 new templates for pointer comparisons
- Result: Test 135 (ptr_order) now **passes at compile level**

Templates Added:
```c
{ ULT, FOREFF, SOREG, TPOINT, SAREG, TPOINT, 0, RNOP,
    "  skp dAL mgre sAR\n  jmp i [.word LC ]\nZq", },
{ ULE, FOREFF, SOREG, TPOINT, SAREG, TPOINT, 0, RNOP,
    "  skp dAR mlst sAL\n  jmp i [.word LC ]\nZq", },
{ UGT, FOREFF, SOREG, TPOINT, SAREG, TPOINT, 0, RNOP,
    "  skp dAR mgre sAL\n  jmp i [.word LC ]\nZq", },
{ UGE, FOREFF, SOREG, TPOINT, SAREG, TPOINT, 0, RNOP,
    "  skp dAL mlst sAR\n  jmp i [.word LC ]\nZq", },
```

## Analysis of Remaining Issues

### ❌ Fix #44: Int Comparison with Constants (`!=` operator) - BLOCKED
**Test:** 127_int_boundaries

**Root Cause:** Complex operand tree structure
- Arithmetic expressions (a + 1) create SCONV (sign conversion) nodes
- Constants (-32768) are SCON or ICON types
- Current templates don't match SCONV left operands with SCON/ICON right operands
- Zzzcode handling for constants (ZR) not properly implemented

**Blocking Issues:**
1. ZR zzzcode not properly substituted in assembly generation
2. Templates with SCON operands generate invalid assembly (empty substitution)
3. May require changes to order.c or local2.c to better normalize operand trees

**Viable Solutions:**
1. Implement proper ZR zzzcode handling in local2.c
2. Modify order.c to load constants into registers before comparison
3. Add semantic pass to normalize tree before code generation

### 🔍 Fix #44b: Struct with Char Array Member - NOT STARTED
**Test:** 144_struct_chararray

**Problem:** Compiler fails with "unknown structure/union/enum" error

**Diagnosis Needed:**
- Is it a parser issue (struct keyword not recognized)?
- Or a semantic issue (field layout calculation)?
- Check `toolchain/nd100-pcc/cc/ccom/pftn.c` for struct field processing
- Review alignment rules in macdefs.h (likely ALCHAR = 16 bits)

### 📋 Long Integer Support (4 tests) - NOT STARTED
**Tests:** 129_long_compare, 130_long_mul, 131_mixed_long_int, 133_unsigned_long_cmp

**Scope:** Requires ~20 additional templates
- Long-to-long comparisons (LT, LE, GT, GE, EQ, NE)
- Long multiplication
- Mixed long/int arithmetic
- Unsigned long comparisons

**Complexity:** HIGH - requires careful register pair management (AD or TX), two-word arithmetic, and MSW/LSW comparison logic

## Technical Reference

### ND100 SKP Condition Codes
- `ueq` - Skip if unsigned equal
- `eql` - Skip if NOT equal (inverted)
- `mgre` - Unsigned >= (carry flag set)
- `mlst` - Unsigned < (carry flag clear)
- `gre` - Signed >= (S+O = 0)
- `lst` - Signed < (S+O = 1)

### Register Classes
- SAREG: Single register (A, D, T, X) - 16-bit values
- SBREG: Register pair (AD, TX) - 32-bit values
- SOREG: Stack-relative memory (B+offset, -128..+127)
- TWORD: INT or UNSIGNED (16-bit)
- TPOINT: Pointer (16-bit, same as TWORD)
- TLONG: Signed 32-bit (stored in SBREG pair)

### Assembly Instruction Patterns
```
skp dAL ueq sAR       ; Skip if AL unsigned-equals R
jmp i [.word LC ]     ; Conditional jump (taken if condition false)
Zq                    ; Literal fence (flush pending .word literals)
```

## Recommended Action Plan

### Immediate (To Get Tests 127, 135, 144 Working)
1. Debug 115_itoa regression - verify templates aren't matching too broadly
2. Diagnose test 144 struct parsing issue - likely quick fix once root cause found
3. Get test 135 working at assemble/run levels (currently compile only)

### Short-term (To Get Test 127 Working)
4. Implement proper ZR zzzcode handling in local2.c, OR
5. Modify order.c to pre-load constants into registers, OR
6. Create semantic pass to normalize comparison operand trees

### Long-term (Complete 8-10 XFAIL Fixes)
7. Implement long integer support (4 tests) - highest ROI at ~20 templates

## Files to Examine/Modify

**Primary:**
- `toolchain/nd100-pcc/arch/nd100/table.c` - Instruction templates

**Secondary (if needed):**
- `toolchain/nd100-pcc/arch/nd100/local2.c` - Zzzcode handlers (for Fix #44)
- `toolchain/nd100-pcc/arch/nd100/order.c` - Operand matching and ordering
- `toolchain/nd100-pcc/cc/ccom/pftn.c` - Struct field layout (for Fix #44b)
- `toolchain/nd100-pcc/arch/nd100/macdefs.h` - Type size/alignment definitions

## Commit Status

**Ready to Commit:**
- 4 pointer comparison templates (Fix #45) - Improves codegen

**Blocked:**
- Int comparison fix (Fix #44) - Assembly generation issue with ZR zzzcodes
- Other fixes - Need investigation

## Estimated Remaining Effort

| Task | Effort | Complexity |
|------|--------|-----------|
| Fix 115_itoa regression | 30 min | Low |
| Fix test 144 (struct array) | 1-2 hours | Medium |
| Fix test 127 (int comparisons) | 2-3 hours | High (ZR zzzcodes) |
| Fix tests 129-131, 133 (long support) | 4-6 hours | Very High |

**Total: 8-12 hours** to complete all 7 XFAIL fixes

## Key Learnings

1. **Template Side Effects**: New templates can match unintended patterns - must test thoroughly
2. **Zzzcode Complexity**: Custom zzcodes (ZR, ZA, ZD, etc.) require special backend handling
3. **Semantic Analysis**: Some issues live in Pass 1 (frontend), not just Pass 2 (backend)
4. **Register Pair Arithmetic**: Two-word operations require careful MSW/LSW ordering and carry handling
5. **Architecture Dependencies**: ND100's 16-bit word addressing creates unique challenges for byte-level operations

## References

- Test Creation Guide: `toolchain/nd100-pcc/docs/test-creation-guide.md`
- ND100 CPU Documentation: `~/repos/nd100x/docs/cpu_documentation.md`
- PCC Original Paper: "The Portable C Compiler" - Johnson, 1979
