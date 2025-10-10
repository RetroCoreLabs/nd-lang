# Test Tools and Utilities

This directory contains utilities for testing the PCC-ND500 toolchain.

## Tools

| Tool | Purpose | Status |
|------|---------|--------|
| `run_in_emulator.sh` | Emulator wrapper for test execution | 🚧 To be implemented |
| `objdump_nd100.c` | Inspect ND-100 object files | 🚧 To be implemented |
| `validate_aout.c` | Validate a.out format | 🚧 To be implemented |
| `parse_registers.sh` | Parse emulator register dumps | 🚧 To be implemented |
| `compare_output.sh` | Compare expected vs actual output | 🚧 To be implemented |

## Usage

### run_in_emulator.sh

```bash
./run_in_emulator.sh <executable> <expected.json>
```

Runs an executable in the nd100x emulator and validates results against expectations.

### objdump_nd100

```bash
./objdump_nd100 <file.o>
```

Displays:
- Header information
- Symbol table
- Relocation entries
- Segment contents

### validate_aout

```bash
./validate_aout <file.o>
```

Validates:
- Header magic number
- Segment sizes
- Symbol table format
- Relocation format

## Building Tools

```bash
make all      # Build all C tools
make clean    # Clean build artifacts
```

## Test Utilities

Common shell functions used across test scripts are in `../common/test_helpers.sh`.

