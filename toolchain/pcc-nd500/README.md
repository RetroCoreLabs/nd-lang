# PCC-ND500: Complete C Toolchain for ND-500/ND-5000

[![CI Status](https://github.com/RonnyA/pcc-nd500/workflows/ND-500%20Toolchain%20CI/badge.svg)](https://github.com/RonnyA/pcc-nd500/actions)
[![Tests](https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/RonnyA/pcc-nd500/main/tests/test-badge.json)](https://github.com/RonnyA/pcc-nd500/actions)
[![License](https://img.shields.io/badge/license-Historical-blue.svg)](LICENSE)

A complete C compiler toolchain for the Norsk Data ND-500/ND-5000 (32-bit) architecture, integrating historical PCC-ND500 compiler with NDIX-C assembler and linker, plus modern inspection tools.

**Note:** For ND-100 (16-bit) development, see the [`nd100/`](nd100/) directory.

## 📋 Table of Contents

- [Overview](#overview)
- [Quick Start](#quick-start)
- [Toolchain Components](#toolchain-components)
- [Complete Build](#complete-build)
- [Development Workflow](#development-workflow)
- [Documentation](#documentation)
- [Testing](#testing)
- [Project Status](#project-status)
- [License](#license)

---

## 🎯 Overview

**PCC-ND500** is a complete, working C compiler toolchain for the **ND-500/ND-5000** 32-bit architecture:

### Toolchain Components

| Component | Status | Description |
|-----------|--------|-------------|
| **Compiler (cc)** | ✅ Working | PCC-based C compiler → ND-500 assembly |
| **Assembler (as)** | ✅ Working | NDIX-C assembler → object files (.o) |
| **Linker (ld)** | ✅ Working | NDIX-C linker → executables |
| **aoutdump** | ✅ Working | Binary inspector (headers, symbols, relocations) |
| **nd500-dis** | ✅ Working | Disassembler with addressing mode support |

### What's Included

```
pcc-nd500/
├── src/
│   ├── compiler/      # PCC compiler (cc, cc1, cc2, cpp)
│   ├── as/            # NDIX-C assembler
│   ├── ld/            # NDIX-C linker
│   └── include/       # ND-500 target headers
├── tools/             # Binary inspection tools
│   ├── aoutdump       # Object file inspector
│   └── nd500-dis      # Disassembler
├── tests/             # Comprehensive test suite
└── bin/               # All compiled binaries
```

---

## 🚀 Quick Start

```bash
# Clone the repository
git clone https://github.com/RonnyA/pcc-nd500.git
cd pcc-nd500

# Build everything
make all

# Test the toolchain
make test

# View available tools
ls -lh bin/
```

**Want a hands-on tutorial?** See [`examples/README.md`](examples/README.md) for step-by-step walkthroughs with sample assembly programs!

### Hello World Example

```bash
# 1. Write a C program
cat > hello.c << 'EOF'
int main() {
    return 42;
}
EOF

# 2. Compile to assembly
bin/cc -S hello.c

# 3. Assemble to object file
bin/nd500-as hello.s -o hello.o

# 4. Inspect the object file
bin/nd500-dump -a hello.o

# 5. Disassemble
bin/nd500-dis -a hello.o

# 6. Link to executable
bin/nd500-ld hello.o -o hello
```

---

## 🔧 Toolchain Components

### 1. Compiler (cc, cc1, cc2, cpp)

**PCC-based C compiler** for ND-500 architecture.

- **Source:** Historical PCC-ND500 from ACE (1985-1988)
- **Language:** K&R C (pre-ANSI)
- **Output:** ND-500 assembly (.s files)

```bash
# Compile C to assembly
bin/cc -S program.c -o program.s

# Compile with optimization
bin/cc -O -S program.c

# See all compilation steps
bin/cc -v -S program.c
```

**Documentation:** [Introduction.md](Introduction.md), the old project notes

### 2. Assembler (as)

**NDIX-C assembler** for ND-500/ND-5000.

- **Source:** NDIX-C operating system (1988)
- **Input:** ND-500 assembly (.s)
- **Output:** a.out object files (.o)
- **Format:** IMAGIC (0411) ND-500 specific

```bash
# Assemble to object file
bin/nd500-as source.s -o output.o

# Assemble with sanitizer (development)
cd src/as && make SANITIZE=1
```

**Documentation:** [src/as/FIX_TRACKING.md](src/as/FIX_TRACKING.md), [docs/toolchain/assembler/STATUS.md](docs/toolchain/assembler/STATUS.md)

### 3. Linker (ld)

**NDIX-C linker** for ND-500/ND-5000.

- **Source:** NDIX-C operating system (1988)  
- **Input:** Object files (.o)
- **Output:** Executables
- **Features:** Symbol resolution, relocation, library support

```bash
# Link object file
bin/nd500-ld program.o -o program

# Link multiple files
bin/nd500-ld main.o utils.o -o program

# Link with library search
bin/nd500-ld program.o -lc -o program
```

**Documentation:** [LINKER_BUILD_SUCCESS.md](LINKER_BUILD_SUCCESS.md)

### 4. Binary Inspection Tools

#### nd500-dump - Object File Inspector

View complete metadata of ND-500 a.out files.

```bash
# Show everything
bin/nd500-dump -a file.o

# Show only symbols
bin/nd500-dump -s file.o

# Show relocations
bin/nd500-dump -r file.o
```

**Features:**
- ✅ File headers and magic numbers
- ✅ Symbol tables with types
- ✅ Relocation information
- ✅ String tables
- ✅ File layout analysis

#### nd500-dis - Disassembler

Disassemble ND-500 binaries with full addressing mode support.

```bash
# Disassemble with addresses
bin/nd500-dis -a file.o

# Disassemble specific section
bin/nd500-dis -a -s 0x20 -n 20 file.o
```

**Features:**
- ✅ Complete addressing mode decoding (LOCAL, indexed, indirect, etc.)
- ✅ Hex byte display
- ✅ Address and offset control
- ✅ All ND-500 operand formats

**Documentation:** [tools/README.md](tools/README.md), [AOUTDUMP_TOOL.md](AOUTDUMP_TOOL.md), [DISASSEMBLER_STATUS.md](DISASSEMBLER_STATUS.md)

---

## 🏗️ Complete Build

### Prerequisites

- GCC or Clang
- Make
- Bison/Yacc (optional, pre-generated files included)

### Build All Components

```bash
# Build everything at once
make all

# Or build individually
make compiler    # Build cc, cc1, cc2, cpp
make assembler   # Build as
make linker      # Build ld
make tools       # Build aoutdump, nd500-dis
```

### Build Output

All binaries are installed to `bin/`:

```
bin/
├── cc          # Compiler driver
├── cc1         # Front-end (parser)
├── cc2         # Back-end (code generator)
├── cpp         # Preprocessor
├── as          # Assembler
├── ld          # Linker
├── aoutdump    # Object inspector
└── nd500-dis   # Disassembler
```

### Clean Build

```bash
make clean      # Remove build artifacts
make rebuild    # Clean and rebuild
```

### System Installation

To install the ND-500 toolchain tools system-wide to `/usr/local/bin`:

```bash
sudo make install-system
```

This installs:
- **nd500-as** - ND-500 assembler
- **nd500-ld** - ND-500 linker
- **nd500-dump** - a.out object file inspector
- **nd500-dis** - ND-500 disassembler

After installation, the tools are available from any directory:

```bash
nd500-as source.s -o program.o
nd500-ld program.o -o program
nd500-dump -a program.o
nd500-dis program.o
```

To uninstall:

```bash
sudo make uninstall-system
```

---

## 💻 Development Workflow

### Complete Compilation Pipeline

```
[C Source]
    ↓ (cc)
[Assembly] (.s)
    ↓ (as)
[Object File] (.o)
    ↓ (ld)
[Executable]
    ↓ (aoutdump, nd500-dis)
[Inspection]
```

### Example Workflow

```bash
# 1. Compile
bin/cc -S program.c -o program.s

# 2. Inspect assembly
cat program.s

# 3. Assemble
bin/nd500-as program.s -o program.o

# 4. Inspect object file
bin/nd500-dump -s program.o      # See symbols
bin/nd500-dump -r program.o      # See relocations
bin/nd500-dis -a program.o     # See disassembly

# 5. Link
bin/nd500-ld program.o -o program

# 6. Inspect executable
bin/nd500-dump -a program
bin/nd500-dis -a program
```

### Debugging Workflow

```bash
# Compile with verbose output
bin/cc -v -S program.c

# Assemble with debug symbols
bin/nd500-as -g program.s -o program.o

# Check for undefined symbols
bin/nd500-dump -s program.o | grep UNDF

# Verify relocations
bin/nd500-dump -r program.o

# Compare disassembly with source
bin/nd500-dis -a program.o
```

---

## 📚 Documentation

### Primary Documentation

| Document | Description |
|----------|-------------|
| [README.md](README.md) | This file - overview and quick start |
| [Introduction.md](Introduction.md) | Compiler architecture deep-dive |
| the old project notes | Build system and debug flags |
| [TODO.md](TODO.md) | Development roadmap |

### Toolchain Documentation

| Component | Documentation |
|-----------|---------------|
| **Assembler** | [ASSEMBLER_STATUS.md](ASSEMBLER_STATUS.md)<br>[src/as/FIX_TRACKING.md](src/as/FIX_TRACKING.md)<br>[CODE_FLOW_ANALYSIS.md](CODE_FLOW_ANALYSIS.md) |
| **Linker** | [LINKER_BUILD_SUCCESS.md](LINKER_BUILD_SUCCESS.md) |
| **Tools** | [tools/README.md](tools/README.md)<br>[AOUTDUMP_TOOL.md](AOUTDUMP_TOOL.md)<br>[DISASSEMBLER_STATUS.md](DISASSEMBLER_STATUS.md) |
| **Overall Status** | [TOOLCHAIN_STATUS.md](TOOLCHAIN_STATUS.md) |

### Testing Documentation

| Document | Description |
|----------|-------------|
| [TESTING_STATUS.md](TESTING_STATUS.md) | Complete test suite status |
| [tests/tools/README.md](tests/tools/README.md) | Tool test documentation |
| [tests/README.md](tests/README.md) | Compiler test suite |

### Technical Reference

| Topic | Documentation |
|-------|---------------|
| **Architecture** | [docs/architecture/](docs/architecture/) |
| **ND-500 Complete Reference** | [docs/architecture/ND500_COMPLETE_REFERENCE.md](docs/architecture/ND500_COMPLETE_REFERENCE.md) |
| **ND-500 Official Manual** | [docs/reference/nd500/instructions.md](docs/reference/nd500/instructions.md) |
| **Language Support** | [docs/language/C_LANGUAGE_SUPPORT.md](docs/language/C_LANGUAGE_SUPPORT.md) |

---

## 🧪 Testing

### Automated Test Suite

The toolchain includes comprehensive automated testing:

```bash
# Run tool tests
cd tests/tools
make test

# Test Results: 17/17 PASS ✅
```

### Test Coverage

**Tool Tests** (17 tests):
- ✅ Assembly preparation
- ✅ Object file creation  
- ✅ Header inspection (aoutdump)
- ✅ Symbol table validation (aoutdump)
- ✅ Relocation display (aoutdump)
- ✅ Disassembly (nd500-dis)
- ✅ Addressing mode decoding
- ✅ Error handling
- ✅ Output formatting

**Compiler Tests** (34 tests):
- Arithmetic operations
- Control flow (if, while, for)
- Functions and recursion
- Pointers and arrays
- Structures and unions
- Type system and casts

**Documentation:** [TESTING_STATUS.md](TESTING_STATUS.md)

---

## 📊 Project Status

### ✅ Complete & Working

| Component | Status |
|-----------|--------|
| Compiler (cc, cc1, cc2, cpp) | ✅ Generates ND-500 assembly |
| Assembler (as) | ✅ Creates object files |
| Linker (ld) | ✅ Links executables |
| aoutdump | ✅ Inspects binaries |
| nd500-dis | ✅ Disassembles code |
| Test Suite | ✅ 17/17 tests passing |

### 🚧 In Progress

- Emulator integration (ND-500 emulator pending)
- Complete runtime library
- Full BSD 2.11 compatibility

### 🎯 Future Goals

1. ND-500 emulator for execution testing
2. Complete C standard library
3. BSD 2.11 source compilation
4. Full opcode table for disassembler

---

## 🔨 Build System

### Top-Level Makefile

```bash
make all        # Build everything (default)
make compiler   # Build compiler only
make assembler  # Build assembler only  
make linker     # Build linker only
make tools      # Build tools only
make test       # Build all and run tests
make clean      # Remove build artifacts
make rebuild    # Clean and rebuild
make help       # Show help
```

### Component Makefiles

Each component has its own Makefile:

```
src/compiler/Makefile    # Compiler build
src/as/Makefile          # Assembler build (with SANITIZE=1)
src/ld/Makefile          # Linker build (with SANITIZE=1)
tools/Makefile           # Tools build
tests/tools/Makefile     # Test automation
```

---

## 🤝 Contributing

Contributions welcome! Areas of interest:

- Completing disassembler opcode table
- ND-500 emulator development
- Runtime library expansion
- Documentation improvements
- Additional testing

### Development Setup

```bash
# Fork and clone
git clone https://github.com/YOUR_USERNAME/pcc-nd500.git
cd pcc-nd500

# Make changes
vim src/...

# Build and test
make rebuild
make test

# Submit PR
```

---

## 📜 License

Historical software originally developed by:
- **ACE (Associated Computer Experts bv)** - ND-500 port (1985-1988)
- **AT&T Bell Labs** - Original PCC
- **NDIX-C Project** - Assembler and linker (1988)

Current preservation and modernization for educational purposes.

---

## 🙏 Acknowledgments

- **ACE (Associated Computer Experts bv)** - Original PCC-ND500 port
- **NDIX-C Team** - Assembler and linker
- **Norsk Data** - ND-500/ND-5000 architecture
- **AT&T Bell Labs** - Portable C Compiler
- **Modern maintainers** - Preservation and enhancement

---

## 🔗 Related Projects

- **[Modern PCC](https://github.com/PortableCC/pcc)** - Anders Magnusson's PCC rewrite
- **[NDIX-C](https://github.com/RonnyA/ndix-c)** - NDIX-C operating system sources
- **ND-500 Emulator** - (Pending development)

---

## 📞 Contact

For questions, issues, or contributions:
- **GitHub Issues**: [github.com/RonnyA/pcc-nd500/issues](https://github.com/RonnyA/pcc-nd500/issues)
- **Discussions**: [github.com/RonnyA/pcc-nd500/discussions](https://github.com/RonnyA/pcc-nd500/discussions)

---

**Historical Note**: This toolchain represents computing history from the 1980s - a pre-ANSI C compiler, targeting a 32-bit minicomputer architecture, now running on modern systems. A unique piece of software archaeology!

**Start exploring:** [Introduction.md](Introduction.md) | [Quick Start](#quick-start) | [Documentation](#documentation)
