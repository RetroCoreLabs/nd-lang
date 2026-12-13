# Plan: cc2 Peephole Optimizer Improvements + classb_reduce Extensions

## Context

The ND-100 backend uses a three-layer strategy: pretend registers are general-purpose,
emit liberal COPY instructions, then clean up in the cc2 peephole optimizer. The cc2
optimizer currently catches basic patterns (consecutive store-load, dead stores, fence
removal) but misses several higher-value patterns found in real test output. Similarly,
classb_reduce() handles 6 levels of CLASSB register pressure but new BSD programs may
expose new patterns.

**Goal**: Improve code quality by extending cc2 with new optimization passes and adding
classb_reduce patterns as needed, without breaking the existing 471-PASS test suite.

**Risk mitigation**: Every change is testable against the full test suite. Each phase
produces independently valuable improvements that can be committed separately.

---

## Phase 1: cc2 Double-Word Store-Load Forwarding (HIGH VALUE, LOW RISK)

### Problem
`optload()` explicitly skips `std`/`ldd` (double-word instructions). This misses the
most common redundant pattern found in real output:

```asm
std ,b -6        ; store AD to offset -6 (writes -6 and -7)
ldd ,b -6        ; REDUNDANT: reload AD from same location
```

Found in: `115_itoa.expected`, `117_strmanip.expected`, `388_fgrep_colormap.expected`

### Implementation

**File**: `toolchain/nd100/nd100-pcc/cc2/cc2.nd100.c`

#### Step 1.1: Extend parse_stld() to recognize std/ldd (~15 lines)
- Currently lines 747-748 and 755-756 return 0 for std/ldd
- Add a new `is_double` output parameter (int pointer)
- Return 1 for std/ldd with `*is_double = 1`, reg = 'a' (since std stores A+D)
- Keep existing single-word behavior unchanged (`*is_double = 0`)

#### Step 1.2: Add optload_double() function (~40 lines)
- New function, separate from optload() to keep the original clean
- Pattern: `std ,b N` immediately followed by `ldd ,b N`
- Same-register case (both 'a'): remove the ldd (value still in AD)
- Cross-register case: NOT needed (std always stores AD, ldd always loads AD)
- Must check: no label on the ldd instruction (same as optload)

#### Step 1.3: Call optload_double() from main optimization pipeline
- Add call after optload() in the main function (~line 129)

### Testing
- Run full test suite: `tests/nd100/run_tests.sh --quiet` (compile level)
- Run full test suite: `tests/nd100/run_tests.sh --level=run --quiet` (run level)
- Verify specific tests that had the pattern: 115_itoa, 117_strmanip, 388_fgrep_colormap
- Check assembly output manually for the removed ldd instructions

### Expected savings
- 1 instruction per occurrence (std+ldd becomes just std)
- ~4-6 occurrences across the test suite based on grep analysis

---

## Phase 2: cc2 STZ-to-RCLR Optimization (MEDIUM VALUE, LOW RISK)

### Problem
`stz ,b N` followed by `lda ,b N` stores zero then loads it back. Could be replaced
with `rclr da` (clear register A directly).

### Implementation

**File**: `toolchain/nd100/nd100-pcc/cc2/cc2.nd100.c`

#### Step 2.1: Add stz forwarding to optload() (~20 lines)
- Currently optload() skips stz at line 828 because "stz has no source register"
- Instead of skipping, check if next instruction loads from the same offset
- If `stz ,b N` followed by `ld[adtx] ,b N`: replace load with `rclr dR`
  where R is the destination register letter
- Keep the stz (it may be needed for later reads from that offset)

### Testing
- Full test suite at both levels
- Grep test output for `stz ,b` followed by `ld[adtx] ,b` to count opportunities
- Create a small targeted test if no existing test covers this pattern

### Expected savings
- 1 instruction per occurrence (load becomes rclr, which is faster)
- Moderate frequency in struct initialization patterns

---

## Phase 3: cc2 Redundant Copy Elimination (MEDIUM VALUE, MEDIUM RISK)

### Problem
Consecutive identical copy pairs appear in output:
```asm
copy sa dt        ; Move A to T
copy sd dx        ; Move D to X
copy sa dt        ; REDUNDANT (T already has A's value)
copy sd dx        ; REDUNDANT (X already has D's value)
```

Found in: `117_strmanip.expected` lines 127-130

### Implementation

**File**: `toolchain/nd100/nd100-pcc/cc2/cc2.nd100.c`

#### Step 3.1: Add parse_copy() helper (~20 lines)
- Parse `copy sR dS` format
- Return source register letter, destination register letter

#### Step 3.2: Add optcopy() function (~50 lines)
- Track last N copy instructions (small circular buffer, N=8)
- For each copy instruction:
  - If identical copy already in buffer AND no intervening write to source or dest: remove
  - If reverse copy (copy sa dd followed by copy sd da): remove the reverse
    (but ONLY if A wasn't modified between them)
- Reset buffer at labels and flow control (same as optdead)

#### Step 3.3: Register invalidation rules
- `copy sR dS` invalidates: any tracked copy where dest == R (source was overwritten)
- `sta ,b N` / `lda ,b N` etc: invalidate copies involving register 'a'
- `radd`, `rsub`, `rmpy`, `rdiv`: invalidate copies involving 'a' (and 'd' for mul/div)
- Labels, jumps, calls: invalidate everything

### Testing
- Full test suite at both levels
- Before/after diff of all .expected files to verify only expected changes
- Create regression test with known copy-chain pattern

### Risk
- Medium: register invalidation rules must be correct or we'll generate wrong code
- Mitigation: conservative invalidation (reset on any doubt)

---

## Phase 4: cc2 Non-Adjacent Store-Load Forwarding (HIGH VALUE, HIGH RISK)

### Problem
Store followed by non-adjacent load from same offset, with no intervening writes:
```asm
sta ,b -3        ; store A to offset -3
radd sd da       ; (modifies A but not offset -3)
lda ,b -3        ; COULD be copy from saved value, but A was modified
```

This is only safe when the register hasn't been modified AND the offset hasn't been
written to between store and load.

### Implementation

**File**: `toolchain/nd100/nd100-pcc/cc2/cc2.nd100.c`

#### Step 4.1: Add register state tracking structure (~30 lines)
```c
#define MAX_REG_TRACK 4  /* a, d, t, x */
struct regstate {
    int valid;           /* 1 if we know what's in this register */
    int from_offset;     /* stack offset this value was stored to */
    struct mblk *store;  /* the store instruction */
};
```

#### Step 4.2: Add optforward() function (~80 lines)
- Walk instructions within basic block
- On `st[adtx] ,b N`: record (register, offset, instruction) in state
- On `ld[adtx] ,b N`: check if we have a record for this offset
  - If source register still holds the value (register not modified since store): remove load
  - If source register was modified but different register holds it: emit copy
- On any instruction that modifies a register: invalidate that register's state
- On any store to an offset: invalidate the offset in all register states
- Reset everything at labels, jumps, calls

#### Step 4.3: Register modification detection (~30 lines)
- Parse instruction to determine which registers it reads/writes
- `lda` / `sta` / `radd` / `rsub` / `rmpy` / `rdiv`: writes A
- `rmpy` / `rdiv`: also writes D
- `copy sR dS`: writes S
- `ldt` / `stt`: writes T
- `ldx` / `stx`: writes X
- `ldd` / `std`: writes A and D
- `ldf` / `stf`: writes A, D, and T

### Testing
- Full test suite at both levels (CRITICAL - this is the highest-risk change)
- Run `tests/nd100/run_tests.sh --level=run --quiet` and verify 0 regressions
- Create 3-4 targeted tests with specific non-adjacent patterns
- Manual review of changed assembly output for correctness

### Risk
- HIGH: incorrect register/offset tracking produces wrong code silently
- Mitigation: start VERY conservative (invalidate on any doubt), then relax
- Mitigation: run full test suite after every small change
- Mitigation: add `--verbose` output showing each optimization decision

---

## Phase 5: classb_reduce() New Patterns (AS NEEDED)

### Current state
6 levels covering all known COLORMAP failure patterns. 14 dedicated tests, all PASS.
3 XFAIL tests are unrelated (long/FP architectural limits).

### When to add new levels
- A new BSD program fails to compile with "Cannot generate code" or COLORMAP error
- The `/fix-pcc-bug` workflow identifies a new register pressure pattern

### Candidate patterns (not yet encountered)
- **Triple charptr**: 3+ charptr variables live simultaneously in a single expression
  (partially covered by L1-L6, but deeper nesting may escape)
- **Charptr + FP**: char* arithmetic mixed with float operations
  (CLASSC + CLASSB = all registers consumed)
- **Switch on charptr index**: `switch(s[i])` where `s` is char* and `i` is complex

### Implementation pattern (for any new level)
1. Write a minimal .c test file that triggers the COLORMAP failure
2. Generate .expected with `--no-compare` to get the error message
3. Add the pattern to classb_reduce() as a new Level N
4. Re-run the test to verify it compiles
5. Run full test suite to verify no regressions
6. Add test to the suite with proper .expected/.rc files

---

## Testing Strategy (applies to ALL phases)

### Regression Prevention

#### Before ANY code change
```bash
# Baseline: record current test results
tests/nd100/run_tests.sh --quiet 2>&1 | tee /tmp/baseline_compile.txt
tests/nd100/run_tests.sh --level=run --quiet 2>&1 | tee /tmp/baseline_run.txt
```

#### After EVERY code change (rebuild + full suite)
```bash
# Rebuild cc2
make
# Compare compile-level output
tests/nd100/run_tests.sh --quiet 2>&1 | tee /tmp/after_compile.txt
diff /tmp/baseline_compile.txt /tmp/after_compile.txt
# Compare run-level output
tests/nd100/run_tests.sh --level=run --quiet 2>&1 | tee /tmp/after_run.txt
diff /tmp/baseline_run.txt /tmp/after_run.txt
```

The compile-level test compares assembly output byte-for-byte against .expected files.
This means ANY cc2 change that modifies output will show as a test failure. This is
actually a feature: it forces us to review every change and update .expected files
deliberately.

#### .expected file update workflow
When a cc2 optimization correctly removes an instruction:
1. Review the diff: is the removed instruction actually redundant?
2. If yes: regenerate .expected for affected tests
   ```bash
   cc/ccom/nd100-nd-bsd-ccom -xuchar tests/nd100/XXX.c \
       | cc/ccom/nd100-nd-bsd-cc2 > tests/nd100/XXX.expected
   ```
3. Run the test at run level to verify the optimized code still works
4. Commit the updated .expected files with the cc2 change

#### Run-level verification
The run-level test actually executes the generated code on the nd100x emulator and
checks the exit code. This catches semantic bugs that assembly comparison would miss.
**Every cc2 change MUST pass run-level tests.**

### New Test Creation (per phase)

Each phase should add 1-2 targeted tests that exercise the specific optimization:

| Phase | Test Name | Pattern |
|-------|-----------|---------|
| 1 | `471_optload_double.c` | Function that triggers std/ldd forwarding |
| 2 | `472_stz_rclr.c` | Struct init followed by field read |
| 3 | `473_copy_chain.c` | Charptr return boxing (double copy) |
| 4 | `474_forward_nonadj.c` | Store, arithmetic, load from same offset |

Each test:
- Small C program (10-30 lines) that exercises the pattern
- .rc file with expected exit code
- .expected file generated AFTER the optimization is implemented
- Verified at run level on emulator

### Safety Net: git bisect compatibility
- Each phase is a separate commit (or small series of commits)
- Every commit passes the full test suite
- If a regression is found later, `git bisect` can isolate which phase caused it

---

## Implementation Order and Dependencies

```
Phase 1 (std/ldd forward) --- independent, start here
Phase 2 (stz->rclr) ---------- independent, can parallel with 1
Phase 3 (copy elimination) --- independent, can parallel with 1-2
Phase 4 (non-adjacent) ------- depends on learnings from 1-3
Phase 5 (classb_reduce) ------ as-needed, independent
```

Phases 1-3 are independent and low-to-medium risk. Phase 4 builds on the pattern
established by 1-3 but is significantly more complex.

## Files Modified

| File | Phases | Changes |
|------|--------|---------|
| `cc2/cc2.nd100.c` | 1-4 | New optimization functions |
| `tests/nd100/471_*.c` etc | 1-4 | New targeted tests |
| `tests/nd100/*.expected` | 1-4 | Updated assembly output for affected tests |
| `arch/nd100/local.c` | 5 | New classb_reduce levels (if needed) |

## Estimated Scope

| Phase | New Lines | Risk | Value |
|-------|-----------|------|-------|
| 1: std/ldd forward | ~60 | Low | High |
| 2: stz->rclr | ~25 | Low | Medium |
| 3: copy elimination | ~80 | Medium | Medium |
| 4: non-adjacent forward | ~150 | High | High |
| 5: classb_reduce | ~50/pattern | Low | As-needed |

---

## Triggering Prompt

To execute this plan, use:

```
Implement the plan in toolchain/nd100/nd100-pcc/pcc-optimize-plan.md
```
