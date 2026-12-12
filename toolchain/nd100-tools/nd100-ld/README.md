# nd100-ld

A linker for the Norsk Data ND-100 minicomputer, targeting the a.out16 object file format.

## Overview

**nd100-ld** links relocatable object files produced by the [ND-100 assembler](https://github.com/ragge/norsk_data) into final executables. It implements a classic two-pass linking algorithm with support for BSD archive libraries, relocatable output, and source-level map generation.

### Features

- Two-pass linking with global symbol resolution
- BSD archive (`.a`) library support with `-l` and `-L`
- Relocatable output (`-r`) for incremental linking
- Auto-overlay linking (`--overlay-group`) with xexec (0431) output and thunk generation
- Common symbol allocation in BSS
- Map file generation for debugging (`.map` and `.srcmap` for the nd100x emulator)
- Extended `.srcmap` with C debug info (functions, parameters, local variables) from STABS
- Configurable text and data segment origins

## Building

### Prerequisites

- GCC (or compatible C compiler)
- GNU Make
- The [ND-100 assembler](https://github.com/ragge/norsk_data) (`nd100-as`) for running the test suite

### Compile

```bash
make            # Build the nd100-ld binary
```

## Quick Start

```bash
# Assemble a program
nd100-as -u -o main.o main.s

# Link with the C runtime (CRT objects from nd100-libc)
nd100-ld -o program.out crt0.o csav.o cret.o main.o

# Link with a map file for debugging
nd100-ld -m -o program.out crt0.o csav.o cret.o main.o
```

## Documentation

For complete usage, command-line reference, file format specifications, relocation details, and examples, see the **[Linker Manual](docs/nd100-ld.md)**.

## Testing

```bash
make test
# or
cd tests && ./run_tests.sh
```

The test suite (119 tests) covers single-file linking, multi-file linking, library resolution, relocatable output round-trips, symbol stripping, relocation types, common symbol allocation, xexec overlay linking, thunk generation, and nd100-dump xexec support.

## Project Structure

```
src/            Linker source code
tests/          Test suite (assembly sources + test runner)
docs/           Linker manual and documentation
```

The C runtime library (crt0, csav, cret, helpers) lives in [nd100-libc](../nd100-libc/).

## Related Tools

- [nd100-dump](../nd100-dump/) - a.out16 object file inspector (used by the test suite)
- [nd100-dis](../nd100-dis/) - ND-100/ND-110 disassembler
- [nd100-libc](../nd100-libc/) - Minimal C standard library for bare-metal ND-100

## License

BSD 3-Clause. See [LICENSE](../LICENSE).
