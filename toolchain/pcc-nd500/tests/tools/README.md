# PCC-ND500 Tool Test Suite

Comprehensive integration tests for the ND-500 toolchain inspection tools.

## Overview

This test suite validates the complete toolchain workflow:

```
C source → Assembly → Object file → Executable
                ↓         ↓            ↓
              (inspect) (inspect)  (inspect)
```

## Tests Included

### Test 1: Compilation
- **Test:** Compile C to assembly using PCC
- **Validates:** Compiler produces valid assembly output

### Test 2: Assembly
- **Test:** Assemble to object file
- **Validates:** Assembler creates valid a.out object

### Test 3: Header Inspection
- **Test:** aoutdump header display
- **Validates:** 
  - Correct magic number (IMAGIC)
  - Valid text segment size
  - Proper file layout

### Test 4: Symbol Table
- **Test:** aoutdump symbol extraction
- **Validates:**
  - All functions present (_add, _subtract, _main)
  - Correct symbol types (TEXT|EXT)
  - Symbol addresses assigned

### Test 5: Relocations
- **Test:** aoutdump relocation display
- **Validates:**
  - Relocation entries present
  - Proper count and format

### Test 6: Disassembly
- **Test:** nd500-dis basic operation
- **Validates:**
  - Disassembler produces output
  - Addressing modes decoded
  - Format is readable

### Test 7: Linking
- **Test:** Link object to executable
- **Validates:**
  - Linker runs (may have undefined symbols without runtime lib)
  - Executable header valid if created

### Test 8: Assembly/Disassembly Comparison
- **Test:** Compare patterns between assembly and disassembly
- **Validates:**
  - Addressing modes match
  - Similar patterns recognized

### Test 9: Error Handling
- **Test:** Tools with invalid input
- **Validates:**
  - Proper error handling
  - Non-zero exit codes
  - No crashes

### Test 10: Output Format
- **Test:** Output formatting
- **Validates:**
  - Headers and formatting present
  - Readable output structure

## Running Tests

### Quick Run
```bash
cd tests/tools
make test
```

### Manual Run
```bash
cd tests/tools
./run_tests.sh
```

### Clean Artifacts
```bash
make clean
```

## Test Output

Success:
```
=== Test 1: Compile C to Assembly ===
✓ PASS: Generated assembly with 45 lines

=== TEST SUMMARY ===
Tests run:    10
Tests passed: 10
Tests failed: 0

✓ ALL TESTS PASSED
```

Failure:
```
=== Test 4: aoutdump - Check Symbols ===
✗ FAIL: Symbol _add not found

=== TEST SUMMARY ===
Tests run:    10
Tests passed: 9
Tests failed: 1

✗ SOME TESTS FAILED
```

## Test Files

- `test_simple.c` - Simple C program for testing
- `run_tests.sh` - Main test script
- `Makefile` - Test automation
- `work/` - Working directory (created during tests)

## Requirements

All tools must be built:
- `bin/nd500-as` - Assembler
- `bin/nd500-ld` - Linker
- `bin/nd500-dump` - Object file inspector
- `bin/nd500-dis` - Disassembler
- `pcc/ccom` - C compiler (optional, for compilation tests)

## Exit Codes

- `0` - All tests passed
- `1` - Some tests failed

## Continuous Integration

This test suite can be run automatically:

```bash
# In GitHub Actions or similar
cd tests/tools
make test || exit 1
```

## Adding New Tests

To add a test:

1. Add test C file to `tests/tools/`
2. Add test section to `run_tests.sh`
3. Follow pattern:
   ```bash
   test_header "Test N: Description"
   # Run test command
   # Check result
   # Call pass() or fail()
   ```

## Known Limitations

- **Linker Test:** May fail if no runtime library available (expected)
- **Disassembly Match:** Heuristic comparison (exact match requires full opcode table)
- **Platform:** Assumes Linux/macOS for `stat` command

## Debugging Failed Tests

If tests fail:

1. Check `work/` directory for artifacts
2. Manually run failing command:
   ```bash
   cd work
   ../../bin/nd500-dump -s test_simple.o
   ```
3. Compare expected vs actual output
4. Check tool build status

## Future Enhancements

- [ ] Add more complex C test cases
- [ ] Test with multiple object files
- [ ] Test library linking
- [ ] Add performance benchmarks
- [ ] Test all addressing modes explicitly
- [ ] Golden file comparison for exact matching
