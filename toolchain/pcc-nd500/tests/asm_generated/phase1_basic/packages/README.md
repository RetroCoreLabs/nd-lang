# Phase 1 Test Packages 📦

**Ready-to-use test files for ND-500 emulator validation.**

---

## 🎯 Quick Start

**Pick one:**
```bash
# Single test (recommended for first test)
unzip move_test_load_only.zip

# All tests
unzip phase1_all_tests.zip
```

**Then:**
1. Load the `.o` file into your emulator
2. Run until breakpoint
3. Check `error_code`: 0 = pass, N = test N failed ✅

---

## 📦 Package Contents

Each package contains **3 files**:

| File | What It Is | How to Use |
|------|------------|------------|
| **`.o`** | Executable object file | **Load this into emulator** |
| **`.map`** | Address → Source line mapping | Use for debugging |
| **`.s`** | Assembly source code | Read to understand test |

## Package Types

### Individual Test Packages (13 files)

**MOVE Tests (7):**
- `move_test_load_only.zip` - Load immediate constants
- `move_test_move_addressing.zip` - Various addressing modes
- `move_test_move_constant.zip` - Different constant sizes
- `move_test_move_memory.zip` - Memory operations
- `move_test_move_register.zip` - Register transfers
- `move_test_move_simple.zip` - Simple moves
- `move_test_move_sizes.zip` - Data size tests

**ARITHMETIC Tests (6):**
- `arithmetic_test_abs.zip` - Absolute value
- `arithmetic_test_add.zip` - Addition operations
- `arithmetic_test_compare.zip` - Comparison operations
- `arithmetic_test_incr_decr.zip` - Increment/decrement
- `arithmetic_test_neg.zip` - Negation operations
- `arithmetic_test_sub.zip` - Subtraction operations

### Combined Package (1 file)

- `phase1_all_tests.zip` - All 13 tests in one archive

## Usage

### Extract Individual Test

```bash
unzip move_test_load_only.zip
# Creates: move/test_load_only.{s,o,map}
```

### Extract All Tests

```bash
unzip phase1_all_tests.zip
# Creates: move/*.{s,o,map} and arithmetic/*.{s,o,map}
```

### Load into Emulator

1. **Use the .o file** for execution
2. **Use the .map file** to correlate addresses with source lines
3. **Use the .s file** for reference

## Test Execution

All tests follow this pattern:

1. **Start at** `_start:` label
2. **Initialize** base register to data section
3. **Run tests** numbered 1 through N
4. **On success**: Set `error_code = 0`, hit breakpoint, return
5. **On failure**: Set `error_code = test_number`, hit breakpoint, hang

## Success/Failure Detection

**Check `error_code` data location:**
- `error_code = 0` → ✅ All tests passed
- `error_code = N` → ❌ Test N failed
- `error_code = ?` → ⚠️ Emulator crashed before setting

**Check `w1` register:**
- Should match `error_code` value
- Contains last test number attempted

## Map File Format

```
; Map file for move/test_load_only.o
; Format: filename:line -> address (octal)
;
move/test_load_only.s:11 -> 000007
move/test_load_only.s:14 -> 000012
...
```

- **Addresses in octal** (ND-500 convention)
- **One entry per source line** that generates code
- **Use for debugging** when emulator fails at specific address

## Test Results Tracking

See `../TEST_RESULTS.md` for:
- Detailed test expectations
- Sub-test checklists
- Manual testing log
- Pass/fail tracking

## Regenerating Packages

```bash
cd toolchain/pcc-nd500/tests/asm_generated/phase1_basic
make package
```

This will:
1. Build all tests (if needed)
2. Create individual zip files
3. Create combined zip file
4. Preserve `.o` files for packaging

## Notes

- All packages built with `-am` flag for map file generation
- Object files use IMAGIC (0411) format
- Tests include memory workarounds for known assembler bugs
- Base register must point to writable data section

---

**Generated**: 2025-10-21
**Phase**: Phase 1 - Basic Instructions
**Total Tests**: 13 (7 MOVE + 6 ARITHMETIC)
