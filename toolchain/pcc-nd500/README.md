# PCC-ND500: Portable C Compiler for ND-500

[![License](https://img.shields.io/badge/license-Historical-blue.svg)](LICENSE)
[![Build Status](https://github.com/ragge0/pcc-nd500/workflows/PCC-ND500%20Test%20Suite/badge.svg)](https://github.com/ragge0/pcc-nd500/actions)
[![Test Results](https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/ragge0/pcc-nd500/main/tests/test-badge.json)](tests/TEST_RESULTS.md)

📊 **[View Detailed Test Results](tests/TEST_RESULTS.md)** | Auto-updated by CI/CD

A C compiler toolchain for the Norsk Data ND-500 (32-bit) architecture. This project integrates the historical PCC-ND500 compiler with NDIX-C assembler and linker to create a complete development environment for ND-500 systems.

**Note:** For ND-100 (16-bit word-addressed) compiler work, see the [`nd100/`](nd100/) directory.

## Table of Contents

- [Overview](#overview)
- [Quick Start](#quick-start)
- [Building the Compiler](#building-the-compiler)
- [Using the Compiler](#using-the-compiler)
- [Complete Toolchain Workflow](#complete-toolchain-workflow)
- [Running on the ND-100 Emulator](#running-on-the-nd-100-emulator)
- [Architecture](#architecture)
- [Project Goals](#project-goals)
- [Documentation](#documentation)
- [Contributing](#contributing)
- [License](#license)

## Overview

**PCC-ND500** is a complete C compiler toolchain for the **ND-500** (32-bit) architecture. It consists of:

1. **PCC Compiler** - Based on historical PCC-ND500 sources (1985-1988) from ACE (Associated Computer Experts bv, Amsterdam)
2. **NDIX-C Assembler** - ND-500 assembler from NDIX-C operating system
3. **NDIX-C Linker** - ND-500 linker from NDIX-C operating system

The compiler generates ND-500 assembly code, which is then assembled and linked using the NDIX-C toolchain to produce ND-500 executables.

### Key Features

- **Multi-pass architecture**: Separate preprocessor, front-end (parser), and back-end (code generator)
- **K&R C support**: Compiles classic C code predating ANSI C (1989)
- **ND-500 target**: Generates assembly for 32-bit ND-500 architecture
- **Template-based code generation**: Flexible instruction selection using pattern matching
- **Cross-compilation capable**: Can run on modern systems while targeting ND-500
- **NDIX-C integration**: Uses proven assembler and linker from NDIX-C operating system

### Project Status

🚧 **In Development** - Active development of complete ND-500 toolchain:
- ✅ Compiler (PCC-ND500) - Generates ND-500 assembly
- ⚙️ Assembler (NDIX-C) - Being integrated
- ⚙️ Linker (NDIX-C) - Being integrated
- 📋 Emulator integration - Planned for future validation

**Note:** ND-100 compiler development is a separate effort (see `nd100/` directory).

## Quick Start

```bash
# Clone the repository
git clone https://github.com/ragge0/pcc-nd500.git
cd pcc-nd500  # Note: repository name reflects historical origins from PCC-ND500

# Build the compiler
cd src/compiler
make

# Compile a simple C program to ND-100 assembly
./cc -S hello.c

# View generated assembly
cat hello.s

# Run the test suite
cd ../tests
make test
```

## Building the Compiler

### Prerequisites

- Modern C compiler (GCC or Clang)
- Make
- Yacc or Bison (for parser generation)

### Build Instructions

```bash
cd src
make all
```

This produces four executables:
- **`cc`** - Compiler driver
- **`cpp`** - C preprocessor
- **`cc1`** - Front-end (parser, type checker, intermediate code generator)
- **`cc2`** - Back-end (code generator for ND-100 assembly)

### Build Options

```bash
# Clean build artifacts
make clean

# Build with verbose output
make VERBOSE=1
```

### Build Configuration

The Makefile uses extensive warning suppressions (`WFLAGS`) to allow legacy K&R C code to compile with modern compilers:

```makefile
TARGET = ND500
CFLAGS = -g -DVAX_UNIX -DDBX -UREPORT -D$(TARGET) ${WFLAGS} -Dnd500
```

## Using the Compiler

### Basic Usage

```bash
# Compile C source to ND-100 assembly
./cc -S program.c

# Stop after preprocessing
./cc -E program.c

# Stop after pass 1 (intermediate code)
./cc -d1 program.c

# Verbose mode (show all compilation steps)
./cc -v -S program.c
```

### Compiler Options

| Option | Description |
|--------|-------------|
| `-c` | Compile only, don't link |
| `-S` | Generate assembly, don't assemble |
| `-E` | Run preprocessor only |
| `-o <file>` | Specify output file name |
| `-d` | Debug mode, preserve intermediate files |
| `-d1` | Stop after pass 1 (intermediate code only) |
| `-g` | Generate debugging info (COFF format) |
| `-v` | Verbose mode, show all commands |
| `-V` | Print version information |
| `-w` | Suppress warnings |

### Debug Flags

Both compiler passes support extensive debugging via the `-W` option:

```bash
# Pass 1 (cc1) debug flags
./cc -Wc0,-Xg program.c    # Enable COFF debugging
./cc -Wc0,-XV program.c    # Verbose mode

# Pass 2 (cc2) debug flags
./cc -Wc1,-e program.c     # Print expression trees
./cc -Wc1,-m program.c     # Print template matching decisions
./cc -Wc1,-r program.c     # Print register allocation
./cc -Wc1,-o program.c     # Print code generation orders
```

See the old project notes for a complete list of debug flags.

## Complete Toolchain Workflow

The complete workflow from C source to executable on ND-100 involves multiple tools:

```
[C Source]
    ↓
[pcc-nd500 compiler] → ND-100 Assembly (.s)
    ↓
[nd100-as assembler] → Object file (.o) or BPUN format
    ↓
[nd100x emulator] → Execution
```

### Step 1: Compile C to Assembly

```bash
cd src
./cc -S myprogram.c
```

This generates `myprogram.s` containing ND-100 assembly code.

### Step 2: Assemble to Binary

Use the ND-100 assembler to convert assembly to binary format:

**Assembler Repository**: [github.com/ragge0/norsk_data/tree/main/nd100-as](https://github.com/ragge0/norsk_data/tree/main/nd100-as)

```bash
# Clone and build the assembler
git clone https://github.com/ragge0/norsk_data.git
cd norsk_data/nd100-as
make

# Assemble to a.out format
./nd100-as -o myprogram.o myprogram.s

# Or assemble to BPUN format (binary punch format)
./nd100-as -b -o myprogram.bpun myprogram.s
```

**Output formats**:
- **a.out** - Standard executable format
- **BPUN** - Binary punch tape format (historical ND-100 format)

### Step 3: Run on ND-100 Emulator

**Emulator Repository**: [github.com/HackerCorpLabs/nd100x](https://github.com/HackerCorpLabs/nd100x)

```bash
# Clone and build the emulator
git clone https://github.com/HackerCorpLabs/nd100x.git
cd nd100x
# Follow build instructions in the nd100x README

# Run a.out format
build/bin/nd100x -b aout -i myprogram.o -v -d

# Run BPUN format
build/bin/nd100x -b bpun -i myprogram.bpun -v -d
```

**Emulator options**:
- `-b aout` or `-b bpun` - Binary format type
- `-i <file>` - Input file to load
- `-v` - Verbose mode
- `-d` - Enable disassembly output

## Architecture

PCC-ND100 uses a classic multi-pass compiler architecture:

### Compilation Pipeline

```
┌─────────────┐
│ C Source    │ hello.c
└──────┬──────┘
       ↓
┌─────────────┐
│ cpp         │ Preprocessor (macros, #include)
└──────┬──────┘
       ↓
┌─────────────┐
│ cc1         │ Front-end (parser, type checker)
└──────┬──────┘
       ↓ Intermediate Code
┌─────────────┐
│ cc2         │ Back-end (code generator)
└──────┬──────┘
       ↓
┌─────────────┐
│ Assembly    │ hello.s (ND-100 assembly)
└─────────────┘
```

### Pass 0: Preprocessor (cpp)
- Handles `#include`, `#define`, `#ifdef` directives
- Macro expansion
- **Files**: `cpp.c`, `cpy.y`, `yylex.c`

### Pass 1: Front-end (cc1)
- **Lexical analysis**: `scan.c` - Tokenization
- **Parsing**: `cgram.y` - Yacc grammar for C
- **Type checking**: `pftn.c` - Symbol table, type validation
- **Tree building**: `trees.c` - Abstract syntax tree construction
- **Optimization**: `optim.c` - Constant folding, strength reduction
- **IC generation**: `code.c` - Intermediate code output

### Pass 2: Back-end (cc2)
- **IC reading**: `reader.c` - Parse intermediate code
- **Template matching**: `match.c` - Pattern-based instruction selection
- **Register allocation**: `allo.c` - Manage ND-100's limited registers
- **Code templates**: `table.c` - ND-100 instruction patterns
- **Code cleanup**: `local2.c` - Peephole optimization, address modes

### Target Architecture: ND-100

The ND-100 is a 16-bit word-addressed minicomputer with unique characteristics:

- **Word size**: 16 bits
- **Addressing**: Word-addressed (not byte-addressed like modern CPUs)
- **Actual Hardware Registers** (8 named registers):
  - **A** - Accumulator (primary arithmetic)
  - **D** - Data register (secondary accumulator, multiply/divide results)
  - **B** - Base register (indexed addressing, array base)
  - **X** - Index register (array indices, byte pointer offset)
  - **T** - Temporary register (general temporary storage)
  - **L** - Link register (subroutine return addresses)
  - **P** - Program counter
  - **STS** - Status register (condition codes/flags)
- **Memory**: Up to 128K words (256KB)
- **Instruction set**: Fixed-length instructions, limited addressing modes

**Compiler Register Model**:

The compiler uses an internal numbering system (R1-R4, FP) that outputs assembly names ("r1"-"r4", "b") which the assembler maps to actual hardware registers:

```
Compiler Internal → Assembly Output → Hardware (by assembler)
R1 (0)           → "r1"           → A, D, or T
R2 (1)           → "r2"           → A, D, or T'
R3 (2)           → "r3"           → A, D, or T
R4 (3)           → "r4"           → A, D, or T
FP (4)           → "b"            → B (frame pointer/base)
RR (5)           → "r"            → record register
```

Only **3-4 registers** available for general arithmetic (A, D, T classes), and B/X for addressing.

**Key challenges**:
1. **Word addressing vs byte pointers**: C char* requires 17 bits (16-bit word + 1-bit byte offset) - potentially needs 2 registers (T for word address, X bit 15 for byte offset)
2. **Limited registers**: Only 3 general-purpose registers (A, D, T) requires aggressive spilling. `NOREGVARS` is defined - no C register variables allowed!
3. **Index register conflicts**: Only B and X support indexed addressing, but B is the frame pointer and X is needed for byte pointers - severe conflict for array indexing

See [Introduction.md](Introduction.md) for a comprehensive deep-dive into the compiler architecture and [docs/architecture/ND100_REGISTERS.md](docs/architecture/ND100_REGISTERS.md) for complete register details.

## Project Goals

The ultimate goal is to **compile BSD 2.11 source code** to run on ND-100 systems.

### Current Status
- ✅ Compiler builds on modern systems (GCC/Clang)
- ✅ Generates ND-100 assembly for simple programs
- ✅ Basic template matching and register allocation working
- 🚧 Byte pointer arithmetic (partially implemented)
- 🚧 Complete BSD 2.11 compatibility
- 🚧 Full standard library support

### Roadmap
1. Complete byte pointer implementation (`local2.c`)
2. Expand instruction templates in `table.c`
3. Implement linking support
4. Test with progressively complex C programs
5. Port BSD 2.11 utilities (cat, ls, grep, etc.)
6. Full BSD 2.11 kernel compilation

## Testing

A comprehensive test suite validates compiler functionality across all major C language features.

### Running Tests

```bash
cd tests
make test        # Run all 34 tests
make list        # Show all test files
make categories  # Show test organization
```

### Test Results (Last Run: 2025-10-10 06:19:29)

| Status | Count |
|--------|-------|
| ✅ Passed | 34 |
| ❌ Failed | 0 |
| ⚠️ Skipped | 0 |
| **Total** | **34** |


### Test Coverage

The test suite includes **34 test files** organized into 12 categories:

- **Arithmetic** (3): Basic math, unary operators, increment/decrement
- **Logical & Bitwise** (3): Bitwise operations, logical operators, shifts
- **Comparisons** (1): All comparison operators
- **Control Flow** (5): if/else, while, for, do-while, goto
- **Functions** (3): Basic calls, recursion, parameter passing
- **Pointers** (3): Basics, pointer arithmetic, char pointers
- **Arrays** (3): 1D arrays, multidimensional, initialization
- **Structures** (3): Structs, unions, nested structures
- **Type System** (3): Data types, casts, sizeof operator
- **Edge Cases** (1): Boundary conditions, overflow handling
- **Preprocessor** (3): #define, #include, conditionals
- **Expressions** (3): Ternary operator, comma operator, compound assignments

### Test Infrastructure

- **Makefile** - Build individual or all tests
- **run_tests.sh** - Automated test runner with colored output
- **README.md** - Complete test documentation

All tests use **K&R C syntax** and compile to ND-500 assembly (`.s` files) for validation.

### Known Test Blockers

Some tests are expected to fail until critical features are implemented:

- **`test_char_ptr.c`** - Blocked by **CP-1** (byte pointer implementation)
- **Function tests** - May need **CP-2** (calling convention finalization)
- **Multi-file tests** - Blocked by **CP-3** (linker implementation)

See [tests/README.md](tests/README.md) for detailed test documentation and [TODO.md](TODO.md) for the development roadmap.

## Documentation

### Primary Documentation
- **[README.md](README.md)** - This file: project overview, quick start, build instructions
- **[Introduction.md](Introduction.md)** - Comprehensive compiler architecture guide
- **the old project notes** - Build system, file organization, debug flags
- **[TODO.md](TODO.md)** - Development roadmap and current tasks

### Technical Reference ([docs/](docs/))
Complete technical specifications and reference materials:

#### Architecture
- **[docs/architecture/ND100_REGISTERS.md](docs/architecture/ND100_REGISTERS.md)** - Complete ND-100 register architecture
- **[docs/architecture/KEY_CHALLENGES_CODE_LOCATIONS.md](docs/architecture/KEY_CHALLENGES_CODE_LOCATIONS.md)** - Maps challenges to exact code locations
- **[docs/architecture/cpu_documentation.md](docs/architecture/cpu_documentation.md)** - Complete ND-100 instruction set

#### Language Support
- **[docs/language/C_LANGUAGE_SUPPORT.md](docs/language/C_LANGUAGE_SUPPORT.md)** - K&R C vs ANSI C feature comparison

### Planning & Research ([planning/](planning/))
Work-in-progress documents, discussions, and strategic planning:

#### Problem Analysis
- **[planning/challenges/](planning/challenges/)** - Architectural challenge analysis
  - `Challenges.md` - Email discussions with Anders
  - `ChallengesAnalysis.md` - Detailed technical analysis
  - `CharPointerChallenge.md` - Byte pointer representation

#### Solution Proposals
- **[planning/solutions/](planning/solutions/)** - Proposed solutions and strategies
  - `FindingSolution.md` - Detailed solutions to ND-100 challenges
  - `SolutionSuggestions.md` - Critical path analysis and recommendations
  - `MigrateToPcc.md` - Modern PCC migration analysis

#### Development Planning
- **[planning/development/](planning/development/)** - Implementation details
  - `CREATE_LINKER.md` - Linker implementation guide (moved to `docs/toolchain/linker/`)
  - `DEBUGGER_SYMBOLS.md` - Debug symbol format (moved to `docs/toolchain/debugger/`)

**For a complete documentation index**, see [docs/README.md](docs/README.md) and [planning/README.md](planning/README.md).

## Contributing

This is a historical preservation and enhancement project. Contributions are welcome!

### Areas for Contribution
- Completing byte pointer arithmetic support
- Expanding code generation templates
- Testing with real-world C programs
- Documentation improvements
- Bug fixes for modern compiler compatibility

### Development Workflow

```bash
# 1. Make your changes
vim src/code.c

# 2. Rebuild
cd src
make

# 3. Run test suite to check for regressions
cd ../tests
make test

# 4. Test with simple program
cd ../src
./cc -S -v test.c

# 5. Check assembly output
cat test.s

# 6. Test with assembler and emulator (see workflow above)
```

### Coding Style
This is 1980s K&R C code. When modifying:
- Preserve original K&R function declarations where possible
- Use existing code style for consistency
- Document changes with comments
- Test thoroughly with both simple and complex C programs

## License

This is historical software originally developed by ACE (Associated Computer Experts bv) and derived from AT&T UNIX System 5.0. The code contains original copyright notices from 1985-1988.

Current modernization efforts are being made available for educational and preservation purposes.

## Related Projects

- **[nd100-as](https://github.com/ragge0/norsk_data/tree/main/nd100-as)** - Assembler for ND-100
- **[nd100x](https://github.com/HackerCorpLabs/nd100x)** - ND-100 emulator
- **[Modern PCC](https://github.com/PortableCC/pcc)** - Anders Magnusson's modern PCC rewrite (2007+)

## Acknowledgments

- **ACE (Associated Computer Experts bv)** - Original ND-500 port (1985-1988)
- **AT&T Bell Labs** - Original Portable C Compiler
- **Norsk Data** - ND-500/ND-100 architecture
- **BSD Project** - Target software to compile
- **Modern maintainers** - Ongoing preservation and enhancement

---

**Historical Note**: This compiler predates ANSI C (1989), uses SCCS version control (pre-Git), and targets a minicomputer architecture from the 1970s. It represents an important piece of computing history being preserved for future generations.

**For detailed technical information**, start with [Introduction.md](Introduction.md) which provides a comprehensive guide to the compiler's internal architecture and operation.
