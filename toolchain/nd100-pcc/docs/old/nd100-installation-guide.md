# ND100 PCC Installation Guide

## Overview

The PCC cross-compiler for ND100 installs via `make install` after configuring
with `./configure --target=nd100-nd-bsd`. This document describes what files
are installed, where they go, how the compiler driver finds its tools, and how
to set up external tools (assembler, linker) so the full toolchain works.

## Build and Install

```
./configure --target=nd100-nd-bsd
make
sudo make install
```

To install to a staging directory instead of `/usr/local`:

```
make install DESTDIR=/path/to/staging
```

## Installed Files

### User-Facing Binaries (`/usr/local/bin/`)

| File | Description |
|------|-------------|
| `nd100-nd-bsd-pcc` | Compiler driver (main entry point) |
| `nd100-nd-bsd-pcpp` | Preprocessor-only driver (copy of pcc) |
| `nd100-nd-bsd-p++` | C++ driver (copy of pcc, not functional for ND100) |

### Internal Toolchain (`/usr/local/libexec/`)

These are invoked by the driver, not called directly by users:

| File | Description |
|------|-------------|
| `nd100-nd-bsd-cpp` | C preprocessor |
| `nd100-nd-bsd-ccom` | Combined compiler (frontend + backend) |
| `nd100-nd-bsd-cc2` | Peephole optimizer |

### Man Pages (`/usr/local/share/man/man1/`)

| File | Description |
|------|-------------|
| `nd100-nd-bsd-pcc.1` | Driver man page |
| `nd100-nd-bsd-pcpp.1` | Preprocessor driver man page |
| `nd100-nd-bsd-p++.1` | C++ driver man page |
| `nd100-nd-bsd-cpp.1` | Preprocessor man page |
| `nd100-nd-bsd-ccom.1` | Compiler man page |

### Directories Created (empty, for user population)

| Path | Purpose |
|------|---------|
| `/usr/local/nd100-nd-bsd/include/` | Standard include path (STDINC) |
| `/usr/local/nd100-nd-bsd/lib/` | Standard library path (LIBDIR) |
| `/usr/local/lib/pcc/nd100-nd-bsd/1.2.0.DEVEL/include/` | PCC-specific includes |
| `/usr/local/lib/pcc/nd100-nd-bsd/1.2.0.DEVEL/lib/` | PCC-specific libraries |

All binaries are stripped during install.

## Compiler Architecture: ccom vs cc0/cc1

PCC supports two linking modes for the compiler proper, controlled at
configure time:

### Default Mode: Combined (`ccom`)

```
./configure --target=nd100-nd-bsd
```

Builds `nd100-nd-bsd-ccom` -- a single binary containing both Pass 1
(frontend: lexing, parsing, semantic analysis, IR generation) and Pass 2
(backend: register allocation, pattern matching, code generation).

The driver invokes: `cpp -> ccom -> cc2 -> as -> ld`

### Two-Pass Mode: Split (`cc0` + `cc1`)

```
./configure --target=nd100-nd-bsd --enable-twopass
```

Builds two separate binaries instead of `ccom`:

| Binary | Pass | Compiled With | Object Files |
|--------|------|---------------|-------------|
| `nd100-nd-bsd-cc0` | Pass 1 (frontend) | `-DPASS1` | builtins, cgram, code, common, compat, complex, dwarf, external, gcc_compat, init, inline, local, main, optim, params, pftn, softfloat, scan, stabs, symtabs, trees, unicode |
| `nd100-nd-bsd-cc1` | Pass 2 (backend) | `-DPASS2` | common2, compat, external, local2, main2, match, optim2, order, reader, regs, table |

The driver invokes: `cpp -> cc0 -> cc1 -> cc2 -> as -> ld`

In two-pass mode, `cc0` writes intermediate representation to a temp file,
then `cc1` reads it and produces assembly. This was historically useful on
memory-constrained systems where loading both passes simultaneously was
impractical.

The ND100 target uses the default combined mode. The split mode is
available but untested for ND100.

## Compilation Pipeline

The driver (`nd100-nd-bsd-pcc`) orchestrates the full compilation pipeline:

```
source.c
   |
   v
 [cpp]  -  C preprocessor (macro expansion, includes)
   |
   v
 [ccom]  -  Compiler (C -> assembly)      or  [cc0] -> [cc1]
   |
   v
 [cc2]  -  Peephole optimizer (assembly -> optimized assembly)
   |
   v
 [as]  -  Assembler (assembly -> object)   ** external, not part of PCC **
   |
   v
 [ld]  -  Linker (objects -> executable)   ** external, not part of PCC **
```

The cc2 peephole optimizer runs when `-O` is passed, or always if PCC was
built with `NEED_CC2` defined (which it is for ND100).

## External Tool Dependencies

The compiler driver expects two external tools that are NOT part of PCC:

| Tool | Driver Looks For | Description |
|------|-----------------|-------------|
| Assembler | `nd100-nd-bsd-as` | ND100 cross-assembler |
| Linker | `nd100-nd-bsd-ld` | ND100 a.out linker |

The driver searches for these on `$PATH` and in `libexecdir`.

### Setting Up the Assembler and Linker

Create symlinks so the driver can find them:

```
sudo ln -s /path/to/nd100-as/as /usr/local/bin/nd100-nd-bsd-as
sudo ln -s /path/to/nd100-ld/nd100-ld /usr/local/bin/nd100-nd-bsd-ld
```

Without these symlinks, `nd100-nd-bsd-pcc` will fail at the assembly or
link stage with a "not found" error.

## Setting Up Include and Library Paths

### Option A: Use `-I` and `-L` flags

```
nd100-nd-bsd-pcc -xuchar \
    -I /path/to/nd100-libc/include \
    -L /path/to/nd100-libc/lib -lc \
    test.c -o test.out
```

### Option B: Populate the standard directories

Copy headers and libraries into the paths PCC searches by default:

```
# Headers
sudo cp /path/to/nd100-libc/include/*.h /usr/local/nd100-nd-bsd/include/

# Libraries and CRT objects
sudo cp /path/to/nd100-libc/lib/libc.a /usr/local/nd100-nd-bsd/lib/
sudo cp /path/to/nd100-libc/build/crt/*.o /usr/local/nd100-nd-bsd/lib/
```

Then compilation simplifies to:

```
nd100-nd-bsd-pcc -xuchar test.c -lc -o test.out
```

## Quick Reference: All Installed Files

```
/usr/local/
  bin/
    nd100-nd-bsd-pcc          # compiler driver
    nd100-nd-bsd-pcpp         # preprocessor-only driver
    nd100-nd-bsd-p++          # C++ driver (non-functional for ND100)
  libexec/
    nd100-nd-bsd-cpp          # C preprocessor
    nd100-nd-bsd-ccom         # compiler (or cc0+cc1 in two-pass mode)
    nd100-nd-bsd-cc2          # peephole optimizer
  lib/pcc/nd100-nd-bsd/1.2.0.DEVEL/
    include/                  # (empty, PCC-specific headers)
    lib/                      # (empty, PCC-specific libraries)
  nd100-nd-bsd/
    include/                  # (empty, standard headers go here)
    lib/                      # (empty, standard libraries go here)
  share/man/man1/
    nd100-nd-bsd-pcc.1
    nd100-nd-bsd-pcpp.1
    nd100-nd-bsd-p++.1
    nd100-nd-bsd-cpp.1
    nd100-nd-bsd-ccom.1
```

## Hardcoded Paths in config.h

These paths are compiled into the binaries and used at runtime:

| Define | Value | Used By |
|--------|-------|---------|
| `STDINC` | `/usr/local/nd100-nd-bsd/include` | cpp (default include search) |
| `LIBDIR` | `/usr/local/nd100-nd-bsd/lib/` | driver (default library search) |
| `PREPROCESSOR` | `nd100-nd-bsd-cpp` | driver |
| `COMPILER` | `nd100-nd-bsd-ccom` | driver |
| `CC2` | `nd100-nd-bsd-cc2` | driver |
| `ASSEMBLER` | `nd100-nd-bsd-as` | driver |
| `LINKER` | `nd100-nd-bsd-ld` | driver |

To change these paths, re-run `./configure --target=nd100-nd-bsd` with
`--prefix=/new/path` and rebuild.
