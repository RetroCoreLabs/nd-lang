# PCC-ND500 Test Suite

Comprehensive test suite for validating the PCC-ND500 compiler toolchain.

## Test Groups

| Group | Tests | Status | Description |
|-------|-------|--------|-------------|
| **1. Compiler** | 34 | ✅ Active | C → assembly compilation |
| **2. Assembler** | TBD | 🚧 Planned | Assembly → object files |
| **3. Linker** | TBD | 🚧 Planned | Object files → executable |
| **4. Emulator** | TBD | 🚧 Planned | Execution validation |
| **5. Integration** | TBD | 🚧 Planned | Multi-phase pipelines |
| **6. End-to-End** | TBD | 🚧 Planned | Real programs |

## Quick Start

```bash
# Run all tests
make test

# Or directly
./run_all_tests.sh

# Run specific test group
make test-compiler
make test-assembler
make test-linker
make test-emulator
make test-integration

# Clean all test artifacts
make clean
```

## Test Structure

```
tests/
├── 1_compiler/          34 tests - C compilation
├── 2_assembler/         To be implemented
├── 3_linker/            To be implemented (blocked by CP-3)
├── 4_emulator/          To be implemented (needs emulator enhancements)
├── 5_integration/       To be implemented
├── 6_end_to_end/        To be implemented
├── tools/               Test utilities
├── common/              Shared test helpers
├── run_all_tests.sh     Master test runner
├── generate_badge.sh    Badge generation for CI/CD
├── TEST_RESULTS.md      Auto-generated results ⭐
└── README.md            This file
```

## Test Results

Test results are automatically generated and saved to `TEST_RESULTS.md` after each run.

### Viewing Results

- **Locally:** `cat TEST_RESULTS.md`
- **GitHub:** See README badges (auto-updated by CI/CD)
- **Pull Requests:** Results posted as comments

### CI/CD Integration

GitHub Actions automatically:
1. Runs tests on every push to `main`/`develop`
2. Generates `TEST_RESULTS.md`
3. Updates test badges
4. Commits results back to repository
5. Posts results on pull requests

## Test Groups Details

### 1. Compiler Tests (Active)

**Status:** ✅ 34 tests running

Tests C → assembly compilation for:
- Arithmetic operations
- Control flow (if, while, for, etc.)
- Functions and recursion
- Pointers and arrays
- Structures and unions
- Type system
- Preprocessor directives

**Run:** `cd 1_compiler && ./run_tests.sh`

### 2. Assembler Tests (Planned)

**Status:** 🚧 To be implemented

Will test:
- All ND-100 instructions
- Relocation generation
- Symbol table creation
- Object file format

### 3. Linker Tests (Planned)

**Status:** 🚧 Blocked by CP-3 (Linker Implementation)

Will test:
- Multi-file linking
- Symbol resolution
- Relocation processing
- Error handling (undefined symbols, multiply defined)

### 4. Emulator Tests (Planned)

**Status:** 🚧 Requires emulator enhancements

Will test:
- Program execution
- Exit code validation
- Output validation
- Register state validation

**Required:** Emulator test-mode support (see plan document)

### 5. Integration Tests (Planned)

**Status:** 🚧 To be implemented

Will test complete pipelines:
- C → object file (compiler + assembler)
- C → executable (compiler + assembler + linker)
- C → execution (full pipeline + emulator)

### 6. End-to-End Tests (Planned)

**Status:** 🚧 To be implemented

Will compile and run real programs:
- Unix utilities (cat, echo, true)
- Algorithms (factorial, fibonacci, sorting)

## Test Execution Flow

```
run_all_tests.sh
├── 1_compiler/run_tests.sh     → test_results.txt
├── 2_assembler/run_tests.sh    → test_results.txt
├── 3_linker/run_tests.sh       → test_results.txt
├── 4_emulator/run_emulator_tests.sh → test_results.txt
├── 5_integration/run_tests.sh  → test_results.txt
└── 6_end_to_end/run_tests.sh   → test_results.txt
    
↓ Aggregates results

TEST_RESULTS.md (complete report)
test-badge.json (shields.io endpoint)
```

## Adding New Tests

### Compiler Tests

1. Create test in appropriate category:
   ```bash
   vim 1_compiler/arithmetic/test_division.c
   ```

2. Run tests:
   ```bash
   cd 1_compiler && ./run_tests.sh
   ```

Tests are automatically discovered by the runner.

### Other Test Groups

See individual README files in each test group directory for specific guidelines.

## Test Tools

Utilities for testing are in `tools/`:
- `run_in_emulator.sh` - Emulator wrapper
- `objdump_nd100` - Object file inspector
- `validate_aout` - Format validator

See `tools/README.md` for details.

## Known Issues

Some tests may fail due to missing compiler features:
- Recursion (CP-2: Calling Convention)
- Byte pointers (CP-1: Byte Pointer Implementation)

See [TODO.md](../TODO.md) for the complete blockers list.

## CI/CD Status

![Build Status](https://github.com/USERNAME/pcc-nd500/workflows/PCC-ND500%20Test%20Suite/badge.svg)
![Test Results](https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/USERNAME/pcc-nd500/main/tests/test-badge.json)

_Note: Replace USERNAME with actual GitHub username_

## Documentation

- [Compiler Tests](1_compiler/README.md)
- [Assembler Tests](2_assembler/README.md)
- [Linker Tests](3_linker/README.md)
- [Emulator Tests](4_emulator/README.md)
- [Integration Tests](5_integration/README.md)
- [End-to-End Tests](6_end_to_end/README.md)
- [Test Tools](tools/README.md)
