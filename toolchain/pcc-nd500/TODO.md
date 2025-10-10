# TODO: PCC-ND500 Development Roadmap

**Goal**: Compile BSD 2.11 source code to run on ND-100 minicomputer systems

**Status**: Compiler builds and generates basic assembly. Major architectural challenges remain.

**Last Updated**: 2025-10-09

---

## Table of Contents

1. [Current Status](#current-status)
2. [Critical Path Tasks](#critical-path-tasks)
3. [Phase 1: Core Functionality](#phase-1-core-functionality)
4. [Phase 2: Advanced Features](#phase-2-advanced-features)
5. [Phase 3: BSD 2.11 Compatibility](#phase-3-bsd-211-compatibility)
6. [Phase 4: Testing & Validation](#phase-4-testing--validation)
7. [Phase 5: Documentation & Release](#phase-5-documentation--release)
8. [Testing Strategy](#testing-strategy)
9. [Known Issues](#known-issues)

---

## Current Status

### ✅ Working
- [x] Compiler builds with modern GCC/Clang
- [x] Basic C syntax parsing (K&R C)
- [x] Type checking and symbol tables
- [x] AST construction and optimization
- [x] Intermediate code generation
- [x] Template matching system
- [x] Basic code generation for ND-500/ND-100
- [x] Register allocation framework
- [x] Debug flags for both passes

### 🚧 In Progress
- [ ] Byte pointer implementation (17-bit: 16-bit word + 1-bit byte offset)
- [ ] Stack frame layout finalization
- [ ] Calling convention edge cases
- [ ] Instruction template expansion

### ❌ Not Yet Implemented
- [ ] Linker (ld) for multi-file programs
- [ ] Full byte pointer arithmetic normalization
- [ ] Complex expression register spilling
- [ ] Structure/union member byte access
- [ ] Floating point support (if needed)
- [ ] Library support (libc)
- [ ] Comprehensive test suite

---

## Critical Path Tasks

These are the **must-have** tasks blocking BSD 2.11 compilation:

### 🔴 **CP-1: Complete Byte Pointer Implementation**
**Priority**: CRITICAL
**Blocker**: Required for all string operations, I/O, system calls

**Subtasks**:
- [ ] **CP-1.1**: Implement byte pointer representation in `local2.c`
  - [ ] Two-register pair (T=word address, X=byte offset in bit 15)
  - [ ] Allocate/free register pairs atomically
  - [ ] Track paired registers in `allo.c`

- [ ] **CP-1.2**: Add byte pointer arithmetic templates to `table.c`
  - [ ] PLUS with TCHAR pointer: `char *p; p += n;`
  - [ ] MINUS with TCHAR pointer: `char *p; p -= n;`
  - [ ] Pointer difference: `char *p, *q; int n = p - q;`
  - [ ] Pre/post increment: `*p++`, `*++p`, `*p--`, `*--p`

- [ ] **CP-1.3**: Implement normalization in `local2.c:zzzcode()`
  - [ ] Normalize after arithmetic (byte offset 2+ → word offset + byte offset)
  - [ ] Handle overflow/underflow
  - [ ] ZZZ codes: `ZN` (normalize), `ZW` (word part), `ZB` (byte part)

- [ ] **CP-1.4**: Test byte pointer operations
  - [ ] Write test cases: `test_char_ptr.c`
  - [ ] String copy: `strcpy()`, `strlen()`
  - [ ] Array access: `char s[10]; s[5] = 'a';`

**Files to modify**:
- `src/local2.c` - zzzcode(), byte pointer helpers
- `src/table.c` - PLUS/MINUS/INCR/DECR templates for TCHAR
- `src/allo.c` - Register pair allocation
- `src/macdefs.h` - Byte pointer constants

**Success Criteria**:
```c
// This should compile and work correctly:
char buf[100];
char *p = buf;
*p++ = 'H';
*p++ = 'i';
*p = '\0';
```

---

### 🔴 **CP-2: Finalize Calling Convention**
**Priority**: CRITICAL
**Blocker**: Required for function calls, system calls, library functions

**Subtasks**:
- [ ] **CP-2.1**: Define parameter passing convention
  - [ ] Decide: Stack-only vs register+stack
  - [ ] Document in `docs/CALLING_CONVENTION.md`
  - [ ] Implement in `code.c:bfcode()` (Pass 1)
  - [ ] Implement in `local2.c` (Pass 2 prologue)

- [ ] **CP-2.2**: Define return value convention
  - [ ] Small values (≤32 bits): Return in A register
  - [ ] Large values (structs): Return via hidden pointer parameter?
  - [ ] Implement in `code.c:efcode()` and `local2.c`

- [ ] **CP-2.3**: Caller/callee saved registers
  - [ ] Document which registers caller must save (A, D, T?)
  - [ ] Document which registers callee must save (B, X, L?)
  - [ ] Generate save/restore code in prologue/epilogue

- [ ] **CP-2.4**: Stack frame structure
  - [ ] Finalize layout (params, return addr, saved regs, locals)
  - [ ] Implement frame setup in `local2.c:prolog()`
  - [ ] Implement frame teardown in `local2.c:epilog()`

- [ ] **CP-2.5**: Test calling convention
  - [ ] Simple calls: `int add(int a, int b)`
  - [ ] Many parameters: `int sum(int a, int b, int c, int d, int e)`
  - [ ] Nested calls: `foo(bar(baz()))`
  - [ ] Recursive calls: `factorial(n)`

**Files to modify**:
- `src/code.c` - bfcode(), efcode()
- `src/local2.c` - prolog(), epilog()
- `src/pftn.c` - Parameter offset calculation
- `docs/CALLING_CONVENTION.md` - NEW: Document convention

**Success Criteria**:
```c
// This should compile and work:
int factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

int main() {
    return factorial(5);  // Should return 120
}
```

---

### 🔴 **CP-3: Implement Linker**
**Priority**: CRITICAL
**Blocker**: Required for multi-file programs, libraries, BSD 2.11

**Subtasks**:
- [ ] **CP-3.1**: Design object file format
  - [ ] Study BSD 2.11 a.out format
  - [ ] Adapt for ND-100 or create custom format
  - [ ] Define relocation entries
  - [ ] Define symbol table format

- [ ] **CP-3.2**: Modify assembler to output object files
  - [ ] Work with `../norsk_data/nd100-as/` assembler
  - [ ] Add relocation record generation
  - [ ] Add external symbol tracking
  - [ ] Generate `.o` files instead of executable `.s`

- [ ] **CP-3.3**: Implement linker (`ld`)
  - [ ] Read multiple `.o` files
  - [ ] Resolve external symbols
  - [ ] Perform relocations
  - [ ] Combine text/data/bss sections
  - [ ] Generate executable

- [ ] **CP-3.4**: Library support
  - [ ] Create standard library archive format (`.a`)
  - [ ] Implement selective linking (only needed functions)
  - [ ] Link with `libc.a`

- [ ] **CP-3.5**: Test linker
  - [ ] Two-file program: `main.c` + `utils.c`
  - [ ] Library linking: link with `printf()` from libc
  - [ ] Complex multi-file: 10+ source files

**Files to create**:
- `src/ld.c` - NEW: Linker implementation
- `src/objfile.h` - NEW: Object file format definitions
- `src/reloc.c` - NEW: Relocation logic
- `src/symtab_ld.c` - NEW: Linker symbol table

**Success Criteria**:
```bash
# This should work:
./cc -c main.c -o main.o
./cc -c utils.c -o utils.o
./ld main.o utils.o -o program
./emulator program  # Runs successfully
```

---

## Phase 1: Core Functionality

### P1.1: Basic Data Types ✅ (Mostly Done)
- [x] **P1.1.1**: int (32-bit, 2 ND-100 words) - WORKING
- [x] **P1.1.2**: char (8-bit, half word) - WORKING
- [x] **P1.1.3**: short (16-bit, 1 word) - WORKING
- [x] **P1.1.4**: long (32-bit, 2 words) - WORKING
- [ ] **P1.1.5**: unsigned variants - NEEDS TESTING
- [ ] **P1.1.6**: pointers (32-bit for data, 17-bit for char*) - PARTIAL (see CP-1)

### P1.2: Arithmetic Operations ✅ (Mostly Done)
- [x] **P1.2.1**: Addition (+) - templates in `table.c`
- [x] **P1.2.2**: Subtraction (-) - templates in `table.c`
- [x] **P1.2.3**: Multiplication (*) - templates in `table.c`
- [x] **P1.2.4**: Division (/) - templates in `table.c`
- [x] **P1.2.5**: Modulo (%) - templates in `table.c`
- [ ] **P1.2.6**: Unary minus (-x) - NEEDS TESTING
- [ ] **P1.2.7**: Increment/decrement (++/--) - PARTIAL (see CP-1 for char*)

### P1.3: Logical and Bitwise Operations ✅ (Mostly Done)
- [x] **P1.3.1**: AND (&) - templates in `table.c`
- [x] **P1.3.2**: OR (|) - templates in `table.c`
- [x] **P1.3.3**: XOR (^) - templates in `table.c`
- [x] **P1.3.4**: NOT (~) - templates in `table.c`
- [x] **P1.3.5**: Left shift (<<) - templates in `table.c`
- [x] **P1.3.6**: Right shift (>>) - templates in `table.c`
- [x] **P1.3.7**: Logical AND (&&) - templates in `table.c`
- [x] **P1.3.8**: Logical OR (||) - templates in `table.c`
- [x] **P1.3.9**: Logical NOT (!) - templates in `table.c`

### P1.4: Comparison Operations ✅ (Mostly Done)
- [x] **P1.4.1**: Equal (==) - templates in `table.c`
- [x] **P1.4.2**: Not equal (!=) - templates in `table.c`
- [x] **P1.4.3**: Less than (<) - templates in `table.c`
- [x] **P1.4.4**: Greater than (>) - templates in `table.c`
- [x] **P1.4.5**: Less or equal (<=) - templates in `table.c`
- [x] **P1.4.6**: Greater or equal (>=) - templates in `table.c`

### P1.5: Control Flow 🚧 (Needs Testing)
- [ ] **P1.5.1**: if/else - NEEDS COMPREHENSIVE TESTING
  - [ ] Write `test_if.c` with nested conditions
  - [ ] Test short-circuit evaluation

- [ ] **P1.5.2**: while loops - NEEDS TESTING
  - [ ] Write `test_while.c`
  - [ ] Test break/continue

- [ ] **P1.5.3**: for loops - NEEDS TESTING
  - [ ] Write `test_for.c`
  - [ ] Test empty initializer/condition/increment

- [ ] **P1.5.4**: do-while loops - NEEDS TESTING
  - [ ] Write `test_do_while.c`

- [ ] **P1.5.5**: switch/case - NEEDS TESTING
  - [ ] Implement jump table generation
  - [ ] Write `test_switch.c`
  - [ ] Test default case, fall-through

- [ ] **P1.5.6**: goto/labels - NEEDS TESTING
  - [ ] Write `test_goto.c`

### P1.6: Functions 🚧 (See CP-2)
- [ ] **P1.6.1**: Function definitions - PARTIAL
- [ ] **P1.6.2**: Function calls - PARTIAL (need CP-2)
- [ ] **P1.6.3**: Return statements - PARTIAL
- [ ] **P1.6.4**: Parameter passing - BLOCKED by CP-2
- [ ] **P1.6.5**: Recursive functions - BLOCKED by CP-2

### P1.7: Arrays 🚧 (Needs Work)
- [ ] **P1.7.1**: Array declarations - WORKING
- [ ] **P1.7.2**: Array indexing - NEEDS TESTING
  - [ ] int arrays: `int a[10]; a[5] = 42;`
  - [ ] char arrays: `char s[10]; s[5] = 'x';` - BLOCKED by CP-1
  - [ ] Multi-dimensional: `int m[5][10];`

- [ ] **P1.7.3**: Array initialization - NEEDS IMPLEMENTATION
  - [ ] `int a[] = {1, 2, 3};`
  - [ ] `char s[] = "Hello";`

- [ ] **P1.7.4**: Pointer-array equivalence - NEEDS TESTING
  - [ ] `a[i]` equivalent to `*(a + i)`

### P1.8: Pointers 🚧 (See CP-1)
- [ ] **P1.8.1**: Pointer declarations - WORKING
- [ ] **P1.8.2**: Address-of operator (&) - NEEDS TESTING
- [ ] **P1.8.3**: Dereference operator (*) - NEEDS TESTING
- [ ] **P1.8.4**: Pointer arithmetic - BLOCKED by CP-1 for char*
- [ ] **P1.8.5**: Pointer comparison - NEEDS TESTING
- [ ] **P1.8.6**: Null pointers - NEEDS TESTING
- [ ] **P1.8.7**: Function pointers - NOT IMPLEMENTED

### P1.9: Structures and Unions 🚧 (Needs Work)
- [ ] **P1.9.1**: Structure declarations - WORKING
- [ ] **P1.9.2**: Structure member access (.) - NEEDS TESTING
- [ ] **P1.9.3**: Structure pointer access (->) - NEEDS TESTING
- [ ] **P1.9.4**: Nested structures - NEEDS TESTING
- [ ] **P1.9.5**: Union declarations - NEEDS TESTING
- [ ] **P1.9.6**: Bit fields - NOT IMPLEMENTED (may not be needed)
- [ ] **P1.9.7**: Byte-aligned members - BLOCKED by CP-1
  - [ ] `struct { char a; int b; }` - alignment issues

### P1.10: Storage Classes 🚧 (Needs Testing)
- [ ] **P1.10.1**: auto - DEFAULT, NEEDS TESTING
- [ ] **P1.10.2**: static - NEEDS TESTING
  - [ ] Static locals
  - [ ] Static globals (file scope)

- [ ] **P1.10.3**: extern - BLOCKED by CP-3 (linker)
- [ ] **P1.10.4**: register - NOT SUPPORTED (NOREGVARS defined)

---

## Phase 2: Advanced Features

### P2.1: Preprocessor Enhancements 🚧
- [ ] **P2.1.1**: #include - WORKING
- [ ] **P2.1.2**: #define - WORKING
- [ ] **P2.1.3**: #ifdef/#ifndef - WORKING
- [ ] **P2.1.4**: #if (expression) - NEEDS TESTING
- [ ] **P2.1.5**: #elif - NEEDS TESTING
- [ ] **P2.1.6**: #pragma - NEEDS TESTING
- [ ] **P2.1.7**: Macro stringification (#) - NEEDS TESTING
- [ ] **P2.1.8**: Token pasting (##) - NEEDS TESTING

### P2.2: Type System Extensions 🚧
- [ ] **P2.2.1**: typedef - NEEDS TESTING
- [ ] **P2.2.2**: enum - NEEDS TESTING
- [ ] **P2.2.3**: const - NOT IMPLEMENTED (K&R C doesn't have it)
- [ ] **P2.2.4**: volatile - NOT IMPLEMENTED (K&R C doesn't have it)
- [ ] **P2.2.5**: Type qualifiers - NOT NEEDED for BSD 2.11

### P2.3: Advanced Expressions 🚧
- [ ] **P2.3.1**: Ternary operator (?:) - NEEDS TESTING
- [ ] **P2.3.2**: Comma operator (,) - NEEDS TESTING
- [ ] **P2.3.3**: sizeof operator - WORKING (likely)
- [ ] **P2.3.4**: Cast expressions - NEEDS TESTING
- [ ] **P2.3.5**: Complex assignments (+=, -=, etc.) - NEEDS TESTING

### P2.4: Register Allocation Improvements 🚧
- [ ] **P2.4.1**: Aggressive spilling for complex expressions
- [ ] **P2.4.2**: Live range analysis
- [ ] **P2.4.3**: Register coalescing
- [ ] **P2.4.4**: Better heuristics for 3-register machine

**Files to modify**:
- `src/allo.c` - Allocation algorithm improvements
- `src/order.c` - Better Sethi-Ullman handling

### P2.5: Optimization Passes 🚧
- [ ] **P2.5.1**: Constant folding - WORKING (`optim.c`)
- [ ] **P2.5.2**: Strength reduction - PARTIAL
- [ ] **P2.5.3**: Dead code elimination - PARTIAL
- [ ] **P2.5.4**: Common subexpression elimination - NOT IMPLEMENTED
- [ ] **P2.5.5**: Peephole optimization - PARTIAL (`local2.c`)
- [ ] **P2.5.6**: Loop optimization - NOT IMPLEMENTED

**Files to modify**:
- `src/optim.c` - Tree-level optimizations
- `src/local2.c` - Peephole optimizations

---

## Phase 3: BSD 2.11 Compatibility

### P3.1: System Call Interface ❌ (Not Started)
- [ ] **P3.1.1**: Analyze BSD 2.11 system call convention
  - [ ] Document in `docs/SYSCALL.md`
  - [ ] System call numbers
  - [ ] Parameter passing (likely trap instruction)

- [ ] **P3.1.2**: Implement system call wrapper generation
  - [ ] Inline assembly for trap instruction?
  - [ ] Or library wrappers?

- [ ] **P3.1.3**: Test basic syscalls
  - [ ] `read()`, `write()`
  - [ ] `open()`, `close()`
  - [ ] `exit()`

### P3.2: Standard C Library (libc) ❌ (Not Started)
- [ ] **P3.2.1**: Port BSD 2.11 libc to ND-100
  - [ ] String functions: `strcpy()`, `strlen()`, `strcmp()`
  - [ ] Memory functions: `memcpy()`, `memset()`, `malloc()`
  - [ ] I/O functions: `printf()`, `scanf()`, `fopen()`, `fclose()`
  - [ ] Math functions: Limited (no FPU on ND-100?)

- [ ] **P3.2.2**: Implement ND-100 specific runtime
  - [ ] `crt0.o` - C runtime startup
  - [ ] Stack initialization
  - [ ] Global variable initialization
  - [ ] Call `main()` with argc/argv

- [ ] **P3.2.3**: Create library archive
  - [ ] Build `libc.a`
  - [ ] Test linking with user programs

**Files to create**:
- `lib/crt0.s` - NEW: C runtime startup
- `lib/libc/` - NEW: Standard library source
- `lib/Makefile` - NEW: Library build system

### P3.3: Header Files ❌ (Not Started)
- [ ] **P3.3.1**: Port BSD 2.11 standard headers
  - [ ] `stdio.h`
  - [ ] `stdlib.h`
  - [ ] `string.h`
  - [ ] `unistd.h`
  - [ ] `sys/types.h`
  - [ ] `sys/stat.h`

- [ ] **P3.3.2**: Create ND-100 specific headers
  - [ ] `machine/types.h` - Machine-dependent types
  - [ ] `machine/endian.h` - Endianness (ND-100 is big-endian)

**Files to create**:
- `include/` - NEW: Standard headers directory

### P3.4: BSD 2.11 Utilities Compilation ❌ (Future)
- [ ] **P3.4.1**: Tier 1 - Simple utilities
  - [ ] `cat` - Concatenate files
  - [ ] `echo` - Print arguments
  - [ ] `true`, `false` - Exit with status

- [ ] **P3.4.2**: Tier 2 - String processing
  - [ ] `wc` - Word count
  - [ ] `grep` - Pattern matching
  - [ ] `sed` - Stream editor

- [ ] **P3.4.3**: Tier 3 - System utilities
  - [ ] `ls` - List directory
  - [ ] `cp`, `mv`, `rm` - File operations
  - [ ] `sh` - Shell (MAJOR effort)

- [ ] **P3.4.4**: Tier 4 - Development tools
  - [ ] `make` - Build automation
  - [ ] `lex`, `yacc` - Parser generators
  - [ ] `ar` - Archive utility

### P3.5: Kernel Compilation ❌ (Ultimate Goal - VERY FUTURE)
- [ ] **P3.5.1**: Analyze BSD 2.11 kernel requirements
- [ ] **P3.5.2**: Port kernel to ND-100 architecture
  - [ ] Memory management
  - [ ] Process scheduling
  - [ ] Device drivers
  - [ ] File system

- [ ] **P3.5.3**: Boot loader for ND-100
- [ ] **P3.5.4**: Test kernel on emulator

---

## Phase 4: Testing & Validation

### P4.1: Unit Test Suite 🚧 (In Progress)
- [ ] **P4.1.1**: Create test framework
  - [ ] `tests/Makefile` - Build all tests
  - [ ] `tests/run_tests.sh` - Run and validate

- [ ] **P4.1.2**: Core language tests
  - [ ] `test_arithmetic.c` - All arithmetic ops
  - [ ] `test_logic.c` - Bitwise and logical ops
  - [ ] `test_control.c` - if/while/for/switch
  - [ ] `test_functions.c` - Calls, recursion
  - [ ] `test_pointers.c` - Pointer operations
  - [ ] `test_arrays.c` - Array indexing
  - [ ] `test_structs.c` - Structure access

- [ ] **P4.1.3**: Edge case tests
  - [ ] `test_edge_cases.c` - Overflow, underflow, null pointers
  - [ ] `test_types.c` - Type conversions, casts

- [ ] **P4.1.4**: Integration tests
  - [ ] Multi-file compilation
  - [ ] Library linking
  - [ ] System calls

**Files to create**:
- `tests/` - NEW: Test suite directory
- `tests/Makefile` - NEW: Test build system
- `tests/run_tests.sh` - NEW: Test runner

### P4.2: Assembler Integration Testing 🚧
- [ ] **P4.2.1**: Validate generated assembly syntax
  - [ ] Parse with `nd100-as` assembler
  - [ ] Check for syntax errors

- [ ] **P4.2.2**: Test instruction selection
  - [ ] Verify optimal instruction choice
  - [ ] Check for illegal instruction combinations

- [ ] **P4.2.3**: Assemble and link test programs
  - [ ] Generate executables
  - [ ] Run on emulator

### P4.3: Emulator Testing 🚧
- [ ] **P4.3.1**: Set up nd100x emulator
- [ ] **P4.3.2**: Load and run compiled programs
- [ ] **P4.3.3**: Validate program behavior
  - [ ] Return codes
  - [ ] Output correctness
  - [ ] Memory access patterns

- [ ] **P4.3.4**: Performance benchmarking
  - [ ] Measure compilation time
  - [ ] Measure code size
  - [ ] Measure execution speed

### P4.4: Regression Testing 🚧
- [ ] **P4.4.1**: Establish baseline
  - [ ] Current working test cases
  - [ ] Known failures

- [ ] **P4.4.2**: Automated regression suite
  - [ ] Run on every commit
  - [ ] Report new failures immediately

- [ ] **P4.4.3**: Continuous integration
  - [ ] GitHub Actions or similar
  - [ ] Build + test on push

---

## Phase 5: Documentation & Release

### P5.1: Technical Documentation 🚧 (In Progress)
- [x] **P5.1.1**: the old project notes - Project overview ✅
- [x] **P5.1.2**: `Introduction.md` - Deep technical guide ✅
- [x] **P5.1.3**: `FindingSolution.md` - Challenge analysis ✅
- [x] **P5.1.4**: `Challenges.md` - Email discussions ✅
- [ ] **P5.1.5**: `docs/CALLING_CONVENTION.md` - NEW
- [ ] **P5.1.6**: `docs/SYSCALL.md` - NEW
- [ ] **P5.1.7**: `docs/BYTE_POINTERS.md` - NEW
- [x] **P5.1.8**: `docs/architecture/ND100_REGISTERS.md` - COMPLETED

### P5.2: User Documentation ❌ (Not Started)
- [ ] **P5.2.1**: `README.md` - Getting started guide
- [ ] **P5.2.2**: `INSTALL.md` - Build and installation
- [ ] **P5.2.3**: `USAGE.md` - Compiler usage guide
- [ ] **P5.2.4**: `FAQ.md` - Frequently asked questions
- [ ] **P5.2.5**: `CONTRIBUTING.md` - Contributor guide

### P5.3: Code Quality ❌ (Not Started)
- [ ] **P5.3.1**: Code review
  - [ ] Review critical paths (CP-1, CP-2, CP-3)
  - [ ] Check for memory leaks
  - [ ] Validate error handling

- [ ] **P5.3.2**: Coding standards
  - [ ] Consistent indentation
  - [ ] Comment quality
  - [ ] Function documentation

- [ ] **P5.3.3**: Refactoring
  - [ ] Remove dead code
  - [ ] Simplify complex functions
  - [ ] Extract common patterns

### P5.4: Release Preparation ❌ (Future)
- [ ] **P5.4.1**: Version tagging
  - [ ] Semantic versioning (e.g., v0.1.0)
  - [ ] Release notes

- [ ] **P5.4.2**: Binary distribution
  - [ ] Prebuilt compiler for common platforms
  - [ ] Installation packages

- [ ] **P5.4.3**: Community engagement
  - [ ] GitHub repository public
  - [ ] Announce on relevant forums
  - [ ] Solicit feedback

---

## Testing Strategy

### Test Pyramid

```
                   /\
                  /  \
                 /    \
                / E2E  \  (BSD utilities, kernel)
               /--------\
              /          \
             / Integration\  (Multi-file, linking)
            /--------------\
           /                \
          /   Unit Tests     \  (Individual C features)
         /--------------------\
        /                      \
       /   Compiler Unit Tests  \  (Internal functions)
      /--------------------------\
```

### Test Levels

1. **Compiler Unit Tests**: Test internal functions (allo.c, match.c)
2. **Language Unit Tests**: Test individual C features (arithmetic, control flow)
3. **Integration Tests**: Test multi-file programs, linking
4. **End-to-End Tests**: Compile real BSD utilities, validate behavior

### Test Execution

```bash
# Build compiler
cd src
make clean
make

# Run test suite
cd ../tests
make clean
make all
./run_tests.sh

# Manual testing
../src/cc test_arithmetic.c -o test_arithmetic.s
nd100-as test_arithmetic.s -o test_arithmetic.o
nd100-ld test_arithmetic.o -o test_arithmetic
nd100x test_arithmetic
```

---

## Known Issues

### High Priority Issues

1. **ISSUE-1: Byte Pointer Normalization Not Implemented**
   - **Status**: CRITICAL
   - **Impact**: String operations don't work
   - **Files**: `local2.c`, `table.c`
   - **Resolution**: See CP-1

2. **ISSUE-2: Calling Convention Incomplete**
   - **Status**: CRITICAL
   - **Impact**: Function calls unreliable
   - **Files**: `code.c`, `local2.c`
   - **Resolution**: See CP-2

3. **ISSUE-3: No Linker**
   - **Status**: CRITICAL
   - **Impact**: Single-file programs only
   - **Files**: Need to create `ld.c`
   - **Resolution**: See CP-3

4. **ISSUE-4: Limited Register Spilling**
   - **Status**: HIGH
   - **Impact**: Complex expressions fail to compile
   - **Files**: `allo.c`, `order.c`
   - **Resolution**: Improve spilling algorithm

5. **ISSUE-5: Index Register Conflicts**
   - **Status**: HIGH
   - **Impact**: Arrays + byte pointers conflict
   - **Files**: `allo.c`, `table.c`
   - **Resolution**: Better register allocation heuristics

### Medium Priority Issues

6. **ISSUE-6: Switch Statement Not Tested**
   - **Status**: MEDIUM
   - **Impact**: Can't compile code with switch
   - **Resolution**: Implement jump table, write tests

7. **ISSUE-7: Structure Byte Members Not Tested**
   - **Status**: MEDIUM
   - **Impact**: Structs with char members may not work
   - **Resolution**: Test and fix byte member access

8. **ISSUE-8: No Floating Point Support**
   - **Status**: MEDIUM (may not be needed)
   - **Impact**: Can't compile FP code
   - **Resolution**: Decide if needed for BSD 2.11, implement if so

### Low Priority Issues

9. **ISSUE-9: No Inline Assembly**
   - **Status**: LOW
   - **Impact**: Can't use inline asm
   - **Resolution**: May not be needed

10. **ISSUE-10: No Function Pointers**
    - **Status**: LOW (but may be needed for BSD)
    - **Impact**: Can't use callbacks
    - **Resolution**: Implement when needed

---

## Dependencies and Blockers

### Critical Path Dependencies

```mermaid
graph TD
    CP1[CP-1: Byte Pointers] --> P1.8[P1.8: Pointers Complete]
    CP1 --> P1.7[P1.7: Char Arrays]
    CP1 --> P1.9[P1.9: Struct Byte Members]

    CP2[CP-2: Calling Convention] --> P1.6[P1.6: Functions Complete]
    P1.6 --> P3.1[P3.1: System Calls]

    CP3[CP-3: Linker] --> P1.10[P1.10: Extern Storage]
    CP3 --> P3.2[P3.2: libc]

    P3.1 --> P3.4[P3.4: BSD Utilities]
    P3.2 --> P3.4
    P1.8 --> P3.4
    P1.6 --> P3.4

    P3.4 --> P3.5[P3.5: Kernel]

    style CP1 fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style CP2 fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style CP3 fill:#F44336,stroke:#D32F2F,stroke-width:2px,color:#fff
    style P1.6 fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style P1.7 fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style P1.8 fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style P1.9 fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style P1.10 fill:#2196F3,stroke:#1976D2,stroke-width:2px,color:#fff
    style P3.1 fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style P3.2 fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style P3.4 fill:#FFA726,stroke:#F57C00,stroke-width:2px,color:#fff
    style P3.5 fill:#4CAF50,stroke:#388E3C,stroke-width:2px,color:#fff
```

**Key Blockers**:
- **BSD Utilities** blocked by: CP-1, CP-2, CP-3, P3.1, P3.2
- **Kernel** blocked by: Everything in BSD Utilities path
- **All P3.x tasks** blocked by critical path completion

---

## Next Actions (Immediate)

### For Ronny (Compiler Developer)

**This Week**:
1. **Start CP-1.1**: Implement byte pointer representation
   - Read Anders' latest guidance in `Challenges.md`
   - Design register pair allocation in `allo.c`
   - Sketch out zzzcode() extensions in `local2.c`

2. **Write Test Case**: `tests/test_char_ptr.c`
   - Simple string operations to validate CP-1

3. **Document Progress**: Update `Challenges.md` with findings

**Next Week**:
1. **Complete CP-1**: Byte pointer templates
2. **Start CP-2.1**: Document calling convention decision
3. **Coordinate with Anders**: Discuss register allocation strategy

### For Anders (Architect)

**Review Needed**:
1. **CP-1 Design**: Approve byte pointer representation approach
2. **CP-2 Design**: Finalize calling convention
3. **CP-3 Scope**: Linker vs using existing GNU ld?

**Guidance Needed**:
1. **Register Allocation**: Best strategy for 3-register machine?
2. **Optimization Priority**: Which optimizations matter most?
3. **BSD 2.11 Kernel**: Realistic goal or too ambitious?

---

## Estimated Timeline

**Note**: These are ROUGH estimates and subject to change.

| Phase | Duration | Completion Date |
|-------|----------|-----------------|
| **CP-1: Byte Pointers** | 2-3 weeks | ~2025-11-01 |
| **CP-2: Calling Convention** | 1-2 weeks | ~2025-11-15 |
| **CP-3: Linker** | 3-4 weeks | ~2025-12-15 |
| **Phase 1: Core Functionality** | 4-6 weeks | ~2026-01-31 |
| **Phase 2: Advanced Features** | 6-8 weeks | ~2026-03-31 |
| **Phase 3: BSD 2.11 Utilities** | 8-12 weeks | ~2026-06-30 |
| **Phase 4: Testing & Validation** | Ongoing | Ongoing |
| **Phase 5: Documentation** | Ongoing | Ongoing |
| **Phase 3.5: Kernel** | 12-24 weeks | ~2026-12-31? |

**Total Estimated Time to BSD Utilities**: ~6 months
**Total Estimated Time to Kernel**: ~12-18 months

---

## Conclusion

The path to compiling BSD 2.11 for ND-100 is well-defined but challenging. The critical path is:

1. **Byte Pointers** (CP-1) - 2-3 weeks
2. **Calling Convention** (CP-2) - 1-2 weeks
3. **Linker** (CP-3) - 3-4 weeks
4. **Core Language Features** (Phase 1) - 4-6 weeks
5. **BSD Compatibility Layer** (Phase 3.1-3.3) - 6-8 weeks
6. **Compile BSD Utilities** (Phase 3.4) - 8-12 weeks

**Success Metrics**:
- ✅ All unit tests pass
- ✅ Can compile multi-file programs
- ✅ Can compile and run basic BSD utilities (cat, echo, wc)
- ✅ Can compile complex BSD utilities (grep, sed, sh)
- 🎯 **Ultimate Goal**: Compile BSD 2.11 kernel

**Current Status**: ~20% complete (compiler builds, basic code generation works)

**Next Milestone**: Complete CP-1 (Byte Pointers) - enables string operations

---

*This TODO was generated for the PCC-ND500 project by an assistant Code*
*Goal: Compile BSD 2.11 source code to run on ND-100 minicomputer systems*
*Last Updated: 2025-10-09*
