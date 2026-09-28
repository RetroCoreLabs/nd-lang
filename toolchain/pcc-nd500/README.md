# PCC-ND500: C toolchain for the Norsk Data ND-500/ND-5000

[![CI Status](https://github.com/RetroCoreLabs/pcc-nd500/workflows/ND-500%20Toolchain%20CI/badge.svg)](https://github.com/RetroCoreLabs/pcc-nd500/actions)

A cross toolchain that runs on a modern Linux or macOS host and produces code for the
Norsk Data ND-500/ND-5000, a 32-bit big-endian machine. It contains the 1980s PCC-based
C compiler and the NDIX assembler and linker, made to build with current GCC/Clang, plus
newer tools for inspecting binaries, splitting kernel images and building NDIX file-system
images.

## History

- **Compiler.** A port of the AT&T Portable C Compiler to the ND-500. The source headers
  carry ACE (Associated Computer Experts bv, Amsterdam) copyright notices from 1985 and
  state that the code is "derived from UNIX System 5.0" (`src/compiler/common/manifest.h`).
  The version strings are `pcc1 Version: 3.1` and `pcc2 Version: 3.4`, both last modified
  88/08/24 (`src/compiler/cc1/V_pcc1.c`, `src/compiler/cc2/V_pcc2.c`). It is K&R C, older
  than ANSI C, and it is not the later PCC rewrite by Anders Magnusson.
- **Assembler and linker.** From NDIX, the 4.3BSD UNIX port for the ND-500/ND-5000. Their
  own version strings are `as Version: 5.0` (85/10/31, `src/nd500-as/as.c`) and
  `ld Version: 2.3` (86/07/23, `src/nd500-ld/ld.c`).

## Tools

`make all` builds everything below and copies the programs to `bin/`.

| Program | Source | What it does |
|---|---|---|
| `nd500-cc` | `src/compiler/driver/` | Compiler driver: runs cpp, cc1, cc2, as and ld |
| `nd500-cpp` | `src/compiler/preprocessor/` | C preprocessor |
| `nd500-cc1` | `src/compiler/cc1/` | Pass 1: parser, type checking, intermediate code |
| `nd500-cc2` | `src/compiler/cc2/` | Pass 2: template matching, register allocation, ND-500 assembly |
| `nd500-as` | `src/nd500-as/` | Assembler: `.s` to a.out object file |
| `nd500-ld` | `src/nd500-ld/` | Linker: object files to executable |
| `nd500-dump` | `src/nd500-dump/` | Prints a.out headers, symbols, relocations, hex; also NRF and DESCRIPTION-FILE files |
| `nd500-dis` | `src/nd500-dis/` | Disassembler for a.out, DOM/SEG and NRF files |
| `nd500-opcodes` | `src/nd500-opcodes/` | Exports the instruction table (`-f text, table, csv, json, c, csharp, disasm, stats`) |
| `nd500-splitseg` | `src/nd500-splitseg/` | Splits an OMAGIC/IMAGIC executable into `.pseg` (text) and `.dseg` (data + bss) |
| `nd500-symorder` | `src/nd500-symorder/` | Reorders the symbol table of an executable in place from an order list |
| `nd500-gentest` | `src/nd500-gentest/` | Generates assembler test files from the instruction JSON |
| `nd500-mkfs` | `src/nd500-mkfs/` | Creates an empty NDIX 4.3BSD FFS disk image (port of NDIX `mkfs.c`) |
| `nd500-mkproto` | `src/nd500-mkproto/` | Fills an `nd500-mkfs` image from a prototype file (port of NDIX `mkproto.c`) |

Libraries (built in place, not copied to `bin/`):

| Library | Source | Used by |
|---|---|---|
| `libaout.a` | `src/lib/aout/` | a.out reading and big-endian pack/unpack; `nd500-dump`, `nd500-dis` |
| `libdom.a` | `src/lib/dom/` | ND-500 DOM/SEG domain files; `nd500-dis` |
| `libnrf.a` | `src/lib/nrf/` | NRF (ND Relocatable Format) object files; `nd500-dump`, `nd500-dis` |
| `libdesc.a` | `src/lib/desc/` | Old-format `DESCRIPTION-FILE:DESC` domain index; `nd500-dump` |

All a.out metadata (header, symbols, relocations) is written big-endian, through the
pack/unpack helpers in `src/include/nd500/a.out.h`.

## Building

Prerequisites: a C compiler (GCC or Clang), `make`, `yacc` (Bison works; `cgram.y` and
the assembler's `parse.y` are generated at build time), and the cJSON library
(`nd500-dis` links `-lcjson`; on Debian/Ubuntu: `apt-get install libcjson-dev`).

```bash
make all          # libraries, compiler, assembler, linker and all tools
make compiler     # nd500-cc, nd500-cpp, nd500-cc1, nd500-cc2
make assembler    # nd500-as
make linker       # nd500-ld
make tools        # the libraries and the other tools
make test         # builds everything, then runs tests/tools/run_tests.sh
make clean        # remove build outputs
make rebuild      # clean, then all
```

`make test` runs only the tool test script `tests/tools/run_tests.sh` (10 test sections:
compile or fall back to a stored `.s`, assemble, header/symbol/relocation checks with
`nd500-dump`, disassembly checks, linking, error handling, output format). The compiler
tests in `tests/1_compiler/` and the assembler tests in `tests/asm_generated/` are run
separately; see [tests/README.md](tests/README.md).

### Installing

```bash
sudo make install                    # into /usr/local/bin
make install PREFIX=$HOME/.local     # into ~/.local/bin
make uninstall PREFIX=...            # remove them again
```

`make install` copies 13 programs: every program in the table above except
`nd500-gentest`.

The driver finds its passes through absolute paths compiled into it:
`src/compiler/driver/Makefile` passes `-DPASS1NAME`, `-DPASS2NAME`, `-DCPPNAME`,
`-DASMNAME` and `-DLDNAME` set to `$(BINDIR)/nd500-cc1` and so on, and `BINDIR` defaults
to this repository's `bin/` directory. The top-level Makefile does not pass the install
directory down, so an installed `nd500-cc` still runs `nd500-cc1`, `nd500-cc2`,
`nd500-cpp`, `nd500-as` and `nd500-ld` from the repository's `bin/`. Keep the build tree
in place after installing, rebuild the driver with `BINDIR` set, or give the pass
prefix at run time with `-B`: `nd500-cc -B/usr/local/bin/nd500- ...` runs
`/usr/local/bin/nd500-cc1`, `-cc2`, `-cpp`, `-as` and `-ld` (`cc.c:400-409` and
`cc.c:546-585`: the prefix is joined with `cc1`, `cc2`, `cpp`, `as`, `ld`). Without these
defines the driver falls back to the original `/lib/pcc1`, `/lib/pcc2`, `/lib/cpp`,
`/bin/as` and `/bin/ld` (`src/compiler/driver/cc.c:139-157`).

## From C to executable

```bash
bin/nd500-cc -S prog.c          # writes prog.s into the current directory
bin/nd500-as prog.s -o prog.o   # a.out object file
bin/nd500-dump -a prog.o        # header, symbols, relocations, strings
bin/nd500-dump -u prog.o        # undefined symbols only
bin/nd500-dis prog.o            # disassemble
bin/nd500-ld prog.o -o prog     # link
bin/nd500-dis -a prog           # disassemble with addresses and bytes
```

Notes, all from `src/compiler/driver/cc.c` and `src/nd500-ld/ld.c`:

- With `-S` the `.s` file is named after the source file and written in the current
  directory; `-o` is used only for the link step.
- `-V` makes the driver and every pass print its version string; `-v` is System V
  compatibility mode, not verbose.
- `-d` keeps the intermediate files; `-d1` stops after pass 1.
- `-W<pass>,<arg>[,<arg>...]` passes arguments to one pass. `<pass>` is `0` (cc1),
  `1` (cc2), `p` (cpp), `a` (as) or `l` (ld), for example `-W1,-e`.
- When `nd500-cc` links, it adds `-x`, `-e start`, `/lib/crt0.o` and `-lc`. No ND-500
  `crt0.o` or `libc` is part of this repository, so link with `nd500-ld` directly.
- `nd500-ld` writes ZMAGIC (text at file offset 2048) by default and IMAGIC (0411) with
  `-i` (`ld.c:1372`). It never writes OMAGIC. `-x` discards local symbols (`ld.c:276`).
- `nd500-splitseg` accepts only OMAGIC or IMAGIC, so link with `-i` before splitting.

A kernel-style build is in [examples/05-c-kernel/](examples/05-c-kernel/).

### Compiler debug flags

Pass them with `-W0,...` (cc1) or `-W1,...` (cc2), for example
`bin/nd500-cc -S -W1,-e,-m prog.c`.

- cc2 (`src/compiler/cc2/reader.c`, `p2init()`): `-e` expression trees, `-m` template
  matching, `-r` register allocation, `-a` `rallo()`, `-O` orders, `-s` shapes, `-t`
  type calls, `-u` Sethi-Ullman, `-x` machine-dependent; `-A`, `-M`, `-S`, `-c`, `-v`
  set further debug counters; `-w` suppresses warnings; `-o <file>` names the output.
- cc1 (`src/compiler/cc1/scan.c` `mainp1()`, `src/compiler/cc1/code.c` `main()`):
  `-a -b -c -d -e -i -t -x -A` set debug counters (`-a` prints the intermediate codes by
  name instead of writing them); `-Xg` turns on stabs (the driver's `-g`), `-XP`
  profiling, `-XV` prints the version.

## Map files

Map files give the address of every source line in the text segment.

```bash
bin/nd500-as -am a.s -o a.o       # writes a.map (output name, extension replaced)
bin/nd500-as -am b.s -o b.o       # writes b.map
bin/nd500-ld -m a.o b.o -o prog   # reads a.map and b.map, writes prog.map
```

- The assembler (`src/nd500-as/pass2.c:263-286`) writes three `;` header lines, then one
  line per text-segment source line:
  `file:line (T) -> 000024  # TEXT - _label`. The address is 6-digit octal and
  `_label` is the last label seen (omitted before the first label). Comments, blank lines
  and directives such as `.globl`, `.stabs` and `.align` get no entry. The file name comes
  from the `.file` directive when there is one, otherwise from the input `.s` name. When
  the `.s` holds N_SOL/N_SLINE stabs (`nd500-cc -g` makes cc1 emit them,
  `src/compiler/cc1/stab.c:656,667`), a second line with the C file and line is written
  for the same address.
- The linker reads the `.map` next to each `.o` (`src/nd500-ld/ld.c:1939-1949`), adds
  each object's relocation and writes `<output>.map` (`ld.c:2046-2111`). `-md` also keeps
  DATA and BSS entries.
- Environment variables, enabled only when set to exactly `1`: `ND500_GENERATE_MAPS`
  (both tools), `ND500_AS_MAP` (assembler, `src/nd500-as/as.c:102-106`), `ND500_LD_MAP`
  and `ND500_LD_MAP_DATA` (linker `-m` and `-md`, `src/nd500-ld/ld.c:497-504`).
- If the executable has the same base name as an object (`prog.o` linked to `prog`), the
  linker's `prog.map` replaces the assembler's `prog.map`.
- With map output on, the assembler also prints `[MAP-DEBUG]` lines on stderr
  (`src/nd500-as/pass2.c:549,558`).

More detail: [src/nd500-as/README_MAP_FILES.md](src/nd500-as/README_MAP_FILES.md).

## Host requirements

The code has been fixed to run on 64-bit little-endian hosts (x86-64, ARM64). A few
places in the assembler still assume a little-endian host; see [PORTING.md](PORTING.md).

## Documentation

| Topic | Document |
|---|---|
| Compiler internals, pass by pass | [Introduction.md](Introduction.md) |
| Host porting notes (byte order, 64-bit) | [PORTING.md](PORTING.md) |
| Open work | [TODO.md](TODO.md) |
| ND-500 architecture | [docs/architecture/ND500_COMPLETE_REFERENCE.md](docs/architecture/ND500_COMPLETE_REFERENCE.md), [docs/architecture/ND500_REGISTERS.md](docs/architecture/ND500_REGISTERS.md), [docs/architecture/ND500_INSTRUCTION_DECODE.md](docs/architecture/ND500_INSTRUCTION_DECODE.md) |
| Instruction set (official manual) | [docs/reference/nd500/instructions.md](docs/reference/nd500/instructions.md) |
| a.out format | [docs/reference/nd500/AOUT_FORMAT.md](docs/reference/nd500/AOUT_FORMAT.md) |
| Assembler syntax | [docs/toolchain/assembler/ND500_ASSEMBLER_SYNTAX.md](docs/toolchain/assembler/ND500_ASSEMBLER_SYNTAX.md) |
| Assembly generation rules | [docs/development/ASM-GEN-RULES.md](docs/development/ASM-GEN-RULES.md) |
| C language support | [docs/language/C_LANGUAGE_SUPPORT.md](docs/language/C_LANGUAGE_SUPPORT.md) |
| Debugger symbols | [docs/toolchain/debugger/DEBUGGER_SYMBOLS.md](docs/toolchain/debugger/DEBUGGER_SYMBOLS.md) |
| Linker | [docs/toolchain/tools/ND500-LD.md](docs/toolchain/tools/ND500-LD.md) |
| nd500-dump | [docs/toolchain/tools/ND500-DUMP.md](docs/toolchain/tools/ND500-DUMP.md) |
| nd500-dis | [src/nd500-dis/README.md](src/nd500-dis/README.md) |
| nd500-opcodes | [src/nd500-opcodes/README.md](src/nd500-opcodes/README.md) |
| nd500-splitseg | [docs/toolchain/tools/ND500-SPLITSEG.md](docs/toolchain/tools/ND500-SPLITSEG.md) |
| nd500-symorder | [docs/toolchain/tools/ND500-SYMORDER.md](docs/toolchain/tools/ND500-SYMORDER.md) |
| nd500-gentest | [docs/toolchain/tools/ND500-GENTEST.md](docs/toolchain/tools/ND500-GENTEST.md) |
| libaout | [src/lib/aout/README.md](src/lib/aout/README.md) |
| Examples | [examples/README.md](examples/README.md) |
| Tests | [tests/README.md](tests/README.md) |

`nd500-mkfs` and `nd500-mkproto` have no separate document yet; their usage is in the
header comment of `src/nd500-mkfs/nd500-mkfs.c` and `src/nd500-mkproto/nd500-mkproto.c`.

## Related

- [nd500x](https://github.com/RetroCoreLabs/nd500x): ND-500/ND-5000 emulator, written in C,
  that runs the code this toolchain produces.
