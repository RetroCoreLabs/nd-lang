# ND100 PCC Unit Test Creation Guide

This document describes how to add new unit tests to the ND100 PCC compiler test suite.

## Overview

The test suite in `toolchain/nd100/nd100-pcc/tests/nd100/` validates compiler output by:
1. Compiling C source code through the full pipeline (ccom → cc2 → assembler → linker → emulator)
2. Comparing generated assembly output against expected output
3. Optionally assembling, linking, and running tests on the emulator
4. Verifying exit codes match expectations

As of 2026-03-07, there are **137 passing tests** with 0 failures.

---

## Test Directory Structure

```
toolchain/nd100/nd100-pcc/tests/nd100/
├── run_tests.sh              # Main test runner script
├── build_menu_test.sh        # Special builder for menu_test
├── <name>.c                  # C source (required)
├── <name>.expected           # Expected assembly output (required)
├── <name>.rc                 # Exit code file (optional, default: 0)
├── <name>.flags              # Custom compiler flags (optional, default: -xuchar)
├── <name>.preprocess         # Enable/configure cpp preprocessing (optional)
├── <name>.linklibs           # Extra linker flags for run level (optional)
├── <name>.input              # stdin for emulator (optional, default: /dev/null)
├── <name>.xfail              # Known limitation, expected compile failure (rare)
└── <name>.compile_fail       # Negative test: compile MUST fail (e.g. diagnostic)
```

---

## Naming Conventions

Test names follow a **numeric prefix pattern** for organization:

| Range | Category | Examples |
|-------|----------|----------|
| `00-09` | Basic operations | `00_return_zero`, `01_return_const`, `10_add` |
| `10-99` | Simple features | `20_if_else`, `50_array`, `75_struct` |
| `100-109` | Advanced algorithms | `100_8queens`, `101_bubblesort`, `104_linked_list` |
| `110-119` | Compiler-specific fixes | `110_branch_relax`, `111_...` |
| `120+` | Regression/edge cases | `125_regalloc_bug`, `124_bug_namecmp_different` |

**Naming rules:**
- Use lowercase with underscores: `125_regalloc_bug` ✓, `125RegallocBug` ✗
- Be descriptive: what feature or bug does it test?
- Prefix with numeric ID so tests sort naturally
- Keep the whole name under 40 characters if possible

---

## File Descriptions

### Required Files

#### `<name>.c` - C Source Code
The C program to compile and test.

**Guidelines:**
- Simple, focused programs that test one feature or bug
- Should not be overly complex (exceptions: `menu_test`, algorithmic tests)
- Include clear comments if behavior is non-obvious
- Use K&R style (matching rest of codebase)

**Example (`125_regalloc_bug.c`):**
```c
static int
compare_arrays(a, b)
	int *a;
	int *b;
{
	int i;
	for (i = 0; i < 4; i++) {
		if (a[i] != b[i])
			return 1;
	}
	return 0;
}

int
main()
{
	int arr[4];
	int cmp[4];

	arr[0] = 1000; arr[1] = 2000; arr[2] = 3000; arr[3] = 4000;
	cmp[0] = 5000; cmp[1] = 5000; cmp[2] = 5000; cmp[3] = 5000;

	if (compare_arrays(arr, cmp) != 1)
		return 1;

	return 0;
}
```

#### `<name>.expected` - Expected Assembly Output
The assembly code that ccom+cc2 should generate. Generated automatically, NOT written by hand.

**How to generate:**
```bash
cd toolchain/nd100/nd100-pcc/tests/nd100

# For simple tests (no preprocessing):
../../cc/ccom/nd100-nd-bsd-ccom -xuchar mytest.c | \
  ../../cc/ccom/nd100-nd-bsd-cc2 > mytest.expected

# For tests using cpp (with #include or /* */ comments):
../../cc/cpp/nd100-nd-bsd-cpp mytest.c | \
  sed '/^[[:space:]]*\.file/d' | \
  ../../cc/ccom/nd100-nd-bsd-ccom -xuchar | \
  ../../cc/ccom/nd100-nd-bsd-cc2 > mytest.expected
```

**Important:**
- Never hand-edit .expected files
- The file is **binary-compared** with compiler output
- Whitespace/formatting must match exactly
- If output changes, regenerate the file

---

### Optional Files

#### `<name>.rc` - Expected Exit Code
Specifies the exit code main() should return when run on the emulator.

**When to create:**
- Only if the test should return non-zero from main()
- Default: 0 (success)

**Format:**
Single integer on one line, e.g.:
```
42
```

**Example tests:**
- `01_return_const.rc` → returns 42
- `100_8queens.rc` → returns 92 (checksum or count)

#### `<name>.flags` - Custom Compiler Flags
Extra flags to pass to ccom (in addition to the default `-xuchar`).

**When to create:**
- Only if test needs non-default compiler flags
- Rare in practice

**Format:**
Flags on one line, e.g.:
```
-xuchar -Wall
```

#### `<name>.preprocess` - Enable C Preprocessor
Marker file (can be empty) to enable cpp preprocessing before compilation.

**When to create:**
- Test uses `#include` directives
- Test uses `/* */` comments (not supported by ccom, only cpp)
- Test needs macro expansion

**Format:**
- Empty file: just enables default cpp with no special flags
- With content: cpp flags, e.g., `-I /some/path -DFLAG=1`

**Important:**
The test runner automatically:
1. Runs `cpp` on the `.c` file
2. Strips `.file` directives (assembler doesn't understand them)
3. Pipes result to ccom

**Example:**
```bash
touch tests/nd100/mytest.preprocess
echo "-I toolchain/nd100/nd100-tools/nd100-libc/include" > tests/nd100/mytest.preprocess
```

#### `<name>.linklibs` - Linker Libraries
Extra linker flags for run-level tests (linking with external libraries).

**When to create:**
- Test calls libc functions (stdio, string, stdlib, etc.)
- Test needs custom libraries at run level

**Format:**
Linker flags on one line, e.g.:
```
-L toolchain/nd100/nd100-tools/nd100-libc/lib -lc
```

**Important:**
- Only used at run level (assemble + link + execute)
- Compile and assemble levels ignore this file
- See `menu_test.linklibs` for example

#### `<name>.input` - Emulator stdin
Provides input to the running program (stdin) on the emulator.

**When to create:**
- Test reads from `getchar()` or similar
- Program needs interactive input

**Format:**
Text file with input lines, one per line (newlines preserved).

**Example (`menu_test.input`):**
```
1
1
2
3
0
2
...
```

#### `<name>.xfail` - Known Limitation Marker
Marker file indicating the test is expected to fail at compile time
because of a known compiler limitation. The runner counts these as
XFAIL (not PASS), which makes them visible as "we know this is broken".

**When to create:**
- A real bug that you cannot fix yet but want a reproducer in tree.
- Use sparingly; the goal is zero XFAILs in steady state.

**Format:**
Reason text, e.g.:
```
Bug #102 deferred: float-via-struct-pointer X-base codegen
```

#### `<name>.compile_fail` - Negative Test (Compile MUST Fail)
Marker file indicating the test is a *negative* test: the compiler
must reject it. This is used to verify diagnostics that should fire
as errors, e.g. the `Wcharptr-cast` hard error. The runner counts a
compile failure as PASS for these tests, and a compile success as FAIL.

**When to create:**
- Verifying a diagnostic correctly fires as an error.
- Checking that the compiler rejects malformed input it should reject.

**Format:**
Reason text, e.g.:
```
charptr-cast must error by default (Bug #099 hardening)
```

Do **not** create both `.xfail` and `.compile_fail` for the same test.
`.compile_fail` is for *intentional* error tests; `.xfail` is for
*unintentional* compiler limitations.

---

## Step-by-Step Test Creation

### 1. Decide What to Test

Before writing code:
- **What feature or bug?** (e.g., "register allocation bug with ldd", "struct return by value")
- **Why is it important?** (regression prevention, feature validation)
- **What should pass/fail?** (expected exit code, behavior)

### 2. Write the C Source (`<name>.c`)

Create a focused, self-contained C program that demonstrates the feature or bug.

**Good practices:**
- Minimal code (usually < 50 lines for regression tests)
- Clear variable names
- Comments for non-obvious logic
- Single main() function (one entry point)
- Return 0 on success, non-zero on failure

**Example (regression test for Fix #43 - regalloc bug):**
```c
/*
 * Test: integer array comparison (register allocation bug)
 * Bug: ldd instruction loads 2 consecutive words when only 1 needed
 * Exposed by: comparing int arrays with different values
 * Fix: NEVER(RegD) constraint prevents RegD allocation
 */
static int
compare_arrays(a, b)
	int *a;
	int *b;
{
	int i;
	for (i = 0; i < 4; i++) {
		if (a[i] != b[i])
			return 1;
	}
	return 0;
}

int
main()
{
	int arr[4], cmp[4];

	/* Different values expose the ldd bug */
	arr[0] = 1000; arr[1] = 2000; arr[2] = 3000; arr[3] = 4000;
	cmp[0] = 5000; cmp[1] = 5000; cmp[2] = 5000; cmp[3] = 5000;

	if (compare_arrays(arr, cmp) != 1)
		return 1;

	return 0;
}
```

### 3. Generate Expected Assembly

From `toolchain/nd100/nd100-pcc/tests/nd100/`:

```bash
# For tests without #include or /* */ comments:
../../cc/ccom/nd100-nd-bsd-ccom -xuchar mytest.c | \
  ../../cc/ccom/nd100-nd-bsd-cc2 > mytest.expected

# For tests WITH #include or /* */ comments:
touch mytest.preprocess
../../cc/cpp/nd100-nd-bsd-cpp mytest.c | \
  sed '/^[[:space:]]*\.file/d' | \
  ../../cc/ccom/nd100-nd-bsd-ccom -xuchar | \
  ../../cc/ccom/nd100-nd-bsd-cc2 > mytest.expected
```

### 4. Create Optional Files (if needed)

**Expected non-zero exit code?**
```bash
echo "42" > mytest.rc
```

**Uses libc?**
```bash
echo "-L toolchain/nd100/nd100-tools/nd100-libc/lib -lc" > mytest.linklibs
touch mytest.preprocess
```

**Uses `getchar()` or reads stdin?**
```bash
printf "1\n2\n3\n0\n" > mytest.input
```

### 5. Test at All Levels

From `toolchain/nd100/nd100-pcc/tests/nd100/`:

```bash
# Compile level (compare assembly output):
./run_tests.sh mytest

# Assemble level (verify assembler accepts it):
./run_tests.sh --level=assemble mytest

# Run level (compile + assemble + link + execute):
./run_tests.sh --level=run mytest
```

**All three should pass PASS before committing.**

### 6. Verify Test Actually Tests Something

**During development**, use `--no-compare` to skip .expected checking:
```bash
./run_tests.sh --no-compare --level=run mytest
```

**To verify the test catches bugs:**
1. Introduce a deliberate bug in the compiler
2. Run test: `./run_tests.sh mytest`
3. It should FAIL (not match .expected)
4. Remove the bug
5. Test should PASS again

---

## Test Patterns and Examples

### Pattern 1: Simple Feature Test

**What:** Basic arithmetic operations
**Example:** `10_add.c`

```c
int
main()
{
	int a = 5;
	int b = 3;
	return a + b;
}
```

**Files needed:**
- `10_add.c` ✓
- `10_add.expected` ✓
- `10_add.rc` = 8 (5+3) ✓

### Pattern 2: Regression Test (No I/O)

**What:** Validates a specific bug fix
**Example:** `125_regalloc_bug.c`

**Key characteristics:**
- Isolates one specific issue
- Uses minimal code
- Returns 0 or 1 based on success/failure
- Has clear comments explaining the bug

**Files needed:**
- `125_regalloc_bug.c` ✓
- `125_regalloc_bug.expected` ✓
- (no .rc, default 0)

### Pattern 3: Algorithm/Stress Test

**What:** More complex program to stress compiler
**Example:** `100_8queens.c` (515 lines, returns 92)

**Key characteristics:**
- Larger, real algorithm
- Multiple functions
- Complex control flow
- Tests many compiler features at once

**Files needed:**
- `100_8queens.c` ✓
- `100_8queens.expected` ✓
- `100_8queens.rc` = 92 ✓

### Pattern 4: Using Standard Library

**What:** Tests with libc integration
**Example:** `menu_test.c`

**Key characteristics:**
- Uses `#include` directives
- Calls printf, getchar, etc.
- Needs preprocessing (cpp)
- Links with libc at run level

**Files needed:**
- `menu_test.c` ✓
- `menu_test.expected` ✓
- `menu_test.preprocess` ✓ (empty, enables cpp)
- `menu_test.linklibs` ✓ (points to libc)
- `menu_test.input` ✓ (interactive input)
- `menu_test.rc` = 21 ✓

---

## Common Issues and Solutions

### Issue: Test Output Doesn't Match .expected

**Cause:** Compiler output changed (intentionally or bug).

**Solution:**
1. Run `--no-compare` to see if assembly is valid:
   ```bash
   ./run_tests.sh --no-compare mytest
   ```
2. If passes, regenerate .expected:
   ```bash
   ../../cc/ccom/nd100-nd-bsd-ccom -xuchar mytest.c | \
     ../../cc/ccom/nd100-nd-bsd-cc2 > mytest.expected
   ```
3. Review the diff to ensure change is intentional
4. Re-run test to verify

### Issue: Assembler Rejects Code

**Cause:** ccom generated invalid ND100 assembly syntax.

**Solution:**
1. Check the assembly with:
   ```bash
   ../../cc/ccom/nd100-nd-bsd-ccom -xuchar mytest.c | \
     ../../cc/ccom/nd100-nd-bsd-cc2 | less
   ```
2. Look for syntax errors (bad operands, unsupported instructions)
3. Compiler bug in code generation

### Issue: Emulator Hangs or Crashes

**Cause:** Infinite loop, stack overflow, or invalid instruction.

**Solution:**
1. Test at compile/assemble level only first
2. Add debug output to understand control flow
3. Reduce test complexity to isolate issue
4. Check for stack frame size problems

### Issue: .expected File Too Large

**Cause:** Test code generated > 10KB assembly.

**Solution:**
- This is OK, some tests (menu_test) generate ~8KB assembly
- No hard limit; test suite runs fine
- If > 20KB, consider splitting into multiple tests

### Issue: stdio/printf Not Working

**When:** Test uses libc functions.

**Solution:**
1. Create `.preprocess` file (enables cpp)
2. Add `#include <stdio.h>` or similar to `.c` file
3. Add `.linklibs` file with libc path:
   ```bash
   echo "-L toolchain/nd100/nd100-tools/nd100-libc/lib -lc" > mytest.linklibs
   ```
4. Generate .expected with preprocessing:
   ```bash
   ../../cc/cpp/nd100-nd-bsd-cpp mytest.c | \
     sed '/^[[:space:]]*\.file/d' | \
     ../../cc/ccom/nd100-nd-bsd-ccom -xuchar | \
     ../../cc/ccom/nd100-nd-bsd-cc2 > mytest.expected
   ```

---

## Important Constraints and Notes

### ND100 Terminal Input

The emulator's terminal sets the high bit (bit 7) on all input characters:
- ASCII '1' (49) arrives as 177 (49+128)
- Newline (10) arrives as 138 (10+128)

**If your test reads input**, mask with `& 127`:
```c
int c = getchar();
c = c & 127;  /* Remove high bit set by emulator */
```

### Unicode Not Supported

The ND100 toolchain is from the late 1980s and doesn't support Unicode. Never use non-ASCII characters in:
- C source comments
- String literals
- Assembly output

### No C99 Features

Tests must use traditional K&R C style:
- All variable declarations at top of scope
- No `//` comments (use `/* */`)
- No `const`, `volatile`, etc.

### Shell Echo Gotcha

In test scripts, never use `echo` for variables containing backslashes (`.ascii "foo\0"`). Always use:
```bash
printf '%s\n' "$var"
```

Dash shell's `echo` interprets backslash escapes, corrupting assembly output.

---

## Checking Test Status

### Run All Tests
```bash
cd toolchain/nd100/nd100-pcc/tests/nd100
./run_tests.sh --level=run
```

### Run Single Test
```bash
./run_tests.sh mytest              # compile level
./run_tests.sh --level=run mytest  # run level
```

### Show Summary Only
```bash
./run_tests.sh --level=run --quiet
```

### During Development (Skip Comparison)
```bash
./run_tests.sh --level=run --no-compare mytest
```

### Verbose Output
```bash
./run_tests.sh --level=run --verbose mytest
```

---

## Checklist for Adding a New Test

- [ ] Write C source (`<name>.c`)
- [ ] Generate `.expected` assembly output
- [ ] Test passes at compile level: `./run_tests.sh <name>`
- [ ] Test passes at assemble level: `./run_tests.sh --level=assemble <name>`
- [ ] Create `.rc` file (if exit code != 0)
- [ ] Create `.preprocess` file (if using `#include` or `/* */`)
- [ ] Create `.linklibs` file (if using libc)
- [ ] Create `.input` file (if reading stdin)
- [ ] Test passes at run level: `./run_tests.sh --level=run <name>`
- [ ] Review comments: does the test purpose make sense?
- [ ] Add to git: `git add <name>.*`
- [ ] Commit with clear message: "Add test <name> for [feature/bug]"

---

## File Locations Reference

```
Compiler:              toolchain/nd100/nd100-pcc/cc/ccom/nd100-nd-bsd-ccom
Peephole optimizer:    toolchain/nd100/nd100-pcc/cc/ccom/nd100-nd-bsd-cc2
C Preprocessor:        toolchain/nd100/nd100-pcc/cc/cpp/nd100-nd-bsd-cpp
Assembler:             ~/repos/ragge/norsk_data/nd100-as/as
Linker:                toolchain/nd100/nd100-tools/nd100-ld/nd100-ld
Emulator:              ~/repos/nd100x/build/bin/nd100x
Stdlib headers:        toolchain/nd100/nd100-tools/nd100-libc/include
Stdlib library:        toolchain/nd100/nd100-tools/nd100-libc/lib/libc.a
Test directory:        toolchain/nd100/nd100-pcc/tests/nd100/
```

---

## See Also

- the old project notes - Full project overview
- `toolchain/nd100/nd100-pcc/tests/nd100/run_tests.sh` - Test runner source
- `toolchain/nd100/nd100-pcc/docs/nd100-assembler-fixes.md` - Bug fixes and learnings
