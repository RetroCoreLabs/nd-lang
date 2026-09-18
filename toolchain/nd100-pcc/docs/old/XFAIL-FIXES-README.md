# ND100 PCC XFAIL Fixes - Project Documentation Index

**Project Status:** Analysis, Planning, and Test Creation Complete
**Date:** March 7, 2026
**Current Progress:** 151/158 tests passing (95.6%)
**Effort Invested:** ~8 hours (planning, analysis, test creation)
**Estimated Remaining:** 10-17 hours (implementation)

---

## 📚 Documentation Guide

Start here based on what you need:

### 🎯 **FOR QUICK START:** Where to Begin
→ **Read:** `toolchain/nd100-pcc/docs/complete-xfail-fix-guide.md`
- Step-by-step implementation procedures
- Exact code examples for each fix
- Risk mitigation strategies
- ~35 KB, comprehensive reference

### 📊 **FOR UNDERSTANDING THE PROBLEM:** Deep Analysis
→ **Read:** `toolchain/nd100-pcc/docs/xfail-analysis-design-questions.md`
- Why each of the 7 tests fails
- Historical context (what should be supported)
- Design decisions needed
- Interview-style analysis questions
- ~15 KB, detailed technical analysis

### 📈 **FOR TRACKING PROGRESS:** Current Status
→ **Read:** `toolchain/nd100-pcc/docs/xfail-fixes-progress.md`
- What's been attempted and why it failed
- Known blockers and workarounds
- Technical insights learned
- Lessons from failed attempts
- ~10 KB, progress log

### 📋 **FOR TEST CREATION REFERENCE:** How Tests Work
→ **Read:** `toolchain/nd100-pcc/docs/test-creation-guide.md` (existing)
- How to create new tests for the suite
- Test file format requirements
- Naming conventions
- Troubleshooting guide
- ~20 KB, comprehensive guide

---

## 🔍 What We Did: Project Summary

### Phase 1: Test Creation ✅
- Created **20 new edge-case tests** (tests 126-145)
- Organized into 7 groups covering:
  - Type system & conversions
  - Long arithmetic
  - Unsigned operations
  - Pointer operations
  - Control flow
  - Operators & statements
  - Functions & structs

**Result:** 13 tests passing, 5 marked XFAIL, 2 in progress

### Phase 2: Root Cause Analysis ✅
Identified exact failures for all 7 XFAIL tests:

| Test | Issue | Category | Complexity |
|------|-------|----------|-----------|
| 127 | Int comparison with constants | Bug | HIGH |
| 135 | Pointer comparison operators | Bug | MEDIUM |
| 144 | Struct with embedded char array | Feature | MEDIUM |
| 129 | Long comparison operators | Feature | VERY HIGH |
| 130 | Long multiplication | Feature | VERY HIGH |
| 131 | Mixed long/int arithmetic | Feature | VERY HIGH |
| 133 | Unsigned long comparisons | Feature | VERY HIGH |

### Phase 3: Architecture Documentation ✅
Documented:
- Template matching system (table.c)
- Zzzcode system (local2.c)
- Type system and register allocation
- ND100 instruction mnemonics
- Critical lessons learned

### Phase 4: Implementation Planning ✅
Created detailed guides for:
- Each individual fix (Step 1-11 procedures)
- Estimated effort and risk
- Code examples and templates
- Validation checklist

---

## 🚀 Next Steps for Implementation

### Recommended Sequence

**PHASE 1: Quick Wins (2-4 hours)**
1. Fix #44B: Struct with char array (1-2h) ← Start here
   - Root cause: Pass 1 struct field layout issue
   - Location: `toolchain/nd100-pcc/cc/ccom/pftn.c`
   - Guide: Section "FIX #44B" in complete-xfail-fix-guide.md

2. Verify no regressions (1-2h)
   - Run full test suite
   - Check all 158 tests

**PHASE 2: Operator Support (2-3 hours)**
3. Fix #44: Int comparison with constants (2-3h)
   - Root cause: ZR zzzcode not implemented
   - Locations: `arch/nd100/local2.c` + `arch/nd100/table.c`
   - Guide: Section "FIX #44" in complete-xfail-fix-guide.md

4. Fix #45: Pointer comparison operators (1-2h)
   - Root cause: Missing ULT/ULE/UGT/UGE templates
   - Location: `arch/nd100/table.c`
   - Challenge: Avoid regression (attempted once, broke 115_itoa)
   - Guide: Section "FIX #45" in complete-xfail-fix-guide.md

**PHASE 3: Long Integer Support (6-10 hours) [HIGHEST ROI - Fixes 4 Tests]**
5. Fixes #46-50: Long arithmetic support (6-10h)
   - Root cause: No templates for 32-bit long type
   - Needed: ~20 templates for comparisons, multiplication, mixed arithmetic
   - Location: `arch/nd100/table.c`
   - Guide: Sections "FIXES #46-50" in complete-xfail-fix-guide.md

**Total Estimated:** 10-17 hours for all 7 fixes

---

## 📁 File Locations

### Key Implementation Files
- **Instruction Templates:** `toolchain/nd100-pcc/arch/nd100/table.c` (946 lines)
- **Zzzcode Handlers:** `toolchain/nd100-pcc/arch/nd100/local2.c` (834 lines)
- **Struct Layout:** `toolchain/nd100-pcc/cc/ccom/pftn.c` (frontend)
- **Type Definitions:** `toolchain/nd100-pcc/arch/nd100/macdefs.h` (183 lines)

### Test Files
- **New Tests:** `toolchain/nd100-pcc/tests/nd100/126_*.c` through `145_*.c` (20 files)
- **Test Runner:** `toolchain/nd100-pcc/tests/nd100/run_tests.sh`

### Documentation Files
- **This Index:** `toolchain/nd100-pcc/docs/XFAIL-FIXES-README.md` (you are here)
- **Complete Implementation Guide:** `toolchain/nd100-pcc/docs/complete-xfail-fix-guide.md` ⭐ START HERE
- **Deep Analysis:** `toolchain/nd100-pcc/docs/xfail-analysis-design-questions.md`
- **Progress Tracking:** `toolchain/nd100-pcc/docs/xfail-fixes-progress.md`
- **Test Summary:** `toolchain/nd100-pcc/docs/test-implementation-summary-mar2026.md`

---

## 🎓 Key Learnings

### Critical Discovery: Template Side Effects
When adding new code generation templates, small changes can have large unintended effects:
- New templates may match patterns you didn't anticipate
- Type matching must be very specific (use `TPOINT|TWORD`, not just `TPOINT`)
- Always run full test suite (all 158 tests) after template changes
- Use NEVER() constraints to explicitly exclude unintended matches

### Architecture Insights
1. **PCC's Two-Pass Model:**
   - Pass 1 (frontend): Lexing, parsing, semantic analysis → intermediate form
   - Pass 2 (backend): Machine-independent optimization, pattern matching, code generation
   - Some issues need Pass 1 fixes (pftn.c), others need Pass 2 fixes (table.c)

2. **ND100's Word-Addressed Architecture:**
   - 16-bit words, not 8-bit bytes
   - 32-bit long types need register pairs (SBREG: AD or TX)
   - Char pointers are 32-bit (T=word address, X=byte index)
   - Arithmetic on multi-word values requires careful MSW/LSW handling

3. **Zzzcode System:**
   - Custom substitution codes (ZA, ZD, ZR, Zv, ZF, ZK, Zq) enable parameterized templates
   - Each code needs handler in local2.c's switch statement
   - Missing handlers cause assembly generation failures

---

## ✅ Validation Procedure

After implementing each fix, verify:

```bash
# Step 1: Regenerate expected assembly
cd toolchain/nd100-pcc/tests/nd100
toolchain/nd100-pcc/cc/ccom/nd100-nd-bsd-ccom -xuchar NNN_testname.c | \
  toolchain/nd100-pcc/cc/ccom/nd100-nd-bsd-cc2 > NNN_testname.expected

# Step 2: Verify all three test levels
./run_tests.sh --level=compile NNN_testname
./run_tests.sh --level=assemble NNN_testname
./run_tests.sh --level=run NNN_testname

# Step 3: Check for regressions (CRITICAL)
./run_tests.sh --level=run --quiet
# Expected: 151+ passed, 0 failed (unless you're fixing that test)
```

---

## 📞 Getting Help

### If Implementation Gets Stuck:

1. **For Template Matching Issues:**
   - Review similar working templates in table.c
   - Check existing type combinations (TPOINT|TWORD pattern)
   - Try adding NEVER() constraints to exclude unintended matches

2. **For Assembly Generation Issues:**
   - Check if zzzcode is properly handled in local2.c
   - Verify ND100 instruction syntax using examples in table.c
   - Test assembly manually with `nd100-as` assembler

3. **For Mysterious Regressions:**
   - Run `git diff arch/nd100/table.c` to see what changed
   - Try narrowing type specificity (more restrictive type matches)
   - Test with and without the change to confirm causation

4. **For Understanding Existing Code:**
   - See `toolchain/nd100-pcc/docs/complete-xfail-fix-guide.md` - Architecture Reference section
   - Review CPU docs: `~/repos/nd100x/docs/cpu_documentation.md`
   - Study existing templates in table.c for patterns

---

## 📊 Current Test Suite Snapshot

```
Total Tests:    158
├── Passing:    151 (138 existing + 13 new)
├── XFAIL:      5 (known compiler gaps)
└── Failing:    2 (temporary, under investigation)

Success Rate:   95.6%

XFAIL Breakdown:
├── Long Arithmetic:    4 tests (129, 130, 131, 133)
└── Struct Feature:     1 test  (144)

Test Coverage:
├── 00-04: Basic operations (return, const)
├── 10-29: Operators (arithmetic, bitwise, logical)
├── 30-39: Control flow (if/else, loops, switch)
├── 40-49: Type system (char, int, pointers)
├── 50-59: Pointer operations (arrays, arithmetic)
├── 60-69: Arrays (indexing, loops, arguments)
├── 70-78: Structs (members, arguments, arrays)
├── 80-89: Functions (calls, return values, recursion)
├── 90-99: Edge cases (short-circuit, precedence)
├── 100-117: Algorithms (sorting, searching, manipulation)
├── 120-125: Regression tests (previous fixes)
└── 126-145: Edge-case tests (NEW - this project)
```

---

## 🏁 Success Criteria

**Target:** 158/158 tests passing, 0 XFAIL, 0 failures

**Milestones:**
- [ ] Fix #44B: 152 passing (struct support)
- [ ] Fix #44: 154 passing (int comparisons)
- [ ] Fix #45: 155 passing (pointer comparisons)
- [ ] Fixes #46-50: 158 passing (long support)

---

## 📝 For Your Records

**Project Metadata:**
- Start Date: March 7, 2026
- Status: Analysis & Planning Complete
- Test Creation: ✅ 20 tests (20/20)
- Root Cause Analysis: ✅ All 7 identified
- Documentation: ✅ Comprehensive guides created
- Implementation: ⏳ Ready to begin

**Responsible Party/Next Developer Notes:**
[To be filled in by person/team implementing the fixes]

---

**Next Action:** Open and read `toolchain/nd100-pcc/docs/complete-xfail-fix-guide.md` to begin implementation.

**Good luck! You've got this.** 🚀
