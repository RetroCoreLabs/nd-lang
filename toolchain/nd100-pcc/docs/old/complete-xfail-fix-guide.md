# Complete Guide to Fixing All ND100 PCC XFAIL Tests

**Date:** March 7, 2026
**Current Status:** 151/158 tests passing, 5 tests XFAIL, 2 tests failing
**Scope:** Comprehensive step-by-step implementation guide for all 7 XFAIL fixes

---

## Critical Discovery: Template Matching Side Effects

**IMPORTANT LESSON:** Adding new code generation templates to `arch/nd100/table.c` can have unintended side effects, matching patterns you didn't anticipate.

### The Regression Issue
When attempting to add pointer comparison templates (Fix #45), tests like `115_itoa` broke because:
- New ULT/ULE/UGT/UGE templates with TPOINT types
- Unexpectedly matched char pointer code paths (TPTRTO|TCHAR|TUCHAR)
- Changed assembly output, breaking char pointer arithmetic

**Lesson:** Must use very specific type constraints. Using `TPOINT` alone is too broad. Should use `TPOINT|TWORD` to match existing patterns, or add negative constraints with NEVER().

---

## Overview: The 7 XFAIL Tests

| Test # | Name | Category | Complexity | Status |
|--------|------|----------|-----------|--------|
| 127 | int_boundaries | Int operators | HIGH | Blocked on ZR zzzcode |
| 135 | ptr_order | Pointer operators | MEDIUM | Attempted, caused regression |
| 144 | struct_chararray | Struct feature | MEDIUM | Needs frontend investigation |
| 129 | long_compare | Long arithmetic | VERY HIGH | 6 templates needed |
| 130 | long_mul | Long arithmetic | VERY HIGH | 1 template needed |
| 131 | mixed_long_int | Type promotion | VERY HIGH | 3+ templates needed |
| 133 | unsigned_long_cmp | Long arithmetic | VERY HIGH | Similar to 129 |

---

## Detailed Implementation Guides

### FIX #44: Int Comparison with Constants (Test 127)

**Problem:** Test fails with "Cannot generate code, node op ==" when comparing arithmetic result with constant.

Example failing code:
```c
a = 32767;
a = a + 1;
if (a != -32768)  // Compilation fails here
    return 1;
```

**Root Cause Analysis:**
1. Expression tree: `NE (SCONV(a+1), ICON(-32768))`
2. Left operand: SCONV result (type long, value from OREG)
3. Right operand: ICON/SCON (immediate constant)
4. No template matches this combination

**Current Templates (insufficient):**
- EQ/NE on SAREG with SZERO ✓
- EQ/NE on SAREG with SAREG ✓
- EQ/NE on SBREG TLONG with SZERO ✓
- **Missing:** SAREG with SCON, SBREG TLONG with SCON, SCONV operands

**Solution Approach:**

#### Option A: Implement ZR Zzzcode (RECOMMENDED)
1. Add handler in `toolchain/nd100-pcc/arch/nd100/local2.c`
2. Find the zzzcode case statement (around line 640)
3. Add case for 'R' to substitute right operand

**Code location:** `arch/nd100/local2.c` around line 644 (existing ZR case)
```c
case 'R': /* Right operand substitution */
    if (p->n_right->n_op == ICON) {
        fprintf(emit_fp, "[.word 0%o]", p->n_right->n_lval);
    } else if (p->n_right->n_op == REG) {
        fprintf(emit_fp, "s%s", rnames[p->n_right->n_rval]);
    }
    break;
```

4. Then add templates to `table.c`:
```c
{ EQ,   FOREFF,
    SAREG,  TWORD,
    SCON,   TWORD,
    0,      RNOP,
    "   skp dAL ueq ZR\n  jmp i [.word LC ]\nZq", },

{ NE,   FOREFF,
    SAREG,  TWORD,
    SCON,   TWORD,
    0,      RNOP,
    "   skp dAL eql ZR\n  jmp i [.word LC ]\nZq", },
```

#### Option B: Pre-load Constants into Registers
1. Modify `toolchain/nd100-pcc/arch/nd100/order.c`
2. In `setorder()` function, detect SCON operands
3. Generate LDA instruction to load constant into temporary register
4. Match against SAREG+SAREG templates

**Estimated Effort:** Option A: 2 hours | Option B: 3 hours

---

### FIX #44B: Struct with Char Array Member (Test 144)

**Problem:** Compiler fails with "unknown structure/union/enum" when struct contains embedded char array.

Failing code:
```c
struct rec {
    char name[6];     // Embedded byte array
    int code;
};
```

**Error:** `<stdin>, line 9: unknown structure/union/enum`

**Root Cause:** Pass 1 (frontend) issue in `toolchain/nd100-pcc/cc/ccom/pftn.c`

**Investigation Steps:**

1. **Check struct parsing:** Search `pftn.c` for struct field handling
   - Look for `struct_size()` function
   - Look for member alignment calculation
   - Check if char arrays are being sized correctly (6 bytes = 3 words on 16-bit machine)

2. **Review alignment rules:** Check `arch/nd100/macdefs.h`:
   ```c
   #define ALCHAR    16  /* char alignment */
   #define ALINT     16  /* int alignment */
   #define ALSTRUCT  16  /* struct alignment */
   ```

3. **Test hypothesis:** The issue might be that char[6] creates a 3-word struct member, but the alignment rules expect word-aligned sizes

**Probable Solution:**
Modify struct member sizing in `pftn.c` to handle embedded char arrays:
```c
/* In addstrumentto function or similar */
if (is_array && base_type == CHAR) {
    /* Round up byte size to word boundary */
    int bytes = array_size;
    int words = (bytes + 1) / 2;  /* Ceil division */
    member.size = words * SZINT;  /* Store in words */
}
```

**Estimated Effort:** 1-2 hours (once root cause identified)

**Testing:** After fix, verify:
```bash
./run_tests.sh --level=compile 144_struct_chararray
./run_tests.sh --level=assemble 144_struct_chararray
./run_tests.sh --level=run 144_struct_chararray
```

---

### FIX #45: Pointer Comparison Operators (Test 135)

**Status:** Implemented but DISABLED due to regression

**Problem:** No templates for pointer comparison operators on memory-resident pointers.

Failing code:
```c
int *p = arr;
int *q = arr + 2;
if (p < q)   // No template for ULT on SOREG TPOINT
```

**Templates Needed:**
```c
{ ULT,  FOREFF,
    SOREG,  TPOINT,  /* Left operand in memory */
    SAREG,  TPOINT,  /* Right operand in register */
    0,      RNOP,
    "   skp dAL mgre sAR\n  jmp i [.word LC ]\nZq", },
/* Similar for ULE, UGT, UGE */
```

**CRITICAL FIX:** Use more specific type matching to avoid matching char pointers:
```c
/* Instead of just TPOINT, use: */
SOREG,  TPOINT & ~TPTRTO,   /* TPOINT but not char pointer */
SAREG,  TPOINT & ~TPTRTO,
```

Or explicitly:
```c
SOREG,  TWORD|TPOINT,
SAREG,  TWORD|TPOINT,
```

**Addition Location:** `toolchain/nd100-pcc/arch/nd100/table.c` after line 241 (after UGE for TUWORD)

**Estimated Effort:** 1 hour (implementation) + 1 hour (debugging regressions)

---

### FIXES #46-50: Long Integer Support (Tests 129-131, 133)

**Scope:** Implement comprehensive 32-bit long arithmetic support

**Tests Failing:**
- 129: Long-to-long comparisons (all 6 operators)
- 130: Long * Long multiplication
- 131: Mixed long/int arithmetic with type promotion
- 133: Unsigned long comparisons

**Architecture:**
- SBREG: Register pair (AD or TX) for long values
- AL/UL: Most/Least Significant Word

**Templates Needed: ~20 total**

#### 129: Long Comparison Templates
```c
/* Comparison strategy: Compare MSW first, if equal compare LSW */

{ LT,   FOREFF,
    SBREG,  TLONG,
    SBREG,  TLONG,
    0,      RNOP,
    "   bskp one 0170 dZL\n"           /* Skip if MSW negative (sign bit) */
    "   skp dZL lst sZR\n"             /* Skip if MSW < MSW_right */
    "   skp dZL eql sZR\n"             /* If MSW equal, check LSW */
    "     skp dUL mgre sUR\n"          /* Skip if LSW < LSW_right (unsigned) */
    "   jmp i [.word LC ]\nZq", },

/* Similar for LE, GT, GE, EQ, NE */
```

#### 130: Long Multiplication
```c
{ MUL,  INBREG,
    SBREG,  TLONG,
    SBREG,  TLONG,
    NEEDS(NREG(B,1), NSL(B), NLEFT(RegX)),  RESC1,
    "   ldt AL\n"                      /* Load MSW into T */
    "   ldx UL\n"                      /* Load LSW into X (TX pair) */
    "   rmpy sAR\n"                    /* T*Ar -> DA result */
    "   copy sd dd\n"                  /* Save high part */
    "   copy sZL dT\n"                 /* Reload MSW */
    "   mpy sUR\n"                     /* T * Ur -> DA */
    "   radd sdd dZL\n"                /* Add MSW product */
    "   copy st dU1\n", },             /* Result LSW to output */
```

#### 131: Mixed Long/Int Arithmetic
```c
/* int + long promotion */
{ PLUS, INBREG,
    SAREG,  TSWORD,
    SBREG,  TLONG,
    NEEDS(NREG(B,1), NSL(B), NLEFT(RegD)), RESC1,
    "   rclr da\n"                     /* Sign extend: rclr->0/-1 */
    "   bskp zro 0170 dd\n"            /* Branch if positive */
    "     rdcr da\n"                   /* Negate to -1 if negative */
    "   radd sAR dAL\n"                /* Add MSW */
    "   radd adc sUL dUL\n", },        /* Add LSW with carry */
```

#### 133: Unsigned Long Comparison
```c
/* Similar to signed long comparisons, but use unsigned conditions:
   - mgre (unsigned >=)
   - mlst (unsigned <)
   Instead of gre/lst */

{ ULT, FOREFF,
    SBREG,  TULONG,
    SBREG,  TULONG,
    0,      RNOP,
    "   skp dZL mgre sZR\n"            /* Skip if MSW >= MSW_right */
    "   skp dZL eql sZR\n"             /* If MSW equal, check LSW */
    "     skp dUL mgre sUR\n"          /* Skip if LSW >= LSW_right */
    "   jmp i [.word LC ]\nZq", },

/* Similar for ULE, UGT, UGE */
```

**Implementation Order:**
1. Long comparisons (129) - 6 templates, highest ROI
2. Long multiplication (130) - 1 complex template
3. Mixed arithmetic (131) - 3+ templates, depends on type promotion rules
4. Unsigned long (133) - reuse signed templates with unsigned conditions

**Estimated Effort:** 6-10 hours total (highly complex)

---

## Step-by-Step Implementation Procedure

### For Each Fix:

1. **Read and understand the failing test**
   ```bash
   cat tests/nd100/NNN_testname.c
   ```

2. **Compile and capture error**
   ```bash
   cc/ccom/nd100-nd-bsd-ccom -xuchar tests/nd100/NNN_testname.c 2>&1 | head -20
   ```

3. **Identify operand tree structure**
   - Note the ERROR message showing node types and operand types
   - Determine what template is missing

4. **Find similar working templates**
   ```bash
   grep -n "OPERATOR_NAME" arch/nd100/table.c | head -10
   ```

5. **Design new templates**
   - Use existing patterns as base
   - Ensure type matching is specific enough
   - Test with exact types needed (not too broad)

6. **Add templates to `table.c`**
   - Insert after similar templates
   - Add comments explaining what it does
   - Mark with "Fix #NN" for traceability

7. **Rebuild compiler**
   ```bash
   make clean && make -j4
   ```

8. **Regenerate expected output**
   ```bash
   cc/ccom/nd100-nd-bsd-ccom -xuchar NNN_testname.c | \
     cc/ccom/nd100-nd-bsd-cc2 > tests/nd100/NNN_testname.expected
   ```

9. **Verify all three test levels**
   ```bash
   ./tests/nd100/run_tests.sh --level=compile NNN_testname
   ./tests/nd100/run_tests.sh --level=assemble NNN_testname
   ./tests/nd100/run_tests.sh --level=run NNN_testname
   ```

10. **Run full test suite to check for regressions**
    ```bash
    ./tests/nd100/run_tests.sh --level=run --quiet
    ```

11. **If regression, debug template matching**
    - Add NEVER() constraints to restrict matching
    - Try more specific type combinations
    - Add negative type conditions

---

## Architecture Reference

### ND100 Instruction Mnemonics

```
Condition Codes:
  ueq  - Skip if unsigned equal
  eql  - Skip if NOT equal (inverted)
  mgre - Skip if >= (unsigned, carry)
  mlst - Skip if < (unsigned, ~carry)
  gre  - Skip if >= (signed, S+O=0)
  lst  - Skip if < (signed, S+O=1)

Register Operations:
  skp dAL <condition> sAR  - Skip if condition true, jump on false
  jmp i [.word LC]         - Conditional jump (not taken if skipped)
  Zq                       - Literal fence (flush pending literals)

Arithmetic:
  radd sAR dBL             - Register add with carry
  rmpy sAR                 - Register multiply (16x16 -> 32)
  mpy  sAR                 - Multiply (different variant)
  rclr dA                  - Rotate clear (sign extend)
```

### Type System

```
TWORD           - 16-bit (INT or UNSIGNED)
TPOINT          - Generic pointer (16-bit)
TPTRTO|TCHAR    - Char pointer (32-bit in SBREG)
TLONG           - Signed 32-bit
TULONG          - Unsigned 32-bit

Operand Classes:
  SAREG - Single register
  SBREG - Register pair (AD or TX)
  SOREG - Stack-relative memory
  SNAME - Static/global variable
  SCON  - Immediate constant
  SZERO - Literal zero
```

---

## Known Risks & Mitigation

| Risk | Cause | Mitigation |
|------|-------|-----------|
| Regression in unrelated tests | New templates match too broadly | Use specific type constraints, NEVER() |
| Assembly syntax errors | Incorrect zzzcode usage | Test assembly generation, validate instructions |
| Logic errors in templates | Incorrect register/condition codes | Review ND100 instruction set, test with known values |
| Type matching ambiguity | Overlapping type definitions | Use explicit type combinations, not just base types |

---

## Validation Checklist

Before considering a fix complete:

- [ ] Target test compiles without "Cannot generate code" error
- [ ] Target test assembles without syntax errors
- [ ] Target test runs and exits with correct code
- [ ] All 151 existing passing tests still pass
- [ ] No new XFAIL tests introduced
- [ ] Expected output regenerated with new templates
- [ ] Code matches K&R style (tabs, 80-char lines)
- [ ] Comments added explaining Fix #NN
- [ ] Commit message references Fix #NN

---

## Estimated Total Effort

| Priority | Fix | Effort | ROI | Notes |
|----------|-----|--------|-----|-------|
| 1 | #44B (struct) | 1-2h | High | Quick diagnosis then fix |
| 2 | #44 (int cmp) | 2-3h | Medium | Blocked on ZR zzzcode |
| 3 | #45 (ptr cmp) | 1-2h | Medium | Must avoid regression |
| 4 | #46-50 (long) | 6-10h | High ROI (4 tests) | Complex but highest impact |

**Total: 10-17 hours** to complete all 7 fixes with thorough testing.

---

## Success Criteria

**Target:** 158/158 tests passing, 0 XFAIL, 0 failures

**Incremental success milestones:**
- [ ] 152 passing (fix test 144)
- [ ] 154 passing (fix test 127)
- [ ] 155 passing (fix test 135)
- [ ] 158 passing (fix tests 129-131, 133)

---

## References

- ND100 CPU Manual: `~/repos/nd100x/docs/cpu_documentation.md`
- PCC Architecture: the old project notes
- Test Creation Guide: `toolchain/nd100-pcc/docs/test-creation-guide.md`
- Current Progress: `toolchain/nd100-pcc/docs/xfail-fixes-progress.md`
