# ND100-PCC: Portable C Compiler for the Norsk Data ND-100

A cross-compiler targeting the **ND-100** minicomputer, based on
[Anders Magnusson's](http://pcc.ludd.ltu.se/) Portable C Compiler (PCC) 1.2.0.DEVEL.

The ND-100 was a 16-bit minicomputer built by
[Norsk Data](https://en.wikipedia.org/wiki/Norsk_Data) in Norway during the
1970s and 1980s.  It uses a word-addressed memory model, has an irregular
register file where most arithmetic is tied to a single accumulator, and
addresses bytes through a two-word pointer scheme -- all properties that
make it a challenging target for a C compiler.

## What This Fork Does

Ragge's original PCC already contained a skeleton ND-100 backend
(`arch/nd100/`) with register definitions, initial code-generation
templates, and a basic peephole optimizer.  This fork turns that skeleton
into a **working compiler** that passes all 123 tests at every level
(compile, assemble, link, run on an emulator).

### Changes from the original PCC

| Area | Original (ragge) | This fork |
|------|-------------------|-----------|
| **Code-gen templates** (`table.c`) | 680 lines, partial | 1,900+ lines, 208 templates covering all C operators |
| **Backend** (`local.c`, `local2.c`, `code.c`, `order.c`) | Basic scaffolding | Full calling convention, char/byte handling, branch relaxation, struct-by-value args, struct return by value, classb pressure reduction |
| **Peephole optimizer** (`cc2/cc2.nd100.c`) | 533 lines, minimal | 957 lines with fence removal, store-load forwarding, dead-store elimination |
| **Runtime library** (`lib/nd100/`) | None | 9+ assembly files (crt0, csav/cret, shifts, byte-pointer helpers, long div/mul/rem) |
| **Test suite** (`tests/nd100/`) | None | 469 C test programs, 3-level test runner (compile/assemble/run) |
| **Documentation** (`docs/`) | None | 16 auto-generated backend docs + 8 design guides |
| **Docgen tool** (`tools/pcc-docgen.c`) | None | Parses source to generate backend reference documentation (`make docs`) |
| **Bug fixes** | -- | 91 documented fixes across assembler, compiler, and toolchain |

### Key problems solved

- **Register asymmetry** -- The ND-100 can only do arithmetic in register A,
  byte ops in the TX pair, and longs in the AD pair.  PCC expects
  general-purpose registers.  The solution: emit liberal COPY instructions
  and clean them up in the cc2 peephole pass.

- **Word-addressed byte pointers** -- C assumes byte addressing; the ND-100
  addresses 16-bit words.  `char *` is represented as a two-word pair
  (T = word address, X = byte offset) with runtime helpers for pointer
  arithmetic that avoid 16-bit overflow.

- **128-word literal displacement limit** -- Indirect operands like
  `[.word sym]` must be within 128 words of the referencing instruction.
  The compiler inserts literal-fence jumps and the peephole optimizer
  removes redundant ones.

- **Fixed stack frames** -- A 64-word frame with the B register as frame
  pointer, using `csav`/`cret` helper routines for prologue/epilogue.

## Building

### Prerequisites

- GCC or Clang (host compiler)
- Bison and Flex
- Make
- For `make docs` (optional): pandoc, xelatex (texlive-latex-base, texlive-latex-extra,
  lmodern), and [mermaid-cli](https://github.com/mermaid-js/mermaid-cli)
  (`npm install @mermaid-js/mermaid-cli`) for diagram rendering in the PDF

### Configure and build

```sh
./configure --target=nd100-nd-bsd
make
```

This produces three binaries in `cc/ccom/` and `cc/cpp/`:

| Binary | Purpose |
|--------|---------|
| `cc/cpp/nd100-nd-bsd-cpp` | C preprocessor |
| `cc/ccom/nd100-nd-bsd-ccom` | C compiler (frontend + backend) |
| `cc/ccom/nd100-nd-bsd-cc2` | Peephole optimizer (stdin/stdout filter) |

### Full toolchain

The compiler produces ND-100 assembly.  To assemble, link, and run you
also need:

| Tool | Repository |
|------|------------|
| **ND-100 assembler** | [nd100-as](https://github.com/HackerCorpLabs/nd100-as) |
| **ND-100 linker** | [nd100-ld](https://github.com/HackerCorpLabs/nd100-tools) |
| **ND-100 emulator** | [nd100x](https://github.com/HackerCorpLabs/nd100x) |
| **ND-100 C library** | [nd100-libc](https://github.com/HackerCorpLabs/nd100-tools) |

### Compile and run a program

```sh
# Preprocess
cc/cpp/nd100-nd-bsd-cpp -I ~/repos/nd100-tools/nd100-libc/include test.c test.i

# Compile + peephole (strip .file directives the assembler rejects)
cc/ccom/nd100-nd-bsd-ccom -xuchar test.i \
    | sed '/^[[:space:]]*\.file/d' \
    | cc/ccom/nd100-nd-bsd-cc2 > test.s

# Assemble
~/repos/norsk_data/nd100-as/as -u -o test.o test.s

# Link with CRT and libc
~/repos/nd100-tools/nd100-ld/nd100-ld -o test.out \
    ~/repos/nd100-tools/nd100-libc/build/crt/crt0.o \
    ~/repos/nd100-tools/nd100-libc/build/crt/csav.o \
    ~/repos/nd100-tools/nd100-libc/build/crt/cret.o \
    ~/repos/nd100-tools/nd100-libc/build/crt/__lsh.o \
    ~/repos/nd100-tools/nd100-libc/build/crt/__rsh.o \
    ~/repos/nd100-tools/nd100-libc/build/crt/__ursh.o \
    ~/repos/nd100-tools/nd100-libc/build/crt/cptr_add.o \
    ~/repos/nd100-tools/nd100-libc/build/crt/cptr_sub.o \
    test.o \
    -L ~/repos/nd100-tools/nd100-libc/lib -lc

# Run on emulator
~/repos/nd100x/build/bin/nd100x -b aout -i test.out
```

## Testing

```sh
# All tests at compile level (compare assembly output)
tests/nd100/run_tests.sh

# All tests at run level (assemble + link + execute on emulator)
tests/nd100/run_tests.sh --level=run

# Single test
tests/nd100/run_tests.sh hello

# Quiet mode (summary only)
tests/nd100/run_tests.sh --level=run --quiet
```

**Current status:** 469 PASS, 3 XFAIL at all levels.

This includes a stress test (`menu_test`) -- a 530-line interactive menu system
that exercises functions, structs, arrays, strings, arithmetic, and control flow.
It is integrated into the standard test runner using `.preprocess` (for cpp) and
`.linklibs` (for libc) markers, and can also be run standalone:

```sh
tests/nd100/build_menu_test.sh        # automated run (expects exit code 21)
tests/nd100/build_menu_test.sh -i     # interactive mode
tests/nd100/build_menu_test.sh -c     # compile only (dump assembly)
tests/nd100/build_menu_test.sh -k     # build and save .out file for manual emulator run
```

The menu test requires the full toolchain: ND-100 assembler, linker and libc
(from [nd100-tools](https://github.com/HackerCorpLabs/nd100-tools)), and the
[nd100x](https://github.com/HackerCorpLabs/nd100x) emulator.

## Project Structure

```
arch/nd100/          ND-100 backend
  macdefs.h            Register definitions, type sizes, classes
  table.c              Code-generation templates (208 entries with @doc annotations)
  local2.c             Zzzcode dispatch, prologue/epilogue, COLORMAP
  local.c              First-pass AST rewrites, classb_reduce()
  code.c               Calling convention, stack frame setup
  order.c              Evaluation ordering, operand placement

cc2/cc2.nd100.c      Peephole optimizer (957 lines)

lib/nd100/           Runtime assembly stubs
  crt0.s               Program entry point
  csav.s / cret.s      Function prologue / epilogue
  __lsh.s / __rsh.s    Left / arithmetic right shift
  __ursh.s             Unsigned (zero-input) right shift
  cptr_add.s           Byte-pointer addition
  cptr_sub.s           Byte-pointer subtraction

tools/pcc-docgen.c   Documentation generator (parses source, emits Markdown)

cc/ccom/             Compiler frontend + backend
cc/cpp/              C preprocessor
mip/                 Machine-independent pass (register allocator, pattern matcher)
common/              Shared utilities (softfloat, compat)
tests/nd100/         Test suite (469 tests)
docs/                Design guides + generated backend reference
```

## Documentation

### Generated Backend Reference

The [PCC ND-100 Backend Reference](docs/pcc-nd100-backend/index.md) is a
16-document set auto-generated from the compiler source by `tools/pcc-docgen.c`.
It covers every code-generation template, zzzcode, key function, register model,
and the char pointer system.  A combined
[PDF version](docs/pcc-nd100-backend/pcc-nd100-backend-reference.pdf) (129 pages)
with clickable table of contents and internal cross-references is also generated.
Regenerate after modifying the backend:

```sh
make docs          # build tools/pcc-docgen, generate Markdown + PDF
make clean-docs    # remove generated docs and binary
```

The generator parses `arch/nd100/table.c`, `local2.c`, `local.c`, `code.c`,
`order.c`, `macdefs.h`, `mip/pass2.h`, `mip/node.h`, and `cc2/cc2.nd100.c`
to extract templates, zzzcodes, functions, operators, shapes, types, and
peephole rules.  Templates annotated with `@doc` / `@example` comments in
`table.c` get human-readable headings; unannotated ones get auto-generated
titles.

| Document | Contents |
|----------|----------|
| [01 Pipeline](docs/pcc-nd100-backend/01-pipeline.md) | C source to assembly flowchart |
| [02 Two-Pass Architecture](docs/pcc-nd100-backend/02-two-pass.md) | Pass 1 (frontend) and Pass 2 (backend) data flow |
| [03 Template Matching](docs/pcc-nd100-backend/03-matching.md) | How PCC picks templates via qtable, shapes, and scoring |
| [04 Template Reference](docs/pcc-nd100-backend/04-templates.md) | All ~208 table.c entries with NEEDS expansion and annotated assembly |
| [05 Template Format](docs/pcc-nd100-backend/05-template-format.md) | How to read template strings (AL, ZX, UL, CR, etc.) |
| [06 Zzzcode Reference](docs/pcc-nd100-backend/06-zzzcodes.md) | All 44 zzzcode letters with cross-references to templates |
| [07 Key Functions](docs/pcc-nd100-backend/07-functions.md) | Important backend functions with file/line locations |
| [08 Operators and Types](docs/pcc-nd100-backend/08-operators.md) | All operator codes, shapes, types, cookies, and rewrites |
| [09 Register Model](docs/pcc-nd100-backend/09-registers.md) | A/D/T/X registers, pairs, classes, and overlap |
| [10 OREG Formation](docs/pcc-nd100-backend/10-oreg.md) | How UMUL nodes become register+offset addressing |
| [11 Char Pointer System](docs/pcc-nd100-backend/11-charptr.md) | 2-word byte pointers, CLASSB pressure, classb_reduce |
| [12 Spill Mechanism](docs/pcc-nd100-backend/12-spill.md) | Static .bss overflow for large stack frames |
| [13 Peephole Optimizer](docs/pcc-nd100-backend/13-peephole.md) | cc2 optimization passes |
| [14 Register Strategy](docs/pcc-nd100-backend/14-regstrategy.md) | Register emulation: pretend general-purpose, emit copies, peephole cleanup |
| [Glossary](docs/pcc-nd100-backend/glossary.md) | PCC-specific terminology |

### Design Guides

Detailed technical guides covering the design decisions, challenges, and
solutions encountered while bringing up a C compiler for a word-addressed
1970s minicomputer:

| Document | Description |
|----------|-------------|
| [Code Generation Strategy](docs/nd100-codegen-strategy.md) | How the compiler generates code for the ND-100's irregular instruction set -- register class mapping, template system, cc2 peephole optimizer, and literal pool management |
| [Implementation Guide](docs/nd100-implementation.md) | Overview of the backend implementation, covering what works, what changed from the original PCC skeleton, and the current state of each subsystem |
| [Compiler Challenges](docs/nd100-compiler-challenges.md) | Analysis of the three fundamental challenges in compiling C for a word-addressed machine: register asymmetry, byte addressing, and stack frame design |
| [Challenges Explained](docs/nd100-challenges-explained.md) | Plain-language guide to why compiling C for the ND-100 is hard, aimed at readers less familiar with compiler internals |
| [Byte Pointer Strategy](docs/nd100-byte-pointer-strategy.md) | Deep dive into the char pointer problem -- explores seven options for byte access on a word-addressed architecture and explains the chosen TX-pair approach |
| [Byte Operation Challenges](docs/nd100-byte-challenges.md) | Technical reference for the mismatches between C's byte model and the ND-100 memory architecture, with worked examples |
| [Stack Frames and Calling Convention](docs/nd100-stack-frames.md) | How the compiler creates, uses, and tears down stack frames -- the 64-word fixed frame, csav/cret helpers, and why the L register is free for general use |
| [Bug Fix Log](docs/nd100-assembler-fixes.md) | All 91 bug fixes documented during development, covering the assembler, compiler templates, runtime helpers, and toolchain integration |

## Supported Architectures

PCC supports 21 CPU architectures.  The ND-100 backend sits alongside:

aarch64, amd64, arm, hppa, i386, i86, m16c, m68k, mips, mips64,
**nd100**, nova, pdp7, pdp10, pdp11, powerpc, riscv, sparc64, vax

## Credits

- **Anders Magnusson (ragge)** -- Original PCC author and ND-100 backend skeleton
- **PCC contributors** -- See individual file headers for copyright notices
- The ND-100 backend work builds on ragge's assembler, the nd100x emulator,
  and the nd100-tools -- all developed as part of the Norsk Data preservation effort

## License

PCC is distributed under a BSD license.  See individual source files for
copyright and license terms.
