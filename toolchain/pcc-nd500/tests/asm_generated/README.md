# ND-500 Assembly Test Suite

**Comprehensive testing infrastructure for the ND-500 instruction set architecture**

## Overview

This directory contains a complete, phased testing framework for validating all 1078 ND-500 instruction variants across 17 instruction classes. The test suite is designed to systematically verify:

- ✅ Assembler correctness (nd500-as)
- ✅ Linker functionality (nd500-ld)
- ✅ Opcode accuracy (via nd500-dump)
- ✅ Disassembly validation (via nd500-dis)
- ✅ Instruction set coverage

## Quick Links

- **📖 [TEST_PLAN.md](TEST_PLAN.md)** - Comprehensive 4-phase test strategy
- **📊 [PHASES.md](PHASES.md)** - Current progress and status tracking
- **🚀 [QUICK_START.md](QUICK_START.md)** - Get started in 5 minutes
- **🔧 Makefile** - Build automation and test execution

## Current Status

| Phase | Description | Instructions | Status |
|-------|-------------|-------------|--------|
| **Phase 1** | Basic (MOVE, ARITHMETIC, LOGICAL) | 108 / 1078 | 🚧 Ready to implement |
| **Phase 2** | Intermediate (SHIFT, BITFIELD, COMPARE) | 234 / 1078 | ⏸️ Not started |
| **Phase 3** | Advanced (BRANCH, CALL, FLOAT, STACK) | 240 / 1078 | ⏸️ Not started |
| **Phase 4** | Complex (STRING, DECIMAL, IO, SYSTEM) | 240 / 1078 | ⏸️ Not started |

**Overall Progress**: 0 / 1078 instructions tested (0%)

## Directory Structure

```
tests/asm_generated/
├── README.md                    # This file
├── TEST_PLAN.md                 # Comprehensive test strategy
├── PHASES.md                    # Phase tracking and progress
├── QUICK_START.md               # Quick start guide
├── Makefile                     # Master build system
├── run_tests.sh                 # Test execution script
├── validate.sh                  # Validation script
│
├── common/                      # Shared test infrastructure
│   ├── test_header.s            # Standard test prologue
│   ├── test_footer.s            # Standard test epilogue
│   └── test_macros.s            # Reusable test patterns
│
├── phase1_basic/                # Phase 1: Basic instructions
│   ├── Makefile
│   ├── move/                    # MOVE class tests
│   ├── arithmetic/              # ARITHMETIC class tests
│   └── logical/                 # LOGICAL class tests
│
├── phase2_intermediate/         # Phase 2: Intermediate (future)
├── phase3_advanced/             # Phase 3: Advanced (future)
├── phase4_complex/              # Phase 4: Complex (future)
│
└── reports/                     # Test results and coverage
    ├── test_run_*.log           # Test execution logs
    ├── test_results_*.txt       # Test results
    ├── validation_*.log         # Validation logs
    ├── failures.log             # Failed tests
    └── coverage_summary.md      # Coverage report
```

## Test Philosophy

### Phased Approach

Tests are organized in 4 phases, progressing from simple to complex:

1. **Phase 1: Basic** - Essential move, arithmetic, and logical operations
2. **Phase 2: Intermediate** - Extended arithmetic, shifts, comparisons
3. **Phase 3: Advanced** - Control flow, floating point, stack operations
4. **Phase 4: Complex** - Specialized instructions (string, I/O, system)

### Self-Validating Tests

Each test:
1. Initializes registers/memory to known values
2. Executes the instruction being tested
3. Compares result with expected value
4. Jumps to `_error` if mismatch (with test number in w1)
5. Falls through to `_success` if all tests pass

### Assembler Workarounds

Due to known assembler bugs, all tests MUST:
- ✅ Use memory intermediaries for register-to-register moves
- ✅ Include `:h` suffix on all branch targets
- ✅ Use `move` mnemonic for prefixed memory writes
- ✅ Avoid bare `comp` instruction with register operands

See [ASSEMBLER_SYNTAX_WORKING.md](../../ASSEMBLER_SYNTAX_WORKING.md) for details.

## Quick Start

### Prerequisites

```bash
# Build toolchain
cd toolchain/pcc-nd500
make all
```

### Run Tests

```bash
cd tests/asm_generated

# Check status
make status

# Generate metadata
make generate-json

# Create Phase 1 structure
make generate-phase1

# Build Phase 1
make phase1

# Run Phase 1 tests
make test-phase1

# Validate results
make validate
```

See [QUICK_START.md](QUICK_START.md) for detailed walkthrough.

## Make Targets

### Building

```bash
make all              # Build all implemented phases
make phase1           # Build Phase 1 only
make phase2           # Build Phase 2 only (not yet implemented)
make phase3           # Build Phase 3 only (not yet implemented)
make phase4           # Build Phase 4 only (not yet implemented)
```

### Testing

```bash
make test             # Build and run all tests
make test-phase1      # Run Phase 1 tests
make validate         # Validate test results
make coverage         # Generate coverage report
```

### Maintenance

```bash
make clean            # Remove build artifacts
make distclean        # Full reset (remove all generated files)
make status           # Show current setup status
make help             # Show all targets
```

### Generation

```bash
make generate-json      # Create instruction metadata JSON
make generate-phase1    # Create Phase 1 directory structure
make regenerate         # Regenerate all tests from JSON [interactive]
```

## Test Structure

### Standard Test Template

```assembly
# Test: <Description>
# Expected: <Expected result>

.data
test_var_0:     .word 100
test_var_1:     .word 50
error_code:     .word 0

.text
_start:
    b := $_start                # Initialize base register

    # Test 1: <Test name>
    w1 := $1                    # Test number
    w2 := $<input1>             # Input value
    w3 := $<input2>             # Input value
    w4 := $0                    # Clear result

    # Execute instruction
    <instruction>               # Execute test

    # Validate
    w3 := $<expected>           # Expected result
    w4 comp w3                  # Compare
    if <> go _error:h           # Fail if not equal

_success:
    w1 := $0
    w1 =: error_code
    bp                          # Emulator hookpoint
    ret

_error:
    w1 =: error_code            # Store failing test number
    bp                          # Emulator hookpoint
    go _error:h                 # Hang
```

## Test Writing Guidelines

### ✓ DO's

1. **Use standard structure** (_start, _success, _error)
2. **Store test number in w1** for error identification
3. **Use memory workarounds** for register operations
4. **Add :h suffix** to all branch targets
5. **Include bp instruction** for emulator hookpoints
6. **Compare w4 (actual) with w3 (expected)**

### ✗ DON'Ts

1. **Don't use `w1 := w2`** (register-to-register - crashes!)
2. **Don't omit :h on branches** (crashes!)
3. **Don't use `w b.4 := $42`** (wrong syntax - use `w move $42,b.4`)
4. **Don't use `w4 comp w3`** with register operands (may crash)

## Coverage Tracking

### Current Coverage

- **Phase 1**: 0 / 108 instructions (0%)
- **Phase 2**: 0 / 234 instructions (0%)
- **Phase 3**: 0 / 240 instructions (0%)
- **Phase 4**: 0 / 240 instructions (0%)
- **TOTAL**: 0 / 1078 instructions (0%)

### Coverage Goals

- ✅ **10%** coverage - Phase 1 complete (108 instructions)
- ⏭️ **32%** coverage - Phase 2 complete (342 instructions)
- ⏭️ **54%** coverage - Phase 3 complete (582 instructions)
- ⏭️ **100%** coverage - Phase 4 complete (1078 instructions)

## Documentation

### Main Documents

- **[TEST_PLAN.md](TEST_PLAN.md)** - Complete test strategy, phases, and approach
- **[PHASES.md](PHASES.md)** - Detailed phase status and progress tracking
- **[QUICK_START.md](QUICK_START.md)** - Step-by-step getting started guide

### Supporting Documents

- **[ASSEMBLER_SYNTAX_WORKING.md](../../ASSEMBLER_SYNTAX_WORKING.md)** - Working assembly patterns
- **[ASSEMBLER_BUG_REGISTER_MOVES.md](../../ASSEMBLER_BUG_REGISTER_MOVES.md)** - Known bugs
- **[TOOLCHAIN_STATUS_SUMMARY.md](../../TOOLCHAIN_STATUS_SUMMARY.md)** - Toolchain status

### Common Infrastructure

- **[common/test_header.s](common/test_header.s)** - Standard test prologue
- **[common/test_footer.s](common/test_footer.s)** - Standard test epilogue
- **[common/test_macros.s](common/test_macros.s)** - Reusable test patterns

## Tools

### ND-500 Toolchain

- **nd500-as** - Assembler (.s → .o)
- **nd500-ld** - Linker (.o → .bin)
- **nd500-dump** - Binary inspector
- **nd500-dis** - Disassembler
- **nd500-opcodes** - Instruction metadata generator
- **nd500-gentest** - Test file generator

### Test Scripts

- **run_tests.sh** - Execute all tests and collect results
- **validate.sh** - Validate binaries and verify correctness
- **generate_coverage.sh** - Generate coverage reports (future)

## Contributing

### Adding a New Test

1. **Choose appropriate phase** (1-4 based on complexity)
2. **Create test file** in relevant class subdirectory
3. **Follow test template** (see above)
4. **Use workarounds** for known assembler bugs
5. **Build and test**: `make phase<N>`
6. **Validate**: `make validate`
7. **Update PHASES.md** to track progress

### Reporting Issues

If you find:
- **Assembler crashes**: Document in ASSEMBLER_BUG_*.md
- **Incorrect opcodes**: Report with nd500-dump output
- **Test failures**: Check reports/failures.log

## Troubleshooting

### Common Issues

**Problem**: Tests won't assemble

**Solution**: Check for assembler bug patterns:
```bash
# Look for register-to-register moves
grep "w[1-4] := w[1-4]" test_file.s

# Look for branches without :h
grep "go [^:]*$" test_file.s

# Look for wrong memory write syntax
grep "w b\." test_file.s
```

**Problem**: Validation fails

**Solution**: Check binary with tools:
```bash
../../bin/nd500-dump -a test.bin
../../bin/nd500-dis -x test.bin
```

**Problem**: No tests found

**Solution**: Generate tests first:
```bash
make generate-phase1
# Then create test files manually or with nd500-gentest
```

## Next Steps

### Immediate (This Week)

1. ✅ Infrastructure complete (Makefiles, scripts, docs)
2. ⏭️ Create Phase 1 test files
3. ⏭️ Build and validate Phase 1
4. ⏭️ Generate Phase 1 coverage report

### Short Term (Next 2 Weeks)

1. Complete Phase 1 (108 instructions)
2. Document Phase 1 results
3. Begin Phase 2 implementation
4. Update nd500-gentest for advanced patterns

### Long Term (Next Month)

1. Complete Phases 2-3
2. Integrate with emulator (if available)
3. Implement execution-level validation
4. Comprehensive edge case testing
5. 100% ISA coverage (1078 instructions)

## Status: Ready for Implementation

✅ **Infrastructure**: Complete (Makefiles, scripts, documentation)
✅ **Strategy**: Defined (4-phase approach, 1078 instructions)
✅ **Workarounds**: Documented (assembler bug mitigations)
⏭️ **Next**: Create Phase 1 test files and begin testing

---

**For detailed information, see [TEST_PLAN.md](TEST_PLAN.md)**

**To get started immediately, see [QUICK_START.md](QUICK_START.md)**
