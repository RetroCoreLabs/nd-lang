# Autonomous Fix Plan: Long Type Support

## Objective
Fix NE (not equal) operator and implement MUL operator without interruptions.
Work autonomously, add debug logging, investigate systematically, implement fixes.

## Phase 1: Debug Investigation (No Approvals Needed)

### Step 1.1: Add Debug Output to Trace NE Transformation
- Modify `cc/ccom/cgram.c` to log when NE operators are processed
- Track what happens from parsing to tree building
- Log before/after AST transformations

### Step 1.2: Add Debug to Template Matching
- Modify `mip/match.c` to log template matching attempts
- Show which templates are being tried for NE
- Show why templates fail or succeed

### Step 1.3: Trace Semantic Analysis
- Add logging to `trees.c` buildtree() function
- Show if NE is being rewritten to UMUL
- Track the exact point where transformation occurs

### Step 1.4: Run Debug Builds with Test Cases
- Compile simple NE test: `long a=1, b=2; if (a!=b) return 1;`
- Capture all debug output
- Analyze output to find transformation point

## Phase 2: Root Cause Analysis (Automated)

### Step 2.1: Compare EQ vs NE Processing
- Run both EQ and NE through debug compiler
- Compare execution paths
- Find divergence point

### Step 2.2: Check for Special Case Code
- Search for NE-specific handling in semantic analysis
- Look for UMUL generation code triggered by NE
- Identify the transformation function

### Step 2.3: Verify Hypothesis
- Test each potential cause:
  - Template ordering/precedence issue
  - Frontend rewrite rule
  - Special case in buildtree
  - Operator precedence handling

## Phase 3: Fix Implementation (Automated)

### Step 3.1: Fix NE Based on Root Cause
- Apply targeted fix based on analysis
- Test with debug output still enabled
- Verify EQ still works

### Step 3.2: Implement __lmul Helper
- Create `toolchain/nd100-pcc/lib/nd100/__lmul.s`
- Algorithm: 32x32->32 signed multiply
- Add template to table.c
- Verify with test compilation

### Step 3.3: Run Full Test Suite
- Compile each XFAIL test
- Verify no errors (or new errors)
- Check assembly output correctness

## Phase 4: Verification & Cleanup

### Step 4.1: Verify All 5 Tests
- Test 129: long comparisons
- Test 130: long multiplication
- Test 131: mixed long/int
- Test 133: unsigned long comparisons
- Test 150: long constants

### Step 4.2: Remove Debug Code
- Clean up debug logging
- Revert temporary debug modifications
- Final compilation verification

### Step 4.3: Update .xfail Files
- Remove .xfail markers from passing tests
- Run final test suite

## Success Criteria
- [ ] Test 129: PASS
- [ ] Test 130: PASS
- [ ] Test 131: PASS
- [ ] Test 133: PASS
- [ ] Test 150: PASS
- [ ] All other tests: PASS (no regressions)
- [ ] Final count: 162 PASS, 0 FAIL, 0 XFAIL

## Tools & Techniques
- GDB breakpoints for stepping through
- Debug printf() statements in compiler
- Compiler -d flag (if available)
- AST dump output
- Template matching logs

## Timeline
- Phase 1: ~30 minutes
- Phase 2: ~30 minutes
- Phase 3: ~60 minutes
- Phase 4: ~15 minutes
- **Total: ~2.5 hours autonomous work**

## Implementation Approach
1. Add strategic debug output to compiler
2. Run debug compiler on test cases
3. Analyze output patterns
4. Identify root cause
5. Implement fix based on findings
6. Run full test suite
7. Verify results
8. Clean up and report final status
