# XFAIL Tests: Deep Analysis & Design Questions

## Executive Summary

**7 XFAIL tests expose gaps in the ND-100 PCC compiler.** The question is not "are they bugs?" but rather "what's the target architecture of this project?"

- **3 tests** expose genuine code generation bugs (127, 135, 144)
- **4 tests** expose a design decision about 32-bit long support (129-131, 133)

---

## Historical Context: PCC & ND-100 (1980s)

**Portable C Compiler (PCC)** - Original 1980s design aimed for:
- Small, portable compiler (~50KB executable)
- Support for 21 CPU architectures
- K&R C (not ANSI C)
- Minimal language features

**Norsk Data ND-100** - 1970s-80s minicomputer:
- 16-bit word size
- Limited memory (~64KB)
- No native 32-bit instructions
- Emphasis on integer/pointer operations

---

## Analysis of Each XFAIL

### Test 127: Int Boundaries (`!=` operator)

**Code:**
```c
a = 32767;
a = a + 1;
if (a != -32768)    // FAILS: compiler can't generate != on int result
    return 1;
```

**Assessment:** 🔴 **BUG - SHOULD FIX**
- `!=` is a fundamental K&R C operator
- Compiler can generate `==` but not `!=`
- This is incomplete code generation, not a design limitation
- **Fix difficulty:** Easy (add template to arch/nd100/table.c)

---

### Tests 129-131, 133: Long Integer Support

**Code Example:**
```c
long a = 100000L;
long b = 200000L;
if (a < b) ...       // FAILS
c = a * b;           // FAILS
c = a + (int)b;      // FAILS
```

**Assessment:** 🟡 **DESIGN DECISION**

**Arguments FOR supporting long:**
- K&R C (1978) includes `long` as standard type
- Other PCC targets (i386, m68k) fully support it
- Users expect basic C to work

**Arguments AGAINST (on 16-bit machines):**
- Requires dual-register pairs (A,D or T,X)
- Adds complexity
- Historical PCC on 16-bit systems had partial support
- Users can target 32-bit platforms if they need full long

**Current State:** Partially implemented (some ops work, some don't) = confusing

**Options:**
1. Full implementation (2-4 hours work)
2. Explicit rejection (compile error on `long`)
3. Leave partial (document as known limitation)

---

### Test 135: Pointer Comparison Operators

**Code:**
```c
int *p = arr;
int *q = arr + 2;
if (p < q) ...       // FAILS: compiler can't generate pointer <
if (p <= q) ...      // FAILS
if (p > q) ...       // FAILS
if (p >= q) ...      // FAILS
```

**Assessment:** 🔴 **BUG - SHOULD FIX**
- Pointer comparison is **fundamental** to C
- Used in: linked list validation, boundary checks, pointer-based loops
- K&R C fully supports this
- This is a critical missing feature, not a design choice
- **Fix difficulty:** Medium (~4 lines in table.c)

---

### Test 144: Struct with Embedded Char Array

**Code:**
```c
struct rec {
    char name[6];    // Embedded byte array
    int code;
};

struct rec r;
r.name[0] = 65;      // FAILS: can't handle byte indexing in struct
```

**Assessment:** 🔴 **BUG - SHOULD FIX**
- Arrays inside structs are **fundamental C**
- Challenge: char arrays need byte addressing
- ND-100 struct fields are word-offset, not byte-offset
- Requires calculating: (field_offset * 2) + byte_index
- This is essential struct functionality
- **Fix difficulty:** Medium (~10 lines in table.c + local2.c)

---

## Summary Classification

| Test # | Feature | Type | Verdict | Fix Difficulty | Priority |
|--------|---------|------|---------|-----------------|----------|
| 127 | `!=` operator | Bug | FIX | Easy | HIGH |
| 129-131 | 32-bit long | Design | DECIDE | Hard | MEDIUM |
| 133 | Unsigned long | Design | DECIDE | Hard | MEDIUM |
| 135 | Pointer < > <= >= | Bug | FIX | Medium | HIGH |
| 144 | Struct char array | Bug | FIX | Medium | HIGH |

---

## Design Philosophy Questions

Before deciding what to fix, answer these questions:

### Question 1: Historical Authenticity vs. Practical Completeness

Do you want to **preserve the 1980s compiler as-is** (warts included)?
Or do you want **completeness and correctness** for modern users?

### Question 2: Long Type Decision

Which approach for long support?
- A) **Fully implement** (best practice, most work)
- B) **Explicitly disable** (honest about limitation, compile error on `long`)
- C) **Leave partial** (current state, confusing but minimal work)

### Question 3: Priority Order

Should I fix the bugs first (127, 135, 144)?
Then decide on long based on actual use case?

### Question 4: Use Case in 2026

What's the real purpose of this ND-100 PCC?
- Educational (teaching old architectures)?
- Preservation (keeping old systems alive)?
- Practical (actual compilation)?
- Research (compiler design study)?

---

## My Professional Recommendation

### **Immediate (Quick Wins)**
Fix tests 127, 135, 144 - these are clear bugs:
- **Effort:** ~30 minutes total
- **Impact:** 3 critical features restored
- **Risk:** Minimal (isolated template additions)

### **Strategic (Requires Decision)**
Decide on long support:
1. **Option A (Best)**: Full long support (~2-4 hours)
2. **Option B (Honest)**: Explicit `long` rejection
3. **Option C (Status Quo)**: Document partial support

### **My Vote**
Fix the bugs. Then, based on your use case, either:
- Add full long support (make it a complete C compiler), OR
- Document that long is intentionally unsupported on 16-bit targets

**Don't leave it partially broken** - that's the worst option.

---

## Files Affected (If We Fix All)

```
arch/nd100/table.c     - Add != template, pointer comparison, struct array handling
arch/nd100/local2.c    - Byte addressing in struct members
arch/nd100/code.c      - Long arithmetic code generation (optional)
```

---

## Questions for You

1. What's your priority: authenticity or completeness?
2. Should we fix the bugs first?
3. How do you want to handle long (full/reject/partial)?
4. What's the actual use case for this compiler in 2026?

Your answers will guide the next phase of development.
